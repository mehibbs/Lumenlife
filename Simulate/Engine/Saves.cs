using System;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Threading;

internal sealed partial class Engine
{
    readonly Stopwatch elapsed = Stopwatch.StartNew();
    readonly Timer timer;
    readonly int interval;
    long regular, retry;
    string saveWarning = "";

    int AutosaveInterval()
    {
        int seconds;
        if (testing && Int32.TryParse(Environment.GetEnvironmentVariable("LUMENLIFE_AUTOSAVE_SECONDS"),
            NumberStyles.None, CultureInfo.InvariantCulture, out seconds) && seconds > 0 && seconds < 300)
            return seconds * 1000;
        return 5 * 60 * 1000;
    }

    // Called only from the menu. Do not advertise a new session until the
    // initial save has been published or a complete record has been restored.
    void Open(bool create, string value)
    {
        var world = new WorldFiles(profile, create ? Guid.NewGuid().ToString("N") : value);
        uint seed = create ? Seed(value) : 0;
        Checkpoint initial;
        try
        {
            if (create)
            {
                byte[] state;
                lock (native)
                {
                    if (Core.StartSea(seed) != 1 || Core.SeaTick() != 0)
                        throw new InvalidDataException("The engine could not start a Wild world.");
                    initial = Capture(world, null, seed, out state);
                }
                world.Publish(null, initial, state);
            }
            else initial = world.Open(Restore);

            lock (native)
            {
                extinct = Core.SeaExtinct() != 0;
                tick = (int)initial.World.Tick;
                hash = initial.Hash;
                files = world;
                saved = initial;
                stopped = extinct;
                broken = false;
                menuWarning = saveWarning = "";
                session = Guid.NewGuid().ToString("N");
            }
        }
        catch (InvalidDataException) { throw; }
        catch (OutOfMemoryException)
        {
            throw new IOException("The engine ran out of memory opening the world. Free some memory and try again. Your saves were kept.");
        }
        catch (Exception)
        {
            throw new IOException(create
                ? "Could not create and save a new world. Check the engine installation, disk space and folder permissions."
                : "Could not open this world. Check the matching engine and access to the save folder.");
        }
        regular = elapsed.ElapsedMilliseconds + interval;
        retry = long.MaxValue;
        Schedule();
    }

    static Checkpoint Capture(WorldFiles world, Checkpoint last, uint seed, out byte[] state)
    {
        var panel = new Reply();
        ReadPanel(panel);
        var info = new WorldInfo
        {
            Id = world.Id, Name = WorldFiles.Name(world.Id),
            Tick = Core.SeaTick(), PlayedUtc = DateTime.UtcNow,
            Population = checked((int)panel.Values[1]), Depth = checked((int)panel.Values[3])
        };
        if (panel.Values[0] != info.Tick || panel.Values[29] != seed)
            throw new InvalidDataException("The live world and its history do not match.");
        state = new byte[Checkpoint.CheckedLength(Core.SeaBytes())];
        if (Core.CaptureSea(state, state.Length) != 1) throw new IOException("The checkpoint was interrupted.");
        return new Checkpoint
        {
            World = info, Seed = seed, Hash = Core.SeaHash(), Era = checked((int)panel.Values[4]),
            Revision = last == null ? info.PlayedUtc.Ticks : Math.Max(info.PlayedUtc.Ticks, checked(last.Revision + 1))
        };
    }

    bool Restore(Checkpoint candidate, byte[] state)
    {
        lock (native)
        {
            int result = Core.LoadSea(state, state.Length);
            if (result < 0) throw new OutOfMemoryException();
            if (result != 1 || Core.SeaTick() != candidate.World.Tick ||
                Core.SeaHash() != candidate.Hash || Core.SeaBytes() != state.Length) return false;
            var panel = new Reply();
            ReadPanel(panel);
            return panel.Values[0] == candidate.World.Tick && panel.Values[1] == candidate.World.Population &&
                panel.Values[3] == candidate.World.Depth && panel.Values[4] == candidate.Era &&
                panel.Values[29] == candidate.Seed;
        }
    }

    // All entry points hold writer. Compression, DPAPI and disk work operate
    // on the immutable copy, so the world can keep advancing throughout.
    bool Save()
    {
        try
        {
            byte[] state;
            Checkpoint next;
            lock (native)
            {
                if (broken) return false;
                next = Capture(files, saved, saved.Seed, out state);
            }
            files.Publish(saved, next, state);
            lock (native)
            {
                saved = next;
                saveWarning = "";
            }
            retry = long.MaxValue;
            return true;
        }
        catch (Exception)
        {
            lock (native)
            {
                saveWarning = "Save failed. Last saved at " + saved.World.PlayedUtc.ToLocalTime().ToString("G") +
                    " (tick " + saved.World.Tick + "). Newer progress is in memory. Check disk space and folder access. The engine will retry.";
            }
            retry = elapsed.ElapsedMilliseconds + Math.Min(interval, 30000);
            Schedule();
            return false;
        }
    }

    void Schedule()
    {
        long delay = Math.Min(regular, retry) - elapsed.ElapsedMilliseconds;
        timer.Change((int)Math.Max(1, delay), Timeout.Infinite);
    }

    // A single one-shot timer. Manual saves never postpone a regular save.
    // Missed intervals coalesce into one fresh capture, never a work queue.
    void Autosave(object unused)
    {
        lock (writer)
        {
            if (stopping || saved == null) return;
            long now = elapsed.ElapsedMilliseconds;
            if (now >= regular || now >= retry)
            {
                bool dirty;
                lock (native)
                {
                    if (broken) return;
                    dirty = tick != saved.World.Tick || saveWarning != "";
                }
                if (dirty) Save();
                now = elapsed.ElapsedMilliseconds;
                if (now >= regular) regular += (1 + (now - regular) / interval) * interval;
            }
            Schedule();
        }
    }
}
