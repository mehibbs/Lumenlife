using System;
using System.ComponentModel;
using System.Diagnostics;
using System.IO;
using System.Collections;
using System.Reflection;
using System.Threading;
using System.Windows;
using System.Windows.Automation;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Threading;

// Drive the packaged WPF controls against the real host. Render offscreen,
// without switching focus or synthesising global keyboard/mouse events.
internal static partial class DesktopProof
{
    const BindingFlags Instance = BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.Instance;
    static Window window;
    static object dashboard, client;
    static string output;

    static object Get(object target, string name)
    {
        return target.GetType().GetField(name, Instance).GetValue(target);
    }

    static void Require(bool ok, string reason)
    {
        if (!ok) throw new InvalidDataException(reason);
    }

    static void Dispatch()
    {
        var frame = new DispatcherFrame();
        window.Dispatcher.BeginInvoke(DispatcherPriority.Background, new Action(() => frame.Continue = false));
        Dispatcher.PushFrame(frame);
    }

    static void Complete()
    {
        var timer = Stopwatch.StartNew();
        while ((bool)Get(dashboard, "busy"))
        {
            Dispatch();
            if (timer.ElapsedMilliseconds > 30000) throw new TimeoutException("Desktop action");
            Thread.Sleep(10);
        }
        string overlay = (string)Get(dashboard, "overlay");
        Require(overlay != "Offline", ((TextBlock)window.FindName("Problem")).Text);
    }

    static void Click(string name)
    {
        Button button = (Button)window.FindName(name);
        Require(button.IsEnabled, "Disabled " + name);
        button.RaiseEvent(new RoutedEventArgs(Button.ClickEvent));
        Complete();
    }

    sealed class OffscreenSource : PresentationSource
    {
        public override Visual RootVisual { get; set; }
        public override bool IsDisposed { get { return false; } }
        protected override CompositionTarget GetCompositionTargetCore() { return null; }
    }

    static void KeyPress(UIElement target, Key key)
    {
        var args = new KeyEventArgs(Keyboard.PrimaryDevice, new OffscreenSource(), 0, key);
        args.RoutedEvent = Keyboard.KeyDownEvent;
        target.RaiseEvent(args);
        Require(args.Handled, "Unhandled shortcut " + key);
        Complete();
    }

    static void Capture(string page, string name, int width = 1120, int height = 700, Action beforeRender = null)
    {
        Require((string)Get(dashboard, "page") == page, "Expected " + page);
        var content = (FrameworkElement)window.Content;
        var size = new Size(width, height);
        // Viewport size changes queue layout work, especially at 125%.
        for (int pass = 0; pass < 4; ++pass)
        {
            Dispatch();
            content.Measure(size);
            content.Arrange(new Rect(size));
            content.UpdateLayout();
        }
        var viewport = (ScrollViewer)window.FindName("Viewport");
        Require(viewport.ScrollableWidth < 1, "Horizontal overflow in " + name);
        var contentArea = (FrameworkElement)window.FindName("ContentArea");
        var edge = contentArea.TranslatePoint(new Point(contentArea.ActualWidth, 0), viewport);
        Require(edge.X <= viewport.ActualWidth + 1, "Content clipped in " + name);
        if (beforeRender != null)
        {
            beforeRender();
            content.UpdateLayout();
        }
        var bitmap = new RenderTargetBitmap(width, height, 96, 96, PixelFormats.Pbgra32);
        bitmap.Render(content);
        var encoder = new PngBitmapEncoder();
        encoder.Frames.Add(BitmapFrame.Create(bitmap));
        using (var stream = File.Create(Path.Combine(output, name + ".png"))) encoder.Save(stream);
    }

    static Rect ButtonBounds(string name)
    {
        var button = (Button)window.FindName(name);
        var root = (FrameworkElement)window.Content;
        return button.TransformToAncestor(root).TransformBounds(new Rect(button.RenderSize));
    }

