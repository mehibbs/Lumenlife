using System;
using System.Collections;
using System.Diagnostics;
using System.IO;
using System.Reflection;
using System.Threading;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Threading;

internal static partial class DesktopProof
{
    static object EngineCall(string command, string value = "", int number = 0)
    {
        return client.GetType().GetMethod("Call", Instance).Invoke(client, new object[] { command, value, number });
    }

    static object Invoke(string method, params object[] args)
    {
        return dashboard.GetType().GetMethod(method, Instance).Invoke(dashboard, args);
    }

    static void Pump(int milliseconds)
    {
        var watch = Stopwatch.StartNew();
        do { Dispatch(); Thread.Sleep(5); } while (watch.ElapsedMilliseconds < milliseconds);
    }

    static IList Decisions { get { return (IList)Get(dashboard, "records"); } }
    static object Sample(int index) { return Get(Decisions[index], "Sample"); }
    static ListBox Terms { get { return (ListBox)window.FindName("MindTerms"); } }

    static void WaitFor(Func<bool> check, string reason)
    {
        var watch = Stopwatch.StartNew();
        while (!check())
        {
            Pump(10);
            if (watch.ElapsedMilliseconds > 5000) throw new InvalidDataException(reason);
        }
    }

    static void ReadNewFrame()
    {
        var task = (System.Threading.Tasks.Task)Invoke("ReadFrame");
        WaitFor(() => task.IsCompleted, "Frame timeout");
        task.GetAwaiter().GetResult();
    }

    static void ConnectWorld(string seed, int tick)
    {
        EngineCall("New", seed);
        if (tick > 0) EngineCall("Step", "", tick);
        Invoke("Connect");
        Complete();
        KeyPress((UIElement)window.FindName("Map"), Key.Right);
    }

    static void CaptureMind(string name, int width = 1280, int height = 840)
    {
        window.Width = width;
        window.Height = height;
        Pump(75);
        Capture("Live", name, width, height);
    }

    static void CheckSleeping(string reason)
    {
        Pump(300);
        Require(!((DispatcherTimer)Get(dashboard, "mindTimer")).IsEnabled &&
            !(bool)Get(dashboard, "mindPending") && Get(Get(dashboard, "network"), "reading") == null, reason);
    }

    static void CheckHistoryLimit()
    {
        // This subject survives the whole interval in Wild 91638.
        Invoke("Select", 141);
        Complete();
        WaitFor(() => Decisions.Count == 1 && (int)Get(Sample(0),"Id") == 141, "Mature subject");
        int first = (int)Get(Sample(0),"Ordinal");
        for (int i = 1; i <= 66; ++i)
        {
            EngineCall("Step", "", 6);
            ReadNewFrame();
            WaitFor(() => (int)Get(Sample(0),"Ordinal") == first + i, "Paused decision step");
        }
        Require(Decisions.Count == 64 && (int)Get(Sample(63), "Ordinal") == first + 3,
            "History did not discard only the oldest observations");
        Require(((TextBlock)window.FindName("DecisionCount")).Text.Contains("64 recorded") &&
            ((TextBlock)window.FindName("RecordHint")).Text.Contains("scroll"), "History count or scrolling hint");
        var table = (ListBox)window.FindName("Records");
        // Make the adjacent offscreen row available in the cache. A generated
        // container alone doesn't imply that the player can see the reading.
        VirtualizingPanel.SetCacheLengthUnit(table, VirtualizationCacheLengthUnit.Item);
        VirtualizingPanel.SetCacheLength(table, new VirtualizationCacheLength(12));
        var range = (TextBlock)window.FindName("RecordRange");
        WaitFor(() => range.Text.StartsWith("Showing 1–") &&
            table.ItemContainerGenerator.ContainerFromIndex(6) != null, "Decision row cache did not fill");
        table.SelectedIndex = 5;
        Click("OlderDecision");
        WaitFor(() => range.Text.EndsWith("–7"), "Cached reading stayed below the viewport");
        table.SelectedIndex = 63;
        table.SelectedIndex = 0;
        table.SelectedIndex = 63;
        Require(!((Button)window.FindName("OlderDecision")).IsEnabled, "Older moved beyond the buffer");
        Click("MindTurn");
        WaitFor(() => range.Text.EndsWith("–64"), "Oldest reading did not scroll into view");
        CaptureMind("HistoryLimit");
        Require(((TextBlock)window.FindName("RecordRange")).Text.EndsWith("–64"), "Missing visible range at oldest reading");
        Click("LiveDecision");
        WaitFor(() => range.Text.StartsWith("Showing 1–"), "Latest did not scroll back");
        Require(Get(dashboard,"heldDecision") == null && (int)Get(Sample(0),"Ordinal") == first + 66,
            "Latest did not restore the newest decision");
        Click("MindAll");
        Console.WriteLine("PASS 67 consecutive decisions retained the newest 64, oldest hold and latest");
    }

