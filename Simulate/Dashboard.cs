using System;
using System.ComponentModel;
using System.IO;
using System.Reflection;
using System.Threading;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Markup;
using System.Windows.Threading;

[assembly: AssemblyFileVersion("14.4.0.1")]
[assembly: AssemblyInformationalVersion("14.x Discovery")]

internal sealed partial class Dashboard
{
    static readonly string Title = "Lumenlife " + Assembly.GetExecutingAssembly()
        .GetCustomAttribute<AssemblyInformationalVersionAttribute>().InformationalVersion;
    readonly EngineClient client;
    readonly Window window;
    readonly string folder;
    readonly DispatcherTimer timer = new DispatcherTimer();
    Reply status = new Reply();
    string page, overlay;
    string focusAfterCommand;
    IInputElement previousFocus;
    bool busy, finished;
    Task poll;
    string notice = "";

    FrameworkElement Element(string name) { return (FrameworkElement)window.FindName(name); }
    Button B(string name) { return (Button)Element(name); }
    TextBlock T(string name) { return (TextBlock)Element(name); }
    bool Active { get { return status.Session.Length > 0; } }

    void Click(string name, Action action)
    {
        B(name).Click += delegate { if (!busy && !finished) action(); };
    }

    internal Dashboard(EngineClient engine, string profile)
    {
        client = engine;
        folder = profile;
        using (var stream = Assembly.GetExecutingAssembly().GetManifestResourceStream("Dashboard.xaml"))
            window = (Window)XamlReader.Load(stream);
        Rect area = SystemParameters.WorkArea;
        window.MinWidth = Math.Min(window.MinWidth, area.Width);
        window.MinHeight = Math.Min(window.MinHeight, area.Height);
        window.Width = Math.Min(window.Width, area.Width);
        window.Height = Math.Min(window.Height, area.Height);

        BindLibrary();
        BindLive();
        BindDesktop();
        BindMind();
        BindGuide();
        Click("RememberWorld", () => Overlay(null));
        Element("Viewport").SizeChanged += delegate { FitPage(); };
        Click("New", () => StartWorld(true));
        Click("Quick", () => StartWorld(false));
        Click("Exit", Quit);
        Click("Reconnect", Connect);
        Click("Leave", Finish);
        Click("Dismiss", () => Inform(""));
        Click("Menu", MainMenu);
        Click("Explore", () => Visit(false));
        Click("RetryIntro", () => Visit(true));
        window.PreviewKeyDown += KeyDown;
        window.Closing += Closing;
        window.Closed += delegate {
            timer.Stop();
            ResetMind();
            DisposeTray();
        };
        timer.Interval = TimeSpan.FromMilliseconds(400);
        timer.Tick += delegate { Poll(); };
        Page("Home", "New");
    }

    void Page(string name, string focus)
    {
        page = name;
        Show("ExitOptions", Active);
        window.Title = Title + (Active ? "  ·  Simulate  ·  " + status.Name : "  ·  Deep Time");
        foreach (var item in new[] { "Home", "Live", "Browser", "Settings" })
            Show(item, name == item);
        FitPage();
        ((ScrollViewer)Element("Viewport")).ScrollToHome();
        UpdateNotice();
        SyncMind();
        Focus(focus);
    }

    // Work in unscaled units so larger text gets the same reflow as a narrower window.
    void FitPage()
    {
        var content = Element("ContentArea");
        var viewport = Element("Viewport");
        double scale = preferences != null && preferences.Zoom ? 1.25 : 1;
        double width = Math.Floor(viewport.ActualWidth / scale);
        double height = Math.Floor(viewport.ActualHeight / scale);
        Element("LastLume").MaxHeight = Math.Max(58, Math.Min(140, height - 305));
        bool narrow = width < 820;
        content.MinHeight = page == "Home" ? (narrow ? 612 : 402) : page == "Settings" ? 510 : 325;
        if (page == "Browser" && worlds.Items.Count == 0)
            content.MinHeight = width < 860 ? 520 : 380;
        // With too little space for a graph below the pinned toolbar, scroll
        // the page as one instead of showing a sliver of each observation.
        bool scrollPage = page == "Live" && height < (narrow ? 488 : 400);
        if (scrollPage || height < content.MinHeight)
            width -= Math.Ceiling(SystemParameters.VerticalScrollBarWidth / scale);
        // Stretch into the space WPF leaves after scrollbar and DPI rounding.
        // Reserving the full unrounded size can force a second scrollbar.
        content.Width = Double.NaN;
        content.Height = scrollPage ? Double.NaN : Math.Max(height - 1, content.MinHeight);
        if (page == "Live") LayoutLive(width, scrollPage);
        if (page == "Browser") LayoutLibrary(width < 860);
        if (page == "Home")
        {
            Element("Home").Margin = new Thickness(narrow ? 22 : 50, 0, narrow ? 22 : 50, 0);
            Element("Introduction").Margin = new Thickness(0, 0, narrow ? 0 : 42, narrow ? 12 : 0);
            Grid.SetColumnSpan(Element("Introduction"), narrow ? 2 : 1);
            Grid.SetColumn(Element("Choices"), narrow ? 0 : 1);
            Grid.SetColumnSpan(Element("Choices"), narrow ? 2 : 1);
            Grid.SetRow(Element("Choices"), narrow ? 1 : 0);
            Element("Sunset").MaxHeight = narrow ? 112 : 235;
        }
    }

