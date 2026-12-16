using System;
using System.Globalization;
using System.Windows;
using System.Windows.Automation;
using System.Windows.Automation.Peers;
using System.Windows.Controls;
using System.Windows.Controls.Primitives;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Imaging;

internal static class Metric
{
    public const int Tick=0, Living=1, Lines=2, Depth=3, Era=4, Births=5, Deaths=6,
        Lessons=7, Links=8, Grips=9, Placements=10, Uses=11, Shared=12, Joins=13,
        Repairs=14, Ashore=15, Trait=16, Root=21, Family=22, Fronds=23, Level=24,
        Site=25, Useful=26, Breaks=27, Lives=28, Seed=29, Events=30, Spacing=31, Original=32,
        AgeTicks=37, Energy=38, Walking=39;
}

internal sealed class Frame
{
    internal readonly double[] Values = new double[40], Points = new double[448*6], Series = new double[2048*24];
    internal readonly int[] Events = new int[96];
    internal readonly byte[] Terrain = new byte[181*118];
    internal int Count, Selected;
    internal int Value(int key) { return (int)Values[key]; }
    internal long Tick { get; private set; }
    // The dashboard packet reserves 256 map positions, followed by fronds.
    // The population and charts describe the whole sea, even if it is larger.
    internal const int MapSlots = 256;
    internal int Visible { get { return Math.Min(MapSlots, Value(Metric.Living)); } }
    internal void Read(Reply reply)
    {
        Tick = reply.Tick;
        reply.Values.CopyTo(Values, 0);
        reply.Points.CopyTo(Points, 0);
        reply.Series.CopyTo(Series, 0);
        reply.Events.CopyTo(Events, 0);
        reply.Terrain.CopyTo(Terrain, 0);
        Count = reply.Count;
        if (SelectedIndex() < 0) Selected = 0;
    }
    internal static string Time(long tick)
    {
        long seconds = tick / 16, days = seconds / 86400;
        return (days > 0 ? days + "d " : "") + TimeSpan.FromSeconds(seconds % 86400).ToString(@"hh\:mm\:ss");
    }
    internal int SelectedIndex() { return IndexOf(Selected); }
    internal int IndexOf(int id)
    {
        if (id == 0) return -1;
        for (int i=0; i<Visible; ++i)
            if (Points[i*6+2] == id) return i;
        return -1;
    }
}

internal static class ChartHelp
{
    internal const string Inherited =
        "Each Lume inherits a version of its parent’s traits with small variations. Bars show the average strength among living Lumes, from 0 to 100%. The white marks show the founders’ averages.";
    internal const string Building =
        "Lumes can carry fallen leaves called fronds. Connections count joins still intact. Held counts fronds being carried.\n\n" +
        "Joins, shared uses and repairs are totals since the start. A shared use saved energy for another Lume. A repair reconnected a previously broken piece.";
    internal const string Range =
        "All time smooths nearby samples to show trends. Faint lines show the recorded values. Hover or click to read an individual sample.\n\n" +
        "Recent windows show every four-second sample from the last few minutes of world time, plus the present.";
    internal static readonly string[] TraitEffects = {
        "Fang helps a Lume take and keep more energy on contact. It costs energy to maintain and reduces the energy gained from lights and pearls.",
        "Armour reduces how much energy another Lume can drain on contact. Heavier armour slows the wearer down.",
        "Veil makes a slow Lume harder to spot, especially in shallow water. It costs energy to maintain and a bright signal can give the Lume away.",
        "Burst gives a Lume extra speed for a short time at high effort. It uses energy and leaves the Lume tired until it slows down.",
        "Scavenging helps a Lume detect and feed on remains. It costs energy to maintain and reduces the energy gained from lights and pearls."
    };
    static readonly string[] Modes = {
        "The solid line counts living Lumes. The dashed line counts founding families with at least one living member. The population can recover even as families disappear.",
        "Each row shows the average strength of one inherited trait among living Lumes at each sample. All rows share the same percentage scale. Gaps mean there were no living Lumes.",
        Building,
        "The solid line counts Lumes walking on land. The dashed line counts swimmers. Together they give the living population at that sample."
    };
    internal static string ForMode(int mode) { return Modes[mode]; }

