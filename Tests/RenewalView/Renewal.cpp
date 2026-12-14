#include "../../Source/Lumenlife/RenewalPanel.h"
#include <cassert>
#include <cstdio>
#include "Canvas.h"
#ifdef NDEBUG
#error Assertions required
#endif
using namespace LumeRenewal;

// Synthetic observations only. No simulation, replay step or study verdict.
static FClip Example()
{
    FClip C;
    C.Sea={{1,2,3,4},21,3,1};
    C.Centre={100,130,2};C.Heading=1.4f;C.Radius=42;
    C.Verified=true;C.Count=4;C.Initial=1;
    const auto Add=[&](int I,int T,EKind Kind,FLife Life)->FEvent&{
        auto& E=C.Events[I];
        E.First=T-3;E.Tick=T;E.Last=T+3;E.Kind=Kind;E.Actor=Life;
        E.Piece=7;E.Verified=true;
        return E;
    };
    Add(0,55,EKind::Hold,{35,-11,100,0});
    auto& Link=Add(1,100,EKind::Release,{35,-11,100,0});
    Link.Causes=Motor|Age|Starved;
    Link.Peer=8;Link.Interval=EInterval::Observed;
    auto& Use=Add(2,307,EKind::Guest,{93,193,400,4});
    Use.Saving=.05678f;Use.Related=35;Use.Relation=ERelation::OtherLine;
    Use.Interval=EInterval::Missing;Use.Reason=EReason::DeathRelease;
    auto& End=Add(3,400,EKind::Death,{93,193,400,4});
    End.First=End.Last=End.Tick;
    return C;
}
static FFrame Sample(const FPanel& P)
{
    FFrame F;
    F.Sea=P.Location().Sea;F.Tick=P.Tick();F.Verified=true;
    F.HasActor=true;F.ActorId=P.Event().Actor.Id;F.Position={125,156,15};
    F.Pieces[0]={7,21,2,54,{77,125,1},{101,121,4},.25f,true,true};
    F.Pieces[1]={8,20,1,43,{101,125,3},{137,151,7},.5f,true,true};
    if(P.Index()==1&&P.Tick()<P.Event().Tick){F.Pieces[0].Stationary=false;F.Holders[0]=35;}
    return F;
}

static void ControlsAndCursor()
{
    FPanel P;
    assert(!P.Active()&&P.Enabled(EKey::Escape)&&!P.Enabled(EKey::Space));
    P.Input(EKey::Escape);assert(P.Returning());
    P.CanSwitch=true;
    assert(P.Open(Example())&&P.Enabled(EKey::Tab)&&!P.Returning());
    assert(P.Tick()==100&&P.Index()==1&&P.Visible()->AtDeath()&&!P.Running());
    const FFrame Dead=Sample(P);
    assert(P.Present(Dead)&&!P.Frame().HasActor);
    P.Input(EKey::Left);
    assert(P.Tick()==99&&!P.Visible()&&!P.HasFrame()&&!P.Present(Dead));
    assert(P.Present(Sample(P))&&P.Frame().HasActor&&P.Frame().Holders[0]==35);
    P.Input(EKey::Space);P.Advance(.03125f);assert(P.Tick()==99&&P.HasFrame());
    P.Advance(.03125f);assert(P.Tick()==100&&P.Running()&&!P.HasFrame());
    P.Input(EKey::Space);P.Advance(2);assert(!P.Running()&&P.Tick()==100);
    P.Input(EKey::Space);P.Advance(100);
    assert(P.Tick()==103&&P.AtEnd()&&!P.Running()&&!P.Enabled(EKey::Right));
    P.Input(EKey::Space);assert(P.Tick()==97&&!P.Visible()&&P.Running());
    P.Input(EKey::Right);assert(P.Tick()==98&&!P.Running());
    P.Input(EKey::V);assert(P.Overhead());
    P.Input(EKey::PageUp);
    assert(P.Tick()==55&&!P.Enabled(EKey::PageUp)&&P.Overhead()&&!P.Visible()->Actor.Died);
    P.Input(EKey::PageDown);P.Input(EKey::PageDown);
    assert(P.Tick()==307&&P.Visible()->Saving==.05678f&&!P.Visible()->Actor.Died);
    P.Input(EKey::Space);P.Input(EKey::PageDown);
    assert(P.Index()==3&&P.Tick()==400&&!P.Running()&&!P.Enabled(EKey::Space));
    assert(!P.Enabled(EKey::Left)&&!P.Enabled(EKey::Right)&&!P.Enabled(EKey::PageDown));
    P.Input(EKey::End);assert(P.Returning()&&!P.Visible()&&!P.Camera(1.8).Valid());
    std::puts("PASS paused entry, 16 Hz step, pause, bounded replay, event jumps, single tick, cancel and return");
}

