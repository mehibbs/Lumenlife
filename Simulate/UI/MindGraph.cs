using System;
using System.Collections.Generic;
using System.Globalization;
using System.Windows;
using System.Windows.Automation;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Animation;

internal sealed class MindGraph : FrameworkElement
{
    // First 50 node IDs are shared with the inspector. The two remaining
    // groups repeat a cell's prior value or show a separate hand feature.
    const int Critic = 4, Memory = 5, Grip = 15, Sense = 18, Before = 50, Hand = MindLabels.HandStart, Count = 82;
    readonly Point[] points = new Point[Count];
    readonly float[] values = new float[Count];
    readonly bool[] changed = new bool[Count];
    readonly List<Wire> wires = new List<Wire>(696);
    readonly Dictionary<string, Caption> captions = new Dictionary<string, Caption>();
    Size drawnSize;
    DrawingGroup backdrop, flash;
    MindSample reading;
    int selected = -1, hover = -1;
    double split, inputX, cellX, outputX, handX, font, step;
    bool narrow, pulse;
    internal event Action<int> Picked;

    static readonly CultureInfo Culture = CultureInfo.InvariantCulture;
    static readonly Typeface Face = new Typeface("Segoe UI Semibold");
    static readonly Brush Ink = Paint(0x0D212B), Text = Paint(0xE0EFF4), Muted = Paint(0xA3C1CA),
        Dim = Paint(0x76939E), Positive = Paint(0x79E3CB), Negative = Paint(0xFFC475),
        Accent = Paint(0xABDAFF), Halo = Paint(0x84C4FA, 51);
    static readonly Pen Rule = Stroke(Paint(0x38515D), 1), Rim = Stroke(Dim, 1),
        Highlight = Stroke(Accent, 1.6), Glow = Stroke(Text, 1.4),
        Dormant = Stroke(Paint(0xA2C4D3, 18), .7);
    static readonly Pen[] Overview = Pens(false), Traced = Pens(true);

    static Brush Paint(int rgb, byte alpha = 255)
    {
        var brush = new SolidColorBrush(Color.FromArgb(alpha, (byte)(rgb >> 16), (byte)(rgb >> 8), (byte)rgb));
        brush.Freeze();
        return brush;
    }

    static Pen Stroke(Brush brush, double width)
    {
        var pen = new Pen(brush, width);
        pen.Freeze();
        return pen;
    }

    static Pen[] Pens(bool focused)
    {
        var pens = new Pen[32];
        for (int i = 0; i < pens.Length; i++)
        {
            double level = (i % 16) / 15.0;
            byte alpha = (byte)(focused ? 52 + 200 * level : 6 + 173 * level * level);
            pens[i] = Stroke(Paint(i < 16 ? 0x79E3CB : 0xFFC475, alpha), .65 + (focused ? 2.6 : 1.45) * level);
        }
        return pens;
    }

    internal MindGraph()
    {
        ClipToBounds = true;
        AutomationProperties.SetName(this, "Decision network. Choose a signal in the inspector to trace it.");
        IsVisibleChanged += delegate {
            if (!IsVisible) StopPulse();
            else if (reading != null || backdrop != null) InvalidateVisual();
        };
    }

    internal void Present(MindSample sample, int target, bool animate)
    {
        if (!animate || sample == null) StopPulse();
        if (reading == sample && selected == target) return;
        pulse = animate && IsVisible && reading != null && sample != null && reading.Id == sample.Id &&
                sample.Ordinal == reading.Ordinal + 1 && selected == target;
        reading = sample;
        selected = target;
        if (sample != null)
        {
            for (int id = 0; id < Count; ++id)
            {
                float value = Reading(id);
                changed[id] = values[id] != value;
                values[id] = value;
            }
        }
        else { hover = -1; hoveredLabel = null; }
        UpdateTip();
        if (IsVisible) InvalidateVisual();
    }

