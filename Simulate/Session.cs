using System;
using System.Diagnostics;
using System.IO;
using System.IO.Compression;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Threading;

internal static class Core
{
    const string Dll = "Sea140.dll";
    [DllImport(Dll)] internal static extern int StartSea(uint seed);
    [DllImport(Dll)] internal static extern int StepSea(int steps);
    [DllImport(Dll)] internal static extern int SeaTick();
    [DllImport(Dll)] internal static extern int SeaBytes();
    [DllImport(Dll)] internal static extern uint SeaHash();
    [DllImport(Dll)] internal static extern int CaptureSea([Out] byte[] data, int size);
    [DllImport(Dll)] internal static extern int LoadSea(byte[] data, int size);
    [DllImport(Dll)] internal static extern void ReadSea([Out] double[] panel, [Out] double[] points,
        [Out] int[] events, [Out] byte[] height);
    [DllImport(Dll)] internal static extern int ReadSeries([Out] double[] rows, int recent);
    [DllImport(Dll, CharSet=CharSet.Unicode, ExactSpelling=true)]
    internal static extern int OfferSea(string name, int focus);
    [DllImport(Dll)] internal static extern int VisitPhase();
    [DllImport(Dll)] internal static extern int AcceptSea();
}

// Only the dashboard writes its private profile. A second dashboard cannot
// acquire the file lock, even if started from another copy of the package.
internal sealed class Session : IDisposable
{
    readonly object sync = new object();
    readonly string file;
    readonly FileStream owner;
    readonly Thread worker;
    bool quit, broken;
    int speed, revision;
    internal string Reason = "";
    internal int Tick { get { lock(sync) return Core.SeaTick(); } }
    internal bool Running { get { lock(sync) return speed != 0; } }
    internal readonly string Folder;
    internal readonly string Game;
    internal bool Recovered;
    internal bool Visiting;
    internal long DiskBytes;

    internal Session(string folder, string game)
    {
        Folder = folder;
        Game = game;
        Directory.CreateDirectory(folder);
        file = Path.Combine(folder, "Present.sea");
        owner = new FileStream(Path.Combine(folder, "Session.lock"), FileMode.OpenOrCreate,
                               FileAccess.ReadWrite, FileShare.None);
        if (File.Exists(file) || File.Exists(file + ".previous"))
        {
            if (!Load(file))
            {
                if (!Load(file + ".previous"))
                    throw new InvalidDataException("Could not verify either checkpoint. The files were kept in " + folder);
                Recovered = true;
            }
            Size();
        }
        else NewSea();
        worker = new Thread(Drive) { IsBackground = true, Name = "Wild sea" };
        worker.Start();
    }

    internal void NewSea()
    {
        var bytes = new byte[4];
        using (var rng = RandomNumberGenerator.Create()) rng.GetBytes(bytes);
        lock (sync)
        {
            if (Visiting) return;
            if (Core.StartSea(BitConverter.ToUInt32(bytes, 0)) != 1)
                throw new InvalidOperationException("This build cannot start Wild.");
            speed = 0;
            revision++;
            broken = false;
            Reason = "";
        }
    }

    internal void Pace(int requested)
    {
        lock(sync)
        {
            if (Visiting || broken) return;
            speed = requested;
            revision++;
        }
    }

    void Drive()
    {
        var clock = Stopwatch.StartNew();
        long before = 0;
        int lastRevision = -1;
        double due = 0;
        for (;;)
        {
            int sleep = 3;
            lock(sync)
            {
                if (quit) return;
                long now = clock.ElapsedTicks;
                double elapsed = (now - before) / (double)Stopwatch.Frequency;
                before = now;
                if (lastRevision != revision || elapsed > .5) due = 0;
                else due += elapsed * speed * 16;
                lastRevision = revision;
                if (speed != 0)
                {
                    // At most one small batch before yielding to Pause or Open.
                    int steps = speed < 0 ? 64 : Math.Min(64, (int)due);
                    if (steps > 0)
                    {
                        if (speed > 0) due = Math.Min(due - steps, 256);
                        int result = Core.StepSea(steps);
                        if (result != 1)
                        {
                            speed = 0;
                            broken = result < 0;
                            Reason = broken ? "Observation failed. Keeping the previous save." :
                                "Spike limit reached. Your sea is paused.";
                        }
                        if (speed < 0 || due >= 16) sleep = 0;
                    }
                }
            }
            Thread.Sleep(sleep);
        }
    }

