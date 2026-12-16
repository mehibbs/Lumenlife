using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;

internal sealed partial class Dashboard
{
    static readonly string[] Topics = { "GuideDecision", "GuideSenses", "GuideLight", "GuideMemory", "GuideActions", "GuideHand" };

    void BindGuide()
    {
        Click("Help", () => OpenGuide(mindOpen));
        Click("CloseGuide", () => Overlay(null));
        Click("GuideWorld", () => GuideTopic("GuideWorld"));
        Click("GuideMind", () => GuideTopic("GuideDecision"));
        foreach (string topic in Topics) Click(topic, () => GuideTopic(topic));
    }

    void OpenGuide(bool mind)
    {
        GuideTopic(mind ? "GuideDecision" : "GuideWorld");
        Overlay("Guide");
    }

    void GuideLine(string text, Brush ink, int size, bool heading)
    {
        var panel = (StackPanel)Element("GuideText");
        panel.Children.Add(new TextBlock {
            Text = text, Foreground = ink, FontSize = size, TextWrapping = TextWrapping.Wrap,
            FontWeight = heading ? FontWeights.SemiBold : FontWeights.Normal,
            Margin = new Thickness(0, heading && panel.Children.Count > 0 ? 12 : 0, 0, 5)
        });
    }

    void GuideTitle(string title) { GuideLine(title, Surface.Gold, 21, true); }

    void GuideEntry(string title, string body)
    {
        GuideLine(title, Surface.Mint, 16, true);
        GuideLine(body, Surface.White, 15, false);
    }

    // Use the same labels and descriptions as the live diagram and its keyboard menus.
    void GuideUnits(int first, int count)
    {
        for (int unit = first; unit < first + count; ++unit)
            GuideEntry(MindLabels.Target(unit), MindHelp.Unit(unit));
    }

