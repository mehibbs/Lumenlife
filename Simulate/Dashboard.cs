using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Markup;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Threading;

internal sealed class Dashboard
{
    readonly Session session;
    readonly Window window;
    readonly Frame frame = new Frame();
    readonly Dictionary<string,Surface> draws = new Dictionary<string,Surface>();
    readonly Stopwatch speedClock = Stopwatch.StartNew();
    readonly Stopwatch sinceSave = Stopwatch.StartNew();
    readonly DispatcherTimer timer = new DispatcherTimer();
    static readonly string[] Speeds={"P1","P10","P100","P300","Pmax"};
    static readonly int[] Rates={1,10,100,300,-1};
    static readonly string[] Charts={"People","Traits","Work"};
    static readonly Brush Active=Surface.Paint("#29504F"), Inactive=Surface.Paint("#1A303A");
    int rate=2, lastTick, lastNotice=-1, savedAt=-1;
    bool recent, busy;
    Process visit;
    string message="";
    DateTime until;
    Button B(string name) { return (Button)window.FindName(name); }
    TextBlock T(string name) { return (TextBlock)window.FindName(name); }
    Border Box(string name) { return (Border)window.FindName(name); }
    void Click(string name, Action action)
    {
        B(name).Click+=delegate { action(); };
    }

    Dashboard(Session run)
    {
        session=run;
        using(var stream=Assembly.GetExecutingAssembly().GetManifestResourceStream("Dashboard.xaml"))
            window=(Window)XamlReader.Load(stream);
        window.MaxHeight=SystemParameters.WorkArea.Height;
        window.MaxWidth=SystemParameters.WorkArea.Width;
        foreach(string item in new[]{"Stats","Genes","Builds","Chart","Map"})
        {
            draws[item]=new Surface(frame,item);
            Box(item).Child=draws[item];
        }
        for(int i=0;i<Rates.Length;i++)
        {
            int k=i;
            Click(Speeds[i],delegate { rate=k; if(session.Running) session.Pace(Rates[k]); ResetRate(); Refresh(); });
        }
        for(int i=0;i<Charts.Length;i++)
        {
            int k=i;
            Click(Charts[i],delegate {draws["Chart"].Mode=k; Refresh();});
        }
        Click("Pause",delegate {session.Pace(session.Running?0:Rates[rate]); ResetRate(); Refresh();});
        Click("Recent",delegate {recent=true; Refresh();});
        Click("All",delegate {recent=false; Refresh();});
        Click("New",New);
        Click("Save",delegate {Keep(false);});
        Click("Explore",delegate {Keep(true);});
        Box("Map").MouseLeftButtonDown+=(sender,args)=>{
            if(session.Visiting || busy) return;
            var map=Box("Map");
            var pos=args.GetPosition(map);
            double nearest=18*18;
            int selected=0;
            for(int i=0;i<frame.Values[1];i++)
            {
                double dx=frame.Points[i*6]*map.ActualWidth/1800-pos.X;
                double dy=frame.Points[i*6+1]*map.ActualHeight/1170-pos.Y;
                double distance=dx*dx+dy*dy;
                if(distance<nearest) {nearest=distance; selected=(int)frame.Points[i*6+2];}
            }
            if(selected!=0) session.Pace(0);
            frame.Selected=selected;
            Refresh();
        };
        window.Closing+=(sender,args)=>{
            if(session.Visiting || busy)
            {
                args.Cancel=true;
                Info(session.Visiting?"Return from 3D with F11 before closing.":"Saving. Please wait a moment.");
                return;
            }
            session.Pace(0);
            try {session.Save();}
            catch(Exception ex)
            {
                args.Cancel=MessageBox.Show(window,ex.Message+"\nClose without saving the latest changes?",
                    "Could not save",MessageBoxButton.YesNo,MessageBoxImage.Warning)!=MessageBoxResult.Yes;
            }
        };
        window.Closed+=delegate {timer.Stop();};
        timer.Interval=TimeSpan.FromMilliseconds(200);
        timer.Tick+=delegate {
            if(visit!=null && visit.HasExited) Return();
            if(!busy && !session.Visiting && sinceSave.Elapsed.TotalSeconds>=90 && savedAt!=session.Tick)
                Keep(false);
            Refresh();
        };
        if(session.DiskBytes>0)
        {
            savedAt=session.Tick;
            Info(session.Recovered?"Recovered the previous checkpoint. Check the date before running.":"Your sea is paused. Choose Run to continue.");
        }
        else session.Pace(Rates[rate]);
        ResetRate();
        Refresh();
    }

