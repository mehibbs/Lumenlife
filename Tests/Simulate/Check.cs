using System;
using System.Diagnostics;
using System.IO;
using System.IO.Pipes;
using System.Linq;
using System.Text;
using System.Threading;

// Runs from a fresh test directory. The native DLL belongs to the child
// engine. No test operation in this process can step its context directly.
internal static class Check
{
    static EngineClient client;
    static string profile;
    static string game;

    static void Require(bool result, string reason)
    {
        if (!result) throw new InvalidDataException(reason);
    }

    static Reply Step(int count)
    {
        long start = client.Call("Status").Tick;
        Reply result = client.Call("Step", "", count);
        Require(result.Tick == start + count, "Wrong tick after test step");
        return result;
    }

    static void ExpectRefusal(Action operation)
    {
        try { operation(); }
        catch (IOException error)
        {
            Console.WriteLine("Rejected: " + error.Message);
            return;
        }
        throw new InvalidDataException("Expected a refusal");
    }

    static void Compare(Reply a, Reply b)
    {
        Require(a.Tick == b.Tick && a.Hash == b.Hash && a.Seed == b.Seed, "World changed");
        Require(a.Count == b.Count && a.Values.SequenceEqual(b.Values) &&
            a.Series.SequenceEqual(b.Series) && a.Events.SequenceEqual(b.Events) &&
            a.Points.SequenceEqual(b.Points) && a.Terrain.SequenceEqual(b.Terrain), "Chart or map changed");
    }

    static byte[] Observe(string session, int from, int command = 1)
    {
        using (var pipe = new NamedPipeClientStream(".", client.PipeName, PipeDirection.InOut))
        {
            pipe.Connect(5000);
            var writer = new BinaryWriter(pipe);
            writer.Write(0x31454c4c);
            writer.Write(Encoding.ASCII.GetBytes(session));
            writer.Write(command);
            writer.Write(from);
            writer.Flush();
            var reader = new BinaryReader(pipe);
            int result = reader.ReadInt32();
            reader.ReadInt32();
            int length = reader.ReadInt32();
            Require(length >= 0 && length < 64000000, "Invalid observation length");
            if (result == 2) EngineWire.Get(reader);
            byte[] bytes = reader.ReadBytes(length);
            if (result == 0) throw new IOException(Encoding.UTF8.GetString(bytes));
            Require(bytes.Length == length, "Incomplete observation");
            return bytes;
        }
    }

    static void Visit(Reply before, bool intro, bool liveStart = false)
    {
        string ticket = client.Call("BeginVisit").Visit;
        var args = "-LumeEngine=" + client.PipeName + " -LumeSession=" + ticket +
            " -LumeFocus=" + (liveStart ? 0 : (int)before.Points[before.Values[1] > 1 ? 8 : 2]) + " -RenderOffscreen" +
            " -NoSound -Unattended -NoCrashDialog -NoSplash -windowed -ResX=1280 -ResY=720" +
            " -UserDir=\"" + Path.Combine(profile, "Visit" + before.Tick) + "\"" +
            (intro ? " -LumeIntro -LumeOpeningCheck" : liveStart ? " -LumeLiveStartCheck" :
                " -LumeEngineCheck -LumeFlightCheck");
        var info = new ProcessStartInfo(game, args);
        info.WorkingDirectory = Path.GetDirectoryName(game);
        info.UseShellExecute = false;
        info.WindowStyle = ProcessWindowStyle.Hidden;
        using (Process visit = Process.Start(info))
        {
            Console.WriteLine("Shipping client PID {0} at {1}", visit.Id, before.Tick);
            if (!visit.WaitForExit(120000))
            {
                visit.Kill();
                visit.WaitForExit();
                throw new TimeoutException("Offscreen visit timed out");
            }
            Require(visit.ExitCode == 0, "Unreal client exited with " + visit.ExitCode);
        }
        Require(client.Call("Status").ViewReady, "Missing startup acknowledgement");
        client.Call("EndVisit", ticket);
        Reply after = client.Call("Frame");
        Require(before.Session == after.Session && before.Id == after.Id, "Engine session changed");
        if (!intro && !liveStart) Require(after.SavedTick == before.Tick, "Ctrl+S did not save the paused frame");
        Require(after.Speed == 0 && (intro ? after.Tick > before.Tick :
            liveStart ? after.Tick >= before.Tick + 4 : after.Tick == before.Tick + 159),
            "Offscreen visit did not complete");
        Console.WriteLine("Engine still connected after 3D visit at {0}", after.Tick);
    }