    float Reading(int id)
    {
        if (id < Critic) return reading.Preference[id];
        if (id == Critic) return reading.Baseline;
        if (id < Grip) return reading.Memory[id - Memory];
        if (id >= Sense && id < Before) return reading.Inputs[id - Sense];
        if (id >= Before && id < Hand) return reading.Previous[id - Before];
        if (reading.HandDecisions == 0) return 0;
        if (id >= Hand) return reading.HandInputs[id - Hand];
        if (id == Grip) return reading.GripPreference;
        // The two auxiliary drives are sums before exploration. Neither
        // their noisy samples nor the eventual blend are recorded here.
        float sum = 0;
        for (int i = 0; i < 22; i++) sum += reading.HandInputs[i] * reading.Palm[22 * (id - Grip) + i];
        return sum;
    }

    void StopPulse()
    {
        pulse = false;
        if (flash == null) return;
        flash.BeginAnimation(DrawingGroup.OpacityProperty, null);
        flash = null;
    }

    struct Wire
    {
        internal int From, To, Index;
        internal StreamGeometry Path;
    }

    void Connect(DrawingContext dc, int from, int to, int index)
    {
        var path = new StreamGeometry();
        Point a = points[from], b = points[to];
        double dx = b.X - a.X;
        using (var pen = path.Open())
        {
            pen.BeginFigure(a, false, false);
            if (from >= Sense && from < Before && to <= Critic)
            {
                // Route the direct sensory connections over the current cells.
                double lane = 26 + (from - Sense) * .52 + to * 2.4;
                pen.BezierTo(new Point(a.X + dx * .16, a.Y), new Point(cellX - dx * .24, lane),
                             new Point(cellX, lane), true, false);
                pen.BezierTo(new Point(cellX + dx * .18, lane), new Point(b.X - dx * .11, b.Y), b, true, false);
            }
            else if (from >= Before && from < Hand)
            {
                pen.BezierTo(new Point(a.X, a.Y + (b.Y - a.Y) * .56),
                             new Point(a.X + dx * .27 - (dx < 0 ? -15 : 15), b.Y), b, true, false);
            }
            else
            {
                pen.BezierTo(new Point(a.X + dx * .42, a.Y), new Point(b.X - dx * .42, b.Y), b, true, false);
            }
        }
        path.Freeze();
        wires.Add(new Wire { From = from, To = to, Index = index, Path = path });
        dc.DrawGeometry(null, Dormant, path);
    }

    void Layout()
    {
        double w = ActualWidth, h = ActualHeight;
        narrow = w < 590;
        font = Math.Min(15, Math.Max(11, w / 58));
        split = w * (narrow ? .735 : .715);
        inputX = narrow ? 53 : w * .15;
        outputX = split - (narrow ? 65 : Math.Max(80, font * 7));
        cellX = (inputX + outputX) / 2;
        handX = split + (narrow ? 12 : 2 * font + 6);
        step = (h - 85) / 32;
        for (int i = 0; i < 32; ++i)
            points[Sense + i] = new Point(inputX, 31 + step * (i + .5));
        for (int i = 0; i < 10; ++i)
        {
            points[Memory + i] = new Point(cellX, 59 + (h - 122) * (i + .5) / 10);
            points[Before + i] = new Point(inputX + 21 + (outputX - inputX - 20) * i / 9, h - 36);
        }
        for (int i = 0; i <= Critic; ++i)
            points[i] = new Point(outputX, 36 + (h - 88) * (i + .5) / 5);
        points[Critic] = new Point(outputX, h - 60);
        for (int i = 0; i < 22; ++i)
            points[Hand + i] = new Point(handX, 32 + (h - 48) * (i + .5) / 22);
        for (int i = 0; i < 3; ++i)
            points[Grip + i] = new Point(w - (narrow ? 30 : font * 7.6), 32 + (h - (narrow ? 84 : 48)) * (i + .5) / 3);

        captions.Clear();
        helpRegions.Clear();
        hover = -1;
        hoveredLabel = null;
        UpdateTip();
        wires.Clear();
        backdrop = new DrawingGroup();
        using (var dc = backdrop.Open())
        {
            dc.DrawRectangle(Ink, null, new Rect(RenderSize));
            dc.DrawLine(Rule, new Point(split, 6), new Point(split, h - 6));
            Labels(dc);
            for (int to = 0; to < Grip; ++to)
            {
                int row = to < Critic ? to : (to == Critic ? 0 : to - Memory);
                for (int i = 0; i < 42; ++i)
                {
                    int from = i < 32 ? Sense + i : (to < Memory ? Memory : Before) + i - 32;
                    Connect(dc, from, to, row * 42 + i);
                }
            }
            for (int row = 0; row < 3; ++row)
                for (int i = 0; i < 22; ++i)
                    Connect(dc, Hand + i, Grip + row, 22 * row + i);
        }
        backdrop.Freeze();
    }