    internal static void Attach(FrameworkElement element, string text)
    {
        if (element.ToolTip as string == text) return;
        element.ToolTip = text;
        ToolTipService.SetShowDuration(element, 30000);
        AutomationProperties.SetHelpText(element, text);
    }
}

internal sealed partial class Surface : FrameworkElement
{
    internal static readonly Brush Mint=Paint("#79E3CB"), Gold=Paint("#FFC475"),
        Blue=Paint("#80BDF6"), Muted=Paint("#A1B9C3"), White=Paint("#ECF5F6"),
        GridLine=Paint("#28404B"), Panel=Paint("#11252E");
    static readonly Brush[] TraitColours = {Mint, Gold, Blue, Paint("#C6A6FC"), Paint("#FF9F90")};
    static readonly string[] Traits = {"Fang","Armour","Veil","Burst","Scavenging"};
    static readonly Typeface Normal = new Typeface("Segoe UI");
    static readonly Typeface Bold = new Typeface("Segoe UI Semibold");
    internal static Brush Paint(string hex)
    {
        var brush = new SolidColorBrush((Color)ColorConverter.ConvertFromString(hex));
        brush.Freeze();
        return brush;
    }

    readonly Frame frame;
    readonly string name;
    DrawingContext canvas;
    double width, height, mouse = -1;
    protected override AutomationPeer OnCreateAutomationPeer()
    {
        return new FrameworkElementAutomationPeer(this);
    }

    internal int Mode;
    readonly ToolTip chartTip;
    internal bool Stacked;
    BitmapSource sea;
    double lastSeed = -1, lastLevel = -1;
    internal Surface(Frame f, string kind)
    {
        frame=f;
        name=kind;
        ClipToBounds=true;
        if (name == "Map")
        {
            MouseMove += delegate(object sender, MouseEventArgs args) {
                pointer = args.GetPosition(this);
                InvalidateVisual();
            };
            MouseLeave += delegate { pointer = null; InvalidateVisual(); };
        }
        if (name == "Chart") BindChart();
        if (name == "Chart" || name == "Genes")
        {
            // A single drawn surface contains all five rows. Keep the tip in
            // sync even when moving directly from one trait to the next.
            chartTip = new ToolTip { Placement = PlacementMode.Bottom };
            ToolTip = chartTip;
            ToolTipService.SetShowDuration(this, 30000);
            MouseMove += delegate(object sender, MouseEventArgs args) {
                UpdateChartTip(args.GetPosition(this).Y);
            };
            MouseLeave += delegate { UpdateChartTip(-1); };
            UpdateChartTip(-1);
            if (name == "Genes") AutomationProperties.SetHelpText(this, String.Join(" ", ChartHelp.TraitEffects));
        }
    }

    void UpdateChartTip(double y)
    {
        bool bars = name == "Genes";
        double firstY = bars ? 0 : top;
        double lastY = bars ? height : bottom;
        string help = bars ? ChartHelp.Inherited : ChartHelp.ForMode(Mode);
        if ((bars || Mode == 1) && y >= firstY && y < lastY)
        {
            int index = (int)((y - firstY) * Traits.Length / (lastY - firstY));
            help = ChartHelp.TraitEffects[index];
        }
        if (chartTip.Content as string != help) chartTip.Content = help;
    }

