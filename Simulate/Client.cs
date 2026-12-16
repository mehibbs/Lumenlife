using System;
using System.Diagnostics;
using System.IO;
using System.IO.Pipes;
using System.Security.AccessControl;
using System.Security.Cryptography;
using System.Security.Principal;
using System.Text;
using System.Threading;

// Shared by the engine and desktop executables. Neither the UI nor the
// transport knows how to step a world or open a checkpoint.
internal sealed class WorldInfo
{
    internal string Id, Name;
    internal long Tick;
    internal int Population, Depth;
    internal DateTime PlayedUtc;
    internal string DeleteKey
    {
        get { return Id + ":" + PlayedUtc.Ticks.ToString(System.Globalization.CultureInfo.InvariantCulture); }
    }
}

// Exact LLDecision layout on Windows x64. The host copies one record while
// holding the native lock. Only the requesting desktop expands its rows.
internal sealed class MindSample
{
    internal const int RecordBytes = 3212;
    internal int Id, Tick, Ordinal, HandDecisions;
    internal float[] Inputs, Previous, Memory, Leak, Hidden, Motors, Critic, Palm;
    internal float[] HandInputs, Prior, Preference, Command;
    internal float Error, Change, Reward, Baseline, Grip, GripPreference, GripPrior;

    static float[] Row(byte[] record, ref int offset, int count)
    {
        var values = new float[count];
        int bytes = count * sizeof(float);
        Buffer.BlockCopy(record, offset, values, 0, bytes);
        offset += bytes;
        return values;
    }

    internal static MindSample Decode(byte[] record)
    {
        int offset = 4 * sizeof(int);
        var sample = new MindSample
        {
            Id = BitConverter.ToInt32(record, 0),
            Tick = BitConverter.ToInt32(record, 4),
            Ordinal = BitConverter.ToInt32(record, 8),
            HandDecisions = BitConverter.ToInt32(record, 12),
            Inputs = Row(record, ref offset, 32),
            Previous = Row(record, ref offset, 10),
            Memory = Row(record, ref offset, 10),
            Leak = Row(record, ref offset, 10),
            Hidden = Row(record, ref offset, 10 * 42),
            Motors = Row(record, ref offset, 4 * 42),
            Critic = Row(record, ref offset, 42),
            Palm = Row(record, ref offset, 3 * 22),
            HandInputs = Row(record, ref offset, 22),
            Prior = Row(record, ref offset, 4),
            Preference = Row(record, ref offset, 4),
            Command = Row(record, ref offset, 4),
            Error = BitConverter.ToSingle(record, offset),
            Change = BitConverter.ToSingle(record, offset + 4),
            Reward = BitConverter.ToSingle(record, offset + 8),
            Baseline = BitConverter.ToSingle(record, offset + 12),
            Grip = BitConverter.ToSingle(record, offset + 16),
            GripPreference = BitConverter.ToSingle(record, offset + 20),
            GripPrior = BitConverter.ToSingle(record, offset + 24)
        };
        return sample;
    }
}

internal sealed class Relative
{
    internal int Id, Generation, Entered, Death;
}

// Matches the fixed-size ReadFamily result in Runner.cpp. A missing group
// means its records could not be listed in full. An empty one is known.
internal sealed class FamilyBranch
{
    const int Slots = 12;
    internal const int RecordBytes = (6 + 4 * (3 + 2 * Slots)) * sizeof(int);
    internal int Root, LineLiving, LineTotal, LivingBelow;
    internal Relative Subject, Parent, Grandparent;
    internal Relative[] Siblings, Children;

    static Relative Life(BinaryReader input, long tick)
    {
        var life = new Relative { Id = input.ReadInt32(), Generation = input.ReadInt32(),
            Entered = input.ReadInt32(), Death = input.ReadInt32() };
        if (life.Id < 1 || life.Generation < 1 || life.Entered < 0 || life.Entered > tick ||
            (life.Death != 0 && (life.Death <= life.Entered || life.Death > tick)))
            throw new InvalidDataException("Invalid family dates.");
        return life;
    }