    struct Caption
    {
        internal Brush Colour;
        internal FormattedText Text;
    }

    void Label(DrawingContext dc, string text, Brush colour, double x, double y, double align = .5)
    {
        Caption caption;
        if (!captions.TryGetValue(text, out caption) || caption.Colour != colour)
        {
            double size = colour == Ink ? Math.Min(11, font) : font;
            caption.Colour = colour;
            caption.Text = new FormattedText(text, Culture, FlowDirection.LeftToRight, Face, size, colour,
                                             VisualTreeHelper.GetDpi(this).PixelsPerDip);
            captions[text] = caption;
        }
        dc.DrawText(caption.Text, new Point(Math.Round(x - align * caption.Text.Width),
                                            Math.Round(y - caption.Text.Height / 2)));
    }

    void Labels(DrawingContext dc)
    {
        double w = ActualWidth;
        CaptionHelp(dc, "Senses", Text, inputX / 2, 12, MindHelp.Senses);
        CaptionHelp(dc, "Memory now", Text, cellX, 12, MindHelp.Memory);
        CaptionHelp(dc, "Preferences", Text, outputX + 15, 12, MindHelp.Preferences);
        CaptionHelp(dc, "Memory before", Muted, cellX + 8, ActualHeight - 12, MindHelp.Before);
        string title = narrow ? "Hand" : "Hand controller";
        CaptionHelp(dc, title, Text, (split + w) / 2, 12, MindHelp.Hand);

        string[] groups = { "Body", "Food", "Pearl", "Peer", "Light", narrow ? "Social" : "Relations",
            narrow ? "Speed" : "Velocity", narrow ? "Alerts" : "Alarm & flash",
            "Shore", narrow ? "Move" : "Last move", narrow ? "Near" : "Contact", "Trails" };
        int[] start = { 0, 2, 5, 8, 12, 14, 17, 19, 21, 24, 26, 28, 32 };
        for (int i = 0; i < groups.Length; i++)
        {
            double y = 31 + start[i] * step;
            double end = 31 + start[i + 1] * step;
            CaptionHelp(dc, groups[i], Muted, inputX - 17, (y + end) / 2, MindHelp.Groups[i], 1);
            dc.DrawLine(Rule, new Point(inputX - 12, y + 2), new Point(inputX - 12, end - 2));
        }
        double divider = (points[3].Y + points[Critic].Y) / 2;
        dc.DrawLine(Rule, new Point(outputX - 22, divider - 12), new Point(split - 6, divider - 12));
        CaptionHelp(dc, "Forecast", Accent, outputX + 15, divider, MindHelp.Critic);
        for (int i = 0; i <= Critic; ++i)
            Label(dc, MindLabels.Target(i), Text, outputX + 15, points[i].Y - 8, 0);
        if (!narrow)
        {
            for (int i = Grip; i < Sense; ++i)
                Label(dc, MindLabels.Target(i), Text, points[i].X + 15, points[i].Y - 8, 0);
            dc.PushTransform(new RotateTransform(-90));
            HandGroup(dc, "Frond", 0, 7);
            HandGroup(dc, "Body", 8, 11);
            HandGroup(dc, "Memory", 12, 21);
            dc.Pop();
        }
    }

