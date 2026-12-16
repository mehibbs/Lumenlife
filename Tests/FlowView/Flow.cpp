#include "../../Source/Lumenlife/FlowPanel.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include "Canvas.h"
#ifdef NDEBUG
#error Assertions required
#endif

using namespace LumeFlow;

// Synthetic poses for the viewer only. No physics, field claims or
// player-facing recordings are inferred from these positions.
static FClip Example()
{
    return {{{1,2,3,4},17,103,1},{42,30,2},96,100,195,{100,120,1},.2f,28,true,true,7,84};
}
static FFrame Sample(const FPanel& Panel)
{
    const auto& C=Panel.Location();
    FFrame F;
    F.Sea=C.Sea;F.Tick=Panel.Tick();F.Verified=true;F.FreeView=Panel.FreeView();
    for(auto* Path:{&F.Actual,&F.Free}){
        Path->Light=C.Light;Path->State=EState::Moving;
        Path->Position={99,120,2};Path->TrailCount=std::min(F.Tick-C.First,12);
        for(int I=0;I<Path->TrailCount;I++)Path->Trail[I]={99.f-(Path->TrailCount-I)*.5f,120,2};
    }
    F.Pieces[0]={12,20,2,60,{91,100,3},{100,118,1},.25f,true,true};
    F.Pieces[1]={14,35,0,0,{100,122,1},{101,136,2},.6f,true,true};
    F.FlowAt={96,120,0};F.DX=.4f;F.DY=.1f;F.HasFlow=true;
    F.HasGap=true;F.EdgeA=F.Pieces[0].B;F.EdgeB=F.Pieces[1].A;F.Opening=4;
    if(F.Tick==C.Event){
        F.Free.Position={102,120,2};
        if(!F.FreeView){F.ContactPiece=12;F.Contact={100,118,0};}
    }
    return F;
}

static void Cursor()
{
    FPanel P;
    P.CanSwitch=true;
    assert(!P.Active()&&!P.Enabled(EKey::Tab)&&P.Enabled(EKey::Escape));
    P.Input(EKey::Escape);assert(P.Returning());
    assert(P.Open(Example())&&!P.Returning()&&!P.Running()&&P.Tick()==96);
    assert(P.Present(Sample(P))&&P.HasFrame()&&!P.Frame().ContactPiece);
    assert(!P.Enabled(EKey::Left)&&P.Enabled(EKey::Tab));
    P.Input(EKey::C);assert(P.FreeView()&&!P.HasFrame()&&P.Tick()==96);
    assert(P.Present(Sample(P)));
    P.Input(EKey::Space);P.Advance(.125);
    assert(P.Tick()==96&&P.HasFrame());
    P.Advance(.125);assert(P.Tick()==97&&!P.HasFrame());
    P.Advance(100);assert(P.Tick()==100);
    P.Advance(1);assert(P.Tick()==100);
    const auto Free=Sample(P);
    assert(P.Present(Free)&&!P.Frame().ContactPiece);
    P.Input(EKey::C);
    assert(!P.FreeView()&&!P.Running()&&!P.HasFrame()&&!P.Present(Free));
    assert(P.Present(Sample(P))&&P.Frame().ContactPiece==12);
    P.Input(EKey::V);assert(P.Overhead()&&P.HasFrame());
    P.Input(EKey::Left);assert(!P.HasFrame()&&!P.Frame().ContactPiece);
    P.Input(EKey::Two);P.Input(EKey::Space);P.Advance(.0625);
    assert(P.Tick()==100&&!P.QuarterSpeed());
    P.Advance(100);assert(P.AtEnd()&&!P.Running()&&!P.Enabled(EKey::Right));
    P.Input(EKey::One);P.Input(EKey::Space);
    assert(P.Tick()==96&&P.Running()&&P.QuarterSpeed());
    P.Input(EKey::Right);assert(P.Tick()==97&&!P.Running());
    P.Input(EKey::End);assert(P.Returning()&&!P.HasFrame()&&!P.Camera(1.5).Valid());
    auto Other=Example();Other.Matched=false;
    assert(P.Open(Other)&&P.Present(Sample(P))&&!P.Enabled(EKey::C));
    assert(P.Frame().Free.State==EState::Missing);
    Other.Verified=false;
    assert(!P.Open(Other)&&!P.Active()&&!P.HasFrame());
    std::puts("PASS local clock, same-tick copy switch, held contact, step, replay and return");
}