static void Evidence()
{
    FPanel P;
    const auto Reject=[&](auto Change){
        auto C=Example();Change(C);
        assert(!P.Open(C)&&!P.Active()&&!P.Visible()&&!P.HasFrame());
    };
    Reject([](auto& C){C.Count=17;});
    Reject([](auto& C){C.Initial=C.Count;});
    Reject([](auto& C){C.Sea.Run={};});
    Reject([](auto& C){C.Events[0].Verified=false;});
    Reject([](auto& C){C.Events[1].Actor.Born=101;});
    Reject([](auto& C){C.Events[1].Peer=7;});
    Reject([](auto& C){C.Events[1].First=101;});
    Reject([](auto& C){std::swap(C.Events[0],C.Events[1]);});
    auto C=Example();
    C.Events[1].Saving=.99f;
    C.Events[2].Saving=std::numeric_limits<float>::quiet_NaN();
    C.Events[2].Related=93;
    assert(P.Open(C)&&P.Visible()->Saving<0&&P.Visible()->Reason==EReason::DeathRelease);
    P.Input(EKey::PageDown);
    assert(P.Visible()->Saving<0&&P.Visible()->Relation==ERelation::Unknown);
    P.Input(EKey::PageUp);P.Input(EKey::Left);
    const auto Original=Sample(P);
    const auto RejectFrame=[&](auto Change){
        auto F=Original;Change(F);
        assert(P.Present(Original)&&!P.Present(F)&&!P.HasFrame()&&!P.Frame().HasActor);
    };
    RejectFrame([](auto& F){++F.Sea.Era;});
    RejectFrame([](auto& F){++F.Sea.Rules;});
    RejectFrame([](auto& F){++F.Sea.Seed;});
    RejectFrame([](auto& F){++F.Sea.Run[1];});
    RejectFrame([](auto& F){++F.Tick;});
    RejectFrame([](auto& F){F.Verified=false;});
    auto F=Original;F.ActorId++;
    assert(P.Present(F)&&!P.Frame().HasActor&&!P.Frame().Pieces[0].Verified);
    F=Original;F.Pieces[1].Slot=7;
    assert(P.Present(F)&&!P.Frame().Pieces[0].Verified&&!P.Frame().Pieces[1].Verified);
    F=Original;F.Pieces[0].GrabTick=100;F.Pieces[1].Born=101;
    assert(P.Present(F)&&!P.Frame().Pieces[0].Verified&&!P.Frame().Pieces[1].Verified);
    F=Original;F.Pieces[0].Wear=2;F.Pieces[1].A.X=std::numeric_limits<float>::infinity();
    assert(P.Present(F)&&P.Frame().Pieces[0].Wear<0&&!P.Frame().Pieces[1].Verified);
    C.Events[1].Kind=EKind::Rejoin;C.Events[1].Actor.Died=0;C.Events[1].Causes=Strain;
    C.Events[1].Reason=EReason::NoLinkedBenefit;
    assert(P.Open(C)&&P.Visible()->Reason==EReason::NoLinkedBenefit&&!P.Visible()->AtDeath());
    assert(!P.HasFrame()&&P.Present(Sample(P))&&P.Frame().HasActor);
    std::puts("PASS scoped frames, prior life, release on death, missing credit, corrupt endpoints and unproven rejoin");
}

