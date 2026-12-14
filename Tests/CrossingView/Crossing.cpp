#include "../../Source/Lumenlife/CrossingPanel.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include "Canvas.h"
#ifdef NDEBUG
#error Assertions required
#endif
using namespace LumeCrossing;

// Synthetic records exercise the display contract, not a sea or its physics.
static FClip Example()
{
    return {{{1,2,3,4},21,104,1},{35,55,55},96,100,227,{100,130,2},1.4f,38,true,true};
}
static FFrame Sample(const FPanel& P)
{
    FFrame Frame;
    Frame.Sea=P.Location().Sea;Frame.Tick=P.Tick();Frame.FreeView=P.FreeView();Frame.Verified=true;
    for(auto* Path:{&Frame.Actual,&Frame.Free}){
        Path->Traveller=P.Location().Traveller;Path->Verified=true;
        Path->Radius=8;Path->Holding=31;
        Path->Shade=.125f;Path->Energy=1.5f;
        Path->Relief=Path==&Frame.Actual?.25f:0;Path->Slip=.15f;
        for(int Tick=std::max(P.Location().First,P.Tick()-127);Tick<=P.Tick();Tick++){
            const float T=float(Tick-P.Location().First);
            Path->Position={82+T*.55f,120+(Path==&Frame.Actual?.06f:-.09f)*T,3};
            Path->Trail[Path->TrailCount++]={Tick,Path->Position,Tick%3==0,Tick>=100&&Tick<=104,Tick==98,Tick==99};
        }
    }
    Frame.Pieces[0]={7,32,2,55,{69,120,1},{91,121,2},.25f,true,true};
    Frame.Pieces[1]={8,44,1,61,{91,121,2},{116,130,2},.5f,true,true};
    Frame.Contacts[0]={7,32,2,2,0,{80,120,1},true};
    Frame.Contacts[1]={8,44,1,3,1,{93,122,1},true};
    return Frame;
}

static void Timing()
{
    FPanel P;
    P.CanSwitch=true;
    assert(!P.Active()&&P.Enabled(EKey::Escape)&&!P.Enabled(EKey::Tab));
    P.Input(EKey::Escape);assert(P.Returning());
    assert(P.Open(Example())&&P.Tick()==96&&!P.Running()&&P.QuarterSpeed());
    assert(P.Present(Sample(P))&&P.Enabled(EKey::C)&&P.Enabled(EKey::Tab));
    P.Input(EKey::Space);P.Advance(.125);assert(P.Tick()==96&&P.HasFrame());
    P.Advance(.125);assert(P.Tick()==97&&!P.HasFrame());
    P.Advance(90.);assert(P.Tick()==100);
    P.Advance(1.);assert(P.Tick()==100);
    const auto Old=Sample(P);
    assert(P.Present(Old));
    P.Input(EKey::C);assert(P.FreeView()&&!P.Running()&&P.Tick()==100&&!P.HasFrame());
    assert(!P.Present(Old)&&P.Present(Sample(P)));
    P.Input(EKey::Right);assert(!P.HasFrame()&&P.Tick()==101);
    P.Input(EKey::Two);P.Input(EKey::Space);P.Advance(.0625);assert(P.Tick()==102);
    P.Advance(100.);assert(P.AtEnd()&&!P.Running()&&!P.Enabled(EKey::Right));
    P.Input(EKey::Space);assert(P.Tick()==96&&P.Running());
    P.Input(EKey::End);assert(P.Returning()&&!P.Running()&&!P.Camera(1.5).Valid());
    auto Clip=Example();
    Clip.Matched=false;assert(P.Open(Clip)&&P.Present(Sample(P))&&!P.Enabled(EKey::C));
    assert(!P.Frame().Free.Verified&&!P.FreeView());
    Clip.Sea.Rules=101;assert(!P.Open(Clip)&&!P.HasFrame());
    std::puts("PASS loading, pause, step, held event, same-tick copy, replay and return");
}

