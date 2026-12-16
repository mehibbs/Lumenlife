using System;
using System.Collections.ObjectModel;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Threading;

internal sealed partial class Dashboard
{
    const int MindCapacity = 64;
    readonly ObservableCollection<MindRecord> records = new ObservableCollection<MindRecord>();
    readonly DispatcherTimer mindTimer = new DispatcherTimer(DispatcherPriority.Background);
    MindGraph network;
    Surface liveMap;
    bool mindOpen, mindVisible, mindPending, mindGone, changingRow, plotVisible;
    int mindEpoch, mindId, target = -1, paintedSpeed;
    long mindRequests;
    long lastPicture = -1;
    MindRecord heldDecision;
    string mindProblem = "";

    void BindMind()
    {
        Click("Mind", OpenMind);
        Click("MindBack", CloseMind);
        Click("OlderDecision", () => MoveDecision(1));
        Click("NewerDecision", () => MoveDecision(-1));
        Click("HoldDecision", () => Hold(records[0]));
        Click("LiveDecision", ResumeDecisions);
        var table = (ListBox)Element("Records");
        table.ItemsSource = records;
        table.AddHandler(ScrollViewer.ScrollChangedEvent, new ScrollChangedEventHandler(RecordScroll));
        table.SelectionChanged += delegate {
            if (!changingRow && table.SelectedItem != null) Hold((MindRecord)table.SelectedItem);
        };
        table.PreviewKeyDown += delegate(object sender, KeyEventArgs args) {
            if (args.Key != Key.End) return;
            ResumeDecisions();
            args.Handled = true;
        };
        network = new MindGraph();
        network.Picked += ChooseUnit;
        network.HintChanged += ShowMindHint;
        ((Border)Element("MindPlot")).Child = network;
        var map = (Border)Element("MindMap");
        liveMap = new Surface(frame, "Map");
        map.Child = liveMap;
        map.KeyDown += MapKeys;
        map.MouseLeftButtonDown += delegate(object sender, MouseButtonEventArgs args) {
            int selected = liveMap.NearestLume(args.GetPosition(liveMap));
            if (selected == 0 || selected == frame.Selected) return;
            map.Focus();
            Select(selected);
        };
        BindUnits();
        mindTimer.Tick += delegate { if (!busy) ReadMind(); };
        Element("MindPanel").IsVisibleChanged += delegate { SyncMind(); };
        network.SizeChanged += delegate { SyncMind(); };
        window.StateChanged += delegate { SyncMind(); };
        ((ScrollViewer)Element("MindScroll")).ScrollChanged += OnMindScroll;
        ((ScrollViewer)Element("Viewport")).ScrollChanged += OnMindScroll;
        Option("MindStill").IsChecked = !SystemParameters.ClientAreaAnimation;
        ((CheckBox)Element("MindStill")).Click += delegate { PaintDecision(false); };
    }

    void OnMindScroll(object sender, ScrollChangedEventArgs args)
    {
        if (!mindOpen) return;
        if (args.OriginalSource == sender && args.VerticalChange != 0)
            network.HoverAt(new Point(-1, -1));
        SyncMind();
    }

    // The virtualized list reports offsets in rows. Its viewport can change
    // with DPI or text size even when the number of stored readings is fixed.
    void RecordScroll(object sender, ScrollChangedEventArgs args)
    {
        var viewer = args.OriginalSource as ScrollViewer;
        if (viewer == null || !viewer.CanContentScroll || args.ViewportHeight < 1) return;
        int first = (int)args.VerticalOffset + 1;
        int last = System.Math.Min(records.Count, first + (int)args.ViewportHeight - 1);
        T("RecordRange").Text = first <= last && last - first + 1 < records.Count ?
            "Showing " + first + "–" + last : "";
    }

    // Put the card above the scrolling dashboard. Even when only a few
    // rows of the network are visible, the entire explanation can fit.
    void ShowMindHint(Point anchor, string title, string body)
    {
        var hint = Element("MindHint");
        if (title == null || !plotVisible || !mindVisible)
        {
            hint.Visibility = Visibility.Collapsed;
            return;
        }
        var layer = Element("HintLayer");
        Point at = network.TranslatePoint(anchor, layer);
        T("HintTitle").Text = title;
        T("HintBody").Text = body;
        hint.LayoutTransform = Element("ContentArea").LayoutTransform;
        hint.Visibility = Visibility.Visible;
        hint.Measure(layer.RenderSize);
        double w = hint.DesiredSize.Width, h = hint.DesiredSize.Height;
        double gap = 22;
        double x = Math.Max(5, Math.Min(at.X - w / 2, layer.ActualWidth - w - 5));
        double y = at.Y + gap;
        if (y + h > layer.ActualHeight - 5) y = at.Y - gap - h;
        y = Math.Max(5, Math.Min(y, layer.ActualHeight - h - 5));
        Canvas.SetLeft(hint, x);
        Canvas.SetTop(hint, y);
    }

