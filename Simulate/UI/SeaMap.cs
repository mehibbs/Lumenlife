using System;
using System.Windows;
using System.Windows.Media;
using System.Windows.Media.Imaging;

internal sealed partial class Surface
{
    Point? pointer;
    static readonly Brush Swimmer = Paint("#9DFFE6"), Rim = Paint("#071F32"),
        Halo = Paint("#4075E4CD"), FocusGlow = Paint("#58FFCC74"), Reed = Paint("#AFD2E2DC");

    // The engine supplies elevations at ten-unit intervals, including both edges.
    // Sample halfway between nodes for finer coastlines without redrawing the
    // terrain when only the swimmers have moved.
    const int Columns = 181, Rows = 118;
    const int MapWidth = Columns * 10 - 10, MapHeight = Rows * 10 - 10;

    static Color Blend(Color low, Color high, double fraction)
    {
        return Color.FromRgb((byte)(low.R + (high.R - low.R) * fraction),
                             (byte)(low.G + (high.G - low.G) * fraction),
                             (byte)(low.B + (high.B - low.B) * fraction));
    }

    static Color[] DepthColours()
    {
        var ramp = new Color[513];
        var stops = new[] { -256, -180, -124, -74, -28, -5, 0, 1, 7, 23, 57, 118, 256 };
        var colours = new[] {
            0x08182F, 0x0D2C48, 0x10506A, 0x157578, 0x2F9387, 0x58B2A0, 0xA6CEAC,
            0xF9D99B, 0xD3AF72, 0x858E58, 0x446656, 0x254543, 0x1D3136 };
        for (int i = 1; i < stops.Length; ++i)
        {
            Func<int, Color> rgb = c => Color.FromRgb((byte)(c >> 16), (byte)(c >> 8), (byte)c);
            for (int h = stops[i-1]; h <= stops[i]; ++h)
            {
                double f = (double)(h - stops[i-1]) / (stops[i] - stops[i-1]);
                Color colour = Blend(rgb(colours[i-1]), rgb(colours[i]), f);
                // Fine depth contours in open water.
                if (h < -10 && h % 36 == 0) colour = Blend(colour, Colors.LightCyan, .14);
                ramp[256 + h] = colour;
            }
        }
        return ramp;
    }

    static readonly Color[] DepthRamp = DepthColours();

    static byte Shade(byte channel, int relief)
    {
        return (byte)Math.Max(0, Math.Min(255, channel + relief));
    }

    BitmapSource ReliefMap()
    {
        const int w = Columns * 2 - 1, h = Rows * 2 - 1;
        var pixels = new byte[w * h * 4];
        var field = frame.Terrain;
        for (int row = 0; row < h; ++row)
        {
            int down = row % 2 * Columns;
            for (int col = 0; col < w; ++col)
            {
                int i = row / 2 * Columns + col / 2;
                int right = col % 2;
                int sum = field[i] + field[i + right] + field[i + down] + field[i + down + right];
                int altitude = (sum + 2) / 4 - (int)lastLevel;
                Color colour = DepthRamp[256 + altitude];
                int relief = 0;
                if (row >= 2 && col >= 2 && row < h - 2 && col < w - 2)
                {
                    int slope = field[i + 1] + field[i + Columns] - field[i - 1] - field[i - Columns];
                    relief = Math.Max(-20, Math.Min(20, slope / (altitude > 0 ? 2 : 4)));
                }
                int pixel = (row * w + col) * 4;
                pixels[pixel] = Shade(colour.B, relief);
                pixels[pixel+1] = Shade(colour.G, relief);
                pixels[pixel+2] = Shade(colour.R, relief);
                pixels[pixel+3] = 255;
            }
        }
        var result = BitmapSource.Create(w, h, 96, 96, PixelFormats.Bgra32, null, pixels, w * 4);
        result.Freeze();
        return result;
    }

