using System;
using System.ComponentModel;
using System.Diagnostics;
using System.IO;
using System.Collections;
using System.Reflection;
using System.Threading;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Threading;

// Drive the packaged WPF controls against the real host. Render offscreen,
// without switching focus or synthesising global keyboard/mouse events.
internal static class DesktopProof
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

    static void Capture(string page, string name, int width = 1120, int height = 700)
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
        var bitmap = new RenderTargetBitmap(width, height, 96, 96, PixelFormats.Pbgra32);
        bitmap.Render(content);
        var encoder = new PngBitmapEncoder();
        encoder.Frames.Add(BitmapFrame.Create(bitmap));
        using (var stream = File.Create(Path.Combine(output, name + ".png"))) encoder.Save(stream);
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
        Click("Latest");
        KeyPress((UIElement)chart, Key.Home);
        Require((long)Get(chart, "inspectedTick") == 0, "Home did not find the first sample");
        KeyPress((UIElement)chart, Key.Right);
        Require((long)Get(chart, "inspectedTick") > 0, "Right did not move the cursor");
        KeyPress((UIElement)chart, Key.End);
        Require(Get(chart, "inspectedTick") == null, "End did not return to live readings");
        Click("Recent");
        Click("All");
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
        Capture("Live", "Selected", 1280, 720);
        Click("Clear");
        Require((int)Get(frame, "Selected") == 0, "Selection did not clear");
        Click("GameSettings");
        ((CheckBox)window.FindName("Zoom")).IsChecked = true;
        Click("Apply");
        Capture("Live", "Zoom", 980, 670);
        Capture("Live", "Narrow", 640, 460);
        Click("GameSettings");
        Require(((CheckBox)window.FindName("Zoom")).IsChecked == true, "Larger text setting lost");
        ((CheckBox)window.FindName("Zoom")).IsChecked = false;
        Click("Apply");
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
        ((CheckBox)window.FindName("Awake")).IsChecked = false;
        Click("Apply");
        Click("Load");
        Capture("Browser", "Empty");
        Click("Back");
        Click("Quick");
        Require((int)Get(Get(dashboard, "status"), "Speed") == 100, "Quick Start");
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
        Require(cancel.Cancel && (string)Get(dashboard, "overlay") == "ClosingChoice", "Close prompt");
        Capture("Live", "Close");
        Click("CancelClose");
        Click("Menu");
        Click("Exit");
        Require((bool)Get(dashboard, "finished"), "Exit");
        Console.WriteLine("PASS menu, settings, empty list, Quick Start, charts, held sample, field notes, focus, larger text, save/load, close and exit");
    }

    [STAThread]
    static int Main(string[] args)
    {
        output = Path.GetDirectoryName(args[0]);
        Environment.SetEnvironmentVariable("LUMENLIFE_PROFILE", args[0]);
        var application = new Application { ShutdownMode = ShutdownMode.OnExplicitShutdown };
        SynchronizationContext.SetSynchronizationContext(new DispatcherSynchronizationContext());
        try
        {
            Run(args[0]);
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
