using System;
using System.IO;
using System.Windows;
using System.Windows.Automation;
using System.Windows.Controls;
using System.Windows.Controls.Primitives;
using System.Windows.Input;
using System.Windows.Media;

internal sealed partial class Dashboard
{
    ListBox worlds;

    void LayoutLibrary(bool compact)
    {
        bool populated = worlds.Items.Count > 0;
        Show("LibraryHead", !compact && populated);
        Show("LibraryBanner", populated);
        Show("LibraryArt", populated && !compact);
        Show("OpenHint", populated && !compact);
        Show("Worlds", populated);
        Show("Open", populated);
        Show("DeleteWorld", populated);
        Element("Browser").Margin = new Thickness(compact ? 18 : 40, 16, compact ? 18 : 40, 16);
        Element("EmptyArt").Margin = compact ? new Thickness(0,0,0,20) : new Thickness(0,0,48,0);
        Element("EmptyArt").MaxHeight = compact ? 112 : 234;
        Grid.SetColumnSpan(Element("EmptyArt"), compact ? 2 : 1);
        Grid.SetColumn(Element("EmptyActions"), compact ? 0 : 1);
        Grid.SetColumnSpan(Element("EmptyActions"), compact ? 2 : 1);
        Grid.SetRow(Element("EmptyActions"), compact ? 1 : 0);
        foreach (ListBoxItem item in worlds.Items)
        {
            var content = (Grid)item.Content;
            content.Children[0].Visibility = compact ? Visibility.Collapsed : Visibility.Visible;
            content.Children[1].Visibility = compact ? Visibility.Visible : Visibility.Collapsed;
        }
    }

    void BindLibrary()
    {
        worlds = (ListBox)Element("Worlds");
        // Match the row's 18-unit padding and two-unit focus outline. The
        // viewport excludes any vertical scrollbar from the header width.
        worlds.AddHandler(ScrollViewer.ScrollChangedEvent, new ScrollChangedEventHandler(
            delegate(object sender, ScrollChangedEventArgs args) {
                if (args.ViewportWidth <= 40) return;
                Element("LibraryHead").HorizontalAlignment = HorizontalAlignment.Left;
                Element("LibraryHead").Width = args.ViewportWidth - 40;
            }));
        Click("Load", Browse);
        Click("EmptyNew", () => StartWorld(true));
        Click("EmptyQuick", () => StartWorld(false));
        Click("Back", () => Page("Home", "Load"));
        Click("Open", OpenSelected);
        Click("DeleteWorld", DeleteSelected);
        worlds.MouseDoubleClick += delegate(object sender, MouseButtonEventArgs args) {
            if (ItemsControl.ContainerFromElement(worlds, args.OriginalSource as DependencyObject) is ListBoxItem)
                OpenSelected();
        };
        worlds.KeyDown += delegate(object sender, KeyEventArgs args) {
            if (args.Key != Key.Enter) return;
            args.Handled = true;
            OpenSelected();
        };
        Click("HomeSettings", EditSettings);
        Click("GameSettings", EditSettings);
        Click("Apply", Apply);
        Click("CancelSettings", EndSettings);
    }

    ListBoxItem Preview(WorldInfo world)
    {
        var fields = new[] { world.Name, Frame.Time(world.Tick), world.Population.ToString("N0"),
            world.Depth.ToString("N0"), world.PlayedUtc.ToLocalTime().ToString("g") };
        var row = new UniformGrid { Columns = fields.Length };
        foreach (string value in fields)
        {
            row.Children.Add(new TextBlock {
                Text = value, ToolTip = value, Margin = new Thickness(0, 0, row.Children.Count == 4 ? 23 : 8, 0),
                FontSize = row.Children.Count == 0 ? 15 : 14,
                FontWeight = row.Children.Count == 0 ? FontWeights.SemiBold : FontWeights.Normal,
                TextTrimming = TextTrimming.CharacterEllipsis, VerticalAlignment = VerticalAlignment.Center,
                Foreground = row.Children.Count == 0 ? Surface.Mint : Surface.White
            });
        }
        var content = new Grid();
        content.Children.Add(row);
        string details = String.Format("Age {1}   ·   Population {2}   ·   Deepest generation {3}\nLast played {4}", fields);
        var compact = new StackPanel { Margin = new Thickness(0,0,22,0) };
        compact.Children.Add(new TextBlock { Text = fields[0], Foreground = Surface.Mint,
            FontWeight = FontWeights.SemiBold, Margin = new Thickness(0, 0, 0, 4) });
        compact.Children.Add(new TextBlock { Text = details, Foreground = Surface.White,
            TextWrapping = TextWrapping.Wrap });
        content.Children.Add(compact);
        var item = new ListBoxItem { Content = content, Tag = world };
        AutomationProperties.SetName(item, fields[0] + ", " + details);
        return item;
    }

    void Browse() { RefreshLibrary(null); }

    void DeleteSelected()
    {
        var item = worlds.SelectedItem as ListBoxItem;
        if (item == null) return;
        var world = (WorldInfo)item.Tag;
        Confirm("Delete " + world.Name + "?",
            "This permanently deletes the saved world and its recovery copy. You can’t undo this.",
            "Delete world", () => RefreshLibrary(world));
    }

