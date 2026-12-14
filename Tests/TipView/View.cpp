#include "../../Source/Lumenlife/TipView.h"
#include <cassert>
#include <cstdio>
#include <limits>
#ifdef NDEBUG
#error Assertions required
#endif

namespace
{
using namespace LumeTips;

// Synthetic records for the reader, never observations about any sea.
FClip Fixture()
{
    const FSea Sea{{1,2,3,4},71038,LL_RULE_BLUEPRINT,1};
    FClip C;
    C.Verified=true;
    const FMember P{10,-120,0,{10},0},Child{35,850,0,{10,35},0};
    const FMember Spread{51,1860,0,{10,35},1},Loss{72,3749,4096,{35},0};
    C.Births[C.BirthCount++]={Sea,4096,P,Child,EEdit::Split};
    C.Births[C.BirthCount++]={Sea,4096,Child,Spread,EEdit::Spread};
    C.Births[C.BirthCount++]={Sea,4096,Spread,Loss,EEdit::Loss};
    auto& T=C.Turns[C.TurnCount++];
    T.Spread=4;T.Radius=10;T.Width=6;T.HasHalf=true;
    for(int I=0;I<=TurnTicks;++I){
        for(int Arm=0;Arm<T.Arms();++Arm){
            auto& Posed=T.Frame[Arm][I];
            const float X=800.f+.75f*I;
            const float Shaft=814.f+(.625f-.125f*Arm)*I;
            Posed.Centre={X,450};
            Posed.Shoulder={X+5,450};
            Posed.Tip[0]={X+14,Arm==1?450.f:455.f};
            if(Arm!=1)Posed.Tip[1]={X+14,445};
            Posed.A={Shaft,430};
            Posed.B={Shaft,470};
            Posed.Primary=Arm==3&&I>9?0:1;
            Posed.Second=Arm==0&&I>0&&I<10;
            Posed.Anchor[0]={Shaft,Posed.Tip[0].Y};
            Posed.Anchor[1]={Shaft,445};
            Posed.Cost=I*(4-Arm)*.0001;
            Posed.Error=.055*Arm;
        }
    }
    auto& Tie=C.Turns[C.TurnCount++];
    Tie=T;Tie.Spread=0;Tie.HasHalf=false;
    for(int I=0;I<=TurnTicks;++I){
        auto Posed=Tie.Frame[1][I];
        Posed.Tip[1]=Posed.Tip[0];
        Tie.Frame[0][I]=Tie.Frame[2][I]=Posed;
    }
    C.Turns[C.TurnCount++]=T;
    C.Turns[2].Steps=5;C.Turns[2].Stop=EStop::Interrupted;
    C.Turns[C.TurnCount++]=T;
    C.Turns[3].Steps=1;C.Turns[3].Stop=EStop::Dead;
    assert(C.Valid());
    return C;
}

void Validate(const FClip& C)
{
    int Checks=0;
    const auto Bad=[&](auto Alter){
        FClip D=C;
        Alter(D);
        FPanel P;
        assert(!D.Valid()&&!P.Open(D)&&!P.Active()&&!P.Turn()&&!P.Birth());
        assert(P.Open(C));++Checks;
    };
    Bad([](FClip& D){D.Verified=false;});
    Bad([](FClip& D){D.BirthCount=MaxBirths+1;});
    Bad([](FClip& D){D.TurnCount=-1;});
    Bad([](FClip& D){D.Births[0].Sea.Run={};});
    Bad([](FClip& D){D.Births[0].Sea.Rules=LL_RULE_BLUEPRINT_FIXED;});
    Bad([](FClip& D){D.Births[0].Parent.Death=D.Births[0].Child.Birth;});
    Bad([](FClip& D){D.Births[0].Through=849;});
    Bad([](FClip& D){D.Births[0].Child.Key[1]=34;});
    Bad([](FClip& D){D.Births[1].Child.Key[1]=10;});
    Bad([](FClip& D){D.Births[1].Child.Spread=-2;});
    Bad([](FClip& D){D.Births[2].Child.Death=4097;});
    Bad([](FClip& D){D.Births[2].Child.Key[0]=1;});
    Bad([](FClip& D){D.Births[2].Child.Spread=1;});
    Bad([](FClip& D){D.Turns[0].Steps=15;});
    Bad([](FClip& D){D.Turns[0].Constructed=false;});
    Bad([](FClip& D){D.Turns[0].Spread=5;});
    Bad([](FClip& D){D.Turns[0].Radius=0;});
    Bad([](FClip& D){D.Turns[0].Frame[1][0].A.X+=.01f;});
    Bad([](FClip& D){D.Turns[0].Frame[2][0].Tip[1].Y+=1;});
    Bad([](FClip& D){D.Turns[0].Frame[1][3].Primary=2;});
    Bad([](FClip& D){D.Turns[0].Frame[2][1].Second=true;});
    Bad([](FClip& D){D.Turns[0].Frame[0][1].Anchor[1].X+=.01f;});
    Bad([](FClip& D){D.Turns[0].Frame[3][9].Primary=2;});
    Bad([](FClip& D){D.Turns[0].Frame[3][11].Primary=1;});
    Bad([](FClip& D){D.Turns[0].Frame[0][10].Cost=0;});
    Bad([](FClip& D){D.Turns[0].Frame[0][10].Distance=1;});
    Bad([](FClip& D){D.Turns[0].Frame[0][10].Error=std::numeric_limits<double>::quiet_NaN();});
    Bad([](FClip& D){D.Turns[0].Frame[0][10].A.X=std::numeric_limits<float>::infinity();});
    FClip D=C;
    D.Births[2].Child.Key[0]=10;
    D.Turns[0].Constructed=false;
    D.Turns[0].Sea=C.Births[0].Sea;
    D.Turns[0].Actor={51,1860,1860};
    D.Turns[0].Tick=3896;D.Turns[0].Piece=71;D.Turns[0].Born=3852;
    assert(D.Valid()&&D.Births[2].Lost()==35);
    D.Turns[0].Born=3897;assert(!D.Valid());
    std::printf("PASS %d corrupted clips rejected, dated and constructed sources, either survivor\n",Checks);
}

void Navigate(FClip C)
{
    FPanel P,Cancel;
    assert(Cancel.Enabled(EKey::Escape)&&!Cancel.Enabled(EKey::C));
    Cancel.Handle(EKey::Escape);assert(Cancel.Returning()&&!Cancel.Open(C));
    assert(P.Open(C)&&!P.Open(C)&&P.Active()&&!P.Trials()&&!P.Running());
    C.Births[0].Child.Key[1]=0;
    assert(P.Birth()->Added()==35&&!P.Enabled(EKey::Left));
    P.Handle(EKey::Right);P.Handle(EKey::Tab);
    assert(P.Birth()->Lost()==10&&!P.Enabled(EKey::Right));
    P.Handle(EKey::C);
    assert(!P.Birth()&&P.Turn()&&P.Enabled(EKey::Four)&&!P.Passed(EArm::Split));
    P.Handle(EKey::Space);
    P.Advance(.125f);assert(P.Step()==0);
    P.Advance(.125f);assert(P.Step()==1);
    P.Advance(-1);P.Advance(std::numeric_limits<float>::quiet_NaN());assert(P.Step()==1);
    P.Advance(60);assert(P.Step()==2);
    P.Handle(EKey::Four);assert(P.Running()&&P.Arm()==EArm::Half);
    P.Handle(EKey::Left);assert(!P.Running()&&P.Step()==1);
    P.Handle(EKey::Space);
    for(int I=2;I<=TurnTicks;++I){
        assert(P.Running()&&!P.Passed(EArm::Split));
        P.Advance(.25f);assert(P.Step()==I);
        assert(P.Held(EArm::Half)==std::min(I,9));
    }
    assert(!P.Running()&&P.Passed(EArm::Split)&&!P.Passed(EArm::Single));
    assert(P.Moved(EArm::Split)==1&&P.Moved(EArm::Muted)==.6);
    P.Handle(EKey::B);assert(P.Index()==2&&P.Birth()->Lost()==10);
    P.Handle(EKey::C);P.Handle(EKey::Space);assert(P.Running()&&!P.Step());
    P.Handle(EKey::Tab);P.Handle(EKey::Four);
    assert(!P.Running()&&!P.Step()&&!P.Pose(EArm::Half)&&P.Arm()==EArm::Split);
    for(int I=1;I<4;++I){
        P.Handle(EKey::Space);
        for(int J=0;J<TurnTicks;++J)P.Advance(.25f);
        assert(!P.Running()&&!P.Passed(EArm::Split)&&P.Step()==P.Turn()->Steps);
        P.Handle(EKey::Tab);
    }
    assert(!P.Index());
    P.Handle(EKey::End);assert(P.Returning()&&!P.Active()&&!P.Enabled(EKey::Escape)&&!P.Turn());
    std::puts("PASS births, 16 steps, threshold, release, equal, interrupted, dead, replay and cancellation");
}

// The length of a ten-birth recording. Dates and keys are test inputs.
FClip Chain()
{
    FClip C;
    C.Verified=true;
    FMember Parent{100,10,0,{23},0};
    for(int I=0;I<10;++I){
        auto Child=Parent;
        Child.Id+=10;Child.Birth+=800;
        EEdit Edit=EEdit::Copy;
        if(I==0){Child.Key[1]=Child.Id;Edit=EEdit::Split;}
        if(I==8){Child.Spread=-1;Edit=EEdit::Spread;}
        if(I==9){Child.Spread=Child.Key[1]=0;Edit=EEdit::Loss;}
        C.Births[C.BirthCount++]={{{1,2,3,4},71013,LL_RULE_BLUEPRINT,2},Child.Birth,Parent,Child,Edit};
        Parent=Child;
    }
    return C;
}

void Follow()
{
    FClip C=Chain();
    FPanel P;
    assert(P.Open(C)&&P.NextEdit()==8&&!P.Enabled(EKey::C));
    P.Handle(EKey::Tab);assert(P.Index()==8&&P.Birth()->Child.Spread==-1);
    P.Handle(EKey::Tab);assert(P.Index()==9&&P.Birth()->Lost()==110);
    P.Handle(EKey::Tab);assert(P.Index()==0);
    for(int I=0;I<10;++I){
        assert(P.Index()==I&&P.Birth()->Through==P.Birth()->Child.Birth);
        P.Handle(EKey::Right);
    }
    for(int I=9;I>=0;--I){assert(P.Index()==I);P.Handle(EKey::Left);}
    C.Births[3].Edit=EEdit::RefusedSplit;
    FPanel Refused;
    assert(Refused.Open(C)&&Refused.NextEdit()==3);
    Refused.Handle(EKey::Tab);assert(Refused.Index()==3&&Refused.NextEdit()==8);
    C.BirthCount=3;
    FPanel Only;
    assert(Only.Open(C)&&Only.NextEdit()==-1);
    Only.Handle(EKey::Tab);assert(Only.Index()==1&&Only.NextEdit()==0);
    C.Births[0]=C.Births[1];C.Births[1]=C.Births[2];C.BirthCount=2;
    FPanel Copies;
    assert(Copies.Open(C)&&Copies.NextEdit()==-1);
    Copies.Handle(EKey::Tab);assert(Copies.Index()==1&&Copies.NextEdit()==-1);
    std::puts("PASS ten dated edges forward and back, edit jumps, rejection and next-record fallback");
}
}

int main()
{
    const auto C=Fixture();
    Validate(C);
    Navigate(C);
    Follow();
    std::printf("PASS panel %zu bytes\n",sizeof(LumeTips::FPanel));
}