static void Survey()
{
    namespace Keys=ShoreCanvas::EKeys;
    FPanel P;
    RenewalCheck::FSurface Screen;
    Screen.Paint(P);
    assert(Screen.Hits.size()==1&&Screen.Offers(Keys::Escape)&&Screen.Says(L"Checking"));
    P.CanSwitch=true;
    assert(P.Open(Example())&&P.Present(Sample(P)));
    for(const auto Size:{std::pair{1280,720},std::pair{1920,1080},std::pair{3440,1440}}){
        Screen.W=float(Size.first);Screen.H=float(Size.second);
        for(float Scale:{1.f,1.5f,2.f}){
            P.TextScale=Scale;P.Reduced=false;
            Screen.Paint(P);
            assert(Screen.Hits.size()==8&&Screen.Offers(Keys::V)&&Screen.Offers(Keys::Tab));
            assert(Screen.Offers(Keys::PageUp)&&Screen.Offers(Keys::PageDown));
            assert(Screen.Says(L"Wild 21")&&Screen.Says(L"released #7 at death")&&Screen.Says(L"#7 joined #8"));
            assert(Screen.Says(L"Grip signal")&&Screen.Says(L"Energy depleted")&&Screen.Says(L"Age limit"));
            assert(Screen.Says(L"Legacy withheld")&&Screen.Says(L"Died 100")&&!Screen.Says(L"Guest"));
            assert(Screen.Says(L"25.0% worn")&&Screen.Says(L"50.0% worn")&&Screen.Strokes.size()==4);
            assert(Screen.Smallest>=12*Scale*.8f);
            P.Input(EKey::Left);
            assert(P.Present(Sample(P)));
            Screen.Paint(P);
            assert(Screen.Says(L"Tick 99")&&!Screen.Says(L"100")&&!Screen.Says(L"death")&&!Screen.Says(L"Died"));
            assert(!Screen.Says(L"joined")&&!Screen.Says(L"Legacy")&&!Screen.Says(L"#8")&&Screen.Strokes.empty());
            P.Input(EKey::PageDown);Screen.Paint(P);
            assert(Screen.Says(L"No scene")&&!Screen.Says(L"worn")&&Screen.Strokes.empty());
            assert(P.Present(Sample(P)));
            Screen.Paint(P);
            assert(Screen.Says(L"Guest")&&Screen.Says(L"Incomplete history")&&!Screen.Says(L"empty ticks"));
            assert(Screen.Says(L"Different founding line from #35")&&Screen.Says(L"0.05678 through tick 307"));
            assert(!Screen.Says(L"Died")&&Screen.Says(L"Born 193")&&Screen.Says(L"Gen 4"));
            const auto Full=Screen.Strokes.size();
            P.Reduced=true;Screen.Paint(P);
            assert(Screen.Strokes.size()<Full&&Screen.Says(L"0.05678")&&Screen.Smallest>=12*Scale*.8f);
            P.Input(EKey::PageUp);assert(P.Present(Sample(P)));
        }
    }
    P.Input(EKey::PageDown);P.Input(EKey::PageDown);Screen.Paint(P);
    assert(!Screen.Offers(Keys::PageDown)&&!Screen.Offers(Keys::SpaceBar)&&Screen.Offers(Keys::PageUp));
    P.Input(EKey::Escape);Screen.Paint(P);
    assert(P.Returning()&&Screen.Hits.empty()&&Screen.Captions.empty());
    std::puts("PASS HUD at 720p, 1080p and ultrawide, 100/150/200%, controls, reduced marks and pre-event silence");
}

static void GapsAndLinks()
{
    FPanel P;
    RenewalCheck::FSurface Screen;
    P.TextScale=2;
    auto C=Example();C.Sea.Rules=4;C.Count=2;
    auto& Last=C.Events[0];auto& Return=C.Events[1];
    Last.Kind=EKind::Leave;Last.Actor.Died=0;
    Return.Kind=EKind::Enter;Return.Actor={41,127,0,3};
    Return.First=2120;Return.Tick=2123;Return.Last=2126;
    Return.Interval=EInterval::Empty;Return.Peer=0;Return.Causes=0;
    assert(P.Open(C));Screen.Paint(P);
    assert(Screen.Says(L"Second Nature 21"));
    assert(Screen.Says(L"First inside")&&Screen.Says(L"Within 96 units")&&Screen.Says(L"2067 empty ticks"));
    assert(!Screen.Says(L"Legacy")&&!Screen.Says(L"restored"));
    P.Input(EKey::PageUp);Screen.Paint(P);
    assert(Screen.Says(L"Last inside")&&!Screen.Says(L"2067")&&!Screen.Says(L"#41"));
    P.Input(EKey::Space);P.Advance(100);
    assert(P.AtEnd()&&P.Index()==0&&P.Tick()==58);
    Return.Interval=EInterval::Missing;
    assert(P.Open(C));Screen.Paint(P);
    assert(Screen.Says(L"Incomplete history")&&!Screen.Says(L"empty"));
    C=Example();C.Events[1].Kind=EKind::Rejoin;C.Events[1].Causes=Motor|Strain;
    C.Events[1].Actor.Died=0;C.Events[1].Reason=EReason::NoLinkedBenefit;
    C.Events[2].Cumulative=false;C.Events[2].Reason=EReason::NoLoss;
    C.Events[2].Relation=ERelation::SameLine;
    assert(P.Open(C)&&P.Present(Sample(P)));Screen.Paint(P);
    assert(Screen.Says(L"#7 rejoined #8")&&Screen.Says(L"Strain")&&Screen.Says(L"effect on guest shade is unverified"));
    assert(!Screen.Says(L"restored")&&!Screen.Says(L"death"));
    P.Input(EKey::PageDown);Screen.Paint(P);
    assert(Screen.Says(L"0.05678 on tick 307")&&Screen.Says(L"Same founding line as #35")&&!Screen.Says(L"Descendant"));
    assert(Screen.Says(L"Earlier loss of shade is unverified"));
    C.Initial=2;C.Events[2].Saving=-1;C.Events[2].Reason=EReason::Missing;
    assert(P.Open(C));Screen.Paint(P);
    assert(Screen.Says(L"saving unrecorded")&&!Screen.Says(L"0.00000"));
    C.Events[2].Saving=0;assert(P.Open(C));Screen.Paint(P);
    assert(Screen.Says(L"0.00000")&&!Screen.Says(L"saving unrecorded"));
    C.Events[2].Saving=.000001f;assert(P.Open(C));Screen.Paint(P);
    assert(Screen.Says(L"<0.00001")&&!Screen.Says(L"0.00000"));
    std::puts("PASS exclusive 2067-tick vacancy, missing interval, unproven function, lineage and zero versus absent credit");
}

