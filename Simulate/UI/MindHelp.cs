using System.Windows;
using System.Windows.Automation;
using System.Windows.Controls;

// One vocabulary for the graph, menus, term rows and keyboard help.
// Indices follow the native Wild decision tape, including the separate hand.
internal static class MindHelp
{
    internal const string Senses = "The 32 numbers available to this Lume when it decided. Directions are relative to where it was facing.";
    internal const string Memory = "Ten cells carry information between decisions. Each mixes some of its old value with new evidence. Select a cell to see what changed it.";
    internal const string Before = "The ten values the Lume brought into this decision. Each one can influence all ten updated cells.";
    internal const string Preferences = "What the Lume leans towards before it tries a variation. Compare these four values with Commands to see what it actually sent to its body.";
    internal const string Critic = "The critic predicts future reward from senses and memory. It compares its last forecast with reward received and what it now expects. The difference guides learning.";
    internal const string Hand = "A separate controller helps the Lume handle fallen leaves called fronds. It can grip a frond and adjust turning and thrust once materials appear.";
    internal const string HandInputs = "The hand reads eight frond cues, four body and bias values, and ten updated memories. Select one to see its effect on the three hand outputs.";
    internal const string Commands = "What the controller actually sent to the body after exploration and any hand adjustment. The world determines the outcome.";
    internal const string Reward = "Energy gained minus costs since the previous decision. Food adds reward. Moving and signalling use energy.";
    internal const string Error = "Prediction error compares the last forecast to reward received plus the new estimate before learning. Positive means better than expected, negative means worse.";
    internal const string Baseline = "The critic’s updated estimate of future reward. The next decision will use this as its starting expectation.";
    internal const string Timing = "A tick is one sixteenth of a world second. A Lume normally makes a new decision every six ticks.";
    internal const string Gap = "How many decisions happened between these two readings without being recorded. This can happen at high speed or while Mind is held or hidden.";
    internal const string Decision = "This Lume’s decision number since birth. Select a row to hold it while the world keeps its current pace.";
    internal const string Inactive = "The hand has not made a decision yet. Its connections are present, but it has no reading to show.";
    internal const string Terms = "Multiply each incoming value by its weight to get its contribution. The sum adds the contributions in network order.";

    static readonly string[] SenseText = {
        "Always 1. Its weight gives a unit a starting bias even when every other input is zero.",
        "How full the Lume’s energy reserve is. Zero represents 61 energy units. Positive means more, negative means less.",
        "How close the nearest food cue is. A larger reading means closer. In Wild a Lume can also sense edible remains.",
        "Whether food is ahead (+) or behind (−). The signal weakens with distance.",
        "Food to the Lume’s right gives a positive value. Food to its left gives a negative value. Zero can mean straight ahead, behind or out of range.",
        "How close the nearest blue pearl is. Two Lumes must reach a pearl to feed from it.",
        "Whether the nearest pearl is ahead (+) or behind (−). A distant pearl gives a weaker signal.",
        "The nearest pearl lies to the Lume’s right (+) or left (−). Distance weakens the signal.",
        "How close the nearest visible Lume is. A larger value means a closer neighbour.",
        "Whether the nearest visible Lume is ahead (+) or behind (−). The signal weakens with distance.",
        "The nearest visible neighbour lies to this Lume’s right (+) or left (−). Distance weakens the signal.",
        "How many visible neighbours are close by. The reading rises with crowd size until it reaches 1.",
        "Strength of nearby pulses in the positive light band. The two bands can carry different signals. Neither has a built-in meaning.",
        "Strength of nearby pulses in the negative light band. The reading grows with brightness. Both bands can be present at once.",
        "1 if the nearest visible neighbour shares this Lume’s clan, otherwise 0. Clan membership alone cannot tell you how closely related they are.",
        "The fading value this Lume associates with the nearest neighbour after past interactions. Zero can mean there is no remembered tie.",
        "The neighbour’s energy minus this Lume’s energy, divided by 100. Positive means the neighbour has more.",
        "The neighbour’s velocity along this Lume’s heading. Positive means it is moving in the direction this Lume faces.",
        "How fast the neighbour is moving towards this Lume’s right (+) or left (−).",
        "A fading response to having energy taken by another Lume. A high value means it happened recently.",
        "A fading response to gaining energy, for example from a meal or gift. A brighter flash means a more recent gain.",
        "How much dry ground supports the Lume. More support can let it walk instead of swim.",
        "How strongly the nearby world boundary points back into the world along the Lume’s heading. Positive points ahead, negative behind.",
        "Which way leads away from the nearby world boundary. Positive points to the Lume’s right and negative points left.",
        "The previous steering command, including exploration and any hand adjustment. Positive turns right and negative turns left.",
        "The forward effort requested at the previous decision. High thrust can still produce slow movement on difficult ground.",
        "1 when the nearest visible neighbour is touching or almost touching this Lume. Energy exchange still has its own conditions.",
        "The nearest neighbour’s signed light pulse multiplied by its sideways position cue. Both the band and the side affect the sign.",
        "Positive-band afterglow ahead on the left. It can come from this Lume, its neighbours or both.",
        "Positive-band afterglow ahead on the right. Compare it with the left reading to see which side is brighter.",
        "Negative-band afterglow ahead on the left. Trails linger after the Lumes that made them have moved on.",
        "Negative-band afterglow ahead on the right. Compare it with the left reading to see which side is brighter."
    };