    static MindSample Mind(Reply world, int id)
    {
        Reply reading = client.Call("Mind", "", id);
        Require(reading.Session == world.Session && reading.Focus == id &&
            reading.Tick == world.Tick && reading.Extinct == world.Extinct, "Wrong decision identity");
        Require(reading.Hash == 0 && reading.Values == null && reading.Series == null &&
            reading.Events == null && reading.Points == null && reading.Terrain == null, "Unexpected frame");
        return reading.Mind;
    }

    static void CheckDecisions()
    {
        client.Call("Menu");
        Reply world = client.Call("New", "709");
        Require(Mind(world, 1).Ordinal == 0, "Expected waiting for a first decision");
        client.Call("Focus", "", 2);
        Reply picture = Step(204);
        MindSample first = Mind(picture, 1);
        Require(first.Id == 1 && first.Tick == 202 && first.Ordinal == 34 &&
            first.Preference[0] == -.247201845f && first.Command[0] == -.25849694f &&
            first.HandDecisions == 0 && first.Leak[0] == .18f, "Wild 709 decision 34");
        Require(Mind(picture, 2).Id == 2 && Mind(picture, Int32.MaxValue) == null,
            "Stale selection or missing ID");
        Reply after = client.Call("Status");
        Require(after.Hash == picture.Hash && after.Tick == 204 && after.Focus == 2 &&
            after.Speed == 0, "Decision read changed the world or selection");
        MindSample next = Mind(Step(4), 1);
        Require(next.Tick == 208 && next.Ordinal == 35 && next.Previous.SequenceEqual(first.Memory),
            "Decision 35 lost incoming memory");
        Console.WriteLine("Wild 709 decision 34 at 202 through 35 at 208, selection and memory exact");
    }

    // Derive each relationship independently from the full Explore packet.
    // The desktop must receive just one small branch, including after reload.
    static void CompareFamilies(Reply frame, byte[] packet)
    {
        int size = 1 + (int)frame.Values[28];
        int[] parent = new int[size], root = new int[size], generation = new int[size],
            entered = new int[size], death = new int[size], total = new int[size],
            living = new int[size], below = new int[size];
        for (int id = size - 1; id > 0; --id)
        {
            int pos = packet.Length - (size - id) * 92;
            parent[id] = BitConverter.ToInt32(packet, pos);
            root[id] = BitConverter.ToInt32(packet, pos + 4);
            generation[id] = BitConverter.ToInt32(packet, pos + 12);
            entered[id] = BitConverter.ToInt32(packet, pos + 16);
            death[id] = BitConverter.ToInt32(packet, pos + 24);
            ++total[root[id]];
            if (death[id] == 0) ++living[root[id]];
            below[parent[id]] += below[id] + (death[id] == 0 ? 1 : 0);
        }
        Func<Relative, int, bool> same = (row, id) => id == 0 ? row == null :
            row != null && row.Id == id && row.Generation == generation[id] &&
            row.Entered == entered[id] && row.Death == death[id];
        for (int id = 1; id < size; ++id)
        {
            Reply reply = client.Call("Family", "", id);
            FamilyBranch b = reply.Family;
            Require(reply.Tick == frame.Tick && reply.Session == frame.Session && reply.Focus == id &&
                reply.Series == null && reply.Values == null && b != null, "Invalid family observation");
            Require(same(b.Subject, id) && same(b.Parent, parent[id]) && same(b.Grandparent, parent[parent[id]]) &&
                b.Root == root[id] && b.LineTotal == total[root[id]] && b.LineLiving == living[root[id]] &&
                b.LivingBelow == below[id], "Family branch mismatch #" + id);
            int siblings = 0, children = 0;
            for (int other = 1; other < size; ++other)
            {
                if (other != id && parent[id] != 0 && parent[other] == parent[id])
                    Require(same(b.Siblings[siblings++], other), "Wrong sibling");
                if (parent[other] == id) Require(same(b.Children[children++], other), "Wrong child");
            }
            Require(siblings == b.Siblings.Length && children == b.Children.Length, "Extra relatives");
        }
        Require(client.Call("Family", "", size).Family == null, "Fabricated life");
        ExpectRefusal(delegate { client.Call("Family", "", -1); });
        Require(client.Call("Status").Focus == frame.Focus, "Family observation moved the map");
        Compare(frame, client.Call("Frame"));
        Console.WriteLine("PASS family branches matched all {0} lives in the Explore observation", size - 1);
    }