    void LayoutMind(double width, bool heightAuto)
    {
        bool stack = width < 906;
        var grid = (Grid)Element("MindLayout");
        var side = Element("MindSide");
        ((ScrollViewer)Element("MindScroll")).VerticalScrollBarVisibility =
            heightAuto ? ScrollBarVisibility.Disabled : ScrollBarVisibility.Auto;
        grid.ColumnDefinitions[1].Width = new GridLength(stack ? 0 : 352);
        // Reserve the five-row table and both toolbars before sizing the graph.
        double available = heightAuto ? 400 : Element("ContentArea").Height - 422;
        double desired = (width - (stack ? 32 : 384)) * .52;
        grid.RowDefinitions[0].Height = new GridLength(Math.Max(stack ? 394 : 378, Math.Min(580, Math.Min(available, desired))));
        grid.RowDefinitions[1].Height = new GridLength(stack ? 405 : 0);
        Grid.SetRow(side, stack ? 1 : 0);
        Grid.SetColumn(side, stack ? 0 : 1);
        side.Margin = new Thickness(stack ? 0 : 10, stack ? 10 : 0, 0, 0);
    }

    void OpenMind()
    {
        if (frame.Selected == 0 || mindOpen) return;
        if (mindId != frame.Selected) ChangeSubject(frame.Selected);
        mindOpen = true;
        Show("Observations", false);
        Show("MindPanel", true);
        ((ScrollViewer)Element("MindScroll")).ScrollToTop();
        ((ScrollViewer)Element("Viewport")).ScrollToTop();
        Display();
        Focus("MindAll");
        if (!preferences.SeenMind)
        {
            OpenGuide(true);
            preferences.SeenMind = true;
            try { Store(preferences); }
            catch (Exception error) { Inform("Couldn’t remember the Mind introduction. " + error.Message); }
        }
    }

    void CloseMind()
    {
        mindOpen = false;
        SyncMind();
        Show("MindPanel", false);
        Show("Observations", true);
        inspectingLume = frame.Selected != 0 || missingLume != 0;
        Display();
        Focus(frame.Selected != 0 ? "Mind" : "Map");
    }

    void ResetMind()
    {
        mindOpen = false;
        SyncMind();
        Show("MindPanel", false);
        Show("Observations", true);
        ChangeSubject(0);
    }

    void ChangeSubject(int id)
    {
        ++mindEpoch;
        mindId = id;
        lastPicture = -1;
        heldDecision = null;
        mindGone = false;
        mindProblem = "";
        records.Clear();
        // An empty virtualized list may report no viewport and no scroll event.
        T("RecordRange").Text = "";
        target = -1;
        if (network != null) network.Present(null, -1, false);
        if (mindVisible) liveMap.InvalidateVisual();
    }

    void UpdateMind()
    {
        int id = frame.Selected == 0 ? missingLume : frame.Selected;
        if (mindId != id && (mindOpen || mindId != 0))
        {
            ChangeSubject(id);
            PaintDecision(false);
        }
        if (!mindOpen) return;
        T("MindName").Text = "Mind  ·  #" + id;
        if (paintedSpeed != status.Speed) PaintDecision(false);
        if (target < 0 && mindVisible)
        {
            liveMap.InvalidateVisual();
            T("MindMapTime").Text = Frame.Time(frame.Tick) + "  ·  live map";
        }
        if (frame.Selected == 0 && !mindGone)
        {
            ++mindEpoch;
            mindGone = true;
            PaintDecision(false);
        }
        SyncMind();
    }

    bool CanSeeMind()
    {
        if (!mindOpen || !Active || page != "Live" || overlay != null || visiting || finished ||
            window.WindowState == WindowState.Minimized || !Element("MindPanel").IsVisible) return false;
        var body = Element("MindBody");
        var viewport = Element("Viewport");
        if (body.ActualHeight == 0 || viewport.ActualHeight == 0) return false;
        var bounds = body.TransformToAncestor(viewport).TransformBounds(new Rect(body.RenderSize));
        return bounds.IntersectsWith(new Rect(viewport.RenderSize));
    }

    // A narrow window stacks the inspector and numeric history under the graph.
    // Keep those visible values live without drawing an offscreen network.
    bool PlotOnScreen()
    {
        foreach (string name in new[] { "MindScroll", "Viewport" })
        {
            var viewer = Element(name);
            var bounds = network.TransformToAncestor(viewer).TransformBounds(new Rect(network.RenderSize));
            if (!bounds.IntersectsWith(new Rect(viewer.RenderSize))) return false;
        }
        return network.ActualHeight > 0;
    }