    static readonly string[] MotorText = {
        "How sharply to steer. Positive turns right, negative turns left and zero asks for straight ahead.",
        "How hard to move forward. Positive values increase effort and negative values ease off. Terrain and the body also affect speed.",
        "How to exchange energy on contact. A strong positive value favours taking energy. A strong negative value favours giving it.",
        "Which light band to favour and how strongly. The actual pulse also depends on recent events and earlier light."
    };

    static readonly string[] HandText = {
        "How close the sensed frond is to this hand. Higher values mean it is closer.",
        "Whether the frond lies ahead of (+) or behind (−) the hand, measured along the Lume’s heading. Distance weakens the signal.",
        "The frond lies to the right (+) or left (−) of the Lume’s hand, relative to the direction it faces.",
        "How wet the sensed frond is, weighted by proximity. A distant frond has less influence.",
        "How many other fronds are joined to this one. Each connection adds one third, up to three connections.",
        "1 if the Lume is already carrying a frond at this decision, otherwise 0.",
        "How far inside the Lume’s pickup range the frond is. Zero means it is outside reach or no frond is sensed.",
        "How much the held frond is slipping and how many connections resist the movement. Zero also occurs when nothing is held.",
        "Always 1. Its weight sets a starting bias for each hand output.",
        "The same energy reading the main network used at this decision. Zero represents 61 units of energy.",
        "How far this Lume’s hand can reach, expressed on a scale from −1 to +1. Larger values mean greater reach.",
        "The Lume’s grip strength trait, expressed on a scale from −1 to +1. Larger values mean greater strength."
    };

    internal static readonly string[] Groups = {
        "A constant input and the Lume’s current energy reserve.",
        "Distance and direction to food. In Wild these signals can also come from edible remains.",
        "Distance and direction to a blue pearl, a meal that needs two Lumes.",
        "Where the nearest visible neighbour is and how crowded the area is.",
        "Light received from other Lumes in two separate bands. The Lume learns how to respond to each.",
        "Shared clan, remembered interactions and the energy difference between this Lume and its nearest neighbour.",
        "How the nearest neighbour moves along and across this Lume’s heading.",
        "Fading signals from losing energy to another Lume or gaining energy from a meal or gift.",
        "Dry ground under the body and the direction away from the world’s outer boundary.",
        "The turn and thrust commands from the previous decision.",
        "Whether a neighbour is close to contact and how its light band combines with its position.",
        "Light left behind in the world. Two forward sensors compare the left and right sides in both bands."
    };

    internal static string Unit(int id)
    {
        if (id < 4) return MotorText[id];
        if (id == 4) return Critic;
        if (id < 15) return Cell(id - 5, false);
        if (id == 15) return "How strongly to grasp or release a frond. Positive favours taking hold and negative favours letting go. The frond must be within reach.";
        if (id == 16) return "The hand’s steering sum before exploration. It can exceed ±1. A nearby or held frond lets the hand adjust the final turn.";
        if (id == 17) return "The hand’s thrust sum before exploration. It can exceed ±1. A nearby or held frond lets the hand adjust the final thrust.";
        if (id < 50) return SenseText[id - 18];
        if (id < 60) return Cell(id - 50, true);
        int index = id - MindLabels.HandStart;
        return index < 12 ? HandText[index] : "The updated value of memory cell " + (index - 11) +
            ". The hand uses this same memory alongside its frond and body signals.";
    }

    static string Cell(int index, bool previous)
    {
        if (previous) return "What cell " + (index + 1) + " retained before this decision. All ten cells receive this value when they update.";
        return "This cell moves " + (18 + 5.5 * index).ToString("0.#") +
            "% towards its new target at each decision. The rest of its old value carries over. Its meaning depends on the weights this Lume learned or inherited.";
    }

    internal static void Attach(FrameworkElement element, string text)
    {
        if (element.ToolTip as string == text) return;
        element.ToolTip = text;
        ToolTipService.SetShowDuration(element, 30000);
        AutomationProperties.SetHelpText(element, text);
    }
}