    internal void Read(Frame frame, bool recent)
    {
        lock(sync)
        {
            Core.ReadSea(frame.Values, frame.Points, frame.Events, frame.Terrain);
            frame.Count = Core.ReadSeries(frame.Series, recent ? 1 : 0);
        }
    }

    void Size()
    {
        DiskBytes = 0;
        foreach (var name in new[] { file, file+".previous" })
            if (File.Exists(name)) DiskBytes += new FileInfo(name).Length;
    }

    // Authenticated, profile-local and bounded. Never feed a user-selected
    // binary file to the native engine. All writes replace one of two slots.
    const int MaxFile = 24 * 1024 * 1024;
    static readonly byte[] Format = System.Text.Encoding.ASCII.GetBytes("Lumenlife.Wild.140003");
    bool Load(string path)
    {
        try
        {
            if (!File.Exists(path) || new FileInfo(path).Length > MaxFile) return false;
            var bytes = ProtectedData.Unprotect(File.ReadAllBytes(path), Format, DataProtectionScope.CurrentUser);
            using (var stream = new MemoryStream(bytes))
            using (var reader = new BinaryReader(stream))
            {
                int count = reader.ReadInt32();
                if (count < 1 || count > MaxFile) return false;
                var state = new byte[count];
                using (var zipped = new DeflateStream(stream, CompressionMode.Decompress))
                {
                    int offset = 0;
                    while (offset < count)
                    {
                        int n = zipped.Read(state, offset, count-offset);
                        if (n == 0) return false;
                        offset += n;
                    }
                    if (zipped.ReadByte() != -1) return false;
                }
                return Core.LoadSea(state, count) == 1;
            }
        }
        catch (Exception) { return false; }
    }

    internal int Save()
    {
        byte[] state;
        int tick;
        lock(sync)
        {
            if (Visiting || broken) throw new IOException("The present is unavailable.");
            state = new byte[Core.SeaBytes()];
            tick = Core.SeaTick();
            if (Core.CaptureSea(state, state.Length) != 1) throw new IOException("Snapshot interrupted.");
        }
        byte[] protectedBytes;
        using (var output = new MemoryStream())
        {
            output.Write(BitConverter.GetBytes(state.Length), 0, 4);
            using (var zip = new DeflateStream(output, CompressionLevel.Fastest, true))
                zip.Write(state, 0, state.Length);
            protectedBytes = ProtectedData.Protect(output.ToArray(), Format, DataProtectionScope.CurrentUser);
        }
        if (protectedBytes.Length > MaxFile) throw new IOException("Checkpoint exceeds the spike limit.");
        string temp = file + ".part";
        using (var target = new FileStream(temp, FileMode.Create, FileAccess.Write, FileShare.None))
        {
            target.Write(protectedBytes, 0, protectedBytes.Length);
            target.Flush(true);
        }
        if (File.Exists(file)) File.Replace(temp, file, Recovered ? null : file+".previous");
        else File.Move(temp, file);
        Recovered = false;
        Size();
        return tick;
    }

    internal Process Open(int focus, bool test)
    {
        Pace(0);
        if (!File.Exists(Game)) throw new FileNotFoundException("Keep Simulate with its complete Windows folder.");
        string ticket = Guid.NewGuid().ToString("N");
        lock(sync)
        {
            if (Core.OfferSea(@"Local\Lume140-" + ticket, focus) != 1)
                throw new IOException("Could not transfer this sea. The dashboard is paused.");
            Visiting = true;
        }
        try
        {
            var start = new ProcessStartInfo(Game);
            start.UseShellExecute = false;
            start.WorkingDirectory = Path.GetDirectoryName(Game);
            string profile = Path.Combine(Folder, "Explore");
            Directory.CreateDirectory(profile);
            start.Arguments = "-LumeDesk=" + ticket + " -UserDir=" + (char)34 + profile + (char)34 +
                " -NoSplash -windowed -ResX=1440 -ResY=900" +
                (test ? " -RenderOffscreen -NoSound -Unattended -NoCrashDialog -LumeDeskCheck" : "");
            if (test) start.WindowStyle = ProcessWindowStyle.Hidden;
            return Process.Start(start);
        }
        catch { Finish(); throw; }
    }

    internal bool Finish()
    {
        lock(sync)
        {
            Visiting = false;
            return Core.AcceptSea() == 1;
        }
    }

    public void Dispose()
    {
        lock(sync) quit = true;
        worker.Join();
        owner.Dispose();
    }
}