    void Show(string name, bool visible)
    {
        Element(name).Visibility = visible ? Visibility.Visible : Visibility.Collapsed;
    }

    void Focus(string name)
    {
        if (busy) focusAfterCommand = name;
        else Element(name).Focus();
    }

    void Overlay(string name)
    {
        if (overlay == null && name != null) previousFocus = Keyboard.FocusedElement;
        overlay = name;
        foreach (var item in new[] { "ClosingChoice", "Confirmation", "Waiting", "Offline", "Extinction" })
            Show(item, name == item);
        if (name != "Confirmation") pendingAction = null;
        Show("Guide", name == "Guide");
        Show("Shade", name != null && name != "Guide");
        SyncMind();
        Element("Pages").IsEnabled = name == null;
        if (name == "Guide") B("CloseGuide").Focus();
        if (name == "Extinction") B("RememberWorld").Focus();
        if (name == "Offline") B("Reconnect").Focus();
        if (name == "ClosingChoice") B("CancelClose").Focus();
        if (name == "Confirmation") B("CancelAction").Focus();
        if (name == null && previousFocus != null)
        {
            previousFocus.Focus();
            previousFocus = null;
        }
    }

    void Inform(string text)
    {
        notice = text;
        UpdateNotice();
    }

    void UpdateNotice()
    {
        string text = status.Warning;
        if (text.Length > 0 && Active && status.SavedTick >= 0)
            text += "  Last save at " + Frame.Time(status.SavedTick) + " world time.";
        if (notice.Length > 0 && notice != status.Warning)
            text += (text.Length == 0 ? "" : "  ") + notice;
        Show("Notice", text.Length > 0);
        Show("Dismiss", notice.Length > 0);
        Show("RetryIntro", retryIntro && page == "Live" && status.Tick == 0);
        T("Explanation").ToolTip = T("Explanation").Text = text;
    }

    // Only the engine advances time. Keep a single observation in flight and
    // finish it before changing session, selection or chart range.
    void Poll()
    {
        if (wake != null && wake.WaitOne(0)) Restore();
        AnnounceExtinction();
        if (busy || !Active || overlay == "Offline" || (poll != null && !poll.IsCompleted)) return;
        if ((!window.IsVisible || page != "Live" || status.Speed == 0) && ++skip < 5) return;
        skip = 0;
        poll = Observe();
    }

    int skip;
    async Task Observe()
    {
        try
        {
            if (!window.IsVisible || page != "Live")
            {
                Reply next = await Call("Status");
                if (next.Session != status.Session) throw new IOException("The engine session changed.");
                Accept(next);
            }
            else await ReadFrame();
        }
        catch (Exception error) { Disconnected(error); }
    }

    Task<Reply> Call(string verb, string value = "", int number = 0)
    {
        return Task.Run(() => client.Call(verb, value, number));
    }

    void Accept(Reply next)
    {
        if (next.Session != status.Session)
        {
            ResetDisplay();
            notice = "";
        }
        status = next;
        UpdateNotice();
        UpdateTray();
    }

    // A failed command may already have reached the engine. Ask where it
    // landed before offering another action. Never repeat it automatically.
    async void Run(string progress, Func<Task> action, bool connecting = false)
    {
        if (busy || finished) return;
        busy = true;
        try
        {
            if (progress != null)
            {
                Overlay("Waiting");
                T("Progress").Text = progress;
            }
            if (poll != null) await poll;
            if (!connecting && overlay == "Offline") return;
            Exception failure = null;
            try { await action(); }
            catch (Exception ex) { failure = ex; }
            if (failure != null)
            {
                if (connecting) Disconnected(failure);
                else await Recover(failure);
            }
        }
        catch (Exception error) { Disconnected(error); }
        finally
        {
            busy = false;
            if (!finished && overlay == "Waiting") Overlay(null);
            if (!finished && focusAfterCommand != null && overlay == null)
                Focus(focusAfterCommand);
            focusAfterCommand = null;
            AnnounceExtinction();
        }
    }

    void Disconnected(Exception error)
    {
        if (window.IsLoaded) Restore();
        T("Problem").Text = error.Message + "\n\nThe world may still be running. Reconnect to check its state. Closing this window leaves the engine alone.";
        Overlay("Offline");
    }

