using System;
using System.Text;
using System.Windows;
using System.Windows.Automation;
using System.Windows.Input;
using System.Windows.Media;

internal sealed partial class Surface
{
    static readonly int[] Population = { Metric.Living, Metric.Lines };
    static readonly int[] Averages = { Metric.Trait, Metric.Trait+1, Metric.Trait+2, Metric.Trait+3, Metric.Trait+4 };
    // Swimming is derived from the same sample as walking, including the
    // held endpoint. It is never an index in the engine's history buffer.
    const int Swimming = -1;
    static readonly int[] Movement = { Metric.Ashore, Swimming };
    static readonly string[] MovementNames = { "Walking", "Swimming" };
    static readonly int[] Building = { Metric.Links, Metric.Shared, Metric.Repairs };
    static readonly string[] PopulationNames = { "Lumes", "Founding lines" };
    static readonly string[] BuildingNames = { "Connections", "Shared uses", "Repairs" };
    static readonly Brush Track = Paint("#152D37");

    // Each history ends at the live observation, which may fall between samples.
    // Never give that last interval the width of a full sampling period.
    int first, samples, pick, smoothingRadius;
    bool allTime = true;
    internal long FirstTick { get { return (long)Sample(first, Metric.Tick); } }
    double start, end, left, right, top, bottom;
    long? inspectedTick;
    readonly double[] held = new double[24];
    internal event Action<bool> InspectionChanged;

    void BindChart()
    {
        Focusable = true;
        AutomationProperties.SetName(this, "Chart. Use left and right to inspect samples, Home for the oldest and End for the latest.");
        GotKeyboardFocus += delegate { InvalidateVisual(); };
        LostKeyboardFocus += delegate { InvalidateVisual(); };
        KeyDown += ChartKeys;
        MouseLeftButtonDown += delegate(object sender, MouseButtonEventArgs args) {
            Focus();
            double x = args.GetPosition(this).X;
            if (x < left || x > right || right <= left) return;
            Inspect((long)Math.Round(start + (end - start) * (x - left) / (right - left)));
        };
        MouseMove += delegate(object sender, MouseEventArgs args) {
            if (inspectedTick.HasValue) return;
            mouse = args.GetPosition(this).X;
            InvalidateVisual();
        };
        MouseLeave += delegate { mouse = -1; InvalidateVisual(); };
    }

    // Keep the exact reading, including live endpoints between scheduled
    // samples. Neither a chart refresh nor thinning may move the marker.
    internal void Inspect(long? tick)
    {
        inspectedTick = null;
        if (tick.HasValue)
        {
            int index = NearestSample(tick.Value);
            for (int key = 0; key < held.Length; ++key) held[key] = Sample(index, key);
            inspectedTick = (long)held[Metric.Tick];
        }
        mouse = -1;
        if (InspectionChanged != null) InspectionChanged(tick.HasValue);
        InvalidateVisual();
    }

    internal void CheckRange(int minutes)
    {
        allTime = minutes == 0;
        first = 0;
        // A live endpoint can land between scheduled samples. Only offer
        // actual observations in the chosen window, including for Home.
        long cutoff = frame.Tick - minutes * 60L * 16;
        if (!allTime)
            while (first < frame.Count && Sample(first, Metric.Tick) < cutoff) ++first;
        if (inspectedTick.HasValue && inspectedTick.Value < FirstTick) Inspect(null);
    }

    int LastSample()
    {
        int count = frame.Count;
        return count > 0 && Sample(count - 1, Metric.Tick) == frame.Tick ? count - 1 : count;
    }

    int NearestSample(double tick)
    {
        int lo = first, hi = LastSample();
        while (lo < hi)
        {
            int mid = lo + (hi - lo) / 2;
            if (Sample(mid, Metric.Tick) < tick) lo = mid + 1;
            else hi = mid;
        }
        if (lo > first && tick - Sample(lo-1, Metric.Tick) <= Sample(lo, Metric.Tick) - tick) --lo;
        return lo;
    }

    void ChartKeys(object sender, KeyEventArgs args)
    {
        int last = LastSample();
        int current = inspectedTick.HasValue ? NearestSample(inspectedTick.Value) : last;
        if (args.Key == Key.Left)
        {
            if (!inspectedTick.HasValue || Sample(current, Metric.Tick) >= inspectedTick.Value)
                current = Math.Max(first, current - 1);
        }
        else if (args.Key == Key.Right)
        {
            if (!inspectedTick.HasValue || Sample(current, Metric.Tick) <= inspectedTick.Value)
                current = Math.Min(last, current + 1);
        }
        else if (args.Key == Key.Home) current = first;
        else if (args.Key == Key.End) current = last;
        else return;
        Inspect(current == last ? (long?)null : (long)Sample(current, Metric.Tick));
        args.Handled = true;
    }

