using System;
using System.Collections.Generic;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Automation;
using System.Windows.Controls;
using System.Windows.Controls.Primitives;
using System.Windows.Media;

internal sealed partial class Dashboard
{
    // Browsing old lives is local to this view. Only Follow changes the
    // selection shared with the map, Mind and Explore.
    int familyId, siblingPage, childPage;
    long familyTick = -1;
    FamilyBranch family;
    readonly List<int> branches = new List<int>();
    int FamilySelection { get { return frame.Selected != 0 ? frame.Selected : missingLume; } }
    int FamilyColumns { get { return Element("FamilyTree").ActualWidth >= 700 ? 5 : 3; } }

    void BindFamily()
    {
        Click("Family", OpenFamily);
        Click("FamilyBack", CloseFamily);
        Click("FamilyFounder", () => Branch(family.Root));
        Click("FamilyAncestor", () => Branch(family.Grandparent.Id));
        Click("FamilyPrevious", () => Branch(branches[branches.Count - 1], true));
        Click("FamilyFollow", () => {
            int id = familyId;
            CloseFamily();
            Select(id);
        });
        Click("FamilyMorePeers", () => { ++siblingPage; DrawFamily(); });
        Click("FamilyMoreChildren", () => { ++childPage; DrawFamily(); });
        Element("FamilyTree").SizeChanged += (sender, args) => {
            if (family != null && args.WidthChanged) DrawFamily();
        };
    }

    void OpenFamily()
    {
        if (FamilySelection <= 0 || mindOpen || familyId != 0) return;
        Branch(FamilySelection);
    }

    void Branch(int id, bool previous = false)
    {
        Run(null, async () => {
            Reply reply = await Call("Family", "", id);
            if (reply.Session != status.Session) return;
            if (previous) branches.RemoveAt(branches.Count - 1);
            else if (familyId != 0)
            {
                if (branches.Count == 32) branches.RemoveAt(0);
                branches.Add(familyId);
            }
            familyId = id;
            siblingPage = childPage = 0;
            PresentBranch(reply);
            Show("Observations", false);
            Show("FamilyPanel", true);
            ((ScrollViewer)Element("FamilyPanel")).ScrollToTop();
            ((ScrollViewer)Element("Viewport")).ScrollToTop();
            Display();
            Focus("FamilyBack");
        });
    }

    void ResetFamily()
    {
        familyId = 0;
        familyTick = -1;
        family = null;
        branches.Clear();
        Show("FamilyPanel", false);
        Show("Observations", true);
    }

    void CloseFamily()
    {
        ResetFamily();
        Display();
        Focus(inspectingLume && FamilySelection > 0 ? "Family" : "Map");
    }

    async Task ReadFamily()
    {
        int id = familyId;
        Reply reply = await Call("Family", "", id);
        if (familyId == id && reply.Session == status.Session) PresentBranch(reply);
    }

    void PresentBranch(Reply reply)
    {
        int id = reply.Focus;
        familyTick = reply.Tick;
        family = reply.Family;
        T("FamilyDate").Text = "Through " + Frame.Time(familyTick) + "  ·  Tick " + familyTick.ToString("N0");
        B("FamilyPrevious").IsEnabled = branches.Count > 0;
        Show("FamilyTree", family != null);
        Show("FamilyFounder", family != null && family.Root != id);
        Show("FamilyFollow", family != null && family.Subject.Death == 0);
        Show("FamilyAncestor", family != null && family.Grandparent != null && family.Grandparent.Id != family.Root);
        if (family == null)
        {
            Show("FamilyMoreChildren", false);
            Show("FamilyMorePeers", false);
            T("FamilyName").Text = "Lume #" + id;
            T("FamilyLine").Text = T("FamilyHint").Text = "";
            T("FamilySummary").Text = "No family record is available for this Lume.";
            return;
        }

        B("FamilyFounder").Content = "Founder #" + family.Root;
        B("FamilyFollow").Content = "Follow #" + id + " on map";
        if (family.Grandparent != null) B("FamilyAncestor").Content = "Grandparent #" + family.Grandparent.Id;
        T("FamilyName").Text = "Lume #" + id + "   ·   Generation " + family.Subject.Generation.ToString("N0");
        T("FamilyLine").Text = String.Format("Line #{0}   ·   {1:N0} alive of {2:N0}",
            family.Root, family.LineLiving, family.LineTotal);
        string descendants = family.LivingBelow == 1 ? "1 living descendant" :
            family.LivingBelow.ToString("N0") + " living descendants";
        if (family.Subject.Death != 0 && family.LivingBelow == 0) descendants = "Branch ended  ·  " + descendants;
        T("FamilySummary").Text = descendants +
            (family.Parent == null ? "" : "     ·     " + KinCount(family.Siblings, "sibling", "siblings")) +
            "     ·     " + KinCount(family.Children, "child", "children");
        T("FamilyHint").Text = "Select a relative to centre their branch. " +
            "Follow on map changes the selection for Simulate and Explore.";
        DrawFamily();
    }

    static string KinCount(Relative[] relatives, string one, string many)
    {
        if (relatives == null) return many + " unavailable";
        return relatives.Length == 1 ? "1 " + one : relatives.Length + " " + many;
    }

