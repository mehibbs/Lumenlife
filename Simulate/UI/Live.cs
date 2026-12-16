using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Linq;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Automation;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;

internal sealed partial class Dashboard
{
    readonly Frame frame = new Frame();
    readonly Dictionary<string, Surface> draws = new Dictionary<string, Surface>();
    readonly Stopwatch speedClock = new Stopwatch();
    static readonly string[] Speeds = { "P1", "P10", "P100", "P300", "Pmax" };
    static readonly int[] Rates = { 1, 10, 100, 300, -1 };
    static readonly string[] Charts = { "People", "Traits", "Work", "Movement" };
    static readonly Brush Highlight = Surface.Paint("#29504F"), Normal = Surface.Paint("#1A303A");
    const int StartSpeed = 1;
    // The engine keeps 256 samples at four-second intervals in the recent history.
    static readonly int[] RangeMinutes = { 0, 1, 5, 10, 15 };
    ComboBox chartRange;
    int requested = StartSpeed, measuredSpeed;
    bool inspectingLume;
    long lastTick;
    int[] lastEvents;
    int rangeIndex;
    bool Recent { get { return rangeIndex != 0; } }
    DateTime manualSave;
    int missingLume;

    // Keep commands above the scrollable observations. On a narrow desktop,
    // put the world map first and give each graph the full width.
    void LayoutLive(double width, bool scrollPage)
    {
        ((ScrollViewer)Element("Observations")).VerticalScrollBarVisibility =
            scrollPage ? ScrollBarVisibility.Disabled : ScrollBarVisibility.Auto;
        bool splitHeader = width < 880;
        DockPanel.SetDock(Element("Actions"), splitHeader ? Dock.Bottom : Dock.Right);
        Element("Actions").Margin = new Thickness(0, splitHeader ? 8 : 0, 0, 0);
        DockPanel.SetDock(Element("Clock"), splitHeader ? Dock.Top : Dock.Left);
        Element("Clock").Margin = new Thickness(0, 0, 0, splitHeader ? 5 : 0);
        DockPanel.SetDock(Element("LastSave"), splitHeader ? Dock.Top : Dock.Right);
        bool stack = width < 950;
        var rows = ((Grid)Element("Panels")).RowDefinitions;
        rows[0].Height = new GridLength(stack ? 126 : 76);
        rows[2].MinHeight = stack ? Math.Min(435, width * .55 + 50) : 256;
        rows[4].MinHeight = stack ? 277 : 190;
        rows[5].Height = new GridLength(stack ? 208 : 0);
        rows[6].Height = new GridLength(stack ? 196 : 0);
        PlacePanel("Trends", stack ? 4 : 2, 0, stack);
        PlacePanel("SeaPanel", 2, stack ? 0 : 2, stack);
        PlacePanel("Details", stack ? 5 : 4, 0, stack);
        PlacePanel("Journal", stack ? 6 : 4, stack ? 0 : 2, stack);
        draws["Stats"].Stacked = stack;
        draws["Stats"].InvalidateVisual();
        SizePanels();
        LayoutMind(width, heightAuto: scrollPage);
        ((ScrollViewer)Element("FamilyPanel")).VerticalScrollBarVisibility =
            scrollPage ? ScrollBarVisibility.Disabled : ScrollBarVisibility.Auto;
    }

    void SizePanels()
    {
        // Bound the journal before measuring it. A long list of milestones
        // should scroll inside its card without stretching its neighbours.
        var panels = (Grid)Element("Panels");
        double minimum = panels.RowDefinitions.Sum(row =>
            row.Height.IsAbsolute ? row.Height.Value : row.MinHeight);
        var viewer = (ScrollViewer)Element("Observations");
        panels.Height = viewer.VerticalScrollBarVisibility == ScrollBarVisibility.Disabled ?
            minimum : Math.Max(minimum, viewer.ActualHeight);
    }

    void PlacePanel(string name, int row, int column, bool fullWidth)
    {
        var item = Element(name);
        Grid.SetRow(item, row);
        Grid.SetColumn(item, column);
        Grid.SetColumnSpan(item, fullWidth ? 3 : 1);
        item.Margin = new Thickness(0, row > 4 ? 10 : 0, 0, 0);
    }

