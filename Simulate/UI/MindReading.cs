using System;
using System.Collections.Generic;
using System.Globalization;
using System.Windows.Media;

// Indices match the Wild controller. Each value belongs to a specific decision,
// including the memory that arrived from the preceding decision.
internal static class MindLabels
{
    static readonly string[] Inputs = {
        "Constant", "Energy", "Food proximity", "Food ahead", "Food to side",
        "Pearl proximity", "Pearl ahead", "Pearl to side", "Peer proximity", "Peer ahead",
        "Peer to side", "Crowding", "Positive light", "Negative light", "Same clan",
        "Affinity", "Energy gap", "Peer fwd speed", "Peer side speed", "Alarm", "Flash",
        "Dry ground", "Edge ahead", "Edge to side", "Previous turn", "Previous thrust",
        "Near contact", "Peer pulse side", "Positive trail L", "Positive trail R", "Negative trail L", "Negative trail R"
    };
    static readonly string[] Targets = {
        "Turn", "Thrust", "Exchange", "Light", "Critic",
        "Memory 1", "Memory 2", "Memory 3", "Memory 4", "Memory 5",
        "Memory 6", "Memory 7", "Memory 8", "Memory 9", "Memory 10",
        "Grip", "Hand turn", "Hand thrust"
    };
    static readonly string[] HandInputs = {
        "Frond proximity", "Frond ahead", "Frond to side", "Wetness", "Connections",
        "Holding", "Within reach", "Load", "Constant", "Energy", "Reach", "Power"
    };

    internal static string Input(int i) { return Inputs[i]; }
    internal static string Hand(int i) { return i < 12 ? HandInputs[i] : Target(i - 7); }
    // The graph repeats prior memory at 50–59, then places the hand inputs at 60–81.
    internal const int HandStart = 60;
    internal static string Target(int i)
    {
        if (i < 0) return "Network";
        if (i >= HandStart) return Hand(i - HandStart);
        return i >= 18 ? Input(i - 18) : Targets[i];
    }
    internal static string Number(double value)
    {
        return value.ToString("+0.0000;−0.0000;0.0000", CultureInfo.InvariantCulture);
    }
}

internal sealed class MindRecord
{
    internal readonly MindSample Sample;
    internal readonly long Picture;
    internal readonly int Skipped;
    internal MindRecord(MindSample sample, long picture, int skipped)
    {
        Sample = sample;
        Picture = picture;
        Skipped = skipped;
    }

    public string Number { get { return "#" + Sample.Ordinal; } }
    public string Tick { get { return Sample.Tick.ToString(); } }
    public string Gap { get { return Skipped < 0 ? "—" : Skipped.ToString("N0"); } }
    public string Turn { get { return MindLabels.Number(Sample.Command[0]); } }
    public string Thrust { get { return MindLabels.Number(Sample.Command[1]); } }
    public string Exchange { get { return MindLabels.Number(Sample.Command[2]); } }
    public string Light { get { return MindLabels.Number(Sample.Command[3]); } }
    public string Grip { get { return Sample.HandDecisions == 0 ? "—" : MindLabels.Number(Sample.Grip); } }
    public string Reward { get { return MindLabels.Number(Sample.Reward); } }
    public string Error { get { return MindLabels.Number(Sample.Error); } }
    public override string ToString()
    {
        return "Decision " + Number + ", tick " + Tick + ", skipped " + Gap + ", turn " + Turn +
            ", thrust " + Thrust + ", exchange " + Exchange + ", light " + Light +
            ", grip " + Grip + ", reward " + Reward + ", prediction error " + Error;
    }
}

internal sealed class MindTerm
{
    internal readonly int Destination;
    internal readonly float Contribution;
    public string Name { get; private set; }
    public string Value { get; private set; }
    public string Weight { get; private set; }
    public string Product { get; private set; }
    public string Description { get; private set; }
    public Brush Ink { get; private set; }

    internal MindTerm(string name, int destination, float value, float weight, bool active, bool previous = false)
    {
        Name = name;
        Destination = destination;
        Weight = MindLabels.Number(weight);
        Contribution = active ? value * weight : 0;
        Value = active ? MindLabels.Number(value) : "—";
        Product = active ? MindLabels.Number(Contribution) : "—";
        Ink = Contribution > 0 ? Surface.Mint : Contribution < 0 ? Surface.Gold : Surface.Muted;
        Description = name + (active ? String.Format(CultureInfo.InvariantCulture,
            "   {0:G7} × {1:G7} = {2:G7}", value, weight, Contribution) : "   Inactive. Weight " + Weight) +
            "\n" + MindHelp.Unit(previous ? 50 + destination - 5 : destination);
    }

    public override string ToString() { return Description; }

    // Follow a sensory input forward, or inspect all the incoming terms of
    // a processing unit. Numeric products explain a drive before saturation.
    internal static List<MindTerm> Read(MindSample s, int target)
    {
        var list = new List<MindTerm>(42);
        if (target >= MindLabels.HandStart)
        {
            int hand = target - MindLabels.HandStart;
            for (int i = 0; i < 3; ++i)
                list.Add(new MindTerm(MindLabels.Target(i + 15), i + 15, s.HandInputs[hand],
                    s.Palm[22 * i + hand], s.HandDecisions > 0));
            return list;
        }
        if (target >= 18)
        {
            int input = target - 18;
            for (int i = 0; i < 15; ++i)
                list.Add(new MindTerm(MindLabels.Target(i), i, s.Inputs[input], WeightAt(s, i, input), true));
            return list;
        }
        if (target >= 15)
        {
            for (int i = 0; i < 22; ++i)
                list.Add(new MindTerm(MindLabels.Hand(i), MindLabels.HandStart + i, s.HandInputs[i],
                    s.Palm[(target - 15) * 22 + i], s.HandDecisions > 0));
            return list;
        }
        for (int i = 0; i < 32; ++i)
            list.Add(new MindTerm(MindLabels.Input(i), i + 18, s.Inputs[i], WeightAt(s, target, i), true));
        bool recurrent = target >= 5;
        for (int i = 0; i < 10; ++i)
        {
            string name = recurrent ? "Prior M" + (i + 1) : MindLabels.Target(i + 5);
            list.Add(new MindTerm(name, i + 5, recurrent ? s.Previous[i] : s.Memory[i],
                WeightAt(s, target, 32 + i), true, recurrent));
        }
        return list;
    }

    static float WeightAt(MindSample s, int target, int input)
    {
        if (target < 4) return s.Motors[target * 42 + input];
        if (target == 4) return s.Critic[input];
        return s.Hidden[(target - 5) * 42 + input];
    }
}
