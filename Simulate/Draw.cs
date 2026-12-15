using System;
using System.Collections.Generic;
using System.Globalization;
using System.Windows;
using System.Windows.Automation;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Imaging;

internal static class Metric
{
    public const int Tick=0, Living=1, Lines=2, Depth=3, Era=4, Births=5, Deaths=6,
        Lessons=7, Links=8, Grips=9, Placements=10, Uses=11, Shared=12, Joins=13,
        Repairs=14, Ashore=15, Trait=16, Root=21, Family=22, Fronds=23, Level=24,
        Site=25, Useful=26, Breaks=27, Lives=28, Seed=29, Events=30, Spacing=31, Original=32;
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
    internal int SelectedIndex()
    {
        if (Selected == 0) return -1;
        for (int i=0; i<Visible; ++i)
            if (Points[i*6+2] == Selected) return i;
        return -1;
    }
}

internal sealed class Surface : FrameworkElement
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
    int inspected = -1;
    internal int Mode;
    BitmapSource sea;
    double lastSeed = -1, lastLevel = -1;
    internal Surface(Frame f, string kind)
    {
        frame=f;
        name=kind;
        ClipToBounds=true;
        if (name=="Chart")
        {
            Focusable = true;
            AutomationProperties.SetName(this, "Chart. Use left and right to inspect samples, Home for the oldest and End for the latest.");
            GotKeyboardFocus += delegate { InvalidateVisual(); };
            LostKeyboardFocus += delegate { inspected = -1; InvalidateVisual(); };
            KeyDown += delegate(object sender, KeyEventArgs args) {
                int last = frame.Count;
                if (last > 0 && frame.Series[(last - 1) * 24] == frame.Tick) --last;
                int current = inspected < 0 ? last : Math.Min(inspected, last);
                if (args.Key == Key.Left) inspected = Math.Max(0, current - 1);
                else if (args.Key == Key.Right) inspected = Math.Min(last, current + 1);
                else if (args.Key == Key.Home) inspected = 0;
                else if (args.Key == Key.End) inspected = -1;
                else return;
                mouse = -1;
                args.Handled = true;
                InvalidateVisual();
            };
            MouseMove += delegate(object sender, MouseEventArgs args) {
                inspected = -1;
                mouse=args.GetPosition(this).X;
                InvalidateVisual();
            };
            MouseLeave += delegate { mouse=-1; InvalidateVisual(); };
        }
    }
    protected override void OnRender(DrawingContext dc)
    {
        canvas=dc;
        width=ActualWidth;
        height=ActualHeight;
        if (width<40 || height<20) return;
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
        double col=width/labels.Length;
        for(int i=0;i<labels.Length;i++)
        {
            double x=i*col;
            if(i>0) Line(x,16,x,height-16,GridLine);
            Text(labels[i],x+15,13,col<165?12:13,Muted);
            string number=frame.Values[keys[i]].ToString("N0");
            double size=Math.Min(26,(col-20)/(number.Length*.57));
            Text(number,x+15,31,size,i==0?Mint:i==1?Gold:White,true);
        }
    }

    void Genes()
    {
        for(int i=0;i<5;i++)
        {
            double y=(i+.5)*height/5;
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
    }

    void Builds()
    {
        string[] labels={"Links now","Fronds held","Joins made","Shared uses","Repairs"};
        int held=0;
        for(int i=0;i<frame.Values[23];i++) if(frame.Points[(Frame.MapSlots+i)*6+5]>0) held++;
        int[] numbers={frame.Value(8),held,frame.Value(13),frame.Value(12),frame.Value(14)};
        for(int i=0;i<5;i++)
        {
            double y=(i+.5)*height/5;
            Text(labels[i],0,y-9,12.5,i<2?White:Muted);
            Text(numbers[i].ToString("N0"),width,y-10,14,i<2?Gold:White,true,1);
        }
    }

    // The overview keeps uniformly spaced samples, plus the actual live point.
    // Break traces at era changes. The empty interval has no trait mean.
    void Chart()
    {
        int[] keys=Mode==0?new[]{1,2}:Mode==1?new[]{16,17,18,19,20}:new[]{8,12,14};
        string[] names=Mode==0?new[]{"Lumes","Lines"}:Mode==1?Traits:new[]{"Links","Shared uses","Repairs"};
        double left=39, top=39, right=width-8, bottom=height-27;
        double start=frame.Series[0], end=Math.Max(start+16,frame.Tick);
        double scale=Mode==1?100:10;
        int n=frame.Count;
        bool add=n==0 || frame.Series[(n-1)*24]!=frame.Tick;
        int samples=n+(add?1:0);
        Func<int,int,double> at=(i,key)=>i<n?frame.Series[i*24+key]:frame.Values[key];
        if(Mode!=1)
        {
            for(int i=0;i<samples;i++)
                foreach(int k in keys) scale=Math.Max(scale,at(i,k));
            scale=Math.Ceiling(scale/4)*4;
        }
        if (scale>=10000) left=77;
        Func<int,double> x=i=>left+(right-left)*(at(i,0)-start)/(end-start);
        Func<double,double> y=v=>bottom-(bottom-top)*v/scale;
        int pick=inspected < 0 ? samples-1 : Math.Min(inspected, samples-1);
        if (IsKeyboardFocused)
            canvas.DrawRectangle(null,new Pen(Gold,1.5),new Rect(1,1,width-2,height-2));
        if(mouse>=left && mouse<=right)
        {
            for(int i=0;i<samples;i++)
                if(Math.Abs(mouse-x(i))<Math.Abs(mouse-x(pick))) pick=i;
        }
        for(int i=0;i<=4;i++)
        {
            double value=scale*i/4;
            Line(left,y(value),right,y(value),GridLine);
            Text(value.ToString("0")+(Mode==1?"%":""),left-7,y(value)-8,11,Muted,false,1);
        }
        for(int i=0;i<=3;i++)
        {
            double t=start+(end-start)*i/3;
            string label=Frame.Time((long)t);
            if(end-start<16*60*60 && end<16*60*60) label=label.Substring(3);
            if(end-start<16*4 && i!=0 && i!=3) continue;
            Text(label,left+(right-left)*i/3,bottom+6,11,Muted,false,i/3.0);
        }
        double labelX=1;
        if(pick!=samples-1)
        {
            Line(x(pick),top,x(pick),bottom,Muted);
            labelX+=Text(Frame.Time((long)at(pick,0)),labelX,6,12,Gold,true)+15;
        }
        for(int j=0;j<keys.Length;j++)
        {
            Brush colour=TraitColours[j];
            int key=keys[j];
            string val=Mode==1 && at(pick,1)==0?"—":at(pick,key).ToString("0")+(Mode==1?"%":"");
            string label=names[j];
            if(Mode==1 && width<640) label=new[]{"Fang","Arm","Veil","Burst","Scav"}[j];
            double font=Mode==1 && width<600?11:12;
            labelX+=Text(label+" "+val,labelX,6,font,colour,true)+ (width<600?10:19);
            var path=new StreamGeometry();
            using(var g=path.Open())
            {
                bool drawing=false;
                for(int i=0;i<samples;i++)
                {
                    if(Mode==1 && at(i,1)==0) {drawing=false;continue;}
                    var point=new Point(x(i),y(at(i,key)));
                    if(!drawing || (i>0 && at(i,4)!=at(i-1,4))) g.BeginFigure(point,false,false);
                    else g.LineTo(point,true,false);
                    drawing=true;
                }
            }
            path.Freeze();
            canvas.DrawGeometry(null,new Pen(colour,1.8),path);
            if(Mode!=1 || at(pick,1)>0)
                canvas.DrawEllipse(colour,new Pen(Panel,1),new Point(x(pick),y(at(pick,key))),3.7,3.7);
        }
    }

    void Map()
    {
        if(sea==null || lastSeed!=frame.Values[29] || lastLevel!=frame.Values[24])
        {
            lastSeed=frame.Values[29];
            lastLevel=frame.Values[24];
            var pixels=new byte[181*118*4];
            for(int i=0;i<frame.Terrain.Length;i++)
            {
                int h=frame.Terrain[i], depth=(int)lastLevel-h;
                bool land=depth<0;
                pixels[i*4]=(byte)(land?64+h/7:65+h/4);
                pixels[i*4+1]=(byte)(land?65+h/5:43+h/3);
                pixels[i*4+2]=(byte)(land?56+h/5:12+h/8);
                pixels[i*4+3]=255;
            }
            sea=BitmapSource.Create(181,118,96,96,PixelFormats.Bgra32,null,pixels,181*4);
            sea.Freeze();
        }
        canvas.DrawImage(sea,new Rect(0,0,width,height));
        var data=frame.Points;
        for(int i=0;i<frame.Values[23];i++)
        {
            int offset=(Frame.MapSlots+i)*6;
            double dx=data[offset+2]*Math.Cos(data[offset+3]);
            double dy=data[offset+2]*Math.Sin(data[offset+3]);
            double x=data[offset],y=data[offset+1];
            bool used=data[offset+4]>0 || data[offset+5]>0;
            Line((x-dx)*width/1800,(y-dy)*height/1170,(x+dx)*width/1800,(y+dy)*height/1170,
                used?Gold:Muted,used?1.6:.7);
        }
        for(int i=0;i<frame.Visible;i++)
        {
            var p=new Point(data[i*6]*width/1800,data[i*6+1]*height/1170);
            bool selected=frame.Selected==data[i*6+2];
            canvas.DrawEllipse(selected?Gold:Mint,new Pen(Panel,1),p,3.1,3.1);
            if(selected) canvas.DrawEllipse(null,new Pen(Gold,1.5),p,8,8);
        }
    }
}