    double Sample(int index, int key)
    {
        if (key == Swimming) return Sample(index, Metric.Living) - Sample(index, Metric.Ashore);
        return index < frame.Count ? frame.Series[index * 24 + key] : frame.Values[key];
    }

    double SampleX(int index)
    {
        if (end == start) return right;
        return left + (right - left) * (Sample(index, Metric.Tick) - start) / (end - start);
    }

    double Reading(int key)
    {
        if (key == Swimming) return Reading(Metric.Living) - Reading(Metric.Ashore);
        return inspectedTick.HasValue ? held[key] : Sample(pick, key);
    }

    double CursorX()
    {
        if (end == start) return right;
        return left + (right - left) * (Reading(Metric.Tick) - start) / (end - start);
    }

    void Chart()
    {
        samples = LastSample() + 1;
        start = FirstTick;
        // Widen the filter with denser histories, capped at 25 samples.
        smoothingRadius = allTime && samples >= 3 ? Math.Min(12, 1 + samples / 50) : 0;
        end = frame.Tick;
        bool paired = Mode == 0 || Mode == 3;
        int[] keys = Mode == 0 ? Population : Mode == 1 ? Averages : Mode == 2 ? Building : Movement;
        string[] names = Mode == 0 ? PopulationNames : Mode == 1 ? Traits : Mode == 2 ? BuildingNames : MovementNames;
        bool traits = Mode == 1;
        double low = traits ? 100 : 0, high = 0;
        for (int i = first; i < samples; ++i)
        {
            if (traits && Sample(i, Metric.Living) == 0) continue;
            foreach (int key in keys)
            {
                double value = Sample(i, key);
                high = Math.Max(high, value);
                low = Math.Min(low, value);
            }
        }
        if (inspectedTick.HasValue && (!traits || held[Metric.Living] > 0))
            foreach (int key in keys)
            {
                high = Math.Max(high, Reading(key));
                low = Math.Min(low, Reading(key));
            }
        left = paired ? (high < 10000 ? 40 : 82) : (high < 10000 ? 139 : 178);
        right = width - 9;
        top = paired ? 45 : 31;
        bottom = height - 26;
        if (bottom <= top || right <= left) return;

        pick = inspectedTick.HasValue ? NearestSample(inspectedTick.Value) : samples - 1;
        UpdateChartTip(IsMouseOver ? Mouse.GetPosition(this).Y : -1);
        bool hovering = mouse >= left && mouse <= right;
        if (hovering) pick = NearestSample(start + (end - start) * (mouse - left) / (right - left));
        string time = Frame.Time((long)Reading(Metric.Tick));
        bool readingSample = hovering || IsKeyboardFocused || inspectedTick.HasValue;
        string prompt;
        if (readingSample)
        {
            prompt = (width >= 480 ? "Sample " : "") + time;
            if (smoothingRadius > 0 && width >= 560) prompt = "Smoothed   ·   Raw " + time;
        }
        else if (smoothingRadius > 0)
            prompt = width >= 520 ? "Smoothed   ·   Click for samples" : "Smoothed";
        else
            prompt = width >= 520 ? "Hover to inspect   ·   Click to hold" : "Click to inspect";
        Text(prompt, width - (inspectedTick.HasValue ? 70 : 5), 6, 12,
             readingSample ? White : Muted, readingSample, 1);
        string[] values = new string[keys.Length];
        var reading = new StringBuilder(time);
        for (int j = 0; j < keys.Length; ++j)
        {
            values[j] = traits && Reading(Metric.Living) == 0 ? "—" :
                Reading(keys[j]).ToString(traits ? "0.#'%'" : "N0");
            reading.Append(", ").Append(names[j]).Append(" ").Append(values[j]);
        }
        AutomationProperties.SetItemStatus(this, reading.ToString());
        AutomationProperties.SetHelpText(this, ChartHelp.ForMode(Mode) + " " + ChartHelp.Range);

        if (paired) PairedChart(keys, names, high, values);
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

    void PairedChart(int[] keys, string[] names, double high, string[] values)
    {
        double step = Math.Max(1, Math.Ceiling(high * 1.10 / 4));
        if (step >= 5) step = Math.Ceiling(step / 5) * 5;
        double legend = 4;
        for (int j = 0; j < keys.Length; ++j)
        {
            Brush colour = TraitColours[j];
            canvas.DrawLine(TracePen(colour, j == 1), new Point(legend, 15), new Point(legend+20, 15));
            legend += 26;
            string label = Mode == 0 && j == 1 && width < 490 ? "Lines" : names[j];
            legend += Text(label, legend, 5, 14, White) + 6;
            legend += Text(values[j], legend, 2, 18, colour, true) + 22;
        }
        for (int i = 0; i <= 4; ++i)
        {
            double y = bottom - (bottom - top) * i / 4;
            Line(left, y, right, y, GridLine);
            Text((step * i).ToString("N0"), left - 8, y - 9, 12, Muted, false, 1);
        }
        if (Reading(Metric.Tick) != end) Line(CursorX(), top, CursorX(), bottom, Muted);
        Trace(keys[0], Mint, top, bottom, 0, 4 * step, false);
        Trace(keys[1], Gold, top, bottom, 0, 4 * step, true);
    }

    // Traits share one percentage range. Current links can be orders of
    // magnitude smaller than the two cumulative counts, so label each scale.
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
            heading = "Connections now · Other totals to date";
        }
        if (!traits && width < 520) heading = "Now · Totals to date";
        Text(heading, 4, 5, 13, White, true);
        double row = (bottom - top) / keys.Length;
        for (int j = 0; j < keys.Length; ++j)
        {
            double y = top + row * j;
            Brush colour = TraitColours[j];
            if (!traits)
            {
                high = Reading(keys[j]);
                for (int i = first; i < samples; ++i) high = Math.Max(high, Sample(i, keys[j]));
                if (high > 0) Text("0–" + high.ToString("N0"), 4, y + row / 2, 12, Muted);
            }
            Text(names[j], 4, y + row / 2 - (!traits && high > 0 ? 18 : 9), 13, White);
            Text(values[j], left - 12, y + row / 2 - 10, 14, colour, true, 1);
            canvas.DrawRoundedRectangle(Track, null, new Rect(left, y+1, right-left, row-2), 4, 4);
            if (Reading(Metric.Tick) != end) Line(CursorX(), y+1, CursorX(), y+row-1, Muted);
            Trace(keys[j], colour, y+5, y+row-5, low, Math.Max(1, high), false);
        }
    }

    bool Gap(int index)
    {
        return Mode == 1 && Sample(index, Metric.Living) == 0;
    }

    // Centre a triangular average on each retained sample. Stop on either
    // side of an era boundary or missing trait mean. Keep the endpoints
    // exact so the trend still meets the latest reading.
    double Trend(int index, int key)
    {
        double value = Sample(index, key);
        if (index == first || index == samples - 1) return value;
        double era = Sample(index, Metric.Era);
        int weight = smoothingRadius + 1;
        double sum = weight * value;
        for (int direction = -1; direction <= 1; direction += 2)
        {
            int neighbour = index;
            for (int w = smoothingRadius; w > 0; --w)
            {
                neighbour += direction;
                if (neighbour < first || neighbour >= samples || Gap(neighbour) ||
                    Sample(neighbour, Metric.Era) != era) break;
                sum += w * Sample(neighbour, key);
                weight += w;
            }
        }
        return sum / weight;
    }

    StreamGeometry TracePath(int key, double upper, double lower, double min, double max, bool smooth)
    {
        var path = new StreamGeometry();
        bool open = false;
        Point previous = new Point();
        using (var line = path.Open())
        {
            for (int i = first; i < samples; ++i)
            {
                bool gap = Gap(i);
                if (open && (gap || Sample(i, Metric.Era) != Sample(i-1, Metric.Era)))
                {
                    line.LineTo(new Point(previous.X, lower), false, false);
                    open = false;
                }
                if (gap) continue;
                double value = smooth ? Trend(i, key) : Sample(i, key);
                double fraction = (value - min) / (max - min);
                Point point = new Point(SampleX(i), lower - fraction * (lower - upper));
                // Fill closes implicitly. A closed stroke would draw a false
                // second trace along the baseline of every series.
                if (!open) line.BeginFigure(new Point(point.X, lower), true, false);
                line.LineTo(point, open, false);
                open = true;
                previous = point;
            }
            if (open) line.LineTo(new Point(previous.X, lower), false, false);
        }
        path.Freeze();
        return path;
    }

    void Trace(int key, Brush ink, double upper, double lower, double min, double max, bool dashed)
    {
        Color colour = ((SolidColorBrush)ink).Color;
        bool smooth = smoothingRadius > 0;
        if (smooth)
        {
            var faint = new SolidColorBrush(Color.FromArgb(72, colour.R, colour.G, colour.B));
            canvas.DrawGeometry(null, new Pen(faint, 1), TracePath(key, upper, lower, min, max, false));
        }
        var path = TracePath(key, upper, lower, min, max, smooth);
        var wash = new LinearGradientBrush(Color.FromArgb(72, colour.R, colour.G, colour.B),
            Color.FromArgb(5, colour.R, colour.G, colour.B), 90);
        wash.Freeze();
        canvas.DrawGeometry(dashed ? null : wash, TracePen(ink, dashed), path);
        if (Mode != 1 || Reading(Metric.Living) != 0)
        {
            double y = lower - (Reading(key) - min) / (max - min) * (lower - upper);
            canvas.DrawEllipse(ink, new Pen(Panel, 1.5), new Point(CursorX(), y), 4, 4);
        }
    }
}