    async Task Recover(Exception error)
    {
        Reply actual = await Call("Status");
        if (actual.Visit.Length != 0) actual = await Call("EndVisit", actual.Visit);
        bool changed = actual.Session != status.Session;
        Accept(actual);
        if (Active)
        {
            if (changed || page != "Settings") Page("Live", "Pause");
            await ReadFrame();
        }
        else if (changed || page == "Live") Page("Home", "Load");
        Inform(error.Message == status.Warning ? "" : error.Message);
    }

    void Connect()
    {
        Run("Connecting to the world engine…", async () => {
            if (preferences == null) ReadSettings();
            Accept(await Task.Run(() => client.Connect()));
            if (status.Visit.Length != 0) Accept(await Call("EndVisit", status.Visit));
            if (status.Awake != preferences.Awake)
                Accept(await Call("Awake", "", preferences.Awake ? 1 : 0));
            if (Active)
            {
                await ReadFrame();
                Page("Live", "Pause");
            }
            else Page("Home", "New");
            timer.Start();
        }, true);
    }

    void StartWorld(bool cinematic)
    {
        Run("Preparing a new world…", async () => {
            Accept(await Call("New"));
            Page("Live", "Pause");
            if (cinematic) await Explore(true);
            else
            {
                Accept(await Call("Pace", "", StartSpeed));
                await ReadFrame();
            }
        });
    }

    void MainMenu()
    {
        Run("Saving before returning to the menu…", async () => {
            Accept(await Call("Menu"));
            Page("Home", "Load");
        });
    }

    void Quit()
    {
        Run(Active ? "Saving before exit…" : "Closing Lumenlife…", async () => {
            await Call("Quit");
            Finish();
        });
    }

    void Finish()
    {
        finished = true;
        window.Dispatcher.BeginInvoke(new Action(window.Close));
    }

    void Closing(object sender, CancelEventArgs args)
    {
        if (finished) return;
        args.Cancel = true;
        if (visiting) { cancelVisit = true; return; }
        if (busy) return;
        if (overlay == "Offline") Finish();
        else if (DismissibleOverlay) Overlay(null);
        else if (Active) ChooseClose();
        else Quit();
    }

    bool DismissibleOverlay
    {
        get { return overlay == "ClosingChoice" || overlay == "Confirmation" || overlay == "Guide" || overlay == "Extinction"; }
    }

    void KeyDown(object sender, KeyEventArgs args)
    {
        if (visiting && args.Key == Key.Escape)
        {
            cancelVisit = true;
            args.Handled = true;
            return;
        }
        if (busy || args.IsRepeat) return;
        if (DismissibleOverlay && args.Key == Key.Escape) Overlay(null);
        else if (overlay != null) return;
        else if (page == "Settings" && args.Key == Key.Escape) EndSettings();
        else if (page == "Browser" && args.Key == Key.Escape) Page("Home", "Load");
        else if (page == "Live")
        {
            // Let the range picker handle Escape and Enter before page shortcuts.
            if (chartRange.IsDropDownOpen) return;
            if (args.Key == Key.F1) OpenGuide(mindOpen);
            else if (args.Key == Key.Escape && familyId != 0) CloseFamily();
            else if (args.Key == Key.Escape && mindOpen) CloseMind();
            else if (args.Key == Key.Escape) MainMenu();
            else if (args.Key == Key.F5 && !mindOpen && (FamilySelection > 0 || familyId != 0))
            {
                if (familyId != 0) CloseFamily();
                else OpenFamily();
            }
            else if (args.Key == Key.M && Keyboard.Modifiers == ModifierKeys.None && frame.Selected > 0 && familyId == 0)
            {
                if (mindOpen) CloseMind();
                else OpenMind();
            }
            else if (args.Key == Key.F11) Visit(false);
            else if (Keyboard.Modifiers == ModifierKeys.Control && args.Key == Key.S) Save();
            else if (Keyboard.Modifiers == ModifierKeys.Control && args.Key == Key.Space) TogglePause();
            else return;
        }
        else return;
        args.Handled = true;
    }

    EventWaitHandle wake;

    [STAThread]
    static int Main()
    {
        try
        {
            string folder = EngineClient.DefaultFolder();
            var client = new EngineClient(folder);
            bool first;
            using (var signal = new EventWaitHandle(false, EventResetMode.AutoReset,
                                                    client.PipeName + "-desktop", out first))
            {
                if (!first)
                {
                    signal.Set();
                    return 0;
                }
                var app = new Application();
                var desk = new Dashboard(client, folder);
                desk.wake = signal;
                desk.window.Loaded += delegate { desk.Connect(); };
                app.Run(desk.window);
            }
            return 0;
        }
        catch (Exception error)
        {
            MessageBox.Show(error.Message, "Lumenlife", MessageBoxButton.OK, MessageBoxImage.Warning);
            return 1;
        }
    }
}