    Point Location(int index)
    {
        return new Point(frame.Points[index * 6] * ActualWidth / MapWidth,
                         frame.Points[index * 6 + 1] * ActualHeight / MapHeight);
    }

    internal int NearestLume(Point position)
    {
        double nearest = 18 * 18;
        int selected = 0;
        for (int i = 0; i < frame.Visible; ++i)
        {
            double distance = (Location(i) - position).LengthSquared;
            if (distance >= nearest) continue;
            nearest = distance;
            selected = (int)frame.Points[i * 6 + 2];
        }
        return selected;
    }

    void Map()
    {
        if (sea == null || lastSeed != frame.Values[Metric.Seed] || lastLevel != frame.Values[Metric.Level])
        {
            lastSeed = frame.Values[Metric.Seed];
            lastLevel = frame.Values[Metric.Level];
            sea = ReliefMap();
        }
        Rect bounds = new Rect(0, 0, width, height);
        canvas.PushClip(new RectangleGeometry(bounds, 6, 6));
        canvas.DrawImage(sea, bounds);
        var data = frame.Points;
        for (int i = 0; i < frame.Value(Metric.Fronds); ++i)
        {
            int offset = (Frame.MapSlots + i) * 6;
            double dx = data[offset+2] * Math.Cos(data[offset+3]);
            double dy = data[offset+2] * Math.Sin(data[offset+3]);
            double x = data[offset], y = data[offset+1];
            bool used = data[offset+4] > 0 || data[offset+5] > 0;
            Line((x-dx)*width/MapWidth, (y-dy)*height/MapHeight,
                 (x+dx)*width/MapWidth, (y+dy)*height/MapHeight, used ? Gold : Reed, used ? 2 : 1);
        }

        int selected = frame.SelectedIndex();
        int hover = pointer.HasValue ? NearestLume(pointer.Value) : 0;
        int preview = -1;
        var outline = new Pen(Rim, 1.25);
        var family = new Pen(Gold, 1.35);
        double radius = frame.Visible > 110 ? 2.9 : 3.8;
        for (int i = 0; i < frame.Visible; ++i)
        {
            if (data[i * 6 + 2] == hover) preview = i;
            if (i == selected) continue;
            Point p = Location(i);
            bool related = selected >= 0 && frame.Value(Metric.Lines) > 1 &&
                           data[i * 6 + 4] == data[selected * 6 + 4];
            canvas.DrawEllipse(Halo, related ? family : null, p, radius + 2, radius + 2);
            canvas.DrawEllipse(Swimmer, outline, p, radius, radius);
        }
        if (selected >= 0)
        {
            Point p = Location(selected);
            canvas.DrawEllipse(FocusGlow, new Pen(Rim, 3), p, 10, 10);
            canvas.DrawEllipse(null, new Pen(Gold, 2), p, 10, 10);
            canvas.DrawEllipse(Gold, outline, p, 5, 5);
            // Point towards the chosen swimmer even when it is near an edge.
            double direction = p.Y < 30 ? 1 : -1;
            double tip = p.Y + direction * 14;
            double edge = p.Y + direction * 21;
            Line(p.X - 5, edge, p.X, tip, Rim, 5);
            Line(p.X + 5, edge, p.X, tip, Rim, 5);
            Line(p.X - 5, edge, p.X, tip, Gold, 3);
            Line(p.X + 5, edge, p.X, tip, Gold, 3);
        }
        if (preview >= 0 && preview != selected)
        {
            Point p = Location(preview);
            canvas.DrawEllipse(null, new Pen(White, 1.5), p, 8, 8);
            double x = Math.Min(width - 106, Math.Max(2, p.X - 52));
            double y = p.Y < 40 ? p.Y + 12 : p.Y - 37;
            canvas.DrawRoundedRectangle(Rim, null, new Rect(x, y, 104, 24), 5, 5);
            Text("Lume #" + hover, x + 52, y + 3, 13, White, true, .5);
        }
        canvas.Pop();
    }
}