static void Focus()
{
    FPanel P;
    auto C=Example();
    C.Events[1].Actor.Died=0;
    C.Events[1].Causes=Motor;
    C.Events[1].Kind=EKind::Join;
    volatile double zeroAspect=0.;
    assert(P.Open(C)&&!P.Camera(zeroAspect).Valid());
    auto F=Sample(P);
    F.Position={140,22,21};
    F.Pieces[0].A={42,102,5};
    F.Pieces[1].B={177,191,2};
    assert(P.Present(F));
    RenewalCheck::FSurface Screen;
    for(float Width:{1280.f,3440.f})for(float Scale:{1.f,2.f}){
        Screen.W=Width;Screen.H=Width==1280?720.f:1440.f;
        P.TextScale=Scale;
        for(int I=0;I<2;I++){
            Screen.Paint(P);
            const auto& S=Screen.Lens;
            assert(S.Valid()&&S.X==C.Centre.X&&S.Y==C.Centre.Y&&S.Z==C.Centre.Z);
            assert(S.Heading==C.Heading&&(P.Overhead()?S.Altitude>1.35:S.Altitude<.5));
            const auto Point=[&](FPoint B){
                ShoreCanvas::FVector2D At;
                assert(Screen.ProjectWorldLocationToScreen({B.X*10.,B.Y*10.,B.Z*10.},At));
                assert(At.X>Screen.W*.14&&At.X<Screen.W*.86);
                assert(At.Y>Screen.H*.2&&At.Y<Screen.H*(Scale==2?.68:.80));
                return At;
            };
            Point(F.Position);
            assert(Screen.Strokes.size()==8);
            for(int J=0;J<2;J++){
                const auto A=Point(F.Pieces[J].A),B=Point(F.Pieces[J].B);
                const auto Line=Screen.Strokes[4+J*2];
                assert(std::hypot(A.X-Line.X,A.Y-Line.Y)<.01||std::hypot(B.X-Line.X,B.Y-Line.Y)<.01);
            }
            P.Input(EKey::V);
        }
    }
    F.HasActor=false;F.Position.X=999999;
    assert(P.Present(F)&&!P.Frame().HasActor&&P.Camera(1.8).Distance<1000);
    P.Input(EKey::Space);P.Advance(.0625f);
    assert(P.Running()&&!P.Present(F)&&!P.Running());
    P.Advance(100);assert(P.Tick()==101&&!P.HasFrame());
    // Two records at the same tick are independent selections, with no
    // implied vacant interval and no sharing of their projected markers.
    C.Events[2]=C.Events[1];C.Events[2].Kind=EKind::Break;C.Events[2].Actor={};
    C.Events[2].Interval=EInterval::Empty;
    assert(P.Open(C)&&P.Present(Sample(P)));
    P.Input(EKey::PageDown);
    assert(P.Tick()==100&&!P.HasFrame()&&P.Index()==2);
    Screen.Paint(P);
    assert(Screen.Says(L"came apart")&&!Screen.Says(L"empty")&&!Screen.Says(L"Shade was lost"));
    std::puts("PASS fixed pin, projected ends in both lenses, distant actor omitted, interrupted play and same-tick break");
}

int main()
{
    ControlsAndCursor();
    Evidence();
    Survey();
    GapsAndLinks();
    Focus();
    std::printf("PASS panel %zu bytes, clip %zu bytes, frame %zu bytes\n",sizeof(FPanel),sizeof(FClip),sizeof(FFrame));
}
