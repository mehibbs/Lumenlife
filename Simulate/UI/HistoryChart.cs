using System;
using System.Text;
using System.Windows;
using System.Windows.Automation;
using System.Windows.Media;

internal sealed partial class Surface
{
    static readonly int[] Population = { Metric.Living, Metric.Lines };
    static readonly int[] Averages = { Metric.Trait, Metric.Trait+1, Metric.Trait+2, Metric.Trait+3, Metric.Trait+4 };
    static readonly int[] Shore = { Metric.Links, Metric.Shared, Metric.Repairs };
    static readonly string[] PopulationNames = { "Lumes", "Founding lines" };
    static readonly string[] ShoreNames = { "Links now", "Shared uses", "Repairs" };
    static readonly Brush Track = Paint("#152D37");

    // Each history ends at the live observation, which may fall between samples.
    // Never give that last interval the width of a full sampling period.
    int samples, pick;
    double start, end, left, right, top, bottom;

    double Sample(int index, int key)
    {
        return index < frame.Count ? frame.Series[index * 24 + key] : frame.Values[key];
    }

    double SampleX(int index)
    {
        if (end == start) return right;
        return left + (right - left) * (Sample(index, Metric.Tick) - start) / (end - start);
    }

    void Chart()
    {
        samples = frame.Count;
        if (samples == 0 || Sample(samples-1, Metric.Tick) != frame.Tick) ++samples;
        start = Sample(0, Metric.Tick);
        end = frame.Tick;
        int[] keys = Mode == 0 ? Population : Mode == 1 ? Averages : Shore;
        string[] names = Mode == 0 ? PopulationNames : Mode == 1 ? Traits : ShoreNames;
        bool traits = Mode == 1;
        double low = traits ? 100 : 0, high = 0;
        for (int i = 0; i < samples; ++i)
        {
            if (traits && Sample(i, Metric.Living) == 0) continue;
            foreach (int key in keys)
            {
                double value = Sample(i, key);
                high = Math.Max(high, value);
                low = Math.Min(low, value);
            }
        }
        left = Mode == 0 ? (high < 10000 ? 40 : 82) : (high < 10000 ? 139 : 178);
        right = width - 9;
        top = Mode == 0 ? 45 : 31;
        bottom = height - 26;
        if (bottom <= top || right <= left) return;

        pick = inspected < 0 ? samples - 1 : Math.Min(inspected, samples - 1);
        bool hovering = mouse >= left && mouse <= right;
        if (hovering)
        {
            for (int i = 0; i < samples; ++i)
                if (Math.Abs(mouse - SampleX(i)) < Math.Abs(mouse - SampleX(pick))) pick = i;
        }
        string time = Frame.Time((long)Sample(pick, Metric.Tick));
        string prompt = hovering || IsKeyboardFocused ? "At " + time : "Hover to inspect";
        Text(prompt, width - 5, 6, 12, hovering || IsKeyboardFocused ? White : Muted, false, 1);
        string[] values = new string[keys.Length];
        var reading = new StringBuilder(time);
        for (int j = 0; j < keys.Length; ++j)
        {
            values[j] = traits && Sample(pick, Metric.Living) == 0 ? "—" :
                Sample(pick, keys[j]).ToString(traits ? "0.#'%'" : "N0");
            reading.Append(", ").Append(names[j]).Append(" ").Append(values[j]);
        }
        AutomationProperties.SetItemStatus(this, reading.ToString());

        if (Mode == 0) PopulationChart(high, values);
        else HistoryRows(keys, names, values, low, high);
        TimeAxis();
        if (IsKeyboardFocused)
            canvas.DrawRoundedRectangle(null, new Pen(Gold, 1.5), new Rect(1,1,width-2,height-2), 5, 5);
    }

    void TimeAxis()
    {
        bool shortTime = end < 16 * 3600;
        int intervals = end - start < 64 ? 1 : (right-left > (shortTime ? 290 : 400) ? 4 : 2);
        for (int i = 0; i <= intervals; ++i)
        {
            if (i < intervals && end - start < 16) continue;
            double fraction = (double)i / intervals;
            string label = Frame.Time((long)(start + (end - start) * fraction));
            if (shortTime) label = label.Substring(3);
            Text(label, left + (right-left) * fraction, bottom + 6, 12, Muted, false, fraction);
        }
    }

    static Pen TracePen(Brush ink, bool dashed)
    {
        var pen = new Pen(ink, 2) { LineJoin = PenLineJoin.Round };
        if (dashed) pen.DashStyle = new DashStyle(new double[] { 4, 2 }, 0);
        pen.Freeze();
        return pen;
    }