    void BindLive()
    {
        BindFamily();
        Element("Observations").SizeChanged += delegate { SizePanels(); };
        Element("Observations").PreviewMouseWheel += ScrollPanels;
        foreach (string item in new[] { "Stats", "Genes", "Builds", "Chart", "Map" })
        {
            draws[item] = new Surface(frame, item);
            ((Border)Element(item)).Child = draws[item];
            var tip = draws[item].ToolTip as ToolTip;
            if (tip != null) tip.Style = (Style)window.FindResource(typeof(ToolTip));
        }
        foreach (string name in Speeds)
            Click(name, () => ChooseSpeed(Rates[Array.IndexOf(Speeds, name)]));
        foreach (string name in Charts)
            Click(name, () => {
                inspectingLume = false;
                draws["Chart"].Mode = Array.IndexOf(Charts, name);
                Display();
            });
        Click("Lume", () => { inspectingLume = true; Display(); });
        for (int i = 0; i < Charts.Length; ++i)
            ChartHelp.Attach(B(Charts[i]), ChartHelp.ForMode(i));
        ChartHelp.Attach(Element("Builds"), ChartHelp.Building);
        ChartHelp.Attach(Element("TraitSummary"), ChartHelp.Inherited);
        Click("Pause", TogglePause);
        draws["Chart"].InspectionChanged += held => {
            Show("Latest", held);
            Show("NoteContext", false);
            if (held) T("SeaTitle").ToolTip = "The map always shows the present.";
            else T("SeaTitle").ToolTip = null;
            UpdateMapLabel();
        };
        Click("Latest", () => {
            draws["Chart"].Inspect(null);
            draws["Chart"].Focus();
        });
        Click("Clear", () => { Select(0); Element("Map").Focus(); });
        Click("Save", Save);
        chartRange = (ComboBox)Element("Ranges");
        foreach (int minutes in RangeMinutes)
            chartRange.Items.Add(minutes == 0 ? "All time" : "Last " + minutes + " min");
        chartRange.SelectedIndex = 0;
        ChartHelp.Attach(chartRange, ChartHelp.Range);
        chartRange.SelectionChanged += delegate {
            int index = chartRange.SelectedIndex;
            if (index == rangeIndex) return;
            if (busy || finished || index < 0) chartRange.SelectedIndex = rangeIndex;
            else Run(null, async () => {
                draws["Chart"].Inspect(null);
                rangeIndex = index;
                await ReadFrame();
            });
        };
        var map = (Border)Element("Map");
        map.GotKeyboardFocus += delegate { map.BorderBrush = Surface.Gold; };
        map.LostKeyboardFocus += delegate { map.BorderBrush = Brushes.Transparent; };
        map.BorderThickness = new Thickness(2);
        map.KeyDown += MapKeys;
        map.MouseLeftButtonDown += delegate(object sender, MouseButtonEventArgs args) {
            map.Focus();
            SelectAt(args.GetPosition(draws["Map"]));
        };
    }

    // WPF swallows wheel events at the ends of nested scroll viewers.
    // Let the parent continue when the journal has reached its limit.
    void ScrollPanels(object sender, MouseWheelEventArgs args)
    {
        var notes = (ScrollViewer)Element("NoteList");
        if (notes.IsMouseOver && (args.Delta < 0 ? notes.VerticalOffset < notes.ScrollableHeight :
                                                   notes.VerticalOffset > 0)) return;
        var panels = (ScrollViewer)Element("Observations");
        var target = panels.ScrollableHeight > 0 ? panels : (ScrollViewer)Element("Viewport");
        if (target.ScrollableHeight == 0) return;
        target.ScrollToVerticalOffset(target.VerticalOffset - args.Delta * .75);
        args.Handled = true;
    }

    void MapKeys(object sender, KeyEventArgs args)
    {
        int count = frame.Visible;
        if (count == 0) return;
        int index = frame.SelectedIndex();
        if (args.Key == Key.Right || args.Key == Key.Down) index = (index + 1) % count;
        else if (args.Key == Key.Left || args.Key == Key.Up)
            index = index <= 0 ? count - 1 : index - 1;
        else return;
        args.Handled = true;
        Select((int)frame.Points[index * 6 + 2]);
    }

    void SelectAt(Point position)
    {
        Select(draws["Map"].NearestLume(position));
    }

    void Select(int id)
    {
        Run(null, async () => {
            Accept(await Call("Focus", "", id));
            inspectingLume = id != 0;
            if (id == 0) frame.Selected = missingLume = 0;
            await ReadFrame();
            if (!mindOpen && inspectingLume && Grid.GetRow(Element("Trends")) > 2)
                Element("Trends").BringIntoView();
        });
    }