    static void CheckMindHelp(string layout, int width, int height)
    {
        object graph = Get(dashboard, "network");
        var hover = graph.GetType().GetMethod("HoverAt", Instance);
        var points = (Point[])Get(graph, "points");
        long requests = (long)Get(dashboard, "mindRequests");
        Require(points.Length == 82, "Wrong network size");
        for (int id = 0; id < points.Length; ++id)
        {
            hover.Invoke(graph, new object[] { points[id] });
            string title = (string)Get(graph, "hintTitle");
            string body = (string)Get(graph, "hintBody");
            Require((int)Get(graph, "hover") == id && title.Length > 0 && body.Length > 32,
                "Missing help on network node " + id);
            if (id == 4)
            {
                Require(title.Contains("forecast") && body.Contains("future reward"), "Critic confused with preference");
            }
            if (id == 4 || id == 22 || id == 60 || (layout == "Enlarged" && id == 2))
            {
                string kind = id == 4 ? "Critic" : id == 22 ? "Sense" : id == 2 ? "Exchange" : "Hand";
                // Capture() arranges at the requested size. Send the hover after
                // that resize, using the node's actual final screen location.
                Capture("Live", layout + kind + "Help", width, height, () => {
                    hover.Invoke(graph, new object[] { points[id] });
                });
                Require((int)Get(graph, "hover") == id, "Tooltip disappeared during capture");
                var hint = (FrameworkElement)window.FindName("MindHint");
                var layer = (FrameworkElement)window.FindName("HintLayer");
                var bounds = hint.TransformToAncestor(layer).TransformBounds(new Rect(hint.RenderSize));
                Require(hint.IsVisible && bounds.Height > 30 && bounds.Width > 0 &&
                    new Rect(layer.RenderSize).Contains(bounds), "Clipped or empty tooltip " + kind);
            }
        }
        var regions = (IList)Get(graph, "helpRegions");
        Require(regions.Count >= 18, "Missing graph headings or sensory groups");
        foreach (var region in regions)
        {
            var bounds = (Rect)Get(region, "Bounds");
            Point middle = new Point(bounds.X + bounds.Width / 2, bounds.Y + bounds.Height / 2);
            hover.Invoke(graph, new object[] { middle });
            Require((string)Get(graph, "hintBody") == (string)Get(region, "Help"),
                "Unreachable caption " + Get(region, "Title") + " at " + middle);
        }
        hover.Invoke(graph, new object[] { new Point(-1, -1) });
        Require(Get(graph, "hintBody") == null, "Tooltip stayed visible after leaving graph");
        foreach (string key in new[] { "MindAll", "MindCells", "MindSense", "MindTurn", "MindThrust",
            "MindExchange", "MindLight", "MindValue", "MindPalm", "MindHandInputs", "MindCommands" })
        {
            var control = (FrameworkElement)window.FindName(key);
            Require(control.ToolTip != null && (string)control.ToolTip ==
                System.Windows.Automation.AutomationProperties.GetHelpText(control), "Missing help on " + key);
            if (control.ContextMenu != null)
                foreach (MenuItem item in control.ContextMenu.Items)
                    Require(item.ToolTip != null && item.ToolTip.ToString().Length > 32, "Missing menu help " + item.Header);
        }
        var columns = ((Panel)window.FindName("DecisionColumns")).Children;
        foreach (TextBlock column in columns)
            Require(column.ToolTip != null, "Missing decision column help " + column.Text);
        Require((long)Get(dashboard,"mindRequests") == requests, "Hover requested another decision");
        Console.WriteLine("PASS {0} help on all 82 nodes, {1} headings and groups, menus and decision columns", layout, regions.Count);
    }