    static void CheckWorldManagement()
    {
        client.Call("Menu");
        ExpectRefusal(delegate { client.Call("Discard"); });
        ExpectRefusal(delegate { client.Call("Delete", "..:1"); });
        int count = client.Call("List").Worlds.Length;
        Reply world = client.Call("New", "709");
        ExpectRefusal(delegate { client.Call("Delete", client.Call("List").Worlds[0].DeleteKey); });
        string ticket = client.Call("BeginVisit").Visit;
        ExpectRefusal(delegate { client.Call("Discard"); });
        client.Call("EndVisit", ticket);
        Step(32);
        Reply saved = client.Call("Save");
        string file = Path.Combine(profile, "Worlds", world.Id, "Present.sea");
        string backup = file + ".previous";
        byte[] presentBytes = File.ReadAllBytes(file);
        byte[] backupBytes = File.ReadAllBytes(backup);
        using (File.Open(file, FileMode.Open, FileAccess.Read, FileShare.None))
        {
            Step(64);
            ExpectRefusal(delegate { client.Call("Quit"); });
            client.Call("Discard");
        }
        Thread.Sleep(500);
        client = new EngineClient(profile);
        Require(client.Connect().Session == "" && File.ReadAllBytes(file).SequenceEqual(presentBytes) &&
            File.ReadAllBytes(backup).SequenceEqual(backupBytes), "Discard changed the save or recovery copy");
        string stale = client.Call("List").Worlds.Single(w => w.Id == world.Id).DeleteKey;
        Reply loaded = client.Call("Load", world.Id);
        Require(loaded.Tick == saved.Tick && loaded.Hash == saved.Hash, "Discard lost the last save");
        Step(16);
        client.Call("Menu");
        ExpectRefusal(delegate { client.Call("Delete", stale); });
        string key = client.Call("List").Worlds.Single(w => w.Id == world.Id).DeleteKey;
        using (File.Open(backup, FileMode.Open, FileAccess.Read, FileShare.None))
            ExpectRefusal(delegate { client.Call("Delete", key); });
        Require(File.Exists(file) && File.Exists(backup), "Locked deletion removed a slot");
        File.SetAttributes(file, FileAttributes.ReadOnly);
        try { ExpectRefusal(delegate { client.Call("Delete", key); }); }
        finally { File.SetAttributes(file, FileAttributes.Normal); }
        Require(File.Exists(backup), "Failed deletion lost recovery");
        File.WriteAllText(file + ".protected", "keep");
        client.Call("Delete", key);
        Require(!File.Exists(file) && !File.Exists(backup) && File.ReadAllText(file + ".protected") == "keep" &&
            client.Call("List").Worlds.Length == count, "Deletion affected the wrong files");
        ExpectRefusal(delegate { client.Call("Load", world.Id); });
        Reply damaged = client.Call("New", "710");
        client.Call("Menu");
        string corrupt = Path.Combine(profile, "Worlds", damaged.Id, "Present.sea");
        File.WriteAllText(corrupt, "unrecognised");
        string recoveryKey = client.Call("List").Worlds.Single(w => w.Id == damaged.Id).DeleteKey;
        client.Call("Delete", recoveryKey);
        Require(File.ReadAllText(corrupt) == "unrecognised" && !File.Exists(corrupt + ".previous"),
            "Deletion must leave unsupported files untouched");
        Console.WriteLine("Discard after failed save, cold restore, stale and locked deletion, protected files passed");
    }