    static void CheckBusyCancel()
    {
        Type type = dashboard.GetType();
        var overlay = type.GetMethod("Overlay", Instance);
        var button = (Button)window.FindName("CancelVisit");
        type.GetField("busy", Instance).SetValue(dashboard, true);
        type.GetField("visiting", Instance).SetValue(dashboard, true);
        try
        {
            overlay.Invoke(dashboard, new object[] { "Waiting" });
            button.Visibility = Visibility.Visible;
            Require(button.IsEnabled, "Visit recovery button disabled while launching");
            button.RaiseEvent(new RoutedEventArgs(Button.ClickEvent));
            Require((bool)Get(dashboard, "cancelVisit"), "Busy launch ignored the recovery click");
            Console.WriteLine("PASS Return to Simulate during a busy launch");
        }
        finally
        {
            button.Visibility = Visibility.Collapsed;
            foreach (string flag in new[] { "busy", "visiting", "cancelVisit" })
                type.GetField(flag, Instance).SetValue(dashboard, false);
            overlay.Invoke(dashboard, new object[] { null });
        }
    }

    static void InspectRunning()
    {
        Click("Movement");
        Capture("Live", "Movement");
        var frame = Get(dashboard, "frame");
        var map = ((IDictionary)Get(dashboard, "draws"))["Map"];
        int id = (int)((double[])Get(frame, "Points"))[2];
        object point = map.GetType().GetMethod("Location", Instance).Invoke(map, new object[] { 0 });
        dashboard.GetType().GetMethod("SelectAt", Instance).Invoke(dashboard, new[] { point });
        Complete();
        object state = Get(dashboard, "status");
        long start = (long)Get(state, "Tick");
        Require((int)Get(state, "Speed") == 1 && (int)Get(state, "Focus") == id &&
            ((TextBlock)window.FindName("Subject")).Text == "Lume #" + id &&
            ((FrameworkElement)window.FindName("Inspector")).Visibility == Visibility.Visible,
            "Map hit must open the live Lume without pausing");
        Thread.Sleep(300);
        Click("P10");
        state = Get(dashboard, "status");
        Require((long)Get(state, "Tick") > start && (int)Get(state, "Speed") == 10 &&
            (int)Get(state, "Focus") == id, "World stopped while watching the Lume");
        double[] values = (double[])Get(frame, "Values");
        Require(values[37] > 0 && values[38] > 0 &&
            ((TextBlock)window.FindName("Energy")).Text == values[38].ToString("0.0") &&
            ((TextBlock)window.FindName("Motion")).Text == (values[39] == 1 ? "Walking" : "Swimming"),
            "Inspector differs from the live observation");
        KeyPress((UIElement)window.FindName("Map"), Key.Right);
        state = Get(dashboard, "status");
        Require((int)Get(state, "Speed") == 10 && (int)Get(state, "Focus") != id,
            "Keyboard selection changed speed or kept the old subject");
        Capture("Live", "Running", 1180, 804);
        Click("Work");
        Require(((FrameworkElement)window.FindName("History")).Visibility == Visibility.Visible &&
            ((Button)window.FindName("Work")).ToolTip.ToString().Contains("fronds"), "Building explanation missing");
        Click("Lume");
        Click("Clear");
        Require((int)Get(Get(dashboard, "status"), "Speed") == 10 &&
            ((Button)window.FindName("Lume")).Visibility == Visibility.Collapsed &&
            (int)Get(((IDictionary)Get(dashboard, "draws"))["Chart"], "Mode") == 2, "Clear lost the chart or speed");
        Console.WriteLine("PASS live pointer hit test, keyboard selection, Lume inspector, Building and clear at speed");
    }