    void ResetRate()
    {
        lastTick=session.Tick;
        speedClock.Restart();
        T("Rate").Text="";
    }

    void Info(string text)
    {
        message=text;
        until=DateTime.UtcNow.AddSeconds(9);
    }

    void New()
    {
        bool running=session.Running;
        session.Pace(0);
        if(MessageBox.Show(window,"Start a new Wild sea? This replaces your current sea and its charts.",
            "New sea",MessageBoxButton.OKCancel,MessageBoxImage.Question,MessageBoxResult.Cancel)!=MessageBoxResult.OK)
        {
            if(running) session.Pace(Rates[rate]);
            return;
        }
        session.NewSea();
        savedAt=-1;
        lastNotice=-1;
        frame.Selected=0;
        Info("A new Wild sea has begun.");
        session.Pace(Rates[rate]);
        ResetRate();
        Refresh();
        Keep(false);
    }

    async void Keep(bool explore)
    {
        if(busy || session.Visiting) return;
        busy=true;
        if(explore) session.Pace(0);
        Refresh();
        try
        {
            savedAt=await Task.Run(()=>session.Save());
            if(explore)
            {
                visit=session.Open(frame.Selected,false);
                ResetRate();
            }
            else Info("Saved at "+Frame.Time(savedAt)+" world time.");
        }
        catch(Exception ex)
        {
            session.Pace(0);
            Info(ex.Message);
        }
        finally
        {
            sinceSave.Restart();
            busy=false;
            Refresh();
        }
    }

    void Return()
    {
        visit.Dispose();
        visit=null;
        bool accepted=session.Finish();
        ResetRate();
        if(window.WindowState==WindowState.Minimized) window.WindowState=WindowState.Normal;
        window.Activate();
        if(accepted)
        {
            Info("Back from Explore. Choose Run to continue.");
            if(savedAt!=session.Tick) Keep(false);
        }
        else Info("3D visit did not return a verified sea. Kept the starting point.");
    }