    void RefreshLibrary(WorldInfo remove)
    {
        Run(remove == null ? "Finding your saved worlds…" : "Deleting " + remove.Name + "…", async () => {
            if (remove != null) await Call("Delete", remove.DeleteKey);
            Reply list = await Call("List");
            Accept(list);
            Inform("");
            worlds.Items.Clear();
            foreach (WorldInfo world in list.Worlds) worlds.Items.Add(Preview(world));
            bool any = worlds.Items.Count > 0;
            T("LoadHint").Text = any && worlds.Items.Count > 1
                ? worlds.Items.Count + " worlds, most recently played first. Each opens paused in Simulate."
                : "Return to your saved world, paused in Simulate.";
            B("Open").IsEnabled = any;
            Show("Empty", !any);
            if (any)
            {
                worlds.SelectedIndex = 0;
                worlds.ScrollIntoView(worlds.SelectedItem);
            }
            Page("Browser", any ? "Worlds" : "EmptyNew");
        });
    }

    void OpenSelected()
    {
        var item = worlds.SelectedItem as ListBoxItem;
        if (item == null) return;
        Run("Opening your world paused…", async () => {
            Accept(await Call("Load", ((WorldInfo)item.Tag).Id));
            await ReadFrame();
            Page("Live", "Pause");
        });
    }

    // Only desktop preferences live here. The engine owns every world file.
    sealed class Preferences
    {
        internal bool Awake = true, Zoom, SeenMind;
        internal string Close = "Ask", Size = "Fullscreen";
    }

    static readonly string[] CloseOptions = { "Ask", "Tray", "Quit" };
    static readonly string[] Sizes = { "Small", "Medium", "Large", "Wide", "Fullscreen" };
    static readonly string[] DisplayArguments = { "-ResX=1024 -ResY=640", "-ResX=1280 -ResY=720",
        "-ResX=1440 -ResY=900", "-ResX=1920 -ResY=1080" };
    Preferences preferences;
    string SettingsPath { get { return Path.Combine(folder, "Desktop.settings"); } }

    void ReadSettings()
    {
        var saved = new Preferences();
        if (File.Exists(SettingsPath))
        {
            foreach (var line in File.ReadAllLines(SettingsPath))
            {
                if (line == "AllowSleep") saved.Awake = false;
                if (line == "LargerText") saved.Zoom = true;
                if (line == "SeenMind") saved.SeenMind = true;
                if (Array.IndexOf(CloseOptions, line) >= 0) saved.Close = line;
                if (Array.IndexOf(Sizes, line) >= 0) saved.Size = line;
            }
        }
        SetPreferences(saved);
    }

    void SetPreferences(Preferences value)
    {
        preferences = value;
        double zoom = value.Zoom ? 1.25 : 1;
        Element("ContentArea").LayoutTransform = new ScaleTransform(zoom, zoom);
        Element("ClosingChoice").LayoutTransform = new ScaleTransform(zoom, zoom);
        Element("Confirmation").LayoutTransform = new ScaleTransform(zoom, zoom);
        Element("GuideCard").LayoutTransform = new ScaleTransform(zoom, zoom);
        Element("Extinction").LayoutTransform = new ScaleTransform(zoom, zoom);
        FitPage();
    }

    void Store(Preferences value)
    {
        Directory.CreateDirectory(folder);
        string temp = SettingsPath + ".tmp";
        File.WriteAllLines(temp, new[] { value.Awake ? "KeepAwake" : "AllowSleep",
            value.Zoom ? "LargerText" : "StandardText", value.Close, value.Size,
            value.SeenMind ? "SeenMind" : "NewToMind" });
        if (File.Exists(SettingsPath)) File.Replace(temp, SettingsPath, null);
        else File.Move(temp, SettingsPath);
        SetPreferences(value);
    }

    ToggleButton Option(string name) { return (ToggleButton)Element(name); }

    void EditSettings()
    {
        Option("Awake").IsChecked = preferences.Awake;
        Option("Zoom").IsChecked = preferences.Zoom;
        Option(preferences.Close).IsChecked = true;
        Option(preferences.Size).IsChecked = true;
        Page("Settings", "Awake");
    }

    void EndSettings()
    {
        if (Active) Page("Live", "GameSettings");
        else Page("Home", "HomeSettings");
    }

    void Apply()
    {
        var updated = new Preferences {
            SeenMind = preferences.SeenMind,
            Awake = Option("Awake").IsChecked == true,
            Zoom = Option("Zoom").IsChecked == true,
            Close = Array.Find(CloseOptions, name => Option(name).IsChecked == true),
            Size = Array.Find(Sizes, name => Option(name).IsChecked == true)
        };
        Run("Applying settings…", async () => {
            Store(updated);
            Accept(await Call("Awake", "", updated.Awake ? 1 : 0));
            Inform("");
            EndSettings();
            if (Active) await ReadFrame();
        });
    }
}