    void HandGroup(DrawingContext dc, string title, int start, int end)
    {
        double first = points[Hand + start].Y, last = points[Hand + end].Y;
        string help = start == 0 ? "What the hand senses about nearby fronds, including distance, wetness, connections and load." :
            start == 8 ? "The hand’s bias, energy, reach and strength inputs." :
            "The ten updated memory values from the main network also feed the hand.";
        CaptionHelp(dc, title, Muted, -(first + last) / 2, split + font * .8, help, .5, true);
        dc.DrawLine(Rule, new Point(-first, handX - 11), new Point(-last, handX - 11));
    }

    void Contributions(DrawingContext dc)
    {
        foreach (Wire wire in wires)
        {
            if (selected >= 0 && (selected >= Sense ? wire.From : wire.To) != selected) continue;
            if (wire.To >= Grip && reading.HandDecisions == 0) continue;
            float[] weights = wire.To < Critic ? reading.Motors : wire.To == Critic ? reading.Critic :
                              wire.To < Grip ? reading.Hidden : reading.Palm;
            float term = values[wire.From] * weights[wire.Index];
            if (term == 0) continue;
            int level = Math.Min(15, (int)(Math.Sqrt(Math.Abs(term)) * 26));
            // Every path already exists in the frozen underlay. Highlight even
            // the smallest non-zero products when tracing one unit.
            if (selected < 0 && level < 4) continue;
            Pen stroke = (selected < 0 ? Overview : Traced)[level + (term < 0 ? 16 : 0)];
            dc.DrawGeometry(null, stroke, wire.Path);
            if (selected >= 0 && level >= 5)
            {
                Point origin = points[selected >= Sense ? wire.To : wire.From];
                double shift = selected >= Sense ? -17 : 16;
                if (wire.From >= Before && wire.From < Hand)
                    origin.Offset(0, -15);
                else origin.Offset(shift, 0);
                Sign(dc, origin, term, 4.2);
            }
        }
    }

    static Brush Tint(float value)
    {
        return value > 0 ? Positive : value < 0 ? Negative : Dim;
    }

    static void Sign(DrawingContext dc, Point p, float value, double radius)
    {
        dc.DrawEllipse(Ink, null, p, radius, radius);
        Brush brush = Tint(value);
        dc.DrawRectangle(brush, null, new Rect(p.X - 3, p.Y - .75, 6, 1.5));
        if (value > 0) dc.DrawRectangle(brush, null, new Rect(p.X - .75, p.Y - 3, 1.5, 6));
    }

    static string Signed(float value)
    {
        return value.ToString("+0.00;−0.00;0.00", Culture);
    }

    void DrawNode(DrawingContext dc, int id)
    {
        Point p = points[id];
        bool memory = (id >= Memory && id < Grip) || (id >= Before && id < Hand);
        bool output = id < Memory || (id >= Grip && id < Sense);
        bool asleep = reading.HandDecisions == 0 && ((id >= Grip && id < Sense) || id >= Hand);
        float value = values[id];
        double magnitude = Math.Min(1, Math.Abs(value));
        double r = output ? 10 : memory ? 8.4 : id >= Hand ? 4.5 : Math.Min(5, step * .41);
        if (id == selected || id == hover || (id >= Before && id < Hand && selected == Memory + id - Before))
            dc.DrawEllipse(Halo, Highlight, p, r + 2.5, r + 2.5);
        dc.DrawEllipse(Ink, asleep ? Rule : Rim, p, r, r);
        if (!memory && !asleep && magnitude > 0)
        {
            double fill = (output ? 5 : 1) + (r - (output ? 5 : 1)) * Math.Sqrt(magnitude);
            dc.DrawEllipse(Tint(value), null, p, fill, fill);
        }
        if (memory)
        {
            double ring = 6.4 + 2.6 * magnitude;
            dc.DrawEllipse(Tint(value), null, p, ring, ring);
            Label(dc, (id - (id >= Before ? Before : Memory) + 1).ToString(Culture), Ink, p.X, p.Y - .5);
        }
        if (narrow && id >= Grip && id < Sense)
        {
            dc.DrawRectangle(Ink, null, new Rect(p.X - 20, p.Y + 12, 40, asleep ? 16 : 34));
            Label(dc, id == Grip ? MindLabels.Target(id) : MindLabels.Target(id - Grip - 1),
                  Text, p.X, p.Y + 20);
        }
        if (output && !asleep)
        {
            if (value != 0) Sign(dc, p, value, 5);
            if (id <= Critic || !narrow) Label(dc, Signed(value), Tint(value), p.X + 15, p.Y + 8, 0);
            else Label(dc, Signed(value), Tint(value), p.X, p.Y + 37);
        }
    }