    protected override void OnRender(DrawingContext dc)
    {
        width=ActualWidth;
        height=ActualHeight;
        if (width<40 || height<20) return;
        canvas=dc;
        dc.DrawRectangle(Brushes.Transparent,null,new Rect(0,0,width,height));
        switch (name)
        {
            case "Stats": Stats(); break;
            case "Chart": Chart(); break;
            case "Map": Map(); break;
            case "Genes": Genes(); break;
            case "Builds": Builds(); break;
        }
        canvas=null;
    }

    double Text(string value, double x, double y, double size, Brush ink, bool bold=false, double anchor=0)
    {
        var text=new FormattedText(value,CultureInfo.CurrentCulture,FlowDirection.LeftToRight,
            bold?Bold:Normal,size,ink,VisualTreeHelper.GetDpi(this).PixelsPerDip);
        canvas.DrawText(text,new Point(x-anchor*text.Width,y));
        return text.Width;
    }
    void Line(double x1,double y1,double x2,double y2,Brush ink,double weight=1)
    {
        canvas.DrawLine(new Pen(ink,weight),new Point(x1,y1),new Point(x2,y2));
    }

    void Stats()
    {
        string[] labels={"Population","Deepest generation","Founding lines left","Births","Deaths","Lessons"};
        int[] keys={1,3,2,5,6,7};
        int columns = Stacked ? 3 : labels.Length;
        double col = width / columns;
        double rowHeight = Stacked ? height / 2 : height;
        if (Stacked) Line(14, rowHeight, width-14, rowHeight, GridLine);
        for(int i=0;i<labels.Length;i++)
        {
            double x = (i % columns) * col;
            double y = (i / columns) * rowHeight;
            if (i % columns != 0) Line(x, y + 14, x, y + rowHeight - 14, GridLine);
            double inset = col < 155 ? 9 : 15;
            Text(labels[i], x + inset, y + (Stacked ? 7 : 12), col < 155 ? 12 : 13, Muted);
            string number=frame.Values[keys[i]].ToString("N0");
            double size=Math.Min(26,(col-20)/(number.Length*.57));
            Text(number, x + inset, y + (Stacked ? 22 : 30), size, i==0 ? Mint : i==2 ? Gold : White, true);
        }
    }

    void Genes()
    {
        string[] details = new string[5];
        for(int i=0;i<5;i++)
        {
            double y=(i+.5)*height/5;
            details[i] = Traits[i] + " " + (frame.Visible > 0 ? frame.Values[Metric.Trait + i].ToString("0.#") + "%" : "no living Lumes") +
                ", founders " + frame.Values[Metric.Original + i].ToString("0.#") + "%";
            Text(Traits[i],0,y-9,12.5,White);
            double x=78, span=width-119;
            if(span<20) continue;
            Line(x,y,x+span,y,GridLine,6);
            double v=frame.Values[16+i];
            if(frame.Values[1]>0) Line(x,y,x+span*v/100,y,TraitColours[i],6);
            double mark=x+span*frame.Values[32+i]/100;
            Line(mark,y-6,mark,y+6,White,1.4);
            Text(frame.Values[1]==0?"—":v.ToString("0")+"%",width,y-9,12.5,White,true,1);
        }
        AutomationProperties.SetName(this, "Inherited traits. " + String.Join(". ", details));
    }

    void Builds()
    {
        string[] labels={"Connections now","Held now","Joins made","Shared uses","Repairs"};
        int held=0;
        for(int i=0;i<frame.Values[23];i++) if(frame.Points[(Frame.MapSlots+i)*6+5]>0) held++;
        int[] numbers={frame.Value(8),held,frame.Value(13),frame.Value(12),frame.Value(14)};
        for(int i=0;i<5;i++)
        {
            double y=(i+.5)*height/5;
            Text(labels[i],0,y-9,12.5,i<2?White:Muted);
            Text(numbers[i].ToString("N0"),width,y-10,14,i<2?Gold:White,true,1);
            labels[i] += " " + numbers[i].ToString("N0");
        }
        AutomationProperties.SetName(this, "Building. " + String.Join(". ", labels));
    }

}