    void AllTime()
    {
        rangeIndex = 0;
        chartRange.SelectedIndex = 0;
    }

    void Save()
    {
        Run("Saving the present…", async () => {
            Accept(await Call("Save"));
            manualSave = DateTime.UtcNow;
            Inform("");
            await ReadFrame();
        });
    }

    void ChooseSpeed(int rate)
    {
        if (busy || status.Extinct) return;
        requested = rate;
        if (status.Speed == 0) Display();
        else ChangeSpeed(rate);
    }

    void TogglePause()
    {
        if (!status.Extinct) ChangeSpeed(status.Speed == 0 ? requested : 0);
    }

    void ChangeSpeed(int rate)
    {
        Run(null, async () => {
            Accept(await Call("Pace", "", rate));
            await ReadFrame();
        });
    }

    void ResetDisplay()
    {
        ResetFamily();
        ResetMind();
        inspectingLume = false;
        frame.Selected = 0;
        missingLume = 0;
        ((ScrollViewer)Element("Observations")).ScrollToHome();
        requested = StartSpeed;
        lastEvents = null;
        AllTime();
        retryIntro = false;
        manualSave = DateTime.MinValue;
        draws["Chart"].Mode = 0;
        draws["Chart"].Inspect(null);
        speedClock.Reset();
    }

    async Task ReadFrame()
    {
        Reply view = await Call("Frame", "", Recent ? 1 : 0);
        Accept(view);
        int following = view.Focus;
        int previous = FamilySelection;
        frame.Selected = following;
        frame.Read(view);
        draws["Chart"].CheckRange(RangeMinutes[rangeIndex]);
        missingLume = frame.Selected == 0 ? following : 0;
        if (following == 0)
        {
            // Explore can clear focus on death or when following a frond.
            // Retain a dead subject's readings, but never invent a Lume #0.
            if (previous > 0 && previous <= frame.Value(Metric.Lives) && frame.IndexOf(previous) < 0)
                missingLume = previous;
            else
            {
                if (mindOpen) ResetMind();
                inspectingLume = false;
            }
        }
        if (familyId != 0 && familyTick < view.Tick) await ReadFamily();
        Display();
    }

    string announcedSession;

    // A tray poll can report the loss before the dashboard has the final
    // counts. Wait for that frame and never replace a confirmation or error.
    void AnnounceExtinction()
    {
        if (!status.Extinct || !Active || announcedSession == status.Session || busy || finished ||
            page != "Live" || overlay != null || !window.IsVisible || window.WindowState == WindowState.Minimized ||
            frame.Tick != status.Tick || frame.Value(Metric.Living) != 0) return;
        announcedSession = status.Session;
        T("LastTide").Text = status.Name + "   ·   " + Frame.Time(frame.Tick) + " of world time\n" +
            "Deepest generation " + frame.Value(Metric.Depth) + "   ·   " + frame.Value(Metric.Deaths).ToString("N0") + " lives";
        Overlay("Extinction");
    }

    void Mark(string name, bool selected)
    {
        B(name).Background = selected ? Highlight : Normal;
        B(name).Foreground = selected ? Surface.Mint : Surface.White;
        B(name).BorderBrush = selected ? Surface.Mint : Surface.GridLine;
        AutomationProperties.SetItemStatus(B(name), selected ? "Selected" : "");
    }

    void MeasurePace()
    {
        if (!speedClock.IsRunning || measuredSpeed != status.Speed)
        {
            T("Rate").Text = "";
            measuredSpeed = status.Speed;
        }
        else if (speedClock.Elapsed.TotalSeconds < 1 || status.Speed == 0) return;
        else
        {
            double rate = (frame.Tick - lastTick) / (16 * speedClock.Elapsed.TotalSeconds);
            T("Rate").Text = rate.ToString(rate < 10 ? "0.0" : "0") + "× actual";
        }
        lastTick = frame.Tick;
        speedClock.Restart();
    }

