using System;
using System.Linq;
using System.Windows;
using System.Windows.Automation;
using System.Windows.Controls;
using System.Windows.Controls.Primitives;
using System.Windows.Input;
using System.Windows.Media;

internal sealed partial class Dashboard
{
    bool strongest = true;
    readonly Border[] bars = new Border[5];
    readonly TextBlock[] commands = new TextBlock[5];
    static readonly string[] motorKeys = { "MindTurn", "MindThrust", "MindExchange", "MindLight", "MindValue" };

    void BindUnits()
    {
        MindHelp.Attach(B("MindAll"), "See all 696 connections. Hover over a label or circle for its meaning. Select a unit to trace its connections.");
        MindHelp.Attach(B("MindSense"), MindHelp.Senses);
        MindHelp.Attach(B("MindCells"), MindHelp.Memory);
        MindHelp.Attach(B("MindPalm"), MindHelp.Hand);
        MindHelp.Attach(B("MindHandInputs"), MindHelp.HandInputs);
        MindHelp.Attach(Element("MindCommands"), MindHelp.Commands);
        MindHelp.Attach(Element("MindStatus"), MindHelp.Decision + " " + MindHelp.Timing);
        MindHelp.Attach(Element("MindTips"), MindHelp.Hand);
        MindHelp.Attach(Element("MindLegend"), "A line shows one input multiplied by its weight. Thicker lines show larger contributions. A faint path can have little or no effect on this reading.");
        for (int i = 0; i < motorKeys.Length; ++i)
            MindHelp.Attach(B(motorKeys[i]), MindHelp.Unit(i));
        string[] columns = { MindHelp.Decision, MindHelp.Timing, MindHelp.Gap,
            MindHelp.Unit(0), MindHelp.Unit(1), MindHelp.Unit(2), MindHelp.Unit(3), MindHelp.Unit(15),
            MindHelp.Reward, MindHelp.Error };
        var headers = ((UniformGrid)Element("DecisionColumns")).Children;
        for (int i = 0; i < columns.Length; ++i)
        {
            var header = (TextBlock)headers[i];
            MindHelp.Attach(header, columns[i]);
            Element("Records").Resources["Explain" + header.Text] = columns[i];
        }
        Click("MindAll", () => ChooseUnit(-1));
        foreach (var key in motorKeys) Click(key, () => ChooseUnit(Array.IndexOf(motorKeys, key)));
        UnitMenu("MindCells", 5, 10);
        UnitMenu("MindPalm", 15, 3);
        UnitMenu("MindHandInputs", MindLabels.HandStart, 22);
        UnitMenu("MindSense", 18, 32);
        Click("SortTerms", () => {
            strongest = !strongest;
            PaintDecision(false);
        });
        var list = (ListBox)Element("MindTerms");
        list.MouseDoubleClick += delegate(object sender, MouseButtonEventArgs args) {
            var row = ItemsControl.ContainerFromElement(list, args.OriginalSource as DependencyObject) as ListBoxItem;
            if (row != null) FollowTerm(row.Content as MindTerm);
        };
        list.KeyDown += delegate(object sender, KeyEventArgs args) {
            if (args.Key != Key.Enter) return;
            FollowTerm(list.SelectedItem as MindTerm);
            args.Handled = true;
        };
        for (int i = 0; i < bars.Length; ++i) BuildMeter(i);
    }

    void UnitMenu(string key, int first, int count)
    {
        Button button = B(key);
        var menu = new ContextMenu { PlacementTarget = button, Placement = PlacementMode.Bottom };
        for (int i = 0; i < count; ++i)
        {
            int index = first + i;
            var option = new MenuItem { Header = MindLabels.Target(index) };
            MindHelp.Attach(option, MindHelp.Unit(index));
            option.Click += delegate { ChooseUnit(index); };
            menu.Items.Add(option);
        }
        button.ContextMenu = menu;
        Click(key, () => {
            foreach (MenuItem item in menu.Items) item.IsChecked = menu.Items.IndexOf(item) + first == target;
            menu.Placement = PlacementMode.Bottom;
            menu.IsOpen = true;
        });
    }

    void FollowTerm(MindTerm term)
    {
        if (term == null || term.Destination < 0) return;
        if (heldDecision == null && records.Count > 0) Hold(records[0]);
        ChooseUnit(term.Destination);
    }

    void BuildMeter(int index)
    {
        int unit = index == 4 ? 15 : index;
        var row = new DockPanel();
        var value = new TextBlock { Width = 77, FontFamily = new FontFamily("Consolas"),
            TextAlignment = TextAlignment.Right, FontSize = 14, VerticalAlignment = VerticalAlignment.Center };
        commands[index] = value;
        DockPanel.SetDock(value, Dock.Right);
        row.Children.Add(value);
        row.Children.Add(new TextBlock { Width = 78, Text = MindLabels.Target(unit), Foreground = Surface.White,
            FontSize = 13, VerticalAlignment = VerticalAlignment.Center });
        var track = new Grid { Background = Surface.GridLine, Height = 5 };
        track.Children.Add(new Border { Width = 1, Height = 12, Background = Surface.Muted });
        var bar = new Border { HorizontalAlignment = HorizontalAlignment.Left };
        bars[index] = bar;
        track.Children.Add(bar);
        row.Children.Add(track);
        var button = new Button { Style = (Style)window.FindResource("Milestone"), Content = row };
        MindHelp.Attach(button, MindHelp.Unit(unit) + " Select to trace this command.");
        button.Click += delegate { ChooseUnit(unit); };
        ((UniformGrid)Element("MotorBars")).Children.Add(button);
        track.SizeChanged += delegate { SetMeter(index, CurrentDecision()); };
    }