    static Relative[] Group(BinaryReader input, int count, long tick)
    {
        if (count < -1 || count > Slots) throw new InvalidDataException("Invalid family size.");
        var lives = count < 0 ? null : new Relative[count];
        for (int i = 0; i < count; ++i) lives[i] = Life(input, tick);
        return lives;
    }

    internal static FamilyBranch Decode(byte[] record, int id, long tick)
    {
        using (var input = new BinaryReader(new MemoryStream(record)))
        {
            var branch = new FamilyBranch { Root = input.ReadInt32(), LineLiving = input.ReadInt32(),
                LineTotal = input.ReadInt32(), LivingBelow = input.ReadInt32() };
            int siblings = input.ReadInt32(), children = input.ReadInt32();
            branch.Subject = Life(input, tick);
            if (branch.Subject.Id != id || branch.Root < 1 || branch.Root > id ||
                branch.LineTotal < 1 || branch.LineLiving > branch.LineTotal ||
                branch.LivingBelow < 0 || branch.LivingBelow > branch.LineLiving)
                throw new InvalidDataException("Invalid family branch.");
            if (branch.Subject.Generation > 1) branch.Parent = Life(input, tick);
            if (branch.Subject.Generation > 2) branch.Grandparent = Life(input, tick);
            input.BaseStream.Position = (6 + 4 * 3) * sizeof(int);
            branch.Siblings = Group(input, siblings, tick);
            input.BaseStream.Position = (6 + 4 * (3 + Slots)) * sizeof(int);
            branch.Children = Group(input, children, tick);
            return branch;
        }
    }
}

internal sealed class Reply
{
    internal string Session = "", Warning = "", Name = "", Id = "";
    internal string Visit = "";
    internal bool ViewReady;
    internal long Tick, SavedTick, DiskBytes;
    internal int Speed, Focus;
    internal bool Awake, Extinct;
    internal uint Seed, Hash;
    internal WorldInfo[] Worlds = new WorldInfo[0];
    internal double[] Values, Points, Series;
    internal int[] Events;
    internal byte[] Terrain;
    internal int Count;
    internal byte[] MindRecord { get; set; } // Host only, before writing the pipe.
    internal MindSample Mind; // Desktop only.
    internal byte[] FamilyRecord { get; set; }
    internal FamilyBranch Family;
}

internal sealed class Request
{
    internal string Session, Verb, Value;
    internal int Number;
    internal bool FromExplore;
}

internal sealed class EngineClient
{
    readonly string folder;
    readonly object gate = new object();
    string session = "";
    internal string PipeName { get; private set; }

    internal EngineClient(string folder)
    {
        this.folder = Path.GetFullPath(folder);
        PipeName = EngineWire.Name(this.folder);
    }

    internal static string DefaultFolder()
    {
        string test = Environment.GetEnvironmentVariable("LUMENLIFE_PROFILE");
        if (!String.IsNullOrWhiteSpace(test)) return Path.GetFullPath(test);
        return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
            "Lumenlife", "DeepTimeDiscovery");
    }

    internal Reply Connect()
    {
        lock (gate)
        {
            // Start only on a connection timeout. Never retry a command whose
            // outcome is unknown. The host independently locks the profile.
            try { return Exchange("Status", "", 0, 400); }
            catch (TimeoutException) { }
            string executable = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "Engine.exe");
            var info = new ProcessStartInfo(executable, "\"" + Path.Combine(folder, ".") + "\"");
            info.UseShellExecute = false;
            info.CreateNoWindow = true;
            info.WorkingDirectory = AppDomain.CurrentDomain.BaseDirectory;
            using (var process = Process.Start(info))
            {
                for (int attempt = 0; attempt < 40; ++attempt)
                {
                    try { return Exchange("Status", "", 0, 250); }
                    catch (TimeoutException)
                    {
                        if (process.HasExited && attempt >= 3) break;
                    }
                }
            }
            throw new IOException("The world engine did not respond. Check the installation and save folder.");
        }
    }

    internal Reply Call(string verb, string value = "", int number = 0)
    {
        lock (gate) return Exchange(verb, value, number, 5000);
    }

    Reply Exchange(string verb, string value, int number, int timeout)
    {
        using (var pipe = new NamedPipeClientStream(".", PipeName, PipeDirection.InOut,
            PipeOptions.Asynchronous, TokenImpersonationLevel.Identification))
        {
            pipe.Connect(timeout);
            using (EngineWire.TimeoutAfter(pipe, 60000))
            {
                var output = new BinaryWriter(pipe);
                output.Write(EngineWire.Desktop);
                EngineWire.Put(output, session);
                EngineWire.Put(output, verb);
                EngineWire.Put(output, value);
                output.Write(number);
                output.Flush();
                var input = new BinaryReader(pipe);
                if (input.ReadInt32() != 1) throw new IOException(EngineWire.Get(input));
                if (verb == "Mind") return EngineWire.ReadMind(input, session, number);
                if (verb == "Family") return EngineWire.ReadFamily(input, session, number);
                Reply result = EngineWire.ReadReply(input);
                if (verb == "Status" || verb == "New" || verb == "Load" || verb == "Menu")
                    session = result.Session;
                return result;
            }
        }
    }
}