static void Evidence()
{
    FPanel P;
    assert(P.Open(Example()));
    P.Input(EKey::Space);P.Advance(5);P.Input(EKey::Space);
    const auto Original=Sample(P);
    assert(P.Present(Original)&&P.Frame().HasGap);
    auto Bad=Original;
    ++Bad.Actual.Light.Generation;
    assert(!P.Present(Bad)&&!P.HasFrame()&&!P.Frame().ContactPiece);
    Bad=Original;Bad.Sea.Run[0]++;assert(!P.Present(Bad));
    Bad=Original;Bad.Sea.Era++;assert(!P.Present(Bad));
    Bad=Original;Bad.Sea.Rules=100;assert(!P.Present(Bad));
    Bad=Original;--Bad.Tick;assert(!P.Present(Bad));
    Bad=Original;Bad.Verified=false;assert(!P.Present(Bad));
    Bad=Original;Bad.Pieces[0].Stationary=false;
    assert(P.Present(Bad)&&!P.Frame().HasGap&&!P.Frame().ContactPiece&&P.Frame().Pieces[1].Verified);
    Bad=Original;Bad.Pieces[0].Born=101;
    assert(P.Present(Bad)&&!P.Frame().HasGap&&!P.Frame().ContactPiece);
    Bad=Original;Bad.Contact.Z=-1;
    assert(P.Present(Bad)&&!P.Frame().ContactPiece);
    Bad=Original;Bad.Pieces[1].Slot=12;
    assert(P.Present(Bad)&&!P.Frame().Pieces[0].Verified&&!P.Frame().HasGap);
    Bad=Original;Bad.Pieces[0].Wear=2;Bad.DX=Bad.DY=0;Bad.Opening=-1;
    assert(P.Present(Bad)&&P.Frame().Pieces[0].Wear<0&&!P.Frame().HasFlow&&!P.Frame().HasGap);
    Bad=Original;Bad.Free.TrailCount=13;Bad.Actual.Trail[2].Z=std::numeric_limits<float>::quiet_NaN();
    assert(P.Present(Bad)&&!P.Frame().Free.TrailCount&&!P.Frame().Actual.TrailCount);
    Bad=Original;Bad.Free.State=EState::Eaten;Bad.Free.Eater=26;Bad.Free.Guest=true;Bad.Free.EndTick=101;
    assert(P.Present(Bad)&&P.Frame().Free.State==EState::Missing&&!P.Frame().Free.Eater);
    Bad.Free.EndTick=100;
    assert(P.Present(Bad)&&P.Frame().Free.Guest&&!P.Frame().Free.TrailCount);
    Bad.Free.Eater=7;assert(P.Present(Bad)&&!P.Frame().Free.Guest);
    Bad.Actual.State=EState::Interrupted;Bad.Actual.EndTick=99;Bad.Actual.Eater=32;
    assert(P.Present(Bad)&&!P.Frame().Actual.Eater&&!P.Frame().ContactPiece&&!P.Frame().HasFlow);
    auto Clip=Example();Clip.Released=0;
    assert(P.Open(Clip)&&!P.HasMover());
    Bad=Sample(P);Bad.ContactPiece=12;Bad.Contact={100,118,0};
    Bad.Free.State=EState::Eaten;Bad.Free.EndTick=96;Bad.Free.Guest=true;Bad.Free.Eater=19;
    assert(P.Present(Bad)&&!P.Frame().Free.Guest&&!P.Frame().ContactPiece);
    Clip.Mover=0;Clip.Released=85;
    assert(P.Open(Clip)&&!P.HasMover());
    Clip.Mover=7;Clip.Released=98;
    assert(P.Open(Clip)&&!P.HasMover());
    P.Input(EKey::Right);P.Input(EKey::Right);
    assert(P.HasMover());P.Input(EKey::Left);assert(!P.HasMover());
    Clip.Sea.Rules=100;assert(!P.Open(Clip)&&!P.Active());
    std::puts("PASS scoped light, reused slot, released and replaced reeds, incomplete paths and unseen meals");
}

static void Camera()
{
    FPanel P;
    volatile double zeroAspect=0.;
    assert(P.Open(Example())&&!P.Camera(zeroAspect).Valid());
    for(double Aspect:{16./9.,3440./1440.})for(float Scale:{1.f,2.f}){
        P.TextScale=Scale;
        auto F=Sample(P);F.Free.Position={181,113,9};F.Pieces[0].A.Z=14;
        assert(P.Present(F));
        for(int I=0;I<2;I++){
            const FShot Shot=P.Camera(Aspect);
            assert(Shot.Valid()&&Shot.X==100&&Shot.Y==120&&Shot.Z==1);
            assert(P.Overhead()?Shot.Altitude>1.35:Shot.Altitude<.4);
            const double C=std::cos(Shot.Heading),D=std::sin(Shot.Heading);
            const double H=std::sin(Shot.Altitude),L=std::cos(Shot.Altitude);
            const auto Check=[&](FPoint At){
                const double X=At.X-Shot.X+Shot.Distance*C*L,Y=At.Y-Shot.Y+Shot.Distance*D*L;
                const double Z=At.Z-Shot.Z-Shot.Distance*H;
                const double HalfWidth=((C*X+D*Y)*L-Z*H)*std::tan(Shot.Fov*.5);
                assert(std::abs(Y*C-X*D)<HalfWidth);
                assert(std::abs((C*X+D*Y)*H+Z*L)<HalfWidth/Aspect*(Scale==1?.67:.46));
            };
            Check(F.Actual.Position);Check(F.Free.Position);Check(F.EdgeA);Check(F.EdgeB);
            for(auto& Piece:F.Pieces){Check(Piece.A);Check(Piece.B);}
            P.Input(EKey::V);
        }
    }
    std::puts("PASS location framing, bank and overhead, outlying copy, large captions and ultrawide");
}

