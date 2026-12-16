using System;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Interop;
using System.Windows.Media.Imaging;
using Drawing = System.Drawing;
using Forms = System.Windows.Forms;

internal sealed partial class Dashboard
{
    Forms.NotifyIcon tray;
    Forms.ContextMenuStrip trayMenu;
    bool visiting, retryIntro, cancelVisit;
    Action pendingAction;
    WindowState restoreState = WindowState.Normal;

    [System.Runtime.InteropServices.DllImport("user32.dll")]
    static extern bool DestroyIcon(IntPtr handle);

    static Drawing.Icon WaveIcon()
    {
        using (var bitmap = new Drawing.Bitmap(32, 32))
        using (var graphics = Drawing.Graphics.FromImage(bitmap))
        using (var pen = new Drawing.Pen(Drawing.Color.FromArgb(121, 227, 203), 3))
        {
            graphics.SmoothingMode = Drawing.Drawing2D.SmoothingMode.AntiAlias;
            graphics.Clear(Drawing.Color.FromArgb(11, 24, 31));
            graphics.FillEllipse(Drawing.Brushes.PeachPuff, 17, 3, 7, 7);
            foreach (int y in new[] { 16, 24 })
                graphics.DrawBezier(pen, 2, y, 13, y - 11, 19, y + 11, 30, y);
            IntPtr handle = bitmap.GetHicon();
            try { return (Drawing.Icon)Drawing.Icon.FromHandle(handle).Clone(); }
            finally { DestroyIcon(handle); }
        }
    }

    void BindDesktop()
    {
        // This is the one command that must work while a launch is busy.
        B("CancelVisit").Click += delegate { if (visiting) cancelVisit = true; };
        using (var icon = WaveIcon())
            window.Icon = Imaging.CreateBitmapSourceFromHIcon(icon.Handle, Int32Rect.Empty,
                                                             BitmapSizeOptions.FromEmptyOptions());
        Click("CancelClose", () => Overlay(null));
        Click("ExitOptions", ShowExitOptions);
        Click("CancelAction", () => Overlay(null));
        // A double-click on the previous page is never confirmation.
        B("ConfirmAction").PreviewMouseLeftButtonDown += (sender, args) => {
            if (args.ClickCount > 1) args.Handled = true;
        };
        Click("ConfirmAction", () => {
            Action confirmed = pendingAction;
            Overlay(null);
            if (confirmed != null) confirmed();
        });
        Click("DiscardExit", () => Confirm("Exit without saving?",
            "You’ll lose progress in " + status.Name + " since the last save or autosave. The save itself stays in Load World.",
            "Exit without saving", () => Run("Closing Lumenlife…", async () => {
                await Call("Discard");
                Finish();
            })));
        Click("Background", () => ConfirmClose("Tray"));
        Click("SaveExit", () => ConfirmClose("Quit"));
        window.StateChanged += delegate {
            if (window.WindowState != WindowState.Minimized)
                restoreState = window.WindowState;
            else if (page == "Live" && Active && !busy && overlay == null)
                Background();
        };
    }

    void ChooseClose()
    {
        if (preferences.Close == "Quit") Quit();
        else if (preferences.Close == "Tray") Background();
        else ShowExitOptions();
    }

    void ShowExitOptions()
    {
        Option("Remember").IsChecked = false;
        T("CloseMessage").Text = status.Name + (status.Speed == 0 ? " will stay paused" : " will keep running") +
            " in the background. Use the Lumenlife icon in the notification area to return.";
        Overlay("ClosingChoice");
    }

    void Confirm(string title, string message, string label, Action action)
    {
        T("ConfirmTitle").Text = title;
        T("ConfirmMessage").Text = message;
        B("ConfirmAction").Content = label;
        pendingAction = action;
        Overlay("Confirmation");
    }

    void ConfirmClose(string choice)
    {
        Overlay(null);
        if (Option("Remember").IsChecked == true)
        {
            try
            {
                Store(new Preferences { Awake = preferences.Awake, Size = preferences.Size, SeenMind = preferences.SeenMind,
                                        Zoom = preferences.Zoom, Close = choice });
                // Restoring from the tray can bring back the still-open Settings page.
                if (page == "Settings") Option(choice).IsChecked = true;
            }
            catch (Exception error)
            {
                Inform("Could not remember your choice. " + error.Message);
                return;
            }
        }
        if (choice == "Tray") Background();
        else Quit();
    }

    void Background()
    {
        if (tray == null)
        {
            trayMenu = new Forms.ContextMenuStrip();
            trayMenu.Items.Add("Open Simulate", null, delegate { Restore(); });
            trayMenu.Items.Add("Save and exit", null, delegate { Restore(); Quit(); });
            tray = new Forms.NotifyIcon { Icon = WaveIcon(), ContextMenuStrip = trayMenu };
            tray.MouseClick += delegate(object sender, Forms.MouseEventArgs args) {
                if (args.Button == Forms.MouseButtons.Left) Restore();
            };
        }
        UpdateTray();
        tray.Visible = true;
        window.Hide();
    }