    static void InspectHistory(long firstTick)
    {
        object chart = ((IDictionary)Get(dashboard, "draws"))["Chart"];
        var surface = chart.GetType();
        surface.GetMethod("Inspect", Instance).Invoke(chart, new object[] { firstTick });
        long pinned = (long)Get(chart, "inspectedTick");
        Require(pinned == firstTick, "Live reading did not match its tick");
        Click("Pause");
        Thread.Sleep(420);
        Click("Pause");
        Capture("Live", "Held");
        Require((long)Get(chart, "inspectedTick") == pinned &&
            (double)surface.GetMethod("Reading", Instance).Invoke(chart, new object[] { 0 }) == firstTick,
            "Held sample changed as the world advanced");
        Click("Movement");
        Capture("Live", "HeldMovement");
        double[] held = (double[])Get(chart, "held");
        string readout = AutomationProperties.GetItemStatus((UIElement)chart);
        Require(readout.Contains("Walking " + held[15].ToString("N0")) &&
            readout.Contains("Swimming " + (held[1] - held[15]).ToString("N0")),
            "Movement totals do not match the held sample");
        KeyPress((UIElement)window.FindName("Map"), Key.Right);
        Click("Movement");
        Require((long)Get(chart, "inspectedTick") == pinned, "Inspecting a Lume lost the held chart");
        Click("Clear");
        Click("Latest");
        KeyPress((UIElement)chart, Key.Home);
        Require((long)Get(chart, "inspectedTick") == 0, "Home did not find the first sample");
        KeyPress((UIElement)chart, Key.Right);
        Require((long)Get(chart, "inspectedTick") > 0, "Right did not move the cursor");
        KeyPress((UIElement)chart, Key.End);
        Require(Get(chart, "inspectedTick") == null, "End did not return to live readings");
        var range = (ComboBox)window.FindName("Ranges");
        KeyPress(range, Key.Down);
        Require(range.SelectedIndex == 1, "Keyboard range choice failed");
        KeyPress(range, Key.Up);
        Require(range.SelectedIndex == 0, "Keyboard return to All time failed");
        var notes = (StackPanel)window.FindName("Notes");
        var note = (Button)notes.Children[0];
        note.RaiseEvent(new RoutedEventArgs(Button.ClickEvent));
        Complete();
        Capture("Live", "Note");
        Require(((TextBlock)window.FindName("NoteContext")).Visibility == Visibility.Visible,
            "Missing note context");
        Click("Latest");
        Require(((TextBlock)window.FindName("NoteContext")).Visibility == Visibility.Collapsed,
            "Old note visible after Latest");
        var frame = Get(dashboard, "frame");
        int subject = (int)((double[])Get(frame, "Points"))[2];
        KeyPress((UIElement)window.FindName("Map"), Key.Right);
        Require(subject > 0 && (int)Get(Get(dashboard, "status"), "Focus") == subject,
            "The engine lost the map selection");
        Require((int)Get(Get(dashboard, "status"), "Speed") == 0, "Selection resumed a paused world");
        Capture("Live", "Selected", 1280, 720);
        dashboard.GetType().GetMethod("Select", Instance).Invoke(dashboard, new object[] { Int32.MaxValue });
        Complete();
        Require(((FrameworkElement)window.FindName("LumeFacts")).Visibility == Visibility.Collapsed &&
            ((TextBlock)window.FindName("FollowHint")).Text.Contains("no longer"), "Stale subject still shown");
        Click("Clear");
        Require((int)Get(frame, "Selected") == 0, "Selection did not clear");
        Click("GameSettings");
        ((CheckBox)window.FindName("Zoom")).IsChecked = true;
        Click("Apply");
        Capture("Live", "ZoomMap", 980, 670);
        CheckStackedSelection("ZoomLume", 980, 670);
        Click("Movement");
        Capture("Live", "Zoom", 980, 670);
        Capture("Live", "Narrow", 640, 460);
        CheckStackedSelection("NarrowLume", 640, 460);
        Click("Clear");
        Click("GameSettings");
        Require(((CheckBox)window.FindName("Zoom")).IsChecked == true, "Larger text setting lost");
        ((CheckBox)window.FindName("Zoom")).IsChecked = false;
        Click("Apply");
    }

    static void CheckStackedSelection(string name, int width, int height)
    {
        KeyPress((UIElement)window.FindName("Map"), Key.Right);
        Capture("Live", name, width, height);
        var facts = (FrameworkElement)window.FindName("LumeFacts");
        var viewport = (FrameworkElement)window.FindName("Viewport");
        double top = facts.TranslatePoint(new Point(), viewport).Y;
        double bottom = facts.TranslatePoint(new Point(0, facts.ActualHeight), viewport).Y;
        Require(top >= 0 && bottom <= height && bottom > top, "Lume facts out of view in " + name);
    }

