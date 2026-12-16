using System;
using System.Globalization;
using System.IO;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Threading;

[assembly: DefaultDllImportSearchPaths(DllImportSearchPath.ApplicationDirectory | DllImportSearchPath.System32)]

// The wire serialises client requests. The clock and autosaves run even
// without a client. Take writer before native when both are needed. Never
// hold native while writing a file or waiting for a client.
internal sealed partial class Engine : IDisposable
{
    static class Core
    {
        const string Dll = "SeaDiscovery.dll";
        [DllImport(Dll)] internal static extern int StartSea(uint seed);
        [DllImport(Dll)] internal static extern int StepSea(int steps);
        [DllImport(Dll)] internal static extern int SeaTick();
        [DllImport(Dll)] internal static extern int SeaBytes();
        [DllImport(Dll)] internal static extern uint SeaHash();
        [DllImport(Dll)] internal static extern int SeaExtinct();
        [DllImport(Dll)] internal static extern int CaptureSea([Out] byte[] data, int size);
        [DllImport(Dll)] internal static extern int LoadSea(byte[] data, int size);
        [DllImport(Dll)] internal static extern void ReadSea([Out] double[] panel, [Out] double[] points,
            [Out] int[] events, [Out] byte[] height, int focus);
        [DllImport(Dll)] internal static extern int ReadSeries([Out] double[] rows, int recent);
        [DllImport(Dll)] internal static extern int ReadDecision(int id, [Out] byte[] data, int bytes);
        [DllImport(Dll)] internal static extern int ReadFamily(int id, [Out] byte[] data, int bytes);
        [DllImport(Dll)] internal static extern int ObservationBytes(int from);
        [DllImport(Dll)] internal static extern int ObserveSea(int from, [Out] byte[] data, int bytes);
    }

    readonly string profile;
    readonly object native = new object();
    readonly object writer = new object();
    readonly bool testing = Environment.GetEnvironmentVariable("LUMENLIFE_TEST") == "1";
    volatile bool stopping;
    string session = "";
    // Revoking an attachment never changes the identity or state of the sea.
    string visit = "";
    bool viewReady;
    int focus;
    string menuWarning = "";
    WorldFiles files;
    Checkpoint saved;
    bool awake = true;
    int tick;
    bool extinct;
    uint? hash;

    static int Main(string[] args)
    {
        if (args.Length != 1) return 1;
        try
        {
            string profile = WorldFiles.Profile(args[0]);
            using (WorldFiles.LockProfile(profile))
            using (var engine = new Engine(profile))
                EngineWire.Serve(profile, engine.Execute, engine.Observe, () => engine.stopping);
            return 0;
        }
        catch (Exception)
        {
            Console.Error.WriteLine("The world engine could not start or serve this profile. Check the folder and other running copies.");
            return 2;
        }
    }

    Engine(string profile)
    {
        this.profile = profile;
        interval = AutosaveInterval();
        timer = new Timer(Autosave, null, Timeout.Infinite, Timeout.Infinite);
        clock = new Thread(Drive) { IsBackground = true, Name = "Wild world" };
        clock.Start();
    }

    public void Dispose()
    {
        lock (writer)
        {
            stopping = true;
            timer.Dispose();
        }
        changed.Set();
        clock.Join();
        changed.Dispose();
    }

    uint Seed(string requested)
    {
        if (!String.IsNullOrEmpty(requested))
        {
            uint seed;
            if (testing && requested.Length <= 10 &&
                UInt32.TryParse(requested, NumberStyles.None, CultureInfo.InvariantCulture, out seed))
                return seed;
            throw new InvalidDataException("A new world needs a random seed.");
        }
        var bytes = new byte[4];
        using (var random = RandomNumberGenerator.Create()) random.GetBytes(bytes);
        return BitConverter.ToUInt32(bytes, 0);
    }