    void DrawFamily()
    {
        int columns = FamilyColumns;
        int centre = columns / 2;
        Show("FamilyParents", family.Parent != null);
        Show("FamilyUpper", family.Parent != null);
        Show("FamilyOrigin", family.Parent == null);
        if (family.Parent != null) Tier("FamilyParents", new[] { family.Parent }, "Parent");

        // Keep the selected life beneath the parent and above its own
        // children. Only the neighbouring siblings change when paging.
        var peers = new Relative[columns];
        peers[centre] = family.Subject;
        Relative[] siblings = FamilyPage("FamilyMorePeers", "Siblings", family.Siblings, columns - 1, ref siblingPage);
        int offset = centre - (siblings.Length + 1) / 2;
        foreach (Relative sibling in siblings)
        {
            if (offset == centre) ++offset;
            peers[offset++] = sibling;
        }
        Tier("FamilyPeers", peers, "Sibling");
        if (family.Parent != null) ConnectTier("FamilyUpper", peers);

        Relative[] children = FamilyPage("FamilyMoreChildren", "Children", family.Children, columns, ref childPage);
        bool any = children.Length > 0;
        Show("FamilyChildren", any);
        Show("FamilyLower", any);
        Show("FamilyEmpty", !any);
        if (any)
        {
            Tier("FamilyChildren", children, "Child");
            ConnectTier("FamilyLower", children);
        }
        else T("FamilyEmpty").Text = family.Children == null ? "Child records unavailable" :
            family.Subject.Death == 0 ? "No children yet" : "No children recorded";
    }

    Relative[] FamilyPage(string name, string group, Relative[] lives, int size, ref int pageIndex)
    {
        int count = lives == null ? 0 : lives.Length;
        Show(name, count > size);
        if (count <= size)
        {
            pageIndex = 0;
            return lives ?? new Relative[0];
        }
        int pages = (count + size - 1) / size;
        pageIndex %= pages;
        B(name).Content = group + "   " + (pageIndex + 1) + " / " + pages + "   →";
        int start = pageIndex * size;
        var page = new Relative[Math.Min(size, count - start)];
        Array.Copy(lives, start, page, 0, page.Length);
        return page;
    }

    void Tier(string name, Relative[] lives, string relation)
    {
        var tier = (UniformGrid)Element(name);
        // Reuse controls so a live update does not discard keyboard focus.
        while (tier.Children.Count < lives.Length)
        {
            var button = new Button { Height = 88, MaxWidth = 178, Padding = new Thickness(2, 1, 2, 1) };
            button.Click += delegate {
                if (!busy && !finished && (int)button.Tag != familyId) Branch((int)button.Tag);
            };
            tier.Children.Add(button);
        }
        while (tier.Children.Count > lives.Length) tier.Children.RemoveAt(tier.Children.Count - 1);
        tier.Columns = lives.Length;
        for (int i = 0; i < lives.Length; ++i)
        {
            var button = (Button)tier.Children[i];
            Relative life = lives[i];
            button.Visibility = life == null ? Visibility.Hidden : Visibility.Visible;
            if (life == null) continue;
            bool centre = life.Id == familyId;
            string label = centre ? "Selected" : relation;
            string title = "#" + life.Id + "  ·  G" + life.Generation;
            string start = (life.Generation == 1 ? "Joined " : "Born ") + Frame.Time(life.Entered);
            string end = life.Death == 0 ? "Alive" : "Died " + Frame.Time(life.Death);
            string description = label + " " + title + ". " + start + ". " + end;
            if (AutomationProperties.GetName(button) == description) continue;
            AutomationProperties.SetName(button, description);
            button.Tag = life.Id;
            button.ToolTip = description + ". Entry tick " + life.Entered +
                (life.Death == 0 ? "" : ", death tick " + life.Death);
            button.Background = centre ? Highlight : Normal;
            button.BorderBrush = centre ? Surface.Gold : Surface.GridLine;
            button.Focusable = !centre;
            button.Cursor = centre ? System.Windows.Input.Cursors.Arrow : System.Windows.Input.Cursors.Hand;
            var text = new StackPanel();
            text.Children.Add(CardLine(label, centre ? Surface.Gold : Surface.Muted, 12));
            text.Children.Add(CardLine(title, Surface.White, 15));
            text.Children.Add(CardLine(start, Surface.Muted, 12));
            text.Children.Add(CardLine(end, life.Death == 0 ? Surface.Mint : Surface.Muted, 12));
            button.Content = new Viewbox { Child = text, StretchDirection = StretchDirection.DownOnly };
        }
    }

    static TextBlock CardLine(string text, Brush ink, int size)
    {
        return new TextBlock { Text = text, TextAlignment = TextAlignment.Center, Foreground = ink, FontSize = size };
    }

    void ConnectTier(string name, Relative[] lives)
    {
        var links = (Grid)Element(name);
        int first = Array.FindIndex(lives, life => life != null);
        int last = Array.FindLastIndex(lives, life => life != null);
        int count = lives.Length;
        string shape = first + "-" + last + "-" + count;
        if ((string)links.Tag == shape) return;
        links.Tag = shape;
        links.Children.Clear();
        links.ColumnDefinitions.Clear();
        // Two equal columns per card put its centre on a grid line.
        for (int i = 0; i < 2 * count; ++i) links.ColumnDefinitions.Add(new ColumnDefinition());
        AddStem(links, count, VerticalAlignment.Top);
        for (int i = first; i <= last; ++i) AddStem(links, 2 * i + 1, VerticalAlignment.Bottom);
        if (last == first) return;
        var line = new Border { Background = Surface.Muted, Height = 2 };
        Grid.SetColumn(line, 2 * first + 1);
        Grid.SetColumnSpan(line, 2 * (last - first));
        links.Children.Add(line);
    }

    static void AddStem(Grid links, int column, VerticalAlignment alignment)
    {
        var line = new Border { Background = Surface.Muted, Width = 2, Height = 12,
            HorizontalAlignment = HorizontalAlignment.Left, VerticalAlignment = alignment };
        Grid.SetColumn(line, column);
        links.Children.Add(line);
    }
}