    void UpdateTray()
    {
        if (tray == null) return;
        string state = status.Extinct ? "Extinct" : status.Speed == 0 ? "Paused" :
            "Running " + (status.Speed == -1 ? "Max" : status.Speed == -2 ? "¼×" : status.Speed + "×");
        string text = "Lumenlife · " + state + (status.Warning.Length > 0 ? " · Warning" : "") + " · " + status.Name;
        if (text.Length > 63) text = text.Substring(0, 62) + "…";
        if (tray.Text != text) tray.Text = text;
    }

    void DisposeTray()
    {
        if (tray == null) return;
        tray.Visible = false;
        tray.Icon.Dispose();
        tray.Dispose();
        trayMenu.Dispose();
    }

    void Restore()
    {
        if (tray != null) tray.Visible = false;
        if (!window.IsVisible) window.Show();
        if (window.WindowState == WindowState.Minimized) window.WindowState = restoreState;
        window.Activate();
        skip = 5;
    }

    void Visit(bool intro)
    {
        Run("Pausing and saving your world…", () => Explore(intro));
    }

    internal static string GamePath()
    {
        return Path.Combine(AppDomain.CurrentDomain.BaseDirectory, @"Lumenlife\Binaries\Win64\Lumenlife-Win64-Shipping.exe");
    }

    ProcessStartInfo LaunchInfo(bool intro)
    {
        string display = preferences.Size == "Fullscreen" ? "-fullscreen" :
            "-windowed " + DisplayArguments[Array.IndexOf(Sizes, preferences.Size)];
        string arguments = "-LumeEngine=" + client.PipeName + " -LumeSession=" + status.Visit +
            " -LumeWorld=\"" + status.Name + "\"" +
            " -LumeFocus=" + frame.Selected.ToString(CultureInfo.InvariantCulture) +
            (intro ? " -LumeIntro" : "") + " -UserDir=\"" + Path.Combine(folder, "Explore") +
            "\" -NoSplash " + display;
        return new ProcessStartInfo(GamePath(), arguments) {
            WorkingDirectory = Path.GetDirectoryName(GamePath()), UseShellExecute = false
        };
    }

    async Task Explore(bool intro)
    {
        Accept(await Call("Pace", "", 0));
        await ReadFrame();
        if (status.SavedTick != status.Tick) Accept(await Call("Save"));
        retryIntro = intro;
        Inform("");
        T("Progress").Text = intro ? "Opening the first tide in 3D…" : "Opening Explore…";
        if (!File.Exists(GamePath()))
            throw new IOException("Explore is missing from this installation. Your world is paused in Simulate.");

        Directory.CreateDirectory(Path.Combine(folder, "Explore"));
        Accept(await Call("BeginVisit"));
        string ticket = status.Visit;
        cancelVisit = false;
        visiting = true;
        Show("CancelVisit", true);
        bool opened = false;
        bool timedOut = false;
        int code = -1;
        try
        {
            using (var process = Process.Start(LaunchInfo(intro)))
            {
                var clock = Stopwatch.StartNew();
                // A splash window is not proof that the engine accepted a
                // client. Allow cancellation even if the process stays alive.
                while (!process.HasExited && !cancelVisit)
                {
                    process.Refresh();
                    if (!opened)
                    {
                        if (clock.Elapsed.TotalSeconds >= 90) { timedOut = true; break; }
                        Reply live = await Call("Status");
                        if (live.Visit != ticket) throw new IOException("The visit ended.");
                        if (live.ViewReady && process.MainWindowHandle != IntPtr.Zero)
                        {
                            opened = true;
                            window.Hide();
                        }
                    }
                    await Task.Delay(250);
                }
                if (process.HasExited) code = process.ExitCode;
            }
        }
        finally
        {
            visiting = false;
            Show("CancelVisit", false);
            Restore();
        }
        T("Progress").Text = "Returning to Simulate…";
        // Revocation and pause occur under the same lock. Even a delayed
        // first frame from the old process can no longer affect this sea.
        Accept(await Call("EndVisit", ticket));
        await ReadFrame();
        retryIntro = intro && status.Tick == 0;
        if (status.SavedTick != status.Tick) Accept(await Call("Save"));
        if (timedOut) Inform("Explore took too long to open. Your world is paused. You can try again.");
        else if (cancelVisit) Inform("Your world is paused in Simulate.");
        else if (!opened || code != 0 || retryIntro)
            Inform("Explore closed unexpectedly. Your world is paused. You can try again from here.");
        Focus("Explore");
    }
}