static void Canvas()
{
    namespace Keys=FlowCheck::EKeys;
    FlowCheck::FSurface Screen;
    FPanel P;
    P.CanSwitch=true;
    Screen.Paint(P);
    assert(Screen.Has(Keys::Escape)&&Screen.Controls.size()==1&&Screen.Says(L"Checking"));
    assert(P.Open(Example())&&P.Present(Sample(P)));
    Screen.Paint(P);
    assert(!Screen.Has(Keys::Left)&&Screen.Has(Keys::Right)&&Screen.Has(Keys::C)&&Screen.Has(Keys::Tab));
    assert(!Screen.Says(L"Wet contact")&&Screen.Says(L"Released 12 ticks ago"));
    P.Input(EKey::Space);P.Advance(1);P.Input(EKey::Space);
    const auto Event=Sample(P);
    assert(P.Present(Event)&&P.Tick()==100);
    for(const auto Size:{std::pair{1280,720},std::pair{1920,1080},std::pair{3440,1440}}){
        Screen.W=float(Size.first);Screen.H=float(Size.second);
        for(float Scale:{1.f,1.5f,2.f}){
            P.TextScale=Scale;P.Reduced=false;
            Screen.Paint(P);
            assert(Screen.Controls.size()==9&&Screen.Says(L"RECORDED WORLD")&&Screen.Says(L"Wet contact"));
            assert(Screen.Says(L"Opening   4.00")&&Screen.Says(L"#12    25% worn")&&Screen.Says(L"#14    60% worn"));
            assert(!Screen.Says(L"Guest")&&!Screen.Says(L"energy"));
            const auto Normal=Screen.Strokes.size();
            P.Reduced=true;
            Screen.Paint(P);
            assert(Screen.Strokes.size()<Normal&&Screen.Says(L"Wet contact")&&Screen.Controls.size()==9);
            P.Input(EKey::C);
            Screen.Paint(P);
            assert(Screen.Says(L"MATCHED COPY")&&!Screen.Says(L"worn")&&!Screen.Says(L"Wet contact"));
            assert(P.Present(Sample(P)));
            Screen.Paint(P);
            assert(Screen.Says(L"MATCHED COPY")&&Screen.Says(L"Only this reed")&&!Screen.Says(L"Wet contact"));
            P.Input(EKey::C);P.Input(EKey::V);
            assert(P.Present(Event));
        }
    }
    auto Loss=Event;
    Loss.Actual.State=EState::Expired;Loss.Actual.EndTick=100;
    Loss.Free.State=EState::Eaten;Loss.Free.EndTick=100;
    Loss.Free.Eater=13;Loss.Free.Guest=true;Loss.Free.Absorbed=4.5f;
    assert(P.Present(Loss));
    Screen.Paint(P);
    assert(Screen.Says(L"Expired")&&Screen.Says(L"Guest Lume #13")&&!Screen.Says(L"Wet contact"));
    assert(!P.Frame().Actual.TrailCount&&!P.Frame().Free.TrailCount);
    Loss.Free.Guest=false;Loss.Free.Absorbed=0;Loss.Free.Eater=7;
    assert(P.Present(Loss));
    Screen.Paint(P);
    assert(Screen.Says(L"0.00 energy")&&!Screen.Says(L"Guest"));
    P.Input(EKey::Left);
    assert(P.Present(Sample(P)));
    Screen.Paint(P);
    assert(!Screen.Says(L"#13")&&!Screen.Says(L"Expired")&&!Screen.Says(L"ate it"));
    P.Input(EKey::Space);P.Advance(1);P.Advance(100);
    auto End=Sample(P);
    End.Actual.State=EState::Uneaten;End.Actual.EndTick=P.Tick();
    End.Free.State=EState::Expired;End.Free.EndTick=P.Tick()-8;
    assert(P.Present(End)&&P.Frame().Actual.TrailCount==12&&!P.Frame().Free.TrailCount);
    Screen.Paint(P);
    assert(Screen.Says(L"Uneaten through tick 195")&&Screen.Says(L"Expired at tick 187"));
    assert(!Screen.Has(Keys::Right)&&Screen.Has(Keys::Left));
    assert(Screen.Has(Keys::SpaceBar)&&Screen.Says(L"\nReplay\n"));
    P.Input(EKey::Space);
    assert(P.Tick()==96&&!P.HasFrame());
    Screen.Paint(P);
    assert(!Screen.Says(L"Uneaten")&&!Screen.Says(L"Expired")&&!Screen.Says(L"Opening"));
    P.Input(EKey::Escape);Screen.Paint(P);
    assert(Screen.Controls.empty()&&Screen.Strokes.empty()&&Screen.Captions.empty());
    std::puts("PASS HUD, loading, pointer targets, overlay cutoffs, losses, reduced drawing, 720p–ultrawide and 100–200% text");
}

int main()
{
    Cursor();Evidence();Camera();Canvas();
    std::printf("Panel %zu B, frame %zu B, clip %zu B\n",sizeof(FPanel),sizeof(FFrame),sizeof(FClip));
}
