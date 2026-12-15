using System;
using System.Collections.Generic;
using System.IO;
using System.Security.Cryptography;

internal sealed class WorldFiles
{
    readonly string folder, present, previous;
    internal readonly string Id;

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

    Checkpoint Read(string path, Func<Checkpoint, byte[], bool> restore)
    {
        if (!Exists(path, false)) return null;
        try
        {
            using (var file = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.Read))
                return Checkpoint.Read(file, Id, restore);
        }
        catch (EndOfStreamException) { return null; }
        catch (InvalidDataException) { return null; }
        catch (CryptographicException) { return null; }
        catch (ArgumentOutOfRangeException) { return null; }
        // Sharing violations and permission errors are temporary. Never
        // roll a player back and replace the newest save because it was busy.
    }

    internal Checkpoint Open(Func<Checkpoint, byte[], bool> restore)
    {
        CheckPath(folder);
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
                    if (Read(present, null) != null)
                        throw new IOException("A newer checkpoint is present.");
                    File.Replace(temp, present, damaged);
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