    static void CheckMind()
    {
        ConnectWorld("709", 0);
        Click("Mind");
        Require((string)Get(dashboard, "overlay") == "Guide" &&
            ((FrameworkElement)window.FindName("GuideTopics")).IsVisible, "Missing first Mind introduction");
        CaptureMind("FirstMind");
        Click("GuideLight");
        CaptureMind("LightGuide");
        Click("GuideSenses");
        Require(((StackPanel)window.FindName("GuideText")).Children.Count == 67, "Incomplete 32 senses");
        Click("GuideMemory");
        Click("GuideActions");
        Click("GuideHand");
        Require(((StackPanel)window.FindName("GuideText")).Children.Count == 53, "Incomplete hand terms");
        Click("CloseGuide");
        Invoke("ReadSettings");
        Require((bool)Get(Get(dashboard, "preferences"), "SeenMind"), "Guide preference not saved");
        WaitFor(() => (long)Get(dashboard,"lastPicture") == 0, "Waiting for first decision");
        Require(Decisions.Count == 0, "Invented decision");
        Click("MindBack");
        EngineCall("Step", "", 204);
        ReadNewFrame();
        CaptureMind("Entry");
        Click("Mind");
        WaitFor(() => Decisions.Count == 1, "No paused decision");
        Require(((TextBlock)window.FindName("DecisionCount")).Text.Contains("1 recorded"), "Wrong initial count");
        CaptureMind("Network");
        CheckMindHelp("Normal", 1280, 840);
        Require(((TextBlock)window.FindName("Status")).Text.Contains("6 ticks"), "Incorrect Mind cadence");
        Require(((IList)Get(Get(dashboard,"network"),"wires")).Count == 696, "Incomplete network");
        long stoppedReads = (long)Get(dashboard,"mindRequests");
        Pump(280);
        Require(stoppedReads == (long)Get(dashboard,"mindRequests"), "Repeated paused observation");
        Require((int)Get(Sample(0), "Ordinal") == 34 && (int)Get(Sample(0), "Tick") == 202 &&
            (long)Get(Decisions[0], "Picture") == 204 && (long)Get(EngineCall("Status"), "Tick") == 204,
            "Wrong first subject or clock");
        Require(Math.Abs(((float[])Get(Sample(0), "Command"))[0] + .25849694) < .000001, "Turn fixture");
        Click("MindTurn");
        Require(Terms.Items.Count == 42, "Missing direct or memory contributions");
        float drive = 0;
        Click("SortTerms");
        foreach (var term in Terms.Items) drive += (float)Get(term, "Contribution");
        Require(drive == -.255119741f, "Turn sum differs from recorded native input order");
        Click("SortTerms");
        CaptureMind("Turn");
        Click("SortTerms");
        Terms.SelectedIndex = 4;
        KeyPress(Terms, Key.Enter);
        Require((int)Get(dashboard,"target") == 22 && Terms.Items.Count == 15, "Trace one sensor");
        CaptureMind("Sensory");
        Click("LiveDecision");
        Invoke("ChooseUnit", 5);
        Require(Terms.Items.Count == 42, "Recurrent terms");
        CaptureMind("Memory");
        Click("MindValue");
        Require(Terms.Items.Count == 42, "Critic terms");
        CaptureMind("Critic");
        Invoke("ChooseUnit", 15);
        Require(Terms.Items.Count == 22 && ((TextBlock)window.FindName("UnitValues")).Text.Contains("No hand"), "Dormant grip");
        Click("MindAll");
        Click("Pause");
        WaitFor(() => Decisions.Count >= 4, "Live stream did not advance");
        var graph = Get(dashboard, "network");
        var hover = graph.GetType().GetMethod("HoverAt", Instance);
        var points = (Point[])Get(graph, "points");
        hover.Invoke(graph, new object[] { points[4] });
        int previous = (int)Get(Sample(0), "Ordinal");
        WaitFor(() => (int)Get(Sample(0), "Ordinal") > previous, "No decision while hovering");
        Capture("Live", "LiveForecast", 1280, 840, () => hover.Invoke(graph, new object[] { points[4] }));
        Require(((FrameworkElement)window.FindName("MindHint")).IsVisible &&
            ((TextBlock)window.FindName("HintTitle")).Text.Contains("forecast"), "Lost live tooltip");
        hover.Invoke(graph, new object[] { new Point(-1,-1) });
        Click("HoldDecision");
        object sample = Get(dashboard,"heldDecision");
        int count = Decisions.Count;
        long before = (long)Get(EngineCall("Status"),"Tick");
        Pump(550);
        Require(Decisions.Count == count && Get(dashboard,"heldDecision") == sample &&
            (long)Get(EngineCall("Status"),"Tick") > before, "Hold changed time or lost decision");
        Click("OlderDecision");
        Require(Get(dashboard,"heldDecision") == Decisions[1], "Older decision");
        Click("NewerDecision");
        Require(Get(dashboard,"heldDecision") == sample, "Newer decision");
        ((ListBox)window.FindName("Records")).SelectedIndex = 2;
        Require(Get(dashboard,"heldDecision") == Decisions[2], "Row selection");
        CaptureMind("HeldMind");
        Click("P10");
        Click("LiveDecision");
        WaitFor(() => Decisions.Count > count, "No new reading after hold");
        Require((int)Get(Decisions[0],"Skipped") > 0, "Unobserved gap not disclosed");
        Click("GameSettings");
        CheckSleeping("Viewer still active in settings");
        Click("CancelSettings");
        WaitFor(() => (bool)Get(dashboard,"mindVisible"), "Viewer did not resume");
        window.Hide();
        CheckSleeping("Viewer still active in tray");
        window.Show();
        WaitFor(() => (bool)Get(dashboard,"mindVisible"), "Viewer did not return");
        Click("Pause");
        int oldId = (int)Get(dashboard, "mindId");
        KeyPress((UIElement)window.FindName("MindMap"), Key.Right);
        WaitFor(() => Decisions.Count == 1, "Selection did not reset history");
        Require((int)Get(Sample(0),"Id") != oldId, "Stale subject");
        Invoke("ReadMind");
        Click("MindBack");
        CheckSleeping("Hidden viewer was still sampling");
        Click("Mind");
        Click("HoldDecision");
        EngineCall("Focus", "", 0);
        ReadNewFrame();
        Require(!(bool)Get(dashboard,"mindOpen") && (int)Get(dashboard,"mindId") == 0,
            "Cleared focus should return to the live map");
        CheckSleeping("Neural viewer active without a selected subject");
        Click("Menu");
        Require(Decisions.Count == 0, "History survived the session");
        ConnectWorld("91638", 9600);
        Click("Mind");
        WaitFor(() => Decisions.Count == 1, "No mature subject");
        Require((int)Get(Sample(0),"HandDecisions") > 0, "Hand should be active");
        CaptureMind("Mature");
        CheckMindHelp("Active", 1280, 840);
        Invoke("ChooseUnit", 15);
        CaptureMind("Grip");
        Terms.SelectedIndex = 0;
        KeyPress(Terms, Key.Enter);
        Require((int)Get(dashboard,"target") == 60 && Terms.Items.Count == 3 &&
            Get(dashboard,"heldDecision") == Decisions[0], "Frond input did not hold and trace");
        CaptureMind("Frond");
        for (int feature = 60; feature < 82; ++feature)
        {
            Invoke("ChooseUnit", feature);
            Require(Terms.Items.Count == 3, "Incomplete hand paths");
        }
        Terms.SelectedIndex = 0;
        KeyPress(Terms, Key.Enter);
        Require((int)Get(dashboard, "target") == 15, "Return to grip");
        Click("LiveDecision");
        CheckHistoryLimit();
        Invoke("ChooseUnit", 15);
        Click("GameSettings");
        ((CheckBox)window.FindName("Zoom")).IsChecked = true;
        Click("Apply");
        CaptureMind("Enlarged", 1024, 720);
        CheckMindHelp("Enlarged", 1024, 720);
        CaptureMind("Small", 650, 480);
        Click("Help");
        CaptureMind("GuideSmall", 650, 480);
        Click("GuideWorld");
        Require(!((FrameworkElement)window.FindName("GuideTopics")).IsVisible, "Simulation topic switch");
        Click("CloseGuide");
        ((FrameworkElement)window.FindName("MindSide")).BringIntoView();
        Pump(120);
        Require(Get(Get(dashboard, "network"), "reading") == null, "Offscreen graph still drawing");
        CaptureMind("SmallTerms", 650, 480);
        ((FrameworkElement)window.FindName("MindCanvas")).BringIntoView();
        WaitFor(() => Get(Get(dashboard, "network"), "reading") != null, "Scrolled network did not return");
        CaptureMind("SmallGraph", 650, 480);
        CheckMindHelp("Narrow", 650, 480);
        Click("MindAll");
        Click("Menu");
        ConnectWorld("709", 0);
        Click("Mind");
        WaitFor(() => (long)Get(dashboard,"lastPicture") == 0, "Waiting for the new subject");
        Require(Decisions.Count == 0 && ((TextBlock)window.FindName("RecordRange")).Text.Length == 0,
            "The previous Lume’s visible range survived an empty list");
        Click("Menu");
        ConnectWorld("71029", 4722);
        Click("Mind");
        WaitFor(() => Decisions.Count == 1, "Last Lume missing");
        Click("HoldDecision");
        Click("Help");
        EngineCall("Step","",1);
        EngineCall("Focus", "", 0);
        ReadNewFrame();
        Require((string)Get(dashboard, "overlay") == "Guide", "Interrupted a dialog on extinction");
        Click("CloseGuide");
        ReadNewFrame();
        Require((string)Get(dashboard, "overlay") == "Extinction" &&
            ((TextBlock)window.FindName("LastTide")).Text.Contains("00:04:55"), "Missing final moment");
        CaptureMind("LastTide", 1120, 760);
        CaptureMind("LastTideSmall", 650, 480);
        Click("RememberWorld");
        ReadNewFrame();
        Require(Get(dashboard, "overlay") == null, "Repeated extinction announcement");
        Require((int)Get(dashboard,"mindId") == 38 && Get(dashboard, "heldDecision") == Decisions[0],
            "Cleared focus on death erased the held subject");
        Require((bool)Get(dashboard,"mindGone") && Decisions.Count == 1 &&
            (int)Get(Sample(0),"Id") == 38, "Last Lume lost or replaced");
        Click("MindBack");
        ReadNewFrame();
        Require(((Button)window.FindName("Family")).IsVisible, "Last family disappeared on refresh");
        Click("Family");
        Require((int)Get(dashboard, "familyId") == 38, "Last family lost after extinction");
        Click("FamilyBack");
        Click("Clear");
        ReadNewFrame();
        Require((int)Get(dashboard, "missingLume") == 0, "Clear restored the last family");
        Click("Menu");
        Console.WriteLine("PASS full Mind, 709 turn, memory, critic, grip, focus, hold, gaps, hiding, settings, zoom, extinction");
    }