internal static class EngineWire
{
    internal const uint Desktop = 0x31444c4c;
    const uint Explore = 0x31454c4c;
    const int TextLimit = 65536;

    internal static string Name(string folder)
    {
        string identity = WindowsIdentity.GetCurrent().User.Value;
        string path = Path.GetFullPath(folder).TrimEnd('\\', '/').ToUpperInvariant();
        using (var sha = SHA256.Create())
        {
            byte[] hash = sha.ComputeHash(Encoding.UTF8.GetBytes(identity + "|" + path));
            return "LumenDiscovery-" + BitConverter.ToString(hash, 0, 16).Replace("-", "");
        }
    }

    // A view lost in the middle of a request must not hold the server forever.
    internal static Timer TimeoutAfter(Stream stream, int milliseconds)
    {
        return new Timer(delegate
        {
            try { stream.Dispose(); }
            catch (IOException) { }
        }, null, milliseconds, Timeout.Infinite);
    }

    internal static void Put(BinaryWriter output, string value)
    {
        byte[] data = Encoding.UTF8.GetBytes(value ?? "");
        if (data.Length > TextLimit) throw new InvalidDataException("Message is too long.");
        output.Write(data.Length);
        output.Write(data);
    }

    static byte[] Exact(BinaryReader input, int count)
    {
        if (count < 0 || count > 1024 * 1024) throw new InvalidDataException("Invalid message length.");
        byte[] bytes = input.ReadBytes(count);
        if (bytes.Length != count) throw new EndOfStreamException();
        return bytes;
    }

    internal static string Get(BinaryReader input)
    {
        int length = input.ReadInt32();
        if (length > TextLimit) throw new InvalidDataException("Message is too long.");
        return Encoding.UTF8.GetString(Exact(input, length));
    }

    static void SendArray(BinaryWriter output, Array source)
    {
        int length = Buffer.ByteLength(source);
        var bytes = new byte[length];
        Buffer.BlockCopy(source, 0, bytes, 0, length);
        output.Write(bytes);
    }

    static void Fill(BinaryReader input, Array target)
    {
        byte[] bytes = Exact(input, Buffer.ByteLength(target));
        Buffer.BlockCopy(bytes, 0, target, 0, bytes.Length);
    }

    // Inspection replies have a fixed header and at most one fixed-size record.
    // No status, world list, live frame or chart data travels on this path.
    static void WriteInspection(BinaryWriter output, Reply reply, byte[] record)
    {
        output.Write(Encoding.ASCII.GetBytes(reply.Session));
        output.Write(reply.Tick);
        output.Write(reply.Focus);
        output.Write(reply.Extinct);
        output.Write(record != null);
        if (record != null) output.Write(record);
    }