    static void CheckChartRanges(UIElement chart)
    {
        var range = (ComboBox)window.FindName("Ranges");
        Require(range.Items.Count == 5 && range.SelectedIndex == 0 &&
            AutomationProperties.GetHelpText(range).Contains("smooth"), "Missing range choices or help");
        foreach (var tab in new[] { "People", "Traits", "Work", "Movement", "TraitSummary" })
            Require(AutomationProperties.GetHelpText((UIElement)window.FindName(tab)).Length > 60, tab + " help missing");
        int[] minutes = { 0, 1, 5, 10, 15 };
        for (int i = 1; i < minutes.Length; ++i)
        {
            range.SelectedIndex = i;
            Complete();
            Capture("Live", "Recent" + minutes[i]);
            Require(Get(chart, "inspectedTick") == null && (int)Get(chart, "smoothingRadius") == 0,
                "Recent samples should be raw and start live");
            KeyPress(chart, Key.Home);
            long oldest = Math.Max(0, 9600 - minutes[i] * 960);
            Require((long)Get(chart, "inspectedTick") == oldest, "Wrong range for " + range.SelectedItem);
            KeyPress(chart, Key.Left);
            Require((long)Get(chart, "inspectedTick") == oldest, "Left escaped the selected window");
        }
        range.SelectedIndex = 1;
        Complete();
        var notes = (StackPanel)window.FindName("Notes");
        ((Button)notes.Children[notes.Children.Count - 1]).RaiseEvent(new RoutedEventArgs(Button.ClickEvent));
        Complete();
        Require(range.SelectedIndex == 0 && (long)Get(chart, "inspectedTick") == 0, "Old note missed All time");
        Click("Latest");
        Click("Traits");
        Capture("Live", "TraitsTrend");
        var genes = (FrameworkElement)((IDictionary)Get(dashboard, "draws"))["Genes"];
        var updateTip = chart.GetType().GetMethod("UpdateChartTip", Instance);
        var chartTip = (ToolTip)((FrameworkElement)chart).ToolTip;
        var geneTip = (ToolTip)genes.ToolTip;
        Require(chartTip.Style != null && geneTip.Style != null, "Chart tips lost wrapping and contrast");
        string[] names = { "Fang", "Armour", "Veil", "Burst", "Scavenging" };
        for (int i = 0; i < names.Length; ++i)
        {
            double t = (i + .5) / names.Length;
            double y = (double)Get(chart, "top") * (1 - t) + (double)Get(chart, "bottom") * t;
            updateTip.Invoke(chart, new object[] { y });
            updateTip.Invoke(genes, new object[] { genes.ActualHeight * t });
            string help = (string)chartTip.Content;
            Require(help.Contains(names[i]) && help == (string)geneTip.Content,
                names[i] + " row help missing or mismatched");
        }
        CheckTrend(chart);
        Console.WriteLine("PASS smooth trends, raw peaks, trait gaps and help, ranges, keyboard and older notes");
    }

    static void CheckTrend(UIElement chart)
    {
        // Use a detached observation with one isolated spike, then a gap.
        Type frameType = Get(chart, "frame").GetType();
        object frame = Activator.CreateInstance(frameType, true);
        frameType.GetField("Count", Instance).SetValue(frame, 7);
        frameType.GetProperty("Tick", Instance).SetValue(frame, 384L, null);
        var series = (double[])Get(frame, "Series");
        for (int i = 0; i < 7; ++i)
        {
            series[24*i] = i * 64;
            series[24*i + 1] = 10;
            series[24*i + 16] = i == 3 ? 100 : 20;
        }
        Type type = chart.GetType();
        var graph = (UIElement)Activator.CreateInstance(type, Instance, null, new object[] { frame, "Chart" }, null);
        type.GetField("Mode", Instance).SetValue(graph, 1);
        graph.Measure(new Size(500, 250));
        graph.Arrange(new Rect(0, 0, 500, 250));
        var trend = type.GetMethod("Trend", Instance);
        object[] atPeak = { 3, 16 };
        double smoothed = (double)trend.Invoke(graph, atPeak);
        Require(smoothed > 20 && smoothed < 100, "All time did not smooth the spike");
        type.GetMethod("Inspect", Instance).Invoke(graph, new object[] { 192L });
        Require(((double[])Get(graph, "held"))[16] == 100, "Lost raw peak");
        series[2*24 + 1] = 0;
        series[4*24 + 4] = 2;
        Require((double)trend.Invoke(graph, atPeak) == 100, "Smoothed across a gap or era boundary");
    }