    void Display()
    {
        if (!mindOpen && familyId == 0)
            foreach (var surface in draws.Values)
                if (!inspectingLume || surface != draws["Chart"]) surface.InvalidateVisual();
        if (Array.IndexOf(Rates, status.Speed) >= 0) requested = status.Speed;
        foreach (var name in Speeds) Mark(name, Rates[Array.IndexOf(Speeds, name)] == requested);
        foreach (var name in Charts) Mark(name, !inspectingLume && Array.IndexOf(Charts, name) == draws["Chart"].Mode);
        AutomationProperties.SetHelpText(Element("Chart"), ChartHelp.ForMode(draws["Chart"].Mode));

        bool running = status.Speed != 0;
        T("WorldName").ToolTip = T("WorldName").Text = status.Name;
        Element("Pacing").IsEnabled = !status.Extinct;
        string speed = requested == -1 ? "Max" : requested + "×";
        B("Pause").Content = running ? "Ⅱ   Pause" : status.Extinct ? "Ended" : "▶  Run " + speed;
        AutomationProperties.SetName(B("Pause"), running ? "Pause" : status.Extinct ? "Ended" : "Run at " + speed);
        T("Activity").Text = status.Extinct ? "Extinct" : running ? "Running" : "Paused";
        T("Activity").Foreground = running && !status.Extinct ? Surface.Mint : Surface.Gold;
        ((Border)Element("Lamp")).Background = running && !status.Extinct ? RunningLamp : PausedLamp;
        T("Time").Text = Frame.Time(frame.Tick);
        T("Era").Text = "Era " + frame.Value(Metric.Era);
        MeasurePace();

        int selected = frame.SelectedIndex();
        UpdateMind();
        ShowInspector(selected);
        T("SeaTitle").Text = selected < 0 ? "Your World" : "Following #" + frame.Selected;
        T("SeaTitle").Foreground = selected < 0 ? Surface.White : Surface.Gold;
        Show("Clear", selected >= 0 || missingLume != 0);
        B("Explore").ToolTip = status.Extinct ? "Visit the empty shore (F11)" :
            selected < 0 ? "Explore the current world at 1× (F11)" :
            "Visit Lume #" + frame.Selected + " in 3D at 1× (F11)";
        UpdateMapLabel();
        string description = frame.Visible == 0 ? "No living Lumes" :
            "Select a Lume to inspect it   ·   Largest line #" + frame.Value(Metric.Root) +
            " (" + frame.Value(Metric.Family) + ")";
        if (missingLume != 0) description = "Lume #" + missingLume + " is no longer on the map.";
        if (selected >= 0)
            description = "Gen " + frame.Points[selected * 6 + 3] + "   ·   Line #" + frame.Points[selected * 6 + 4] +
                (frame.Points[selected * 6 + 5] > 0 ? "   ·   Holding a frond" : "") + "   ·   F11 to visit";
        T("MapInfo").ToolTip = T("MapInfo").Text = description;
        AutomationProperties.SetItemStatus(Element("Map"), T("SeaTitle").Text + ". " + description);
        string summaryStats = String.Format(
            "Population {0}, deepest generation {1}, founding lines {2}, births {3}, deaths {4}, lessons {5}",
            frame.Values[1], frame.Values[3], frame.Values[2], frame.Values[5], frame.Values[6], frame.Values[7]);
        AutomationProperties.SetName(Element("Stats"), summaryStats);
        AutomationProperties.SetName(draws["Stats"], summaryStats);
        string cadence = familyId != 0 ? "Family dates use world time" :
            mindOpen ? "Decisions every 6 ticks   ·   16 ticks per world second" :
            "Chart interval " + (Recent ? 4 : frame.Values[Metric.Spacing] / 16) + " world seconds";
        string summary = "Autosaves every 5 real minutes   ·   " + cadence;
        if ((DateTime.UtcNow - manualSave).TotalSeconds < 6) summary = "World saved.";
        if (status.Extinct) summary = "The last Lume has died. This run has ended.";
        T("Status").ToolTip = T("Status").Text = summary;
        T("LastSave").Text = status.SavedTick < 0 ? "No save yet" :
            "Last save at " + Frame.Time(status.SavedTick) + " world time";
        T("Disk").Text = (status.DiskBytes / 1048576.0).ToString("0.00") + " MiB";
        Notes();
        AnnounceExtinction();
    }