    // Compare a selected Lume with the viewer never opened, closed and visible.
    // Seed, starting tick and ID match within each block. Reverse the order on repeat.
    static void MeasureMind()
    {
        AppDomain.MonitoringIsEnabled = true;
        Console.WriteLine("seed,speed,pass,view,id,start,end,ms,reads,rows,skipped,uiCpuMs,allocBytes,pauseMs,alive,extinct");
        foreach (string seed in new[] { "91638", "91932" })
        {
            const int start = 9600;
            int subject = LongLivedSubject(seed, start);
            foreach (int rate in new[] { 1, 10, 100, 300, -1 })
                for (int pass = 0; pass < 2; ++pass)
                    foreach (string mode in pass == 0 ? new[] { "off", "hidden", "open" } : new[] { "open", "hidden", "off" })
                        MeasureTrial(seed, start, subject, rate, mode, pass);
        }
    }

    static int LongLivedSubject(string seed, int start)
    {
        EngineCall("New", seed);
        EngineCall("Step", "", start);
        object reply = EngineCall("Frame");
        var points = (double[])Get(reply, "Points");
        int count = (int)((double[])Get(reply, "Values"))[1];
        int id = (int)points[2];
        for (int checkpoint = 0; checkpoint < 7; ++checkpoint)
        {
            if ((bool)Get(EngineCall("Status"), "Extinct")) break;
            EngineCall("Step", "", 480);
            reply = EngineCall("Frame");
            var later = (double[])Get(reply, "Points");
            int living = (int)((double[])Get(reply, "Values"))[1];
            bool found = false;
            for (int i = 0; i < count && !found; ++i)
                for (int j = 0; j < living; ++j)
                    if (points[i*6+2] == later[j*6+2])
                    {
                        id = (int)points[i*6+2];
                        found = true;
                        break;
                    }
            if (!found) break;
        }
        EngineCall("Menu");
        return id;
    }