    static void CheckMovement()
    {
        var call = client.GetType().GetMethod("Call", Instance);
        call.Invoke(client, new object[] { "New", "91638", 0 });
        call.Invoke(client, new object[] { "Step", "", 9600 });
        dashboard.GetType().GetMethod("Connect", Instance).Invoke(dashboard, null);
        Complete();
        Click("Movement");
        Capture("Live", "Landfall", 1280, 800);
        var chart = (UIElement)((IDictionary)Get(dashboard, "draws"))["Chart"];
        string counts = AutomationProperties.GetItemStatus(chart);
        Require(counts.Contains("Walking 50") && counts.Contains("Swimming 12"), "Wild 91638 movement at 9600");
        KeyPress(chart, Key.Home);
        CheckChartRanges(chart);
        Click("Work");
        Capture("Live", "Building", 1280, 800);
        KeyPress((UIElement)window.FindName("Map"), Key.Right);
        Capture("Live", "Adult", 1280, 800);
        CheckFamily();
        Click("Menu");
        Require((int)Get(dashboard, "familyId") == 0 && Get(dashboard, "family") == null, "Family survived a change of world");
        Console.WriteLine("PASS Wild 91638 at tick 9600, 50 walking and 12 swimming");
    }

    static void CheckFamily()
    {
        Invoke("Select", 141);
        Complete();
        Click("Family");
        Capture("Live", "Family", 1280, 800);
        var parent = (Button)((Panel)window.FindName("FamilyParents")).Children[0];
        int parentId = (int)parent.Tag;
        Require(parentId > 0 && parentId < 141 && (int)Get(dashboard, "familyId") == 141, "Missing parent");
        parent.RaiseEvent(new RoutedEventArgs(Button.ClickEvent));
        Complete();
        Capture("Live", "FamilyParent", 1120, 700);
        Require((int)Get(dashboard, "familyId") == parentId && (int)Get(EngineCall("Status"), "Focus") == 141,
            "Browsing a parent changed the live map");
        bool found = false;
        foreach (Button child in ((Panel)window.FindName("FamilyChildren")).Children)
            if ((int)child.Tag == 141) found = true;
        Require(found, "Missing reciprocal child");
        Capture("Live", "FamilyNarrow", 640, 640);
        Require(((Button)window.FindName("FamilyMorePeers")).Visibility == Visibility.Visible,
            "Missing sibling navigation at narrow width");
        Click("FamilyMorePeers");
        var peers = (Panel)window.FindName("FamilyPeers");
        var sibling = (Button)peers.Children[0];
        Require((int)sibling.Tag == 84 && sibling.Visibility == Visibility.Visible, "Wrong second sibling page");
        sibling.RaiseEvent(new RoutedEventArgs(Button.ClickEvent));
        Complete();
        Require((int)Get(dashboard, "familyId") == 84, "Sibling click lost identity");
        Click("FamilyPrevious");
        Click("FamilyFounder");
        Capture("Live", "FamilyFounder", 640, 460);
        Require(((UIElement)window.FindName("FamilyOrigin")).Visibility == Visibility.Visible &&
            ((UIElement)window.FindName("FamilyFollow")).Visibility == Visibility.Collapsed,
            "Offered to follow a dead founder");
        Click("FamilyPrevious");
        Require((int)Get(dashboard, "familyId") == parentId, "Lost previous branch");
        Click("FamilyFollow");
        Require((int)Get(dashboard, "familyId") == 0 && (int)Get(EngineCall("Status"), "Focus") == parentId &&
            (long)Get(EngineCall("Status"), "Tick") == 9600, "Follow changed world time or map identity");
        foreach (Key key in new[] { Key.F5, Key.Escape, Key.F5 })
        {
            var args = new KeyEventArgs(Keyboard.PrimaryDevice, new OffscreenSource(), 0, key);
            args.RoutedEvent = Keyboard.PreviewKeyDownEvent;
            window.RaiseEvent(args);
            Complete();
            Require(args.Handled && (int)Get(dashboard, "familyId") == (key == Key.Escape ? 0 : parentId),
                "Family shortcut " + key);
        }
        EngineCall("Step", "", 6);
        ReadNewFrame();
        Require((long)Get(dashboard, "familyTick") == 9606, "Open branch did not refresh with the live frame");
        Console.WriteLine("PASS family parent, child, sibling paging, founder, previous, follow, F5, Esc and live update");
    }