    void SetMeter(int index, MindRecord record)
    {
        var sample = record == null ? null : record.Sample;
        bool hasValue = sample != null && (index != 4 || sample.HandDecisions > 0);
        double value = !hasValue ? 0 : index == 4 ? sample.Grip : sample.Command[index];
        var bar = bars[index];
        double half = ((Grid)bar.Parent).ActualWidth / 2;
        double position = half * Math.Max(-1, Math.Min(1, value));
        bar.Width = Math.Abs(position);
        bar.Margin = new Thickness(half + Math.Min(0, position), 0, 0, 0);
        bar.Background = commands[index].Foreground = !hasValue ? Surface.Muted : value >= 0 ? Surface.Mint : Surface.Gold;
        commands[index].Text = hasValue ? MindLabels.Number(value) : "—";
    }

    MindRecord CurrentDecision()
    {
        return heldDecision ?? (records.Count == 0 ? null : records[0]);
    }

    void ChooseUnit(int unit)
    {
        if (!mindOpen) return;
        target = unit;
        PaintDecision(false);
        var list = (ListBox)Element("MindTerms");
        if (list.Items.Count > 0) list.ScrollIntoView(list.Items[0]);
        if (Grid.GetRow(Element("MindSide")) > 0 && target >= 0) Element("MindSide").BringIntoView();
    }

    void PaintDecision(bool animate)
    {
        if (!mindVisible) return;
        paintedSpeed = status.Speed;
        var record = CurrentDecision();
        var sample = record == null ? null : record.Sample;
        int index = heldDecision == null ? 0 : records.IndexOf(heldDecision);
        bool held = heldDecision != null;
        bool detail = target >= 0 && sample != null;
        B("OlderDecision").IsEnabled = index + 1 < records.Count;
        B("NewerDecision").IsEnabled = index > 0;
        B("HoldDecision").IsEnabled = sample != null && !held;
        B("LiveDecision").IsEnabled = held;
        Mark("HoldDecision", held);
        Mark("LiveDecision", !held && !mindGone);
        Mark("MindAll", target < 0);
        Mark("MindCells", target >= 5 && target < 15);
        Mark("MindSense", target >= 18 && target < MindLabels.HandStart);
        Mark("MindHandInputs", target >= MindLabels.HandStart);
        Mark("MindPalm", target >= 15 && target < 18);
        for (int i = 0; i < motorKeys.Length; ++i) Mark(motorKeys[i], target == i);
        Show("MindDetail", detail);
        Show("MindOverview", !detail);
        Show("MindEmpty", sample == null);
        string mode = mindGone ? "Last seen" : held ? "Held" : status.Speed == 0 ? "Paused" : "Live";
        T("MindStatus").Text = mode + (sample == null ? "" : "   ·   Decision #" + sample.Ordinal + "   ·   Tick " + sample.Tick);
        T("MindStatus").Foreground = held || mindGone ? Surface.Gold : Surface.Mint;
        string wait = mindGone ? "This Lume is no longer alive. Select another one on the map." :
            status.Speed == 0 ? "No decision yet. Run the world to see this Lume act." : "Waiting for the first decision…";
        T("MindEmpty").Text = mindProblem == "" ? wait : mindProblem;
        T("DecisionCount").Text = "Decisions   ·   " + records.Count + " recorded";
        T("RecordHint").Text = mindProblem != "" ? mindProblem :
            mindGone ? "Lume #" + mindId + " is no longer alive. These readings are from its lifetime." :
            held ? "Reading " + (index + 1) + " of " + records.Count + "   ·   Scroll for more   ·   Latest resumes sampling" :
            records.Count > 5 ? "Hold to scroll through older readings   ·   Newest first   ·   Limit " + MindCapacity :
            "Select a row to hold   ·   Skipped counts decisions between readings";
        T("MindLegend").Text = detail ? "Double-click a term to hold and follow it" : "Select a unit to trace its inputs";
        if (plotVisible) network.Present(sample, target, animate && Option("MindStill").IsChecked != true);
        if (!detail)
        {
            T("MindMapTime").Text = Frame.Time(frame.Tick) + "  ·  live map";
            for (int i = 0; i < 5; ++i) SetMeter(i, record);
            T("MindTips").Text = sample == null ? wait :
                "696 weights   ·   " + (sample.HandDecisions > 0 ? "Hand active" : "Hand inactive") +
                "\nSelect a command to compare preference with action.";
        }
        else ShowTerms(sample);
    }