    void GuideTopic(string topic)
    {
        bool world = topic == "GuideWorld";
        Mark("GuideWorld", world);
        Mark("GuideMind", !world);
        Show("GuideTopics", !world);
        foreach (string item in Topics) Mark(item, topic == item);
        ((StackPanel)Element("GuideText")).Children.Clear();
        T("GuideClock").Text = "Time keeps its current pace while you read. Close Help and press Ctrl+Space to pause or resume.";
        switch (topic)
        {
            case "GuideWorld":
                GuideTitle("What changed while you were away?");
                GuideEntry("Start with the founding lines", "Each world begins with 30 Lumes. They spend energy moving and signalling, compete for food and can leave offspring with slightly different traits. Population can rebound even as entire families disappear. Compare the two lines on the population chart.");
                GuideEntry("Find the moment", "All time smooths the trend. Choose 1, 5, 10 or 15 minutes for recent samples. Select a field note or click the chart to hold a reading. Step through samples with the arrow keys. Latest returns to the present. The map stays live.");
                GuideEntry("Meet a Lume", "Pick one on the map. Open Mind (M) to see how its senses and memories shaped a decision. Hover over an inherited trait to learn what it changes and what it costs.");
                GuideEntry("Trace a branch", "Open Family tree (F5). Select a relative to see their parent and offspring. Living descendants count only the branches below that Lume. The founder’s line includes cousins too. Choose Follow on map to switch to a living relative.");
                GuideEntry("Look for traces on shore", "Lumes can carry fallen leaves called fronds. In Building, a shared use means another Lume saved energy under the cover. Was it still there a generation later?");
                GuideEntry("Set the pace", "Ctrl+Space runs or pauses. Max goes as fast as your computer allows. F11 opens Explore at 1×. Fly with WASD and hold the right mouse button to look around. Release it to use the pointer. F11 returns to Simulate paused.");
                GuideEntry("Keep a world", "Ctrl+S saves. The engine also saves every five real minutes. Close the window for background or exit choices, or use Settings → Exit options. When the last Lume dies, the run ends permanently. You can still study its history.");
                break;
            case "GuideDecision":
                GuideTitle("Why did this Lume turn?");
                GuideEntry("1    Hold a decision", "Try 1×. Select a row under Decisions, then choose Turn. Holding keeps the diagram still while the world continues at its current pace. Use ‹ and › to compare readings, or Latest to watch again.");
                GuideEntry("2    Follow a signal", "A neural network connects simple calculations. Each circle shows a value. Each line multiplies it by a weight, a number that sets the strength and direction of that connection. Mint adds to the sum, amber subtracts. Thicker lines have a larger effect. Double-click a term or press Enter to follow it.");
                GuideEntry("3    Try the numbers", "Suppose food is on the right. Food to side reads +0.5. A weight of −0.6 contributes −0.3, pulling the turn left. Other signals can outweigh it. The network combines 32 senses and 10 memories, then compresses the total into a preference.");
                GuideEntry("4    Compare preference and action", "Birth policy uses inherited weights on these same inputs. Preference uses the current weights. Exploration tries small variations, and the hand can adjust movement. Command shows the final request. The world determines what actually happens.");
                GuideEntry("How much did you see?", MindHelp.Timing + " Mind keeps up to " + MindCapacity + " readings of this Lume, newest first. The range above the table tells you which rows are visible. Choose Hold and scroll for older readings. " + MindHelp.Gap + " Switching Lumes clears the list.");
                break;
            case "GuideSenses":
                GuideTitle("The 32 inputs");
                GuideEntry("Read from the Lume’s point of view", "Ahead and sideways are relative to its heading at the decision tick. Check proximity first. Zero sideways can mean straight ahead, straight behind or nothing in range.");
                GuideUnits(18, 32);
                break;
            case "GuideLight":
                GuideTitle("Why are there two lights?");
                GuideEntry("One sender, two possible bands", "The Light command nudges a pulse towards positive or negative. Earlier light, recent gains, injury and proximity to a pearl also shape the pulse. Bright signals cost energy. Neither band comes with a fixed message such as “food” or “danger”.");
                GuideEntry("Two readings keep both signals", "Imagine one neighbour sends a positive pulse and another sends an equally strong negative pulse. Adding them would give silence. Instead, each band has its own strength reading from zero towards one. Nearby senders count more. Each connection can learn a different response.");
                GuideUnits(30, 2);
                GuideUnits(45, 1);
                GuideEntry("Look for a trail", "The four trail inputs sample light left in the world. Compare left and right within one band. Then open Turn to see whether those differences mattered.");
                GuideUnits(46, 4);
                break;
            case "GuideMemory":
                GuideTitle("How the past shapes a choice");
                GuideEntry("Before and after", MindHelp.Before + " Each cell mixes a fraction of its new target into its old value. A faster cell changes more with each decision. The updated values feed the actions, the critic and the hand.");
                GuideEntry("Learning from a surprise", MindHelp.Critic + " A turn may cost energy now and lead to a meal later. A forecast lets that later reward influence earlier choices.");
                GuideEntry("Reward", MindHelp.Reward);
                GuideEntry("Error", MindHelp.Error);
                GuideEntry("Baseline", MindHelp.Baseline);
                GuideUnits(5, 10);
                break;
            case "GuideActions":
                GuideTitle("From preference to command");
                GuideEntry("Read the terms", MindHelp.Terms + " The same signal can have different weights for different actions. A negative reading times a negative weight pushes the sum up.");
                GuideUnits(0, 5);
                GuideEntry("Grip", MindHelp.Unit(15));
                break;
            case "GuideHand":
                GuideTitle("A second network for fronds");
                GuideEntry("When it wakes up", MindHelp.Hand + " A dash means the hand has no reading yet. " + MindHelp.HandInputs);
                GuideUnits(15, 3);
                GuideUnits(MindLabels.HandStart, 22);
                break;
        }
        ((ScrollViewer)Element("GuideScroll")).ScrollToTop();
    }
}