    static void Run(string profile)
    {
        var assembly = Assembly.LoadFrom(Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "Lumenlife.exe"));
        client = Activator.CreateInstance(assembly.GetType("EngineClient"), Instance, null, new object[] { profile }, null);
        Type type = assembly.GetType("Dashboard");
        dashboard = Activator.CreateInstance(type, Instance, null, new object[] { client, profile }, null);
        window = (Window)Get(dashboard, "window");
        type.GetMethod("Connect", Instance).Invoke(dashboard, null);
        Complete();
        Capture("Home", "Menu");
        Capture("Home", "SmallMenu", 640, 460);
        Click("HomeSettings");
        Capture("Settings", "Settings");
        Require(((RadioButton)window.FindName("Fullscreen")).IsChecked == true, "Default display");
        foreach (bool intro in new[] { false, true })
        {
            string args = ((ProcessStartInfo)Invoke("LaunchInfo", intro)).Arguments;
            Require(args.Contains("-fullscreen") && !args.Contains("-windowed") && !args.Contains("-ResX") &&
                args.Contains("-LumeIntro") == intro, "Expected full-screen Explore launch");
        }
        ((RadioButton)window.FindName("Medium")).IsChecked = true;
        ((CheckBox)window.FindName("Awake")).IsChecked = false;
        Click("Apply");
        Invoke("ReadSettings");
        Require(((ProcessStartInfo)Invoke("LaunchInfo", false)).Arguments.Contains("-windowed -ResX=1280 -ResY=720"),
            "Windowed preference lost");
        Click("HomeSettings");
        ((RadioButton)window.FindName("Fullscreen")).IsChecked = true;
        Click("Apply");
        Click("Load");
        Capture("Browser", "Empty");
        Click("Back");
        Click("Quick");
        string version = FileVersionInfo.GetVersionInfo(assembly.Location).ProductVersion;
        Require(window.Title.Contains(version) && window.Title.Contains("Simulate") &&
            window.Title.Contains((string)Get(Get(dashboard, "status"), "Name")) &&
            !((TextBlock)window.FindName("Status")).Text.Contains("Wild"), "Simulate version or footer");
        Require((int)Get(Get(dashboard, "status"), "Speed") == 1 &&
            ((TextBlock)window.FindName("SeaTitle")).Text == "Your World", "Quick Start or map heading");
        InspectRunning();
        Thread.Sleep(650);
        Click("Pause");
        var state = Get(dashboard, "status");
        string id = (string)Get(state, "Id");
        long tick = (long)Get(state, "Tick");
        Require(tick > 0 && (int)Get(state, "Speed") == 0, "Pause");
        CheckBusyCancel();
        foreach (var chart in new[] { "People", "Traits", "Work" })
        {
            Click(chart);
            Capture("Live", chart);
        }
        InspectHistory(tick);
        tick = (long)Get(Get(dashboard, "status"), "Tick");
        Click("Save");
        Click("Menu");
        Click("Load");
        Capture("Browser", "Load");
        ListBox worlds = (ListBox)window.FindName("Worlds");
        Require(worlds.Items.Count == 1, "Saved world count");
        worlds.SelectedIndex = 0;
        Click("Open");
        state = Get(dashboard, "status");
        Require((long)Get(state, "Tick") == tick && (string)Get(state, "Id") == id &&
            (int)Get(state, "Speed") == 0, "Load World must return paused");
        var cancel = new CancelEventArgs();
        type.GetMethod("Closing", Instance).Invoke(dashboard, new object[] { window, cancel });
        Require((int)Get(dashboard, "requested") == 1, "Loaded world did not default to 1×");
        Require(cancel.Cancel && (string)Get(dashboard, "overlay") == "ClosingChoice", "Close prompt");
        Capture("Live", "Close");
        Rect discard = ButtonBounds("DiscardExit");
        Click("DiscardExit");
        Capture("Live", "Discard");
        Require(!discard.IntersectsWith(ButtonBounds("ConfirmAction")), "Discard double-click risk");
        Click("CancelAction");
        Require(!(bool)Get(dashboard, "finished") && (string)Get(dashboard, "overlay") == null,
            "Cancelling discard did not return to Simulate");
        Click("Menu");
        CheckMovement();
        Click("HomeSettings");
        ((CheckBox)window.FindName("Zoom")).IsChecked = true;
        ((RadioButton)window.FindName("Quit")).IsChecked = true;
        Click("Apply");
        Click("Load");
        worlds.SelectedIndex = 1;
        Capture("Browser", "TwoWorlds", 650, 480);
        Rect delete = ButtonBounds("DeleteWorld");
        Click("DeleteWorld");
        Require(((TextBlock)window.FindName("ConfirmTitle")).Text.Contains((string)Get(state, "Name")),
            "Confirmation did not identify the selected world");
        Capture("Browser", "Delete", 650, 480);
        Require(!delete.IntersectsWith(ButtonBounds("ConfirmAction")), "Delete double-click risk");
        Click("CancelAction");
        Require(worlds.Items.Count == 2 && worlds.SelectedIndex == 1, "Cancelled delete lost selection");
        Click("DeleteWorld");
        Click("ConfirmAction");
        Require(worlds.Items.Count == 1 && (string)Get(((ListBoxItem)worlds.Items[0]).Tag, "Id") != id,
            "Wrong world deleted");
        Click("DeleteWorld");
        Click("ConfirmAction");
        Require(worlds.Items.Count == 0 && ((Button)window.FindName("DeleteWorld")).Visibility == Visibility.Collapsed,
            "Deleting final world did not restore the empty list");
        Click("EmptyQuick");
        Thread.Sleep(400);
        Click("Pause");
        string fresh = (string)Get(Get(dashboard, "status"), "Id");
        string save = Path.Combine(profile, "Worlds", fresh, "Present.sea");
        Click("Help");
        Require((string)Get(dashboard, "overlay") == "Guide" &&
            ((FrameworkElement)window.FindName("GuideTopics")).Visibility == Visibility.Collapsed, "Simulation guide");
        Capture("Live", "Help", 1120, 700);
        Click("GuideMind");
        Click("CloseGuide");
        Click("GameSettings");
        Click("ExitOptions");
        ((CheckBox)window.FindName("Remember")).IsChecked = true;
        Click("Background");
        Require(((RadioButton)window.FindName("Tray")).IsChecked == true, "Stale close preference on restore");
        ((RadioButton)window.FindName("Quit")).IsChecked = true;
        Click("Apply");
        Click("GameSettings");
        Click("ExitOptions");
        Capture("Settings", "CloseLarge", 650, 480);
        discard = ButtonBounds("DiscardExit");
        ((CheckBox)window.FindName("Remember")).IsChecked = true;
        Click("DiscardExit");
        Capture("Settings", "DiscardLarge", 650, 480);
        Require(!discard.IntersectsWith(ButtonBounds("ConfirmAction")), "Large discard double-click risk");
        Click("ConfirmAction");
        Require((bool)Get(dashboard, "finished") && File.Exists(save) && !File.Exists(save + ".previous") &&
            File.ReadAllText(Path.Combine(profile, "Desktop.settings")).Contains("Quit"), "Discard saved or changed settings");
        Console.WriteLine("PASS menu, settings, Quick Start, charts, held sample, field notes, focus, larger text, save/load");
        Console.WriteLine("PASS Simulate {0}, exit without saving, cancellation, separate confirmation targets and selected/final deletion", version);
    }

    [STAThread]
    static int Main(string[] args)
    {
        output = Path.GetDirectoryName(args[0]);
        Environment.SetEnvironmentVariable("LUMENLIFE_PROFILE", args[0]);
        Environment.SetEnvironmentVariable("LUMENLIFE_TEST", "1");
        var application = new Application { ShutdownMode = ShutdownMode.OnExplicitShutdown };
        SynchronizationContext.SetSynchronizationContext(new DispatcherSynchronizationContext());
        try
        {
            if (args[1] == "mind" || args[1] == "pace") RunMind(args[0], args[1] == "pace");
            else Run(args[0]);
            return 0;
        }
        catch (Exception error)
        {
            Console.Error.WriteLine(error);
            if (client != null)
            {
                try { client.GetType().GetMethod("Call", Instance).Invoke(client, new object[] { "Quit", "", 0 }); }
                catch (Exception cleanup) { Console.Error.WriteLine(cleanup.Message); }
            }
            return 1;
        }
        finally { application.Shutdown(); }
    }
}