    static Reply ReadInspection(BinaryReader input, string session, int id)
    {
        var reply = new Reply
        {
            Session = Encoding.ASCII.GetString(Exact(input, 32)),
            Tick = input.ReadInt64(),
            Focus = input.ReadInt32(),
            Extinct = input.ReadBoolean()
        };
        if (reply.Session != session || reply.Focus != id || reply.Tick < 0)
            throw new InvalidDataException("The record belongs to a different selection.");
        return reply;
    }

    internal static Reply ReadFamily(BinaryReader input, string session, int id)
    {
        Reply reply = ReadInspection(input, session, id);
        if (input.ReadBoolean())
            reply.Family = FamilyBranch.Decode(Exact(input, FamilyBranch.RecordBytes), id, reply.Tick);
        return reply;
    }

    internal static Reply ReadMind(BinaryReader input, string session, int id)
    {
        Reply reply = ReadInspection(input, session, id);
        if (!input.ReadBoolean()) return reply;
        MindSample sample = MindSample.Decode(Exact(input, MindSample.RecordBytes));
        if (reply.Extinct || sample.Id != id || id <= 0 || sample.Tick < 0 || sample.Tick > reply.Tick ||
            sample.Ordinal < 0 || sample.HandDecisions < 0 || sample.HandDecisions > sample.Ordinal)
            throw new InvalidDataException("Invalid decision.");
        reply.Mind = sample;
        return reply;
    }

    static void WriteReply(BinaryWriter output, Reply reply)
    {
        Put(output, reply.Session);
        Put(output, reply.Visit);
        output.Write(reply.ViewReady);
        Put(output, reply.Warning);
        Put(output, reply.Name);
        Put(output, reply.Id);
        output.Write(reply.Tick);
        output.Write(reply.SavedTick);
        output.Write(reply.DiskBytes);
        output.Write(reply.Speed);
        output.Write(reply.Focus);
        output.Write(reply.Awake);
        output.Write(reply.Extinct);
        output.Write(reply.Seed);
        output.Write(reply.Hash);
        WorldInfo[] worlds = reply.Worlds ?? new WorldInfo[0];
        output.Write(worlds.Length);
        foreach (WorldInfo world in worlds)
        {
            Put(output, world.Id);
            Put(output, world.Name);
            output.Write(world.Tick);
            output.Write(world.Population);
            output.Write(world.Depth);
            output.Write(world.PlayedUtc.ToBinary());
        }
        output.Write(reply.Values != null);
        if (reply.Values == null) return;
        output.Write(reply.Count);
        SendArray(output, reply.Values);
        SendArray(output, reply.Points);
        SendArray(output, reply.Series);
        SendArray(output, reply.Events);
        SendArray(output, reply.Terrain);
    }

    internal static Reply ReadReply(BinaryReader input)
    {
        var reply = new Reply();
        reply.Session = Get(input);
        reply.Visit = Get(input);
        reply.ViewReady = input.ReadBoolean();
        reply.Warning = Get(input);
        reply.Name = Get(input);
        reply.Id = Get(input);
        reply.Tick = input.ReadInt64();
        reply.SavedTick = input.ReadInt64();
        reply.DiskBytes = input.ReadInt64();
        reply.Speed = input.ReadInt32();
        reply.Focus = input.ReadInt32();
        reply.Awake = input.ReadBoolean();
        reply.Extinct = input.ReadBoolean();
        reply.Seed = input.ReadUInt32();
        reply.Hash = input.ReadUInt32();
        int count = input.ReadInt32();
        if (count < 0 || count > 1000000) throw new InvalidDataException("Invalid world count.");
        reply.Worlds = new WorldInfo[count];
        for (int i = 0; i < count; ++i)
        {
            var world = new WorldInfo();
            world.Id = Get(input);
            world.Name = Get(input);
            world.Tick = input.ReadInt64();
            world.Population = input.ReadInt32();
            world.Depth = input.ReadInt32();
            world.PlayedUtc = DateTime.FromBinary(input.ReadInt64());
            reply.Worlds[i] = world;
        }
        if (!input.ReadBoolean()) return reply;
        reply.Count = input.ReadInt32();
        if (reply.Count < 0 || reply.Count > 2048) throw new InvalidDataException("Invalid sample count.");
        reply.Values = new double[40];
        reply.Points = new double[448 * 6];
        reply.Series = new double[2048 * 24];
        reply.Events = new int[96];
        reply.Terrain = new byte[181 * 118];
        Fill(input, reply.Values);
        Fill(input, reply.Points);
        Fill(input, reply.Series);
        Fill(input, reply.Events);
        Fill(input, reply.Terrain);
        return reply;
    }

