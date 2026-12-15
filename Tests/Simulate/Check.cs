using System;
using System.IO;
using System.Reflection;
using System.Windows;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Controls;
using System.Diagnostics;

class Check
{
    const BindingFlags Methods=BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.Static | BindingFlags.Instance;
    static Assembly app;
    static object Call(object instance, string method, params object[] args)
    {
        Type type=instance is string?app.GetType((string)instance):instance.GetType();
        return type.GetMethod(method,Methods).Invoke(instance is string?null:instance,args);
    }
    static object Get(object instance,string name)
    {
        return instance.GetType().GetField(name,Methods).GetValue(instance);
    }
    static object Make(string type,params object[] args)
    {
        return Activator.CreateInstance(app.GetType(type),Methods,null,args,null);
    }
    static void Assert(bool ok,string reason)
    {
        if(!ok) throw new InvalidOperationException(reason);
    }

    static void Show(object run,string path)
    {
        var board=Make("Dashboard",run);
        Call(run,"Pace",0);
        Call(board,"Refresh");
        Window window=(Window)Get(board,"window");
        var surface=(FrameworkElement)window.Content;
        foreach(string tab in new[]{"People","Traits","Work"})
        {
            ((Button)window.FindName(tab)).RaiseEvent(new RoutedEventArgs(Button.ClickEvent));
            int w=tab=="Traits"?920:1134, h=tab=="Traits"?665:766;
            var size=new Size(w,h);
            surface.Measure(size);
            surface.Arrange(new Rect(size));
            surface.UpdateLayout();
            var target=new RenderTargetBitmap(w,h,96,96,PixelFormats.Pbgra32);
            var image=new DrawingVisual();
            using(var dc=image.RenderOpen())
            {
                dc.DrawRectangle(window.Background,null,new Rect(size));
                dc.DrawRectangle(new VisualBrush(surface),null,new Rect(22,15,w-44,h-27));
            }
            target.Render(image);
            var encoder=new PngBitmapEncoder();
            encoder.Frames.Add(BitmapFrame.Create(target));
            using(var output=File.Create(Path.Combine(path,tab+".png"))) encoder.Save(output);
        }
        Console.WriteLine("Window loaded and all three charts rendered.");
    }

    static int Tick() { return (int)Call("Core","SeaTick"); }
    static uint Hash() { return (uint)Call("Core","SeaHash"); }
    static void Step(int n)
    {
        int target=Tick()+n;
        Assert((int)Call("Core","StepSea",n)==1 && Tick()==target,"advance");
    }

    [STAThread]
    static int Main(string[] args)
    {
        try
        {
            app=Assembly.LoadFrom(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"Simulate.exe"));
            string folder=Path.GetFullPath(args[0]);
            string game=args[3];
            var application=new Application();
            bool cold=args[1]=="cold";
            uint seed=uint.Parse(args[2]);
            using(var run=(IDisposable)Make("Session",folder,game))
            {
                if(cold)
                {
                    string expected=File.ReadAllText(Path.Combine(folder,"expected.txt"));
                    Assert(Tick()+" "+Hash()==expected,"cold resume");
                    Console.WriteLine("Cold restore matched "+expected);
                    Step(960);
                    uint continued=Hash();
                    int tick=Tick();
                    Call("Core","StartSea",seed);
                    Step(tick);
                    Assert(Hash()==continued,"cold continuation");
                    Console.WriteLine("Cold continuation matched "+tick+" "+continued);
                    return 0;
                }
                Assert((int)Call("Core","StartSea",seed)==1,"start");
                Step(9600);
                if(seed==91638) Assert(Hash()==4226322384u,"Wild 91638 parity");
                if(seed==91932) Assert(Hash()==3813859632u,"Wild 91932 parity");
                Console.WriteLine("Wild "+seed+" at "+Tick()+" hash "+Hash());
                Call(run,"Save");
                if(args[1]=="view")
                {
                    Show(run,folder);
                    int tick=Tick();
                    Call(run,"Pace",100);
                    System.Threading.Thread.Sleep(520);
                    Call(run,"Pace",0);
                    Assert(Tick()>tick,"pacing");
                    int paused=Tick();
                    System.Threading.Thread.Sleep(100);
                    Assert(Tick()==paused,"pause");
                    Console.WriteLine("Pacing and pause passed at "+Tick());
                    try
                    {
                        using(var duplicate=(IDisposable)Make("Session",folder,game)) {}
                        throw new InvalidOperationException("Duplicate acquired lock.");
                    }
                    catch(TargetInvocationException e)
                    {
                        if(!(e.InnerException is IOException)) throw;
                        Console.WriteLine("Second dashboard refused.");
                    }
                }
                if(args[1]=="pair")
                {
                    for(int n=0;n<2;n++)
                    {
                        int before=Tick();
                        using(var process=(Process)Call(run,"Open",0,true))
                        {
                            Console.WriteLine("3D PID "+process.Id);
                            if(!process.WaitForExit(120000)) throw new Exception("3D visit timed out");
                            Console.WriteLine("Exit "+process.ExitCode+" phase "+Call("Core","VisitPhase"));
                            Assert((bool)Call(run,"Finish"),"round trip");
                            Assert(Tick()==before+159,"3D did not advance from paused frame");
                            Console.WriteLine("Exact context, history and watch match at "+Tick());
                        }
                        Step(480);
                    }
                }
                if(args[1]=="stress")
                {
                    Step(1382400-9600);
                    Call(run,"Save");
                }
                Call(run,"Save");
                Console.WriteLine("At "+Tick()+" bytes for both slots "+Get(run,"DiskBytes"));
                File.WriteAllText(Path.Combine(folder,"expected.txt"),Tick()+" "+Hash());
                Call(run,"Save");
                var beforeLock=Hash();
                Assert((int)Call("Core","OfferSea",@"Local\Lume140-"+Guid.NewGuid().ToString("N"),0)==1,"offer");
                Assert((int)Call("Core","StepSea",16)==-1,"lost ownership");
                Assert((int)Call("Core","AcceptSea")==0 && Hash()==beforeLock,"failed launch rollback");
                Console.WriteLine("Refused step during transfer and preserved state on cancelled launch.");
            }
            return 0;
        }
        catch(Exception ex) { Console.Error.WriteLine(ex); return 1; }
    }
}
