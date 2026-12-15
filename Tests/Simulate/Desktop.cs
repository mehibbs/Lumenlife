using System;
using System.ComponentModel;
using System.Diagnostics;
using System.IO;
using System.Reflection;
using System.Threading;
using System.Windows;
using System.Windows.Controls;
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

    static void Capture(string page, string name, int width = 1120, int height = 700)
    {
        Require((string)Get(dashboard, "page") == page, "Expected " + page);
        var content = (FrameworkElement)window.Content;
        var size = new Size(width, height);
        content.Measure(size);
        content.Arrange(new Rect(size));
        content.UpdateLayout();
        var bitmap = new RenderTargetBitmap(width, height, 96, 96, PixelFormats.Pbgra32);
        var drawing = new DrawingVisual();
        using (var dc = drawing.RenderOpen())
        {
            dc.DrawRectangle(window.Background, null, new Rect(size));
            dc.DrawRectangle(new VisualBrush(content), null, new Rect(size));
        }
        bitmap.Render(drawing);
        var encoder = new PngBitmapEncoder();
        encoder.Frames.Add(BitmapFrame.Create(bitmap));
        using (var stream = File.Create(Path.Combine(output, name + ".png"))) encoder.Save(stream);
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
        foreach (var chart in new[] { "People", "Traits", "Work" })
        {
            Click(chart);
            Capture("Live", chart);
        }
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
        Console.WriteLine("PASS menu, settings, empty list, Quick Start, charts, save/load, close and exit");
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