static void Evidence()
{
    FPanel P;
    assert(P.Open(Example()));
    P.Input(EKey::Space);P.Advance(1);P.Input(EKey::Space);
    const auto Baseline=Sample(P);
    assert(P.Present(Baseline)&&P.Frame().Touches(7)&&P.Frame().Touches(8));
    assert(P.Frame().Actual.Outcome==EOutcome::Unknown&&!P.Frame().Actual.SupportedPassage());
    const auto Reject=[&](auto Change){
        auto Bad=Baseline;Change(Bad);
        assert(!P.Present(Bad)&&!P.HasFrame()&&!P.Frame().Touches(7));
    };
    Reject([](auto& F){++F.Sea.Run[2];});
    Reject([](auto& F){++F.Sea.Era;});
    Reject([](auto& F){++F.Sea.Seed;});
    Reject([](auto& F){++F.Actual.Traveller.Birth;});
    Reject([](auto& F){++F.Actual.Traveller.Entered;});
    Reject([](auto& F){++F.Tick;});
    auto F=Baseline;
    F.Pieces[0].Born++;
    F.Pieces[1].Stationary=false;
    assert(P.Present(F)&&!P.Frame().Touches(7)&&!P.Frame().Touches(8));
    F=Baseline;F.Actual.Holding=7;F.Contacts[1].Revision++;
    assert(P.Present(F)&&!P.Frame().Piece(7)&&!P.Frame().Touches(8));
    F=Baseline;F.Contacts[1].Pair=2;F.Contacts[1].Side=0;
    assert(P.Present(F)&&!P.Frame().Touches(7)&&!P.Frame().Touches(8));
    F=Baseline;F.Actual.Outcome=EOutcome::Crossed;F.Actual.OutcomeTick=101;
    F.Actual.EntryBank=1;F.Actual.ExitBank=2;
    F.Actual.ConnectedSpan=F.Actual.ContinuousSupport=F.Actual.Guest=true;
    assert(P.Present(F)&&P.Frame().Actual.Outcome==EOutcome::Unknown&&!P.Frame().Actual.ExitBank);
    F.Actual.OutcomeTick=100;assert(P.Present(F)&&P.Frame().Actual.SupportedPassage());
    F.Actual.Guest=false;assert(P.Present(F)&&!P.Frame().Actual.SupportedPassage());
    F.Actual.Guest=true;F.Actual.ContinuousSupport=false;
    assert(P.Present(F)&&!P.Frame().Actual.SupportedPassage());
    F.Actual.ContinuousSupport=true;F.Disconnected=true;
    assert(P.Present(F)&&!P.Frame().Actual.SupportedPassage()&&P.Frame().Actual.Shade==.125f);
    F.Actual.ExitBank=1;assert(P.Present(F)&&P.Frame().Actual.Outcome==EOutcome::Unknown);
    F.Actual.Outcome=EOutcome::TurnedBack;
    assert(P.Present(F)&&P.Frame().Actual.Outcome==EOutcome::TurnedBack);
    F.Actual.Outcome=EOutcome::AlongBank;F.Actual.Energy=std::numeric_limits<float>::quiet_NaN();
    F.Free.Verified=false;
    assert(P.Present(F)&&!P.Enabled(EKey::C)&&P.Frame().Actual.Energy<0);
    F.Actual.Outcome=EOutcome::Dead;F.Actual.OutcomeTick=99;
    assert(P.Present(F)&&!P.Frame().Selected().Alive()&&!P.Frame().Touches(7));
    assert(P.Frame().Actual.TrailCount==3);
    std::puts("PASS material and life identities, uncovered gap, independent shade, incomplete trip and bank tests");
}