    void ShowInspector(int selected)
    {
        Show("Lume", selected >= 0 || missingLume != 0);
        Mark("Lume", inspectingLume);
        Show("History", !inspectingLume);
        Show("Ranges", !inspectingLume);
        Show("Inspector", inspectingLume);
        if (!inspectingLume) return;

        // A Lume can disappear between a pointer press and the next engine frame.
        // Never reuse another occupant's data, even when the slot stays full.
        Show("Mind", selected >= 0);
        Show("Family", FamilySelection > 0 && FamilySelection <= frame.Value(Metric.Lives));
        Show("LumeFacts", selected >= 0);
        if (selected < 0)
        {
            T("Subject").Text = "Lume #" + missingLume;
            T("Motion").Text = "";
            T("FollowHint").Text = "This Lume is no longer on the map. Select another Lume or clear the selection.";
            return;
        }
        int offset = selected * 6;
        int root = (int)frame.Points[offset + 4];
        int members = 0;
        for (int i = 0; i < frame.Visible; ++i)
            if (frame.Points[i * 6 + 4] == root) ++members;
        T("Subject").Text = "Lume #" + frame.Selected;
        T("Motion").Text = frame.Value(Metric.Walking) == 1 ? "Walking" : "Swimming";
        T("Age").Text = Frame.Time(frame.Value(Metric.AgeTicks));
        T("Energy").Text = frame.Values[Metric.Energy].ToString("0.0");
        T("Carrying").Text = frame.Points[offset + 5] > 0 ? "Frond" : "Nothing";
        T("Generation").Text = frame.Points[offset + 3].ToString("N0");
        T("Founder").Text = "#" + root;
        T("Relatives").Text = members.ToString("N0");
        T("FollowHint").Text = "Use the arrow keys on the map to switch Lumes. Press F11 to visit in 3D.";
    }

    static readonly Brush RunningLamp = Surface.Paint("#20463E"), PausedLamp = Surface.Paint("#423424");

    void UpdateMapLabel()
    {
        T("MapLabel").Text = (!inspectingLume && Element("Latest").Visibility == Visibility.Visible ? "Present   ·   " : "") +
            (frame.Visible < frame.Value(Metric.Living) ? frame.Visible + " shown   ·   " : "") +
            frame.Value(Metric.Ashore) + " on land";
    }

    void InspectNote(int tick, int kind, string title)
    {
        Run(null, async () => {
            if (Recent && tick < draws["Chart"].FirstTick)
            {
                AllTime();
                await ReadFrame();
            }
            var chart = draws["Chart"];
            inspectingLume = false;
            chart.Mode = kind == 3 ? 3 : kind >= 4 ? 2 : 0;
            Display();
            chart.Inspect(tick);
            T("NoteContext").ToolTip = T("NoteContext").Text =
                Frame.Time(tick) + "   ·   " + title + "   ·   Nearest sample below";
            Show("NoteContext", true);
            chart.Focus();
            Element("Trends").BringIntoView();
        });
    }

    void Notes()
    {
        if (lastEvents != null && lastEvents.SequenceEqual(frame.Events)) return;
        lastEvents = (int[])frame.Events.Clone();
        string[] names = { "", "First founders arrived", "Generation {0} reached", "First landing",
            "First frond picked up", "First frond moved", "First fronds joined",
            "First useful move", "First shared cover", "First repair recorded", "First shared site" };
        var notes = (StackPanel)Element("Notes");
        notes.Children.Clear();
        int count = frame.Value(Metric.Events);
        foreach (int i in Enumerable.Range(0, count).OrderByDescending(k => frame.Events[k * 3]))
        {
            int kind = frame.Events[3 * i + 1], value = frame.Events[3 * i + 2];
            if (kind <= 0 || kind >= names.Length) continue;
            int tick = frame.Events[3 * i];
            string title = String.Format(names[kind], value);
            var row = new DockPanel();
            row.Children.Add(new TextBlock { Text = Frame.Time(tick), MinWidth = 67,
                Margin = new Thickness(0, 0, 10, 0), Foreground = Surface.Muted, FontSize = 12 });
            row.Children.Add(new TextBlock { Text = title,
                Foreground = kind == 2 ? Surface.White : Surface.Gold,
                TextWrapping = TextWrapping.Wrap, FontSize = 13 });
            var link = new Button { Content = row, Style = (Style)window.FindResource("Milestone"),
                ToolTip = "Inspect the nearest chart sample. The map stays at the present." };
            AutomationProperties.SetName(link, Frame.Time(tick) + " " + title + ". Inspect nearest chart sample");
            link.Click += delegate { InspectNote(tick, kind, title); };
            notes.Children.Add(link);
        }
    }
}