    protected override void OnRender(DrawingContext dc)
    {
        if (reading == null || ActualWidth < 380 || ActualHeight < 310) return;
        if (backdrop == null || drawnSize != RenderSize)
        {
            drawnSize = RenderSize;
            Layout();
        }
        // Keep the dynamic numeric glyph cache bounded even on very long runs.
        if (captions.Count > 256) captions.Clear();
        dc.DrawDrawing(backdrop);
        Contributions(dc);
        for (int i = 0; i < Count; ++i) DrawNode(dc, i);
        if (reading.HandDecisions == 0)
            Label(dc, "Inactive", Muted, (split + ActualWidth) / 2, ActualHeight - 12);

        DrawTip(dc);
        if (!pulse) return;
        pulse = false;
        // One compositor fade for all changed readings. Never queue frames
        // across skipped decisions or attach to CompositionTarget.Rendering.
        flash = new DrawingGroup { Opacity = 0 };
        using (var glints = flash.Open())
            for (int i = 0; i < Count; ++i)
                if (changed[i])
                {
                    double r = i < Sense || (i >= Before && i < Hand) ? 10 : 5;
                    glints.DrawEllipse(null, Glow, points[i], r, r);
                }
        var fade = new DoubleAnimation(.8, 0, TimeSpan.FromMilliseconds(190)) { FillBehavior = FillBehavior.Stop };
        flash.BeginAnimation(DrawingGroup.OpacityProperty, fade);
        dc.DrawDrawing(flash);
    }

    int Hit(Point p)
    {
        if (reading == null || backdrop == null || p.X < 0 || p.Y < 0) return -1;
        for (int id = 0; id < Count; id++)
        {
            Point node = points[id];
            if (id < Memory && p.X >= node.X - 13 && p.X < split && Math.Abs(p.Y - node.Y) <= 18) return id;
            if (id >= Grip && id < Sense && p.X >= node.X - (narrow ? 22 : 12) &&
                p.Y >= node.Y - 16 && p.Y <= node.Y + (narrow ? 43 : 16)) return id;
            if (id >= Sense && id < Before && Math.Abs(p.X - inputX) < 10 &&
                Math.Abs(p.Y - node.Y) <= step / 2) return id;
            if (id >= Hand && Math.Abs(p.X - handX) < 10 &&
                Math.Abs(p.Y - node.Y) < (ActualHeight - 48) / 44) return id;
            if (id >= Memory && id < Grip && (p - node).LengthSquared <= 110) return id;
            if (id >= Before && id < Hand && (p - node).LengthSquared <= 72) return id;
        }
        return -1;
    }

    // The drawing is one WPF element. Keep a hit box for each caption so
    // moving between nearby labels changes the explanation without delay.
    sealed class HelpRegion
    {
        internal Rect Bounds;
        internal string Title, Help;
    }
    readonly List<HelpRegion> helpRegions = new List<HelpRegion>();
    readonly HelpRegion inactive = new HelpRegion { Title = "Inactive", Help = MindHelp.Inactive };
    HelpRegion hoveredLabel;
    string hintTitle, hintBody;
    Point hintAnchor;
    static readonly Brush HintBackground = Paint(0x173943), HintBorder = Paint(0x51818B);

