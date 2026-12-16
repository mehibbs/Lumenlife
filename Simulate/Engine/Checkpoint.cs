using System;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Security.Cryptography;
using System.Text;

// Never give native code a file or a user-selected path. Only the engine
// produces these records. The small authenticated header also serves as the
// Load World preview, independent of the live native context.
internal sealed class Checkpoint
{
    internal WorldInfo World;
    internal uint Seed, Hash;
    internal int Era;
    internal long Revision, DiskBytes;
    internal bool Recovered;

    // Native counts are signed ints and the Framework uses single arrays.
    // Check this before allocating for CaptureSea or an observation too.
    internal static int CheckedLength(int length)
    {
        if (length <= 0 || length > 0x7fefffff)
            throw new InvalidDataException("The world data size is outside the engine's supported range.");
        return length;
    }

    static byte[] Entropy(string id, string part)
    {
        return Encoding.ASCII.GetBytes("Lumenlife.Engine.Wild.Discovery." + id + "." + part);
    }

    static byte[] Protect(string id, string part, byte[] bytes)
    {
        return ProtectedData.Protect(bytes, Entropy(id, part), DataProtectionScope.CurrentUser);
    }

    static byte[] Unprotect(string id, string part, byte[] bytes)
    {
        return ProtectedData.Unprotect(bytes, Entropy(id, part), DataProtectionScope.CurrentUser);
    }

    byte[] Header(int length, byte[] body)
    {
        using (var stream = new MemoryStream())
        using (var writer = new BinaryWriter(stream))
        using (var sha = SHA256.Create())
        {
            writer.Write(Revision);
            writer.Write(World.PlayedUtc.Ticks);
            writer.Write(Seed);
            writer.Write(Hash);
            writer.Write(World.Tick);
            writer.Write(World.Population);
            writer.Write(World.Depth);
            writer.Write(Era);
            writer.Write(length);
            writer.Write(body.Length);
            writer.Write(sha.ComputeHash(body));
            return Protect(World.Id, "header", stream.ToArray());
        }
    }

    internal void Write(FileStream file, byte[] state)
    {
        byte[] body;
        using (var compressed = new MemoryStream())
        {
            using (var zip = new DeflateStream(compressed, CompressionLevel.Fastest, true))
                zip.Write(state, 0, state.Length);
            body = Protect(World.Id, "state", compressed.ToArray());
        }
        byte[] header = Header(state.Length, body);
        var writer = new BinaryWriter(file);
        writer.Write(header.Length);
        writer.Write(header);
        writer.Write(body);
        file.Flush(true);

        // Check the bytes on disk before replacing either published slot.
        file.Position = 0;
        Checkpoint check = Read(file, World.Id, null);
        if (check == null || check.Revision != Revision) throw new InvalidDataException();
    }

    static byte[] Expand(string id, byte[] body, int size)
    {
        using (var compressed = new MemoryStream(Unprotect(id, "state", body)))
        using (var zip = new DeflateStream(compressed, CompressionMode.Decompress))
        {
            var state = new byte[size];
            int pos = 0;
            while (pos < size)
            {
                int count = zip.Read(state, pos, size - pos);
                if (count == 0) throw new InvalidDataException();
                pos += count;
            }
            if (zip.ReadByte() != -1) throw new InvalidDataException();
            return state;
        }
    }

    internal static Checkpoint Read(FileStream file, string id, Func<Checkpoint, byte[], bool> restore)
    {
        var input = new BinaryReader(file);
        int length = input.ReadInt32();
        if (length < 1 || length > 4096 || length > file.Length - 4) throw new InvalidDataException();
        byte[] header = Unprotect(id, "header", input.ReadBytes(length));

        // Both the compressed and expanded sizes must come from the sealed
        // record for this world. Never allocate based on the file length.
        var info = new WorldInfo { Id = id, Name = WorldFiles.Name(id) };
        var save = new Checkpoint { World = info };
        using (var stream = new MemoryStream(header))
        using (var reader = new BinaryReader(stream))
        using (var sha = SHA256.Create())
        {
            save.Revision = reader.ReadInt64();
            info.PlayedUtc = new DateTime(reader.ReadInt64(), DateTimeKind.Utc);
            save.Seed = reader.ReadUInt32();
            save.Hash = reader.ReadUInt32();
            info.Tick = reader.ReadInt64();
            info.Population = reader.ReadInt32();
            info.Depth = reader.ReadInt32();
            save.Era = reader.ReadInt32();
            int size = CheckedLength(reader.ReadInt32());
            int stored = CheckedLength(reader.ReadInt32());
            byte[] digest = reader.ReadBytes(32);
            if (stream.Position != stream.Length || save.Revision <= 0 || info.Tick < 0 ||
                info.Population < 0 || info.Depth < 1 || save.Era < 1 ||
                stored != file.Length - file.Position) throw new InvalidDataException();

            if (restore == null)
            {
                if (!sha.ComputeHash(file).SequenceEqual(digest)) throw new InvalidDataException();
            }
            else
            {
                byte[] body = input.ReadBytes(stored);
                if (body.Length != stored || !sha.ComputeHash(body).SequenceEqual(digest))
                    throw new InvalidDataException();
                if (!restore(save, Expand(id, body, size))) return null;
            }
        }
        return save;
    }
}