    Reply Execute(Request request)
    {
        if (request.Verb == "Status")
        {
            lock (native)
            {
                if (!broken) return Status();
            }
            // A valid snapshot taken before the failed batch may still be
            // publishing. Let it finish before reporting the recovery tick.
            lock (writer)
            lock (native)
            {
                LeaveWorld();
                return Status();
            }
        }
        if (request.Verb == "List")
        {
            string warning = "";
            WorldInfo[] worlds;
            try
            {
                lock (writer) worlds = WorldFiles.List(profile, out warning);
            }
            catch (Exception)
            {
                // A failing disk must not prevent a view from reconnecting.
                warning = "The saved worlds could not be listed. Check access to the save folder.";
                worlds = new WorldInfo[0];
            }
            lock (native)
            {
                Reply result = Status();
                result.Worlds = worlds;
                if (result.Warning == "") result.Warning = warning;
                return result;
            }
        }

        lock (native)
        {
            if (request.FromExplore ? (visit.Length == 0 || request.Session != visit) : request.Session != session)
                throw new InvalidOperationException("The active world changed. Reconnect before trying again.");
            if (request.FromExplore && !viewReady && request.Verb != "Observe" && request.Verb != "Ready")
                throw new InvalidOperationException("Explore has not finished opening.");
            if (request.Verb == "Awake")
            {
                awake = Flag(request.Number);
                changed.Set();
                return Status();
            }
            if (request.Verb == "Delete")
            {
                if (saved != null) throw new InvalidOperationException("Return to Load World before deleting a save.");
            }
            else if (request.Verb == "New" || request.Verb == "Load")
            {
                if (saved != null) throw new InvalidOperationException("Return to the menu before opening another world.");
            }
            else if (request.Verb != "Quit")
            {
                if (saved == null) throw new InvalidOperationException("Open a world first.");
                if (broken && request.Verb != "Menu") throw new InvalidOperationException(StopMessage);
                switch (request.Verb)
                {
                    case "BeginVisit":
                        if (visit.Length != 0 || speed != 0)
                            throw new InvalidOperationException("Pause and close the previous visit first.");
                        visit = Guid.NewGuid().ToString("N");
                        viewReady = false;
                        return Status();
                    case "Ready":
                        if (!request.FromExplore || viewReady) throw new InvalidOperationException("Invalid visit.");
                        viewReady = true;
                        return Status();
                    case "EndVisit":
                        if (visit.Length == 0 || request.Value != visit)
                            throw new InvalidOperationException("That visit has already ended.");
                        visit = "";
                        viewReady = false;
                        Pace(0);
                        return Status();
                    case "Pace":
                        Pace(request.Number);
                        return Status();
                    case "Mind":
                        return ReadMind(request.Number);
                    case "Family":
                        return ReadFamily(request.Number);
                    case "Frame":
                        Reply frame = Status();
                        ReadPanel(frame);
                        frame.Series = new double[2048 * 24];
                        frame.Count = Core.ReadSeries(frame.Series, Flag(request.Number) ? 1 : 0);
                        if (frame.Count < 0 || frame.Count > 2048)
                            throw new InvalidDataException("The chart is unavailable.");
                        return frame;
                    case "ViewStatus":
                    case "Observe":
                        return Status();
                    case "Focus":
                        if (request.Number < 0) throw new InvalidDataException("Invalid selection.");
                        focus = request.Number;
                        return Status();
                    case "Step":
                        if (!testing || speed != 0 || request.Number < 0 || stopped)
                            throw new InvalidOperationException("Exact steps require a paused test world.");
                        int remaining = request.Number;
                        while (remaining > 0)
                        {
                            int steps = Math.Min(remaining, Batch);
                            if (Advance(steps) != steps) throw new InvalidOperationException(StopMessage);
                            remaining -= steps;
                            if (stopped && remaining != 0) throw new InvalidOperationException(StopMessage);
                        }
                        return Status();
                    case "Discard":
                        if (visit.Length != 0) throw new InvalidOperationException("Close Explore before exiting.");
                        break;
                    case "Save":
                    case "Menu":
                        break;
                    default:
                        throw new InvalidDataException("Unknown engine command.");
                }
            }
            if (request.Verb == "Menu" || request.Verb == "Quit") Pace(0);
        }

        lock (writer)
        {
            if (request.Verb == "Delete")
                WorldFiles.Delete(profile, request.Value);
            else if (request.Verb == "Discard")
            {
                // An autosave already publishing may finish. Stop the clock
                // and detach under both locks before any retry can start.
                lock (native)
                {
                    Pace(0);
                    LeaveWorld();
                    stopping = true;
                }
            }
            else if (request.Verb == "New" || request.Verb == "Load")
                Open(request.Verb == "New", request.Value);
            else
            {
                bool leaving = request.Verb != "Save";
                if (saved != null && !(leaving && broken) && !Save())
                    throw new IOException(broken ? StopMessage : saveWarning);
                if (leaving)
                {
                    lock (native)
                    {
                        LeaveWorld();
                        if (request.Verb == "Quit") stopping = true;
                    }
                }
            }
            lock (native) return Status();
        }
    }

