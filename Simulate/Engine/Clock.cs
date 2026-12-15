using System;
using System.IO;
using System.Runtime.InteropServices;
using System.Threading;

internal sealed partial class Engine
{
    const int Batch = 64;
    const int Max = -1;
    const int Slow = -2;
    const int TicksPerSecond = 16;
    readonly AutoResetEvent changed = new AutoResetEvent(false);
    readonly Thread clock;
    int speed;
    bool resetPacing, broken, stopped;
    string powerWarning = "";

    // The clock thread owns the entire lifetime of its idle sleep request.
    // No display requirement or machine power policy changes.
    const uint Continuous = 0x80000000;
    const uint SystemRequired = 1;
    [DllImport("kernel32.dll")] static extern uint SetThreadExecutionState(uint flags);
    [DllImport("kernelbase.dll")] static extern void QueryUnbiasedInterruptTimePrecise(out long time);

    string StopMessage
    {
        get
        {
            if (broken) return "A simulation step failed. The engine stopped to protect the last valid checkpoint.";
            return extinct ? "The last Lume has died." : "The engine reached a safe stopping point. Save this world before leaving.";
        }
    }

    void Pace(int requested)
    {
        if (requested != Slow && requested != Max && requested != 0 && requested != 1 &&
            requested != 10 && requested != 100 && requested != 300)
            throw new InvalidDataException("Choose a supported simulation speed.");
        if (requested != 0 && (stopped || broken)) throw new InvalidOperationException(StopMessage);
        if (speed == requested) return;
        speed = requested;
        resetPacing = true;
        changed.Set();
    }

    // A failed history callback can leave the native context partly advanced.
    // Do not inspect it again, retry the batch or publish a checkpoint of it.
    int Advance(int steps)
    {
        try
        {
            int result = Core.StepSea(steps);
            if (result != 0 && result != 1) throw new InvalidDataException();
            int after = Core.SeaTick();
            long delta = (long)after - tick;
            if (delta < 0 || delta > steps || (result == 1 && delta != steps))
                throw new InvalidDataException();
            extinct = Core.SeaExtinct() != 0;
            tick = after;
            hash = null;
            if (result == 0)
            {
                stopped = true;
                Pace(0);
            }
            return (int)delta;
        }
        catch (Exception)
        {
            broken = true;
            Pace(0);
            return -1;
        }
    }

    void Drive()
    {
        bool holding = false;
        long before = 0;
        double due = 0;
        try
        {
            while (!stopping)
            {
                int delay = Timeout.Infinite;
                lock (native)
                {
                    bool required = awake && speed != 0;
                    if (required != holding)
                    {
                        if (SetThreadExecutionState(Continuous | (required ? SystemRequired : 0)) == 0)
                        {
                            powerWarning = "Windows could not update the keep-awake request.";
                            delay = 1000;
                        }
                        else
                        {
                            holding = required;
                            powerWarning = "";
                        }
                    }
                    if (speed != 0)
                    {
                        // 100 ns units, excluding time in sleep and hibernation.
                        long now;
                        QueryUnbiasedInterruptTimePrecise(out now);
                        double seconds = (now - before) / (double)TimeSpan.TicksPerSecond;
                        before = now;
                        int rate = speed == Slow ? TicksPerSecond / 4 : TicksPerSecond * speed;
                        if (resetPacing || seconds > 0.5) due = 0;
                        else if (speed != Max) due = Math.Min(due + seconds * rate, 4 * Batch);
                        resetPacing = false;
                        int steps = speed == Max ? Batch : Math.Min(Batch, (int)due);
                        if (steps > 0)
                        {
                            if (speed != Max) due -= steps;
                            Advance(steps);
                            delay = 0;
                        }
                        else delay = Math.Max(1, (int)Math.Ceiling((1 - due) * 1000 / rate));
                    }
                }
                if (delay == 0) Thread.Yield();
                else changed.WaitOne(delay);
            }
        }
        finally
        {
            if (holding) SetThreadExecutionState(Continuous);
        }
    }
}
