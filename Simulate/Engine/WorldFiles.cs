using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Security.AccessControl;
using System.Security.Cryptography;
using Microsoft.Win32.SafeHandles;

internal sealed class WorldFiles
{
    readonly string folder, present, previous;
    internal readonly string Id;
    byte[] rejectedPresent;

    // Resolve only local drive paths. The launcher may append a final "\.".
    internal static string Profile(string argument)
    {
        if (argument.Length < 3 || argument[1] != ':' || argument.IndexOf(':', 2) >= 0 ||
            (argument[2] != '\\' && argument[2] != '/')) throw new InvalidDataException();
        string path = Path.GetFullPath(argument);
        if (path == Path.GetPathRoot(path)) throw new InvalidDataException();
        return path;
    }

    static bool Exists(string path, bool directory)
    {
        FileAttributes attributes;
        try { attributes = File.GetAttributes(path); }
        catch (FileNotFoundException) { return false; }
        catch (DirectoryNotFoundException) { return false; }
        if ((attributes & FileAttributes.ReparsePoint) != 0 ||
            ((attributes & FileAttributes.Directory) != 0) != directory)
            throw new IOException("Unexpected link or file in the save folder.");
        return true;
    }

    static void CheckPath(string path)
    {
        for (var dir = new DirectoryInfo(path); dir != null; dir = dir.Parent)
            Exists(dir.FullName, true);
    }

    internal static FileStream LockProfile(string profile)
    {
        CheckPath(profile);
        Directory.CreateDirectory(profile);
        string path = Path.Combine(profile, "Engine.lock");
        Exists(path, false);
        return new FileStream(path, FileMode.OpenOrCreate, FileAccess.ReadWrite, FileShare.None);
    }

    static bool IsId(string value)
    {
        Guid id;
        return value != null && value.Length == 32 && Guid.TryParseExact(value, "N", out id)
            && value == id.ToString("N");
    }

    internal static string Name(string id)
    {
        string[] waters = { "Bay", "Sound", "Lagoon", "Reach", "Cove", "Strait", "Shore", "Inlet" };
        string[] colours = { "Glass", "Amber", "Opal", "Jade", "Silver", "Coral", "Pearl", "Indigo" };
        return colours[id[0] % colours.Length] + " " + waters[id[1] % waters.Length] +
            " " + id.Substring(2, 4).ToUpperInvariant();
    }

    internal WorldFiles(string profile, string id)
    {
        if (!IsId(id)) throw new InvalidDataException("Choose a saved world from the list.");
        Id = id;
        folder = Path.Combine(profile, "Worlds", id);
        present = Path.Combine(folder, "Present.sea");
        previous = present + ".previous";
    }

    static long Size(string path)
    {
        return Exists(path, false) ? new FileInfo(path).Length : 0;
    }

    static byte[] Fingerprint(FileStream file)
    {
        // A larger file cannot be a Framework checkpoint. Never scan or
        // replace it automatically, even when the other slot is usable.
        if (file.Length > Int32.MaxValue) return null;
        file.Position = 0;
        using (var sha = SHA256.Create()) return sha.ComputeHash(file);
    }

    Checkpoint Verify(FileStream file, Func<Checkpoint, byte[], bool> restore)
    {
        try { return Checkpoint.Read(file, Id, restore); }
        catch (EndOfStreamException) { }
        catch (InvalidDataException) { }
        catch (CryptographicException) { }
        catch (ArgumentOutOfRangeException) { }
        return null;
    }