    // Caller holds writer and native. A broken context can only be replaced
    // by StartSea or LoadSea. Never ask it for a final frame or checkpoint.
    void LeaveWorld()
    {
        timer.Change(Timeout.Infinite, Timeout.Infinite);
        if (broken)
            menuWarning = StopMessage + " Open " + saved.World.Name + " from Load World to resume at tick " +
                saved.World.Tick + ". Progress after that save was lost.";
        files = null;
        saved = null;
        focus = 0;
        visit = "";
        viewReady = false;
        session = "";
        stopped = broken = false;
    }

    static bool Flag(int number)
    {
        if (number != 0 && number != 1) throw new InvalidDataException("Expected an on or off setting.");
        return number == 1;
    }

    Reply Status()
    {
        var reply = new Reply { Session = session, Speed = speed, Awake = awake, Warning = powerWarning };
        if (saved == null)
        {
            if (menuWarning != "") reply.Warning = menuWarning;
            return reply;
        }
        reply.Id = saved.World.Id;
        reply.Focus = focus;
        reply.Visit = visit;
        reply.ViewReady = viewReady;
        reply.Name = saved.World.Name;
        reply.Tick = tick;
        reply.Seed = saved.Seed;
        reply.Extinct = extinct;
        reply.SavedTick = saved.World.Tick;
        reply.DiskBytes = saved.DiskBytes;
        if (!broken)
        {
            if (!hash.HasValue) hash = Core.SeaHash();
            reply.Hash = hash.Value;
        }
        if (saved.Recovered) reply.Warning = "Recovered the previous checkpoint at tick " + saved.World.Tick + ".";
        if (saveWarning != "") reply.Warning = saveWarning;
        if (stopped || broken) reply.Warning = StopMessage + " " + reply.Warning;
        return reply;
    }

    // Caller holds native. Observe the requested ID without changing focus,
    // computing the world hash or waiting on a pipe while the clock is locked.
    Reply ReadMind(int id)
    {
        if (id < 0) throw new InvalidDataException("Invalid selection.");
        var result = new Reply { Session = session, Tick = tick, Focus = id, Extinct = extinct };
        if (extinct || id == 0) return result;
        var record = new byte[MindSample.RecordBytes];
        int found = Core.ReadDecision(id, record, record.Length);
        if (found < 0) throw new InvalidOperationException("The decision is unavailable.");
        if (found == 1) result.MindRecord = record;
        return result;
    }

    // The ledger still describes dead relatives, even after extinction.
    Reply ReadFamily(int id)
    {
        if (id <= 0) throw new InvalidDataException("Invalid family selection.");
        var result = new Reply { Session = session, Tick = tick, Focus = id, Extinct = extinct };
        var record = new byte[FamilyBranch.RecordBytes];
        int found = Core.ReadFamily(id, record, record.Length);
        if (found < 0) throw new InvalidOperationException("The family record is unavailable.");
        if (found == 1) result.FamilyRecord = record;
        return result;
    }

    static void ReadPanel(Reply frame)
    {
        frame.Values = new double[40];
        frame.Points = new double[448 * 6];
        frame.Events = new int[96];
        frame.Terrain = new byte[181 * 118];
        Core.ReadSea(frame.Values, frame.Points, frame.Events, frame.Terrain, frame.Focus);
    }

    byte[] Observe(int from)
    {
        lock (native)
        {
            if (broken || saved == null) throw new InvalidOperationException("The live view is unavailable.");
            if (from < 0) throw new InvalidDataException("Invalid start of the life records.");
            int count = Checkpoint.CheckedLength(Core.ObservationBytes(from));
            var data = new byte[count];
            if (Core.ObserveSea(from, data, count) != 1)
                throw new InvalidOperationException("The engine could not capture the requested observation.");
            return data;
        }
    }
}