    void Mark(string name,bool selected)
    {
        B(name).Background=selected?Active:Inactive;
        B(name).Foreground=selected?Surface.Mint:Surface.White;
        B(name).BorderBrush=selected?Surface.Mint:Surface.GridLine;
    }
    void Refresh()
    {
        bool visiting=session.Visiting;
        bool running=session.Running;
        session.Read(frame,recent);
        if(frame.SelectedIndex()<0) frame.Selected=0;
        foreach(var item in draws.Values) item.InvalidateVisual();
        for(int i=0;i<Speeds.Length;i++) Mark(Speeds[i],i==rate);
        for(int i=0;i<Charts.Length;i++) Mark(Charts[i],i==draws["Chart"].Mode);
        Mark("Recent",recent);
        Mark("All",!recent);
        B("Explore").IsEnabled=B("Save").IsEnabled=B("New").IsEnabled=!busy&&!visiting;
        B("Pause").IsEnabled=!visiting && !busy && session.Reason=="";
        B("Pause").Content=running?"Ⅱ   Pause":"▶   Run";
        ((StackPanel)window.FindName("Pacing")).IsEnabled=!visiting;
        T("Time").Text=Frame.Time(frame.Tick);
        T("Era").Text="Era "+frame.Values[4];
        T("Activity").Text=visiting?(Core.VisitPhase()==3?"In 3D":"Opening 3D"):running?"Running":"Paused";
        T("Activity").Foreground=running?Surface.Mint:Surface.Gold;
        if(speedClock.Elapsed.TotalSeconds>=1)
        {
            double pace=(frame.Tick-lastTick)/(16*speedClock.Elapsed.TotalSeconds);
            T("Rate").Text=running?pace.ToString(pace<10?"0.0":"0")+"× actual":"";
            lastTick=frame.Tick;
            speedClock.Restart();
        }
        if(!running) T("Rate").Text="";
        int selected=frame.SelectedIndex();
        T("MapLabel").Text=frame.Values[15]+" on land";
        T("MapInfo").Text=selected<0?
            (frame.Values[1]==0?"No living Lumes": "Largest line  #"+frame.Values[21]+"   ·   "+frame.Values[22]+" living   ·   Click a Lume"):
            "Lume #"+frame.Selected+"   ·   Gen "+frame.Points[selected*6+3]+"   ·   Line #"+frame.Points[selected*6+4];
        T("Disk").Text=session.DiskBytes==0?"No save yet":(session.DiskBytes/1048576.0).ToString("0.00")+" MiB on disk";
        T("Status").Text=visiting?"Simulate is paused. Press F11 in Explore to return with the current sea.":
            busy?"Saving the present…":session.Reason!=""?session.Reason:DateTime.UtcNow<until?message:
            "Wild   /   "+(savedAt<0?"Autosaves every 90 seconds":"Last save "+Frame.Time(savedAt))+
            "   ·   Dashboard samples every "+(recent?4:frame.Values[31]/16)+" world seconds";
        T("Status").TextTrimming=TextTrimming.CharacterEllipsis;
        T("Status").Margin=new Thickness(0,0,145,0);
        T("Status").ToolTip=T("Status").Text;
        Notes();
    }

    void Notes()
    {
        string[] names={"","First founders arrived","Generation {0} reached","First landing",
            "First frond picked up","First frond moved","First fronds joined",
            "First useful move","First shared cover","First repair recorded","First shared site"};
        int count=frame.Value(Metric.Events);
        if(lastNotice==frame.Events[0] && lastNotice>=0) return;
        lastNotice=frame.Events[0];
        var content=(StackPanel)window.FindName("Notes");
        content.Children.Clear();
        foreach(int i in Enumerable.Range(0,count).OrderByDescending(k=>frame.Events[k*3]))
        {
            int kind=frame.Events[3*i+1], value=frame.Events[3*i+2];
            var row=new DockPanel { Margin=new Thickness(0,5,0,5) };
            row.Children.Add(new TextBlock { Text=Frame.Time(frame.Events[3*i]), Width=82, Foreground=Surface.Muted, FontSize=12 });
            string label=kind==1 && value>1?"Era "+value+" began":String.Format(names[kind],value);
            row.Children.Add(new TextBlock { Text=label,Foreground=kind==2?Surface.White:Surface.Gold,
                                             TextWrapping=TextWrapping.Wrap, FontSize=13 });
            content.Children.Add(row);
        }
    }

    internal static string GamePath()
    {
        return Path.Combine(AppDomain.CurrentDomain.BaseDirectory,@"Lumenlife\Binaries\Win64\Lumenlife-Win64-Shipping.exe");
    }

    [STAThread]
    static int Main(string[] args)
    {
        try
        {
            var app=new Application();
            string folder=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
                                       "Lumenlife","Simulate140");
            using(var run=new Session(folder,GamePath()))
            {
                var board=new Dashboard(run);
                board.timer.Start();
                app.Run(board.window);
            }
            return 0;
        }
        catch(Exception ex)
        {
            MessageBox.Show(ex is IOException ? "Check that Simulate is not already open.\n"+ex.Message : ex.ToString(),
                            "Lumenlife · Simulate",MessageBoxButton.OK,MessageBoxImage.Warning);
            return 1;
        }
    }
}