    static Request DesktopRequest(BinaryReader input)
    {
        return new Request { Session = Get(input), Verb = Get(input), Value = Get(input),
            Number = input.ReadInt32() };
    }

    static Request ExploreRequest(BinaryReader input)
    {
        string session = Encoding.ASCII.GetString(Exact(input, 32));
        Guid id;
        if (!Guid.TryParseExact(session, "N", out id)) throw new InvalidDataException("Invalid session.");
        int command = input.ReadInt32();
        string[] verbs = { "", "Observe", "Pace", "Save", "Step", "ViewStatus", "Focus", "Ready" };
        if (command < 1 || command >= verbs.Length) throw new InvalidDataException("Unknown command.");
        return new Request { Session = session, Verb = verbs[command], Value = "",
            Number = input.ReadInt32(), FromExplore = true };
    }

    static void Respond(Stream pipe, Func<Request, Reply> execute, Func<int, byte[]> observe)
    {
        var input = new BinaryReader(pipe);
        var output = new BinaryWriter(pipe);
        uint kind;
        Request request;
        using (TimeoutAfter(pipe, 5000))
        {
            kind = input.ReadUInt32();
            if (kind != Desktop && kind != Explore) return;
            request = kind == Desktop ? DesktopRequest(input) : ExploreRequest(input);
        }
        Reply reply;
        byte[] payload = null;
        try
        {
            reply = execute(request);
            if (kind == Explore && request.Verb == "Observe") payload = observe(request.Number);
            if (kind == Explore && request.Verb == "ViewStatus") payload = BitConverter.GetBytes(reply.Tick);
        }
        catch (Exception error)
        {
            using (TimeoutAfter(pipe, 5000))
            {
                output.Write(0);
                if (kind == Explore) output.Write(0);
                Put(output, error.Message);
                output.Flush();
            }
            return;
        }
        using (TimeoutAfter(pipe, 10000))
        {
            bool hasWarning = kind == Explore && !String.IsNullOrEmpty(reply.Warning);
            output.Write(hasWarning ? 2 : 1);
            if (kind == Desktop && request.Verb == "Mind") WriteInspection(output, reply, reply.MindRecord);
            else if (kind == Desktop && request.Verb == "Family") WriteInspection(output, reply, reply.FamilyRecord);
            else if (kind == Desktop) WriteReply(output, reply);
            else
            {
                output.Write(reply.Speed);
                output.Write(payload == null ? 0 : payload.Length);
                if (hasWarning) Put(output, reply.Warning);
                if (payload != null) output.Write(payload);
            }
            output.Flush();
        }
    }

    internal static void Serve(string folder, Func<Request, Reply> execute,
        Func<int, byte[]> observe, Func<bool> stopping)
    {
        string name = Name(folder);
        var security = new PipeSecurity();
        security.AddAccessRule(new PipeAccessRule(WindowsIdentity.GetCurrent().User,
            PipeAccessRights.FullControl, AccessControlType.Allow));
        security.AddAccessRule(new PipeAccessRule(new SecurityIdentifier(WellKnownSidType.NetworkSid, null),
            PipeAccessRights.FullControl, AccessControlType.Deny));
        while (!stopping())
        {
            using (var pipe = new NamedPipeServerStream(name, PipeDirection.InOut, 1,
                PipeTransmissionMode.Byte, PipeOptions.Asynchronous, 65536, 65536, security))
            {
                try
                {
                    pipe.WaitForConnection();
                    Respond(pipe, execute, observe);
                }
                catch (IOException) { } // Client closed mid-frame. Keep the engine alive.
                catch (ObjectDisposedException) { }
                catch (InvalidDataException) { }
            }
        }
    }
}