    void CaptionHelp(DrawingContext dc, string title, Brush ink, double x, double y, string help,
                     double align = .5, bool rotated = false)
    {
        Label(dc, title, ink, x, y, align);
        var text = captions[title].Text;
        var bounds = new Rect(x - align * text.Width, y - text.Height / 2, text.Width, text.Height);
        if (rotated) bounds = new Rect(bounds.Top, -bounds.Right, bounds.Height, bounds.Width);
        bounds.Inflate(3, 2);
        helpRegions.Add(new HelpRegion { Bounds = bounds, Title = title, Help = help });
    }

    void UpdateTip()
    {
        Cursor = hover < 0 ? null : Cursors.Hand;
        if (hover < 0)
        {
            hintTitle = hoveredLabel == null ? null : hoveredLabel.Title;
            hintBody = hoveredLabel == null ? null : hoveredLabel.Help;
        }
        else
        {
            string name = hover < Before ? MindLabels.Target(hover) : hover < Hand ?
                MindLabels.Target(Memory + hover - Before) + " before" : "Hand input · " + MindLabels.Hand(hover - Hand);
            if (hover < Critic || hover == Grip) name += " preference";
            if (hover == Critic) name += " · Reward forecast";
            if (hover > Grip && hover < Sense) name += " sum";
            bool asleep = reading.HandDecisions == 0 && ((hover >= Grip && hover < Sense) || hover >= Hand);
            hintTitle = name + "   " + (asleep ? "Inactive" : values[hover].ToString("+0.0000;−0.0000;0.0000", Culture));
            hintBody = MindHelp.Unit(hover);
        }
        AutomationProperties.SetHelpText(this, hintBody ?? "");
    }

    void DrawTip(DrawingContext dc)
    {
        if (hintTitle == null) return;
        double dpi = VisualTreeHelper.GetDpi(this).PixelsPerDip;
        double inner = Math.Min(302, ActualWidth - 40);
        var title = new FormattedText(hintTitle, Culture, FlowDirection.LeftToRight, Face, 14, Positive, dpi);
        var body = new FormattedText(hintBody, Culture, FlowDirection.LeftToRight,
            new Typeface("Segoe UI"), 13, Text, dpi);
        title.MaxTextWidth = body.MaxTextWidth = inner;
        double width = Math.Max(title.Width, body.Width) + 24;
        double height = title.Height + body.Height + 23;
        double x = Math.Max(5, Math.Min(hintAnchor.X - width / 2, ActualWidth - width - 5));
        double y = hintAnchor.Y + 21;
        if (y + height > ActualHeight - 5) y = Math.Max(5, hintAnchor.Y - 21 - height);
        dc.DrawRoundedRectangle(HintBackground, new Pen(HintBorder, 1), new Rect(x, y, width, height), 7, 7);
        dc.DrawText(title, new Point(x + 12, y + 9));
        dc.DrawText(body, new Point(x + 12, y + 14 + title.Height));
    }

    void HoverAt(Point location)
    {
        int id = Hit(location);
        HelpRegion label = null;
        if (id < 0 && reading != null)
            foreach (var region in helpRegions)
                if (region.Bounds.Contains(location)) { label = region; break; }
        if (id < 0 && label == null && reading != null && reading.HandDecisions == 0 &&
            location.X > split && location.Y > ActualHeight - 24) label = inactive;
        if (hover == id && hoveredLabel == label) return;
        hover = id;
        hoveredLabel = label;
        hintAnchor = location;
        UpdateTip();
        if (IsVisible) InvalidateVisual();
    }

    protected override void OnMouseMove(MouseEventArgs e)
    {
        HoverAt(e.GetPosition(this));
    }

    protected override void OnMouseLeave(MouseEventArgs e)
    {
        HoverAt(new Point(-1, -1));
    }

    protected override void OnMouseLeftButtonDown(MouseButtonEventArgs e)
    {
        int id = Hit(e.GetPosition(this));
        if (id < 0 || Picked == null) return;
        if (id >= Before && id < Hand) id = Memory + id - Before;
        Picked(id);
        e.Handled = true;
    }
}