    static void CheckRecovery()
    {
        Reply previous = client.Call("Save");
        int subject = (int)client.Call("Frame").Points[2];
        MindSample before = Mind(previous, subject);
        string file = Path.Combine(profile, "Worlds", previous.Id, "Present.sea");
        byte[] valid = File.ReadAllBytes(file);
        Step(128);
        client.Call("Menu");
        Require(File.Exists(file + ".previous"), "Missing recovery checkpoint");
        // Damage only the isolated test copy, after its world was unloaded.
        File.WriteAllBytes(file, new byte[] { 1, 2, 3 });
        Reply recovered = client.Call("Load", previous.Id);
        Require(recovered.Speed == 0 && recovered.Tick == previous.Tick &&
            recovered.Hash == previous.Hash && !String.IsNullOrEmpty(recovered.Warning),
            "Recovery should disclose the last good checkpoint");
        MindSample restored = Mind(recovered, subject);
        Require(before.Ordinal == restored.Ordinal && before.Tick == restored.Tick &&
            before.Memory.SequenceEqual(restored.Memory) && before.Command.SequenceEqual(restored.Command) &&
            before.Hidden.SequenceEqual(restored.Hidden) && before.Motors.SequenceEqual(restored.Motors) &&
            before.Critic.SequenceEqual(restored.Critic) && before.Palm.SequenceEqual(restored.Palm),
            "Decision changed on checkpoint recovery");
        Step(16);
        client.Call("Save");
        Require(File.ReadAllBytes(file + ".previous").SequenceEqual(valid), "Recovery copy displaced");
        Console.WriteLine("Damaged checkpoint recovered at " + previous.Tick);
    }

    static void CheckExtinction()
    {
        client.Call("Menu");
        client.Call("New", "71029");
        Reply survivor = Step(4722);
        int id = (int)client.Call("Frame").Points[2];
        Require(Mind(survivor, id) != null, "Last survivor missing");
        Reply last = Step(1);
        Require(Mind(last, id) == null, "Dead Lume still returned a decision");
        Require(last.Extinct && last.Speed == 0, "Expected final death");
        client.Call("Menu");
        Reply loaded = client.Call("Load", last.Id);
        Require(loaded.Extinct && loaded.Tick == last.Tick && loaded.Hash == last.Hash,
            "Reopened world lost its final state");
        ExpectRefusal(delegate { client.Call("Pace", "", 1); });
        Require(client.Call("Frame").Values[1] == 0 && Mind(loaded, id) == null, "Repopulated extinct world");
        FamilyBranch family = client.Call("Family", "", id).Family;
        Require(family.Subject.Death == loaded.Tick && family.LivingBelow == 0 && family.LineLiving == 0,
            "Final family record lost after extinction");
        Console.WriteLine("Extinction persists across reopening at " + last.Tick);
    }

    static void CheckRetry()
    {
        Reply saved = client.Call("Save");
        string ticket = client.Call("BeginVisit").Visit;
        Observe(ticket, 0, 7);
        string file = Path.Combine(profile, "Worlds", saved.Id, "Present.sea");
        long during;
        using (File.Open(file, FileMode.Open, FileAccess.Read, FileShare.None))
        {
            client.Call("Pace", "", 10);
            var wait = Stopwatch.StartNew();
            Reply running;
            do
            {
                Thread.Sleep(250);
                running = client.Call("Status");
            } while (String.IsNullOrEmpty(running.Warning) && wait.ElapsedMilliseconds < 6000);
            Require(!String.IsNullOrEmpty(running.Warning) && running.Speed == 10 &&
                running.Tick > saved.Tick && running.SavedTick == saved.Tick, "Failed autosave handling");
            CheckViewStatus(running, true);
            during = running.Tick;
            Thread.Sleep(1200);
            Require(client.Call("Status").Tick > during, "Simulation stopped after failed write");
        }
        var retry = Stopwatch.StartNew();
        Reply resumed;
        do
        {
            Thread.Sleep(250);
            resumed = client.Call("Status");
        } while (resumed.SavedTick <= during && retry.ElapsedMilliseconds < 15000);
        Require(resumed.SavedTick > during && String.IsNullOrEmpty(resumed.Warning), "Retry failed");
        CheckViewStatus(client.Call("Pace", "", 0), false);
        client.Call("EndVisit", ticket);
        Console.WriteLine("Autosave retried after write failure at " + resumed.SavedTick);
    }