static void Lens()
{
    FPanel P;
    // Use a runtime input like the viewport. MSVC 14.52 diagnoses the
    // constant zero inside the inlined projection past its early return.
    volatile double zeroAspect=0.;
    assert(P.Open(Example())&&!P.Camera(zeroAspect).Valid());
    P.Input(EKey::Space);P.Advance(1);P.Input(EKey::Space);
    auto F=Sample(P);
    F.Free.Position={174,128,9};F.Free.Trail[0].Position={40,191,3};
    F.Actual.Trail[0].Position={100,10,3}; // lower edge of an overhead route
    assert(P.Present(F));
    for(const double Aspect:{16./9.,3440./1440.})for(float Scale:{1.f,2.f}){
        P.TextScale=Scale;
        const auto Body=F.Actual.Position;
        for(int I=0;I<2;I++){
            const FShot S=P.Camera(Aspect);
            assert(S.Valid());
            const auto Aim=P.Overhead()?P.Location().Centre:Body;
            assert(S.X==Aim.X&&S.Y==Aim.Y&&S.Z==Aim.Z);
            assert(P.Overhead()?S.Altitude>1.35:S.Altitude<.4);
            const double X=std::cos(S.Heading),Y=std::sin(S.Heading);
            const double U=std::sin(S.Altitude),V=std::cos(S.Altitude);
            const auto InFrame=[&](FPoint B,double R){
                const double DX=B.X-S.X+X*V*S.Distance,DY=B.Y-S.Y+Y*V*S.Distance;
                const double H=B.Z-S.Z-U*S.Distance,Forward=X*DX+Y*DY;
                const double Span=(Forward*V-H*U-R)*std::tan(.5*S.Fov);
                assert(std::abs(X*DY-Y*DX)+R<Span);
                assert(std::abs(Forward*U+H*V)+R<Span/Aspect*(Scale==1?.68:.44));
            };
            InFrame(Body,F.Actual.Radius);
            for(const auto& C:F.Contacts)if(C.Verified)InFrame(C.Point,0);
            if(P.Overhead()){
                InFrame(F.Free.Position,F.Free.Radius);
                InFrame(F.Free.Trail[0].Position,0);
                const auto Low=F.Actual.Trail[0].Position;
                const double Forward=X*(Low.X-S.X)+Y*(Low.Y-S.Y);
                const double Depth=S.Distance+Forward*V-(Low.Z-S.Z)*U;
                const double Descent=-(Forward*U+(Low.Z-S.Z)*V)*Aspect/(Depth*std::tan(S.Fov*.5));
                assert(Descent<(Scale==2?.23:.58));
                for(const auto& Piece:F.Pieces)if(Piece.Verified){InFrame(Piece.A,0);InFrame(Piece.B,0);}
            }
            P.Input(EKey::V);
        }
    }
    P.Input(EKey::C);F.FreeView=true;
    assert(P.Present(F)&&P.Camera(1.8).X==F.Free.Position.X);
    P.Input(EKey::V);assert(P.Camera(1.8).X==P.Location().Centre.X);
    std::puts("PASS low traveller tracking, fixed overhead site, either branch and far route bounds");
}