    void ShowTerms(MindSample sample)
    {
        var rows = MindTerm.Read(sample, target);
        bool input = target >= 18;
        bool handInput = target >= MindLabels.HandStart;
        bool palm = handInput || (target >= 15 && !input);
        bool active = !palm || sample.HandDecisions > 0;
        string title = MindLabels.Target(target);
        string values, explanation;
        if (handInput)
        {
            title = "Hand  ·  " + title;
            int index = target - MindLabels.HandStart;
            values = active ? "Signal   " + MindLabels.Number(sample.HandInputs[index]) : "No hand decision yet";
            explanation = !active ? "The hand controller is inactive. Only its weights are available." :
                "This input feeds grip and two movement adjustments. Each row shows its contribution before exploration.";
        }
        else if (input)
        {
            values = "Signal   " + MindLabels.Number(sample.Inputs[target - 18]);
            explanation = "One input feeds ten memory cells, four motor preferences and the critic. Each row leads to a different unit.";
        }
        else if (target < 4)
        {
            values = "Birth policy  " + MindLabels.Number(sample.Prior[target]) +
                "\nPreference    " + MindLabels.Number(sample.Preference[target]) +
                "\nCommand       " + MindLabels.Number(sample.Command[target]);
            explanation = target == 2 ? "Exchange also needs contact with an eligible Lume." :
                target == 3 ? "This command can influence light emitted later." :
                sample.HandDecisions > 0 ? "Exploration and the hand policy can change the command." :
                "Exploration can shift the command away from its preference.";
        }
        else if (target == 4)
        {
            values = "Reward      " + MindLabels.Number(sample.Reward) + "\nError       " +
                MindLabels.Number(sample.Error) + "\nBaseline    " + MindLabels.Number(sample.Baseline);
            explanation = "The critic predicts future reward. Error shows how surprising the outcome was. Baseline is the updated forecast after learning.";
        }
        else if (target < 15)
        {
            int cell = target - 5;
            values = "Previous   " + MindLabels.Number(sample.Previous[cell]) + "\nUpdated    " +
                MindLabels.Number(sample.Memory[cell]) + "\nNew input  " + sample.Leak[cell].ToString("0.#%");
            explanation = "This cell blends its prior value with the compressed sum. Total absolute change across all memory weights was " +
                sample.Change.ToString("0.0000") + ".";
        }
        else if (!active)
        {
            values = "No hand decision yet";
            explanation = "The hand controller is dormant until materials appear. Only the weights are available.";
        }
        else if (target == 15)
        {
            values = "Birth policy  " + MindLabels.Number(sample.GripPrior) +
                "\nPreference    " + MindLabels.Number(sample.GripPreference) + "\nCommand       " + MindLabels.Number(sample.Grip);
            explanation = "Grip has its own 22 inputs, including ten updated memories. Grabbing also requires a reachable frond.";
        }
        else
        {
            double blend = .32 * Math.Max(sample.HandInputs[0], sample.HandInputs[5]);
            values = "Hand blend    " + blend.ToString("0.0%") + "\nFinal command " + MindLabels.Number(sample.Command[target - 16]);
            explanation = "The hand mixes its own exploratory command into movement. The table shows its drive before exploration.";
        }
        T("UnitTitle").Text = title + "   ·   #" + sample.Ordinal;
        MindHelp.Attach(T("UnitTitle"), MindHelp.Unit(target));
        MindHelp.Attach(T("UnitExplanation"), MindHelp.Unit(target));
        string key = target == 4 ? MindHelp.Reward + "\n" + MindHelp.Error + "\n" + MindHelp.Baseline :
            target < 4 || target == 15 ? "Birth policy uses inherited weights on the same readings. Preference is the current choice before exploration. Command is the final request sent to the body." :
            MindHelp.Unit(target);
        MindHelp.Attach(T("UnitValues"), active ? key : MindHelp.Inactive);
        MindHelp.Attach(T("TermsTotal"), !active ? MindHelp.Inactive :
            input ? "The number of units that receive this signal. Each uses its own weight." : MindHelp.Terms);
        MindHelp.Attach(T("TermHeading"), input ? "The unit that receives this signal." : "Where this value came from. Double-click a row to follow it.");
        T("UnitValues").Text = values;
        T("UnitExplanation").Text = explanation;
        T("TermHeading").Text = input ? "Destination" : "Source";
        // The native dot product accumulates in float, in input order.
        // Ranking the contributions must never change the displayed drive.
        float sum = 0;
        if (!input && active)
            foreach (var row in rows) sum += row.Contribution;
        T("TermsTotal").Text = input || !active ? rows.Count + " connections" :
            "Sum   " + MindLabels.Number(sum);
        B("SortTerms").Content = strongest ? "Network order" : "Strongest first";
        var list = (ListBox)Element("MindTerms");
        AutomationProperties.SetHelpText(list, "Double-click a term or press Enter to follow a connection and hold the decision.");
        list.ItemsSource = strongest ? rows.OrderByDescending(r => Math.Abs(r.Contribution)).ToList() : rows;
    }
}
