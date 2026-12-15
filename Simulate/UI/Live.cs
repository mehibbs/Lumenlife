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
    static readonly string[] Charts = { "People", "Traits", "Work" };
    static readonly Brush Highlight = Surface.Paint("#29504F"), Normal = Surface.Paint("#1A303A");
    int requested = 100, measuredSpeed;
    long lastTick;
    int[] lastEvents;
    bool recent;
    DateTime manualSave;

    void BindLive()
    {
        foreach (string item in new[] { "Stats", "Genes", "Builds", "Chart", "Map" })
        {
            draws[item] = new Surface(frame, item);
            ((Border)Element(item)).Child = draws[item];
        }
        foreach (string name in Speeds)
            Click(name, () => ChooseSpeed(Rates[Array.IndexOf(Speeds, name)]));
        foreach (string name in Charts)
            Click(name, () => {
                draws["Chart"].Mode = Array.IndexOf(Charts, name);
                Display();
            });
        Click("Pause", TogglePause);
        Click("Save", Save);
        Click("Recent", () => Range(true));
        Click("All", () => Range(false));
        var map = (Border)Element("Map");
        map.GotKeyboardFocus += delegate { map.BorderBrush = Surface.Gold; };
        map.LostKeyboardFocus += delegate { map.BorderBrush = Brushes.Transparent; };
        map.BorderThickness = new Thickness(2);
        map.KeyDown += MapKeys;
        map.MouseLeftButtonDown += delegate(object sender, MouseButtonEventArgs args) {
            map.Focus();
            var picture = draws["Map"];
            Point position = args.GetPosition(picture);
            double nearest = 18 * 18;
            int selected = 0;
            for (int i = 0; i < frame.Visible; ++i)
            {
                double dx = frame.Points[i * 6] * picture.ActualWidth / 1800 - position.X;
                double dy = frame.Points[i * 6 + 1] * picture.ActualHeight / 1170 - position.Y;
                double distance = dx * dx + dy * dy;
                if (distance >= nearest) continue;
                nearest = distance;
                selected = (int)frame.Points[i * 6 + 2];
            }
            Select(selected);
        };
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

    void Select(int id)
    {
        Run(null, async () => {
            if (id != 0 && status.Speed != 0) Accept(await Call("Pace", "", 0));
            frame.Selected = id;
            await ReadFrame();
            if (id != 0 && frame.Selected == 0)
                Inform("That Lume is no longer on the map. Choose another to follow.");
        });
    }

    void Range(bool tail)
    {
        Run(null, async () => {
            recent = tail;
            await ReadFrame();
        });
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
        frame.Selected = 0;
        requested = 100;
        lastEvents = null;
        recent = retryIntro = false;
        manualSave = DateTime.MinValue;
        draws["Chart"].Mode = 0;
        speedClock.Reset();
    }

    async Task ReadFrame()
    {
        Reply view = await Call("Frame", "", recent ? 1 : 0);
        Accept(view);
        frame.Read(view);
        Display();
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
        foreach (var surface in draws.Values) surface.InvalidateVisual();
        if (Array.IndexOf(Rates, status.Speed) >= 0) requested = status.Speed;
        foreach (var name in Speeds) Mark(name, Rates[Array.IndexOf(Speeds, name)] == requested);
        foreach (var name in Charts) Mark(name, Array.IndexOf(Charts, name) == draws["Chart"].Mode);
        Mark("All", !recent);
        Mark("Recent", recent);

        bool running = status.Speed != 0;
        T("WorldName").ToolTip = T("WorldName").Text = status.Name;
        Element("Pacing").IsEnabled = !status.Extinct;
        B("Pause").Content = running ? "Ⅱ   Pause" : "▶   Run";
        T("Activity").Text = status.Extinct ? "Extinct" : running ? "Running" : "Paused";
        T("Activity").Foreground = running && !status.Extinct ? Surface.Mint : Surface.Gold;
        T("Time").Text = Frame.Time(frame.Tick);
        T("Era").Text = "Era " + frame.Value(Metric.Era);
        MeasurePace();

        int selected = frame.SelectedIndex();
        T("MapLabel").Text = (frame.Visible < frame.Value(Metric.Living) ? frame.Visible + " shown   ·   " : "") +
                             frame.Value(Metric.Ashore) + " on land";
        string description = frame.Visible == 0 ? "No living Lumes" :
            "Largest line #" + frame.Value(Metric.Root) + "   ·   " + frame.Value(Metric.Family) + " living   ·   Select a Lume";
        if (selected >= 0)
            description = "Lume #" + frame.Selected + "   ·   Gen " + frame.Points[selected * 6 + 3] +
                          "   ·   Line #" + frame.Points[selected * 6 + 4];
        T("MapInfo").ToolTip = T("MapInfo").Text = description;
        AutomationProperties.SetItemStatus(Element("Map"), description);
        AutomationProperties.SetName(Element("Stats"), String.Format(
            "Population {0}, deepest generation {1}, founding lines {2}, births {3}, deaths {4}, lessons {5}",
            frame.Values[1], frame.Values[3], frame.Values[2], frame.Values[5], frame.Values[6], frame.Values[7]));
        string summary = "Wild   ·   Autosaves every 5 minutes   ·   Sample interval " +
            (recent ? 4 : frame.Values[Metric.Spacing] / 16) + " world seconds";
        if ((DateTime.UtcNow - manualSave).TotalSeconds < 6) summary = "World saved.";
        if (status.Extinct) summary = "The last Lume has died. This run has ended.";
        T("Status").ToolTip = T("Status").Text = summary;
        T("LastSave").Text = status.SavedTick < 0 ? "No save yet" :
            "Last save at " + Frame.Time(status.SavedTick) + " world time";
        T("Disk").Text = (status.DiskBytes / 1048576.0).ToString("0.00") + " MiB";
        Notes();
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
            var row = new DockPanel { Margin = new Thickness(0, 4, 0, 4) };
            row.Children.Add(new TextBlock { Text = Frame.Time(frame.Events[3 * i]), MinWidth = 83,
                Margin = new Thickness(0, 0, 10, 0), Foreground = Surface.Muted, FontSize = 12 });
            row.Children.Add(new TextBlock { Text = String.Format(names[kind], value),
                Foreground = kind == 2 ? Surface.White : Surface.Gold,
                TextWrapping = TextWrapping.Wrap, FontSize = 13 });
            notes.Children.Add(row);
        }
    }
}