    static void CheckViewStatus(Reply current, bool warning)
    {
        using (var pipe = new NamedPipeClientStream(".", client.PipeName, PipeDirection.InOut))
        {
            pipe.Connect(5000);
            var writer = new BinaryWriter(pipe);
            writer.Write(0x31454c4c);
            writer.Write(Encoding.ASCII.GetBytes(current.Visit));
            writer.Write(5);
            writer.Write(0);
            writer.Flush();
            var reader = new BinaryReader(pipe);
            Require(reader.ReadInt32() == (warning ? 2 : 1), "3D save warning state");
            Require(reader.ReadInt32() == current.Speed && reader.ReadInt32() == 8, "3D status");
            if (warning) Require(EngineWire.Get(reader) == current.Warning, "Missing warning text");
            Require(reader.ReadInt64() >= current.Tick, "Stale view");
        }
    }

    static void Exercise(string phase, uint seed)
    {
        Reply first = client.Connect();
        Require(String.IsNullOrEmpty(first.Session) && client.Call("List").Worlds.Length == 0,
            "Fresh profile should show an empty menu");
        Require(client.Call("Awake", "", 0).Awake == false, "Could not turn off idle sleep request");
        client.Call("New", seed.ToString());
        if (phase == "intro") Visit(client.Call("Frame"), true);
        Step(checked(9600 - (int)client.Call("Status").Tick));
        Reply initial = client.Call("Frame");
        if (seed == 91638) Require(initial.Hash == 4226322384u, "Wild 91638 parity");
        if (seed == 91932) Require(initial.Hash == 3813859632u, "Wild 91932 parity");
        Console.WriteLine("Wild {0} tick {1} hash {2}", initial.Seed, initial.Tick, initial.Hash);
        var stale = new EngineClient(profile);
        Require(stale.Connect().Session == initial.Session, "Reconnect created another world");
        client.Call("Save");
        Step(37);
        var returning = new EngineClient(profile);
        Require(returning.Connect().Tick == 9637, "Reconnection lost unsaved progress");
        Reply live = client.Call("Frame");
        int selected = (int)live.Points[live.Values[1] > 1 ? 8 : 2];
        client.Call("Focus", "", selected);
        Require(new EngineClient(profile).Connect().Focus == selected, "Lost selection on reconnect");
        Reply focused = client.Call("Frame");
        Require(focused.Focus == selected && focused.Hash == live.Hash && focused.Tick == live.Tick &&
            focused.Values.Take(37).SequenceEqual(live.Values.Take(37)) &&
            focused.Values[37] >= 0 && focused.Values[37] <= live.Tick + 24 * 16 && focused.Values[38] > 0 &&
            (focused.Values[39] == 0 || focused.Values[39] == 1), "Selection changed world data or lost its subject");
        client.Call("Focus", "", Int32.MaxValue);
        Compare(live, client.Call("Frame"));
        client.Call("Focus", "", selected);
        // A cancelled process can still wake after the next launch.
        MindSample watched = Mind(focused, selected);
        Reply pending = client.Call("BeginVisit");
        Require(!pending.ViewReady && pending.Visit.Length == 32, "Premature readiness");
        ExpectRefusal(delegate { Observe(pending.Visit, 1, 2); });
        Reply cancelled = client.Call("EndVisit", pending.Visit);
        Require(cancelled.Speed == 0 && cancelled.Hash == live.Hash, "Changed sea after cancelled launch");
        string ticket = client.Call("BeginVisit").Visit;
        ExpectRefusal(delegate { Observe(pending.Visit, 0, 7); });
        ExpectRefusal(delegate { Observe(pending.Visit, 1, 2); });
        var snapshot = Observe(ticket, 0);
        Observe(ticket, 0, 7);
        Require(client.Call("Status").ViewReady, "View never became ready");
        Require(BitConverter.ToInt32(snapshot, 16) == live.Tick &&
            BitConverter.ToUInt32(snapshot, 12) == seed, "Wrong 3D observation");
        int births = (int)live.Values[28];
        byte[] tail = Observe(ticket, births);
        Require(tail.Length + births * 92 == snapshot.Length && snapshot.Take(tail.Length).SequenceEqual(tail),
            "Incremental observation diverged");
        client.Call("EndVisit", ticket);
        ExpectRefusal(delegate { Observe(ticket, 1, 2); });
        Compare(focused, client.Call("Frame"));
        if (phase == "engine") CompareFamilies(focused, snapshot);
        Require(Mind(focused, selected).Command.SequenceEqual(watched.Command),
            "Opening and closing a view changed the decision");
        if (phase == "pair")
        {
            Visit(live, false);
            Visit(client.Call("Frame"), false);
            Visit(client.Call("Frame"), false, true);
        }
        if (phase == "stress")
        {
            for (int i = 0; i < 144; ++i) Step(9600);
        }
        Reply saved = client.Call("Frame");
        client.Call("Menu");
        ExpectRefusal(delegate { stale.Call("Pace", "", 100); });
        client.Call("New", seed == 91638 ? "91932" : "91638");
        Step(128);
        Reply other = client.Call("Frame");
        Require(other.Id != saved.Id && other.Session != saved.Session && other.Focus == 0, "World identity reused");
        ExpectRefusal(delegate { Observe(saved.Session, 0); });
        ExpectRefusal(delegate { stale.Call("Mind", "", selected); });
        ExpectRefusal(delegate { stale.Call("Family", "", selected); });
        client.Call("Menu");
        WorldInfo[] worlds = client.Call("List").Worlds;
        Require(worlds.Length == 2, "World list");
        WorldInfo preview = worlds.Single(w => w.Id == saved.Id);
        Require(preview.Name == saved.Name && preview.Tick == saved.Tick &&
            preview.Depth == saved.Values[3] && preview.Population == saved.Values[1] &&
            preview.PlayedUtc.Year >= 2020, "World preview");
        client.Call("Quit");
        Thread.Sleep(500);
        Environment.SetEnvironmentVariable("LUMENLIFE_AUTOSAVE_SECONDS", "1");
        client = new EngineClient(profile);
        Require(String.IsNullOrEmpty(client.Connect().Session), "Restart did not return to menu");
        Reply loaded = client.Call("Load", saved.Id);
        Require(loaded.Speed == 0 && loaded.Session != saved.Session, "Cold session state");
        client.Call("Focus", "", saved.Focus);
        Compare(saved, client.Call("Frame"));
        if (phase == "engine") CompareFamilies(client.Call("Frame"), snapshot);
        ExpectRefusal(delegate { stale.Call("Save"); });
        Reply continued = Step(960);
        client.Call("Menu");
        client.Call("Load", other.Id);
        Compare(other, client.Call("Frame"));
        client.Call("Menu");
        client.Call("New", seed.ToString());
        while (client.Call("Status").Tick < continued.Tick)
            Step((int)Math.Min(9600, continued.Tick - client.Call("Status").Tick));
        Require(continued.Hash == client.Call("Status").Hash, "Cold continuation differs from continuous control");
        Console.WriteLine("Two worlds and fresh control match at {0} hash {1}", continued.Tick, continued.Hash);
        long previousSave = client.Call("Save").Tick;
        client.Call("Pace", "", 10);
        Thread.Sleep(3200);
        Reply paused = client.Call("Pace", "", 0);
        Require(paused.Tick > previousSave && paused.SavedTick > previousSave, "Autosave timer");
        Thread.Sleep(200);
        Require(client.Call("Status").Tick == paused.Tick, "Pause did not hold");
        Console.WriteLine("Timed save at {0}, paused at {1}", paused.SavedTick, paused.Tick);
        CheckRecovery();
        CheckRetry();
        if (phase == "engine") CheckDecisions();
        CheckExtinction();
        if (phase == "engine") CheckWorldManagement();
    }

    static int Main(string[] args)
    {
        try
        {
            profile = args[0];
            game = args[3];
            Environment.SetEnvironmentVariable("LUMENLIFE_TEST", "1");
            // A one-second autosave can replace the manual Ctrl+S checkpoint
            // during the 159-tick step or Unreal shutdown. Use the ordinary
            // interval for those visits, then speed it up on the cold restart.
            Environment.SetEnvironmentVariable("LUMENLIFE_AUTOSAVE_SECONDS", args[1] == "pair" ? null : "1");
            Environment.SetEnvironmentVariable("LUMENLIFE_PROFILE", profile);
            client = new EngineClient(profile);
            Exercise(args[1], UInt32.Parse(args[2]));
            client.Call("Quit");
            return 0;
        }
        catch (Exception error)
        {
            Console.Error.WriteLine(error);
            try { client.Call("Status"); client.Call("Quit"); }
            catch (Exception cleanup) { Console.Error.WriteLine(cleanup.Message); }
            return 1;
        }
    }
}