    // The timer belongs to the visible view only. A late reply cannot populate
    // a different subject, a different session, or a reading the player held.
    void SyncMind()
    {
        bool visible = CanSeeMind();
        bool plot = visible && PlotOnScreen();
        if (plot != plotVisible)
        {
            plotVisible = plot;
            if (!plot) network.Present(null, -1, false);
            else if (mindVisible && CurrentDecision() != null) network.Present(CurrentDecision().Sample, target, false);
        }
        if (visible != mindVisible)
        {
            mindVisible = visible;
            ++mindEpoch;
            if (visible) { liveMap.InvalidateVisual(); PaintDecision(false); }
        }
        if (!visible || mindId <= 0 || heldDecision != null || mindGone)
        {
            mindTimer.Stop();
            return;
        }
        if (status.Speed == 0)
        {
            mindTimer.Stop();
            if (lastPicture != frame.Tick) ReadMind();
            return;
        }
        // At very high speeds coalesce updates with the dashboard cadence.
        int period = status.Speed == 1 ? 125 : status.Speed == -1 || status.Speed >= 300 ? 400 : 200;
        TimeSpan interval = TimeSpan.FromMilliseconds(period);
        if (mindTimer.Interval != interval) mindTimer.Interval = interval;
        if (!mindTimer.IsEnabled)
        {
            mindTimer.Start();
            ReadMind();
        }
    }

    async void ReadMind()
    {
        if (mindPending || !mindVisible || heldDecision != null || mindGone || !CanSeeMind()) return;
        int epoch = mindEpoch;
        string session = status.Session;
        int id = mindId;
        mindPending = true;
        ++mindRequests;
        try
        {
            Reply answer;
            try { answer = await Call("Mind", "", id); }
            catch (Exception error)
            {
                if (epoch != mindEpoch || !CanSeeMind()) return;
                mindProblem = "Decision unavailable. " + error.Message;
                PaintDecision(false);
                return;
            }
            if (epoch != mindEpoch || answer.Session != session || answer.Session != status.Session ||
                !CanSeeMind() || id != answer.Focus || heldDecision != null) return;
            bool recovering = mindProblem.Length > 0;
            mindProblem = "";
            lastPicture = answer.Tick;
            MindSample sample = answer.Mind;
            if (sample == null)
            {
                mindGone = true;
                mindTimer.Stop();
                PaintDecision(false);
                return;
            }
            if (sample.Id != id || sample.Ordinal == 0)
            {
                if (recovering) PaintDecision(false);
                return;
            }
            int previous = records.Count > 0 ? records[0].Sample.Ordinal : 0;
            if (sample.Ordinal <= previous)
            {
                if (recovering) PaintDecision(false);
                return;
            }
            int gap = previous == 0 ? -1 : sample.Ordinal - previous - 1;
            records.Insert(0, new MindRecord(sample, answer.Tick, gap));
            if (records.Count > MindCapacity) records.RemoveAt(MindCapacity);
            // Reset only the table's own offset. ScrollIntoView would also
            // scroll the surrounding dashboard on every new decision.
            ScrollToReading(0);
            PaintDecision(status.Speed == 1 && gap == 0);
        }
        finally
        {
            mindPending = false;
            if (mindEpoch != epoch && mindVisible) SyncMind();
        }
    }

    void ScrollToReading(int index)
    {
        var table = (ListBox)Element("Records");
        if (VisualTreeHelper.GetChildrenCount(table) == 0) return;
        var border = VisualTreeHelper.GetChild(table, 0) as Border;
        var scroll = border == null ? null : border.Child as ScrollViewer;
        if (scroll == null) return;
        // WPF caches rows outside the visible page. Use logical row offsets
        // even for an existing container, and queue the final position after
        // any outstanding scroll from a sample or earlier selection.
        double rows = Math.Max(1, Math.Floor(scroll.ViewportHeight));
        double top = Math.Min(index, Math.Max(scroll.VerticalOffset, index + 1 - rows));
        scroll.ScrollToVerticalOffset(top);
    }

    void MoveDecision(int delta)
    {
        int index = heldDecision == null ? 0 : records.IndexOf(heldDecision);
        index += delta;
        if (index >= 0 && index < records.Count) Hold(records[index]);
    }

    void Hold(MindRecord reading)
    {
        ++mindEpoch;
        heldDecision = reading;
        mindTimer.Stop();
        changingRow = true;
        var table = (ListBox)Element("Records");
        table.SelectedItem = reading;
        ScrollToReading(table.SelectedIndex);
        changingRow = false;
        PaintDecision(false);
    }

    void ResumeDecisions()
    {
        heldDecision = null;
        ((ListBox)Element("Records")).SelectedIndex = -1;
        ScrollToReading(0);
        PaintDecision(false);
        SyncMind();
    }
}