static void Canvas()
{
    namespace Keys=FlowCheck::EKeys;
    FlowCheck::FCrossingSurface Screen;
    FPanel P;P.CanSwitch=true;
    Screen.Paint(P);
    assert(Screen.Has(Keys::Escape)&&Screen.Controls.size()==1&&Screen.Says(L"Checking"));
    assert(P.Open(Example())&&P.Present(Sample(P)));
    Screen.Paint(P);
    assert(Screen.Has(Keys::Right)&&!Screen.Has(Keys::Left)&&Screen.Has(Keys::C)&&Screen.Has(Keys::Tab));
    P.Input(EKey::Space);P.Advance(2);P.Input(EKey::Space);
    const auto Original=Sample(P);
    assert(P.Present(Original));
    for(const auto Size:{std::pair{1280,720},std::pair{1920,1080},std::pair{3440,1440}}){
        Screen.W=float(Size.first);Screen.H=float(Size.second);
        for(float Scale:{1.f,1.5f,2.f}){
            P.TextScale=Scale;P.Reduced=false;
            Screen.Paint(P);
            assert(Screen.Controls.size()==9&&Screen.Has(Keys::V));
            assert(Screen.Says(L"Recorded")&&Screen.Says(L"Carrying reed #31"));
            assert(Screen.Says(L"2 pre-move contacts")&&Screen.Says(L"#7    25.0% worn"));
            assert(Screen.Says(L"Shade saved 0.1250")&&Screen.Says(L"Spent 1.5000"));
            assert(Screen.Says(L"Windward")&&Screen.Says(L"Uncovered")&&Screen.Says(L"Footing"));
            assert(!Screen.Says(L"Crossed")&&!Screen.Says(L"other bank"));
            P.Input(EKey::V);
            Screen.Paint(P);
            const auto Full=Screen.Strokes.size();
            P.Reduced=true;Screen.Paint(P);
            assert(Screen.Strokes.size()<Full&&Screen.Says(L"2 pre-move contacts"));
            P.Input(EKey::C);Screen.Paint(P);
            assert(Screen.Says(L"MATCHED COPY")&&!Screen.Says(L"worn")&&Screen.Strokes.empty());
            auto Comparison=Sample(P);
            Comparison.Disconnected=Comparison.HasGap=true;Comparison.Opening=2.25f;
            Comparison.EdgeA={95,121,1};Comparison.EdgeB={97.25f,121,1};
            Comparison.Free.OutcomeTick=100;Comparison.Free.Outcome=EOutcome::TurnedBack;
            Comparison.Free.EntryBank=Comparison.Free.ExitBank=8;
            assert(P.Present(Comparison));Screen.Paint(P);
            assert(Screen.Says(L"Returned to the same bank")&&Screen.Says(L"Disconnected")&&Screen.Says(L"Gap 2.25"));
            assert(Screen.Says(L"Relief 0.0%")&&!Screen.Says(L"Footing"));
            for(auto& Contact:Comparison.Contacts)Contact={};
            assert(P.Present(Comparison));Screen.Paint(P);
            assert(Screen.Says(L"25.0% worn")&&Screen.Says(L"No verified foot contact"));
            assert(!P.Frame().Touches(7)&&!Screen.Says(L"Crossed"));
            P.Input(EKey::C);P.Input(EKey::V);assert(P.Present(Original));
        }
    }
    auto Interrupted=Original;
    Interrupted.Actual.Holding=0;Interrupted.Actual.Relief=0;
    Interrupted.Actual.Outcome=EOutcome::AlongBank;Interrupted.Actual.OutcomeTick=100;
    Interrupted.Actual.Shade=.19f;
    Interrupted.Pieces[0].Verified=Interrupted.Pieces[1].Verified=false;
    assert(P.Present(Interrupted));Screen.Paint(P);
    assert(Screen.Says(L"Along the bank")&&Screen.Says(L"Shade saved 0.1900")&&!Screen.Says(L"worn"));
    assert(!Screen.Says(L"Carrying")&&Screen.Says(L"No verified foot contact"));
    P.Input(EKey::Left);
    assert(P.Present(Sample(P)));Screen.Paint(P);
    assert(!Screen.Says(L"Along the bank"));
    P.Input(EKey::Escape);Screen.Paint(P);
    assert(Screen.Strokes.empty()&&Screen.Controls.empty()&&Screen.Captions.empty());
    std::puts("PASS HUD hit areas, independent shade, carrying, comparison, return, 720p to ultrawide and 100–200% text");
}

int main()
{
    Timing();Evidence();Lens();Canvas();
    std::printf("Panel %zu B, frame %zu B, clip %zu B\n",sizeof(FPanel),sizeof(FFrame),sizeof(FClip));
}
