#include "../../Source/Lumenlife/RenewalPanel.h"
#include <cassert>
#include <cstdio>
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

int main()
{
    ControlsAndCursor();
    Evidence();
    std::printf("PASS panel %zu bytes, clip %zu bytes, frame %zu bytes\n",sizeof(FPanel),sizeof(FClip),sizeof(FFrame));
}