    void PopulationChart(double high, string[] values)
    {
        double step = Math.Max(1, Math.Ceiling(high * 1.10 / 4));
        if (step >= 5) step = Math.Ceiling(step / 5) * 5;
        double legend = 4;
        for (int j = 0; j < Population.Length; ++j)
        {
            Brush colour = TraitColours[j];
            canvas.DrawLine(TracePen(colour, j == 1), new Point(legend, 15), new Point(legend+20, 15));
            legend += 26;
            string label = j == 1 && width < 490 ? "Lines" : PopulationNames[j];
            legend += Text(label, legend, 5, 14, White) + 6;
            legend += Text(values[j], legend, 2, 18, colour, true) + 22;
        }
        for (int i = 0; i <= 4; ++i)
        {
            double y = bottom - (bottom - top) * i / 4;
            Line(left, y, right, y, GridLine);
            Text((step * i).ToString("N0"), left - 8, y - 9, 12, Muted, false, 1);
        }
        if (pick != samples - 1) Line(SampleX(pick), top, SampleX(pick), bottom, Muted);
        Trace(Metric.Living, Mint, top, bottom, 0, 4 * step, false);
        Trace(Metric.Lines, Gold, top, bottom, 0, 4 * step, true);
    }

    // Matched scales make the rows comparable. A narrower, explicitly labelled
    // trait range reveals small shifts without overlaying five similar traces.
    void HistoryRows(int[] keys, string[] names, string[] values, double low, double high)
    {
        bool traits = Mode == 1;
        string heading;
        if (traits)
        {
            if (low > high) { low = 0; high = 100; }
            low = Math.Max(0, Math.Floor(low / 5) * 5 - 5);
            high = Math.Min(100, Math.Ceiling(high / 5) * 5 + 5);
            heading = "Living averages   ·   " + low + "–" + high + "%";
        }
        else
        {
            heading = high == 0 ? "No links, shared uses or repairs recorded" :
                "Links now and totals   ·   0–" + high.ToString("N0");
            high = Math.Max(1, high);
        }
        Text(heading, 4, 5, 13, White, true);
        double row = (bottom - top) / keys.Length;
        for (int j = 0; j < keys.Length; ++j)
        {
            double y = top + row * j;
            Brush colour = TraitColours[j];
            Text(names[j], 4, y + row / 2 - 9, 13, White);
            Text(values[j], left - 12, y + row / 2 - 10, 14, colour, true, 1);
            canvas.DrawRoundedRectangle(Track, null, new Rect(left, y+1, right-left, row-2), 4, 4);
            if (pick != samples - 1) Line(SampleX(pick), y+1, SampleX(pick), y+row-1, Muted);
            Trace(keys[j], colour, y+5, y+row-5, low, high, false);
        }
    }

    void Trace(int key, Brush ink, double upper, double lower, double min, double max, bool dashed)
    {
        var path = new StreamGeometry();
        bool open = false;
        Point previous = new Point();
        Point? marker = null;
        using (var line = path.Open())
        {
            for (int i = 0; i < samples; ++i)
            {
                bool gap = Mode == 1 && Sample(i, Metric.Living) == 0;
                if (open && (gap || Sample(i, Metric.Era) != Sample(i-1, Metric.Era)))
                {
                    line.LineTo(new Point(previous.X, lower), false, false);
                    open = false;
                }
                if (gap) continue;
                double fraction = (Sample(i, key) - min) / (max - min);
                Point point = new Point(SampleX(i), lower - fraction * (lower - upper));
                // Fill closes implicitly. A closed stroke would draw a false
                // second trace along the baseline of every series.
                if (!open) line.BeginFigure(new Point(point.X, lower), true, false);
                line.LineTo(point, open, false);
                open = true;
                if (i == pick) marker = point;
                previous = point;
            }
            if (open) line.LineTo(new Point(previous.X, lower), false, false);
        }
        path.Freeze();
        Color colour = ((SolidColorBrush)ink).Color;
        var wash = new LinearGradientBrush(Color.FromArgb(72, colour.R, colour.G, colour.B),
            Color.FromArgb(5, colour.R, colour.G, colour.B), 90);
        wash.Freeze();
        canvas.DrawGeometry(dashed ? null : wash, TracePen(ink, dashed), path);
        if (marker.HasValue)
        {
            canvas.DrawEllipse(ink, new Pen(Panel, 1.5), marker.Value, 4, 4);
        }
    }
}