    static void MeasureTrial(string seed, int start, int id, int rate, string mode, int pass)
    {
        ConnectWorld(seed, start);
        Invoke("Select", id);
        Complete();
        Pump(100);
        if (mode != "off")
        {
            Click("Mind");
            if ((string)Get(dashboard, "overlay") == "Guide") Click("CloseGuide");
            WaitFor(() => Decisions.Count == 1, "No starting decision");
            if (mode == "hidden") Click("MindBack");
        }
        Pump(120);
        Click(rate < 0 ? "Pmax" : "P" + rate);
        var domain = AppDomain.CurrentDomain;
        long bytes = domain.MonitoringTotalAllocatedMemorySize;
        TimeSpan cpu = domain.MonitoringTotalProcessorTime;
        long requests = (long)Get(dashboard,"mindRequests");
        var watch = Stopwatch.StartNew();
        Click("Pause");
        Pump(rate == 300 ? 420 : 1350);
        long elapsed = watch.ElapsedMilliseconds;
        // A fast world may become extinct during the measurement. Its
        // stopped clock cannot be used to estimate sustained throughput.
        if (!(bool)Get(Get(dashboard, "status"), "Extinct")) Click("Pause");
        bool extinct = (bool)Get(Get(dashboard, "status"), "Extinct");
        long latency = watch.ElapsedMilliseconds - elapsed;
        double processor = (domain.MonitoringTotalProcessorTime - cpu).TotalMilliseconds;
        long allocated = domain.MonitoringTotalAllocatedMemorySize - bytes;
        long end = (long)Get(Get(dashboard,"status"),"Tick");
        Require(end > start, "Clock did not run");
        long reads = (long)Get(dashboard,"mindRequests") - requests;
        if (mode != "open") Require(reads == 0, "Unexpected neural request while closed");
        else Require(reads > 0 || (bool)Get(dashboard, "mindGone"), "No neural requests while open");
        int skipped = 0;
        foreach (object row in Decisions) skipped += Math.Max(0, (int)Get(row,"Skipped"));
        Console.WriteLine(String.Join(",",seed,rate,pass,mode,id,start,end,elapsed,reads,Decisions.Count,
            skipped,(long)processor,allocated,latency,(int)Get(Get(dashboard,"frame"),"Selected") == id ? 1 : 0, extinct ? 1 : 0));
        Click("Menu");
    }

    static void RunMind(string profile, bool pace)
    {
        var assembly = Assembly.LoadFrom(Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "Lumenlife.exe"));
        client = Activator.CreateInstance(assembly.GetType("EngineClient"), Instance, null, new object[] { profile }, null);
        dashboard = Activator.CreateInstance(assembly.GetType("Dashboard"), Instance, null, new object[] { client, profile }, null);
        window = (Window)Get(dashboard, "window");
        window.ShowActivated = false;
        window.ShowInTaskbar = false;
        window.WindowStartupLocation = WindowStartupLocation.Manual;
        window.Left = -30000;
        window.Top = -30000;
        window.Opacity = 0;
        window.Show();
        Invoke("Connect");
        Complete();
        Click("HomeSettings");
        ((CheckBox)window.FindName("Awake")).IsChecked = false;
        Click("Apply");
        if (pace) MeasureMind();
        else CheckMind();
        Click("Exit");
    }
}