    Checkpoint Read(string path, Func<Checkpoint, byte[], bool> restore)
    {
        if (!Exists(path, false)) return null;
        using (var file = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.Read))
        {
            Checkpoint valid = Verify(file, restore);
            if (valid != null) return valid;
            // A sealed file can still fail native validation. Record the
            // exact bytes rejected on this handle before trying the backup.
            // Sharing failures, out of memory and other I/O errors propagate.
            if (restore != null && path == present) rejectedPresent = Fingerprint(file);
            return null;
        }
    }

    // Lock both slots before removing either. Delete through the handles
    // we authenticated, so a later path lookup cannot target another file.
    [DllImport("kernel32.dll")]
    static extern bool SetFileInformationByHandle(SafeFileHandle handle, int infoClass,
        ref byte deleteFile, uint size);

    static FileStream LockSlot(string path)
    {
        if (!Exists(path, false)) return null;
        return new FileStream(path, FileMode.Open, FileSystemRights.Read | FileSystemRights.Delete,
            FileShare.None, 4096, FileOptions.None);
    }

    static bool SetRemoval(FileStream file, byte delete)
    {
        const int FileDispositionInfo = 4;
        return SetFileInformationByHandle(file.SafeFileHandle, FileDispositionInfo, ref delete, 1);
    }

    internal static void Delete(string profile, string key)
    {
        var world = new WorldFiles(profile, key.Split(':')[0]);
        try
        {
            CheckPath(world.folder);
            using (var current = LockSlot(world.present))
            using (var backup = LockSlot(world.previous))
            {
                Checkpoint latest = current == null ? null : world.Verify(current, null);
                Checkpoint recovery = backup == null ? null : world.Verify(backup, null);
                Checkpoint listed = latest ?? recovery;
                if (listed == null || listed.World.DeleteKey != key)
                    throw new InvalidOperationException("The save changed. Reopen Load World and check your selection.");
                // Never touch an unidentified file, even in a known slot.
                if (recovery != null && !SetRemoval(backup, 1)) throw new IOException();
                if (latest != null && !SetRemoval(current, 1))
                {
                    // Undo the pending removal while the recovery handle is open.
                    if (recovery != null) SetRemoval(backup, 0);
                    throw new IOException();
                }
            }
        }
        catch (Exception error)
        {
            if (!(error is IOException || error is UnauthorizedAccessException)) throw;
            throw new IOException("Could not finish deleting this world. Check folder access and reopen Load World.");
        }
        // Only remove an empty directory. Preserve unrelated files and snapshots.
        try { Directory.Delete(world.folder); }
        catch (IOException) { }
        catch (UnauthorizedAccessException) { }
    }

    internal Checkpoint Open(Func<Checkpoint, byte[], bool> restore)
    {
        CheckPath(folder);
        rejectedPresent = null;
        long bytes = checked(Size(present) + Size(previous));
        Checkpoint save = Read(present, restore);
        if (save == null)
        {
            save = Read(previous, restore);
            if (save == null) throw new InvalidDataException("Neither checkpoint could be verified. Both files were kept.");
            save.Recovered = true;
        }
        save.DiskBytes = bytes;
        return save;
    }

    internal static WorldInfo[] List(string profile, out string warning)
    {
        warning = "";
        var worlds = new List<WorldInfo>();
        string root = Path.Combine(profile, "Worlds");
        CheckPath(root);
        if (!Exists(root, true)) return worlds.ToArray();
        int scanned = 0;
        foreach (string path in Directory.EnumerateDirectories(root))
        {
            if (++scanned > 10000)
            {
                warning = "There are too many folders to show every world.";
                break;
            }
            string id = Path.GetFileName(path);
            if (!IsId(id)) continue;
            try
            {
                var files = new WorldFiles(profile, id);
                worlds.Add(files.Open(null).World);
            }
            catch (Exception error)
            {
                if (!(error is IOException || error is UnauthorizedAccessException ||
                      error is InvalidDataException || error is OverflowException)) throw;
                warning = "Some worlds could not be verified. Their files were kept.";
            }
        }
        worlds.Sort((a, b) => b.PlayedUtc.CompareTo(a.PlayedUtc));
        return worlds.ToArray();
    }

    // The engine serialises publication with world changes and other writes.
    // A failed save must not rotate a damaged present over a recovered copy.
    internal void Publish(Checkpoint last, Checkpoint next, byte[] state)
    {
        CheckPath(folder);
        if (last == null)
        {
            if (Exists(folder, true)) throw new IOException("That world folder is already in use.");
            Directory.CreateDirectory(folder);
        }
        string temp = Path.Combine(folder, Guid.NewGuid().ToString("N") + ".part");
        bool created = false;
        try
        {
            using (var output = new FileStream(temp, FileMode.CreateNew, FileAccess.ReadWrite, FileShare.None))
            {
                created = true;
                next.Write(output, state);
                next.DiskBytes = output.Length;
            }
            CheckPath(folder);
            if (last == null)
            {
                File.Move(temp, present);
                created = false;
                return;
            }

            string good = last.Recovered ? previous : present;
            Checkpoint disk = Read(good, null);
            if (disk == null || disk.Revision != last.Revision)
                throw new IOException("The saved world changed outside the engine.");
            next.DiskBytes += Size(good);
            string damaged = Path.Combine(folder, Guid.NewGuid().ToString("N") + ".damaged");
            if (last.Recovered)
            {
                if (!Exists(present, false)) File.Move(temp, present);
                else
                {
                    using (var file = new FileStream(present, FileMode.Open, FileAccess.Read,
                        FileShare.Read | FileShare.Delete))
                    {
                        byte[] current = Fingerprint(file);
                        if (current == null || rejectedPresent == null || !current.SequenceEqual(rejectedPresent))
                            throw new IOException("The rejected checkpoint changed outside the engine.");
                        File.Replace(temp, present, damaged);
                    }
                }
            }
            else
            {
                if (Exists(previous, false))
                {
                    Checkpoint backup = Read(previous, null);
                    if (backup == null) File.Move(previous, damaged);
                    else if (backup.Revision >= last.Revision)
                        throw new IOException("The recovery copy has changed.");
                }
                File.Replace(temp, present, previous);
            }
            created = false;
        }
        finally
        {
            if (created)
            {
                try { File.Delete(temp); }
                catch (IOException) { }
                catch (UnauthorizedAccessException) { }
            }
        }
    }
}
