#include "../../Source/Lumenlife/TipView.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include "Canvas.h"
#ifdef TIP_VIEW_RECORDING
#include "TipTrials.inl"
#endif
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
            const int Charged=Arm==3?std::min(10,I):I;
            const float Shaft=814.f+(.625f-.125f*Arm)*Charged;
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
            Posed.Cost=Charged*(4-Arm)*.0001;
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
    Bad([](FClip& D){D.Births[0].Child.Spread=2;});
    Bad([](FClip& D){D.Births[2].Parent.Key[0]=36;});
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
    D.Turns[0].Frame[3][16].Cost+=.1;assert(!D.Valid());
    D.Turns[0].Frame[3][16].Cost=D.Turns[0].Frame[3][15].Cost;assert(D.Valid());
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

// Sea 71013 era 2. Pin the ten links from Tests/TipLine/Transcript.csv,
// masking every death and later event at the child's own admission.
FClip Chain()
{
    FClip C;
    C.Verified=true;
    const FMember Line[]={
        {146,11984,0,{79},0},{154,12465,0,{79,154},0},{171,13434,0,{79,154},0},
        {180,13997,0,{79,154},0},{186,14475,0,{79,154},0},{203,15622,0,{79,154},0},
        {224,16841,0,{79,154},0},{252,18653,0,{79,154},0},{282,20684,0,{79,154},0},
        {292,21506,0,{79,154},-1},{308,22497,0,{154},0}
    };
    for(int I=0;I<10;++I){
        EEdit Edit=EEdit::Copy;
        if(I==0)Edit=EEdit::Split;
        if(I==8)Edit=EEdit::Spread;
        if(I==9)Edit=EEdit::Loss;
        C.Births[C.BirthCount++]={{{1,2,3,4},71013,LL_RULE_BLUEPRINT,2},Line[I+1].Birth,Line[I],Line[I+1],Edit};
    }
    return C;
}

void Follow()
{
    FClip C=Chain();
    FPanel P;
    assert(P.Open(C)&&P.NextEdit()==8&&!P.Enabled(EKey::C));
    P.Handle(EKey::Tab);assert(P.Index()==8&&P.Birth()->Child.Spread==-1);
    P.Handle(EKey::Tab);assert(P.Index()==9&&P.Birth()->Lost()==79&&P.Birth()->Child.Key[0]==154);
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

void Layout(const FClip& C,int Width,int Height,float Scale)
{
    FTipCanvas Canvas(Width,Height);
    FPanel P,Cancel;
    P.TextScale=Cancel.TextScale=Scale;
    const bool Capture=Width==1280&&Scale==2;
    P.Reduced=Width==1920;
    Canvas.Render(Cancel);assert(Canvas.Has("Checking"));
    Canvas.Click(Cancel,EKey::Escape);assert(Cancel.Returning()&&Canvas.Captions.empty());
    assert(P.Open(C));
    Canvas.Render(P);
    const auto Click=[&](EKey Key){Canvas.Click(P,Key);};
    assert(Canvas.Has("copied as tip 35")&&Canvas.Has("Projected")&&Canvas.Has("Next edit"));
    if(Capture)Canvas.Save(L"FixtureSplit.png");
    Click(EKey::Tab);assert(Canvas.Has("spacing changes")&&Canvas.Has("+1/8"));
    if(Capture)Canvas.Save(L"FixtureSpread.png");
    Click(EKey::Right);assert(Canvas.Has("Tip 10 was lost")&&Canvas.Has("Died 4096"));
    if(Capture)Canvas.Save(L"FixtureLoss.png");
    Click(EKey::Left);assert(P.Index()==1);
    Click(EKey::C);assert(Canvas.Has("Constructed")&&Canvas.Has("Muted")&&!Canvas.Has("passed"));
    Click(EKey::Right);assert(Canvas.Has("Two contacts")&&!Canvas.Has("Released"));
    Click(EKey::Two);assert(P.Arm()==EArm::Single);
    Click(EKey::Three);assert(P.Arm()==EArm::Muted&&!Canvas.Has("Two contacts"));
    Click(EKey::Four);Click(EKey::Left);assert(!P.Step());
    Click(EKey::Space);
    for(int I=1;I<=TurnTicks;++I){
        P.Advance(.25f);Canvas.Render(P);
        if(I<10)assert(!Canvas.Has("Released"));
        else assert(Canvas.Has("Released at step 10"));
        if(I<TurnTicks)assert(!Canvas.Has("passed"));
        if(I==5){
            Click(EKey::One);
            if(Capture)Canvas.Save(L"FixtureHold.png");
            Click(EKey::Four);
        }
    }
    assert(Canvas.Has("Split passed")&&Canvas.Has("+0.20000")&&Canvas.Has("0.006400"));
    if(Capture)Canvas.Save(L"FixtureResult.png");
    Click(EKey::Tab);assert(!P.Step()&&P.Arm()==EArm::Split&&Canvas.Has("one site"));
    Click(EKey::Space);
    while(P.Running())P.Advance(.25f);
    Canvas.Render(P);assert(Canvas.Has("Equal result"));
    if(Capture)Canvas.Save(L"FixtureTie.png");
    Click(EKey::Tab);assert(!Canvas.Has("interrupted"));
    Click(EKey::Space);
    while(P.Running())P.Advance(.25f);
    Canvas.Render(P);assert(Canvas.Has("interrupted"));
    Click(EKey::Tab);assert(!Canvas.Has("died"));
    Click(EKey::Right);assert(Canvas.Has("died"));
    Click(EKey::B);assert(P.Index()==1);
    Click(EKey::Escape);assert(P.Returning());
    std::printf("PASS %d software frames %dx%d at %.0f%%, minimum fit %.2f%%\n",Canvas.Frames,Width,Height,
        100.*Scale,100.*Canvas.MinFit);
    assert(Canvas.MinFit>.97f);
}

void Limits(const FClip& C)
{
    FTipCanvas Canvas(1280,720);
    FPanel P;
    P.TextScale=std::numeric_limits<float>::infinity();assert(P.Scale()==1);
    P.TextScale=3;assert(P.Scale()==2);
    assert(P.Open(Chain()));
    for(int I=0;I<10;++I){
        Canvas.Render(P);
        assert(P.Index()==I&&Canvas.Has("Family record only")&&!Canvas.Has("Died"));
        if(I<8)assert(!Canvas.Has("spacing changes")&&!Canvas.Has("lost."));
        if(I==0)assert(Canvas.Has("12465")&&Canvas.Has("Tip 79 was copied as tip 154"));
        if(I==8)assert(Canvas.Has("21506")&&Canvas.Has("-1/8")&&Canvas.Has("Tip 154 moved up")&&!Canvas.Has("22497"));
        if(I==9)assert(Canvas.Has("22497")&&Canvas.Has("Tip 79 was lost")&&!Canvas.Has("26121"));
        if(I<9)Canvas.Click(P,EKey::Right);
    }
    Canvas.Click(P,EKey::Tab);assert(P.Index()==0);
    Canvas.Click(P,EKey::Tab);assert(P.Index()==8);
    Canvas.Click(P,EKey::Tab);assert(P.Index()==9);
    Canvas.Click(P,EKey::Escape);

    FClip Empty;
    Empty.Verified=true;
    FPanel Missing,Interrupted;
    assert(Missing.Open(Empty));Canvas.Render(Missing);assert(Canvas.Has("No matching"));
    Empty.Interrupted=true;
    assert(Interrupted.Open(Empty));Canvas.Render(Interrupted);assert(Canvas.Has("interrupted"));

    FClip Gaps=Chain();
    Gaps.Interrupted=true;
    Gaps.Births[1].Edit=EEdit::RefusedSplit;
    auto& Refusal=Gaps.Births[Gaps.BirthCount++];
    Refusal=Gaps.Births[9];
    Refusal.Edit=EEdit::RefusedLoss;
    Refusal.Parent=Refusal.Child;
    ++Refusal.Child.Id;Refusal.Through=++Refusal.Child.Birth;
    FPanel Refused;
    Refused.TextScale=2;assert(Refused.Open(Gaps));
    Canvas.Render(Refused);assert(Canvas.Has("recording has a gap"));
    Canvas.Click(Refused,EKey::Tab);assert(Canvas.Has("Split refused"));
    Canvas.Click(Refused,EKey::Left);Canvas.Click(Refused,EKey::Tab);
    for(int I=0;I<3;++I)Canvas.Click(Refused,EKey::Tab);
    assert(Canvas.Has("Loss refused")&&Canvas.Has("one tip"));

    // A rejected third tip and an independent spacing change at the
    // same birth. One edit must not hide the other in the caption.
    FClip Rejected;
    Rejected.Verified=true;Rejected.BirthCount=1;
    Rejected.Births[0]={Gaps.Births[0].Sea,14862,Gaps.Births[0].Child,
        {194,14862,0,{79,154},-1},EEdit::RefusedSplit};
    FPanel Combined;
    Combined.TextScale=2;assert(Combined.Open(Rejected));
    Canvas.Render(Combined);assert(Canvas.Has("Split refused")&&Canvas.Has("spacing still changed"));

    FClip Miss=C;
    Miss.BirthCount=0;Miss.TurnCount=1;
    auto& T=Miss.Turns[0];
    T.Constructed=false;
    T.Sea=C.Births[0].Sea;T.Actor={51,1860,1860};
    T.Tick=8720;T.Piece=141;T.Born=3852;
    for(int Arm=0;Arm<T.Arms();++Arm)for(int I=0;I<=T.Steps;++I){
        auto& Pose=T.Frame[Arm][I];
        Pose.Error=-1;
        // A missed diagonal shaft at constant distance. No second object.
        Pose.A={837,432};Pose.B={873,468};
        Pose.Primary=0;Pose.Second=false;
        if(I)Pose.Cost=T.Frame[Arm][1].Cost;
    }
    FPanel Missed;
    Missed.TextScale=2;assert(Missed.Open(Miss));
    Canvas.Render(Missed);assert(Canvas.Has("Recorded start")&&Canvas.Has("Reed 141")&&!Canvas.Has("Missed"));
    Canvas.Click(Missed,EKey::Right);assert(Canvas.Has("Missed the shaft")&&!Canvas.Has("No benefit"));
    for(int I=1;I<TurnTicks;++I)Missed.Handle(EKey::Right);
    Canvas.Render(Missed);
    assert(Canvas.Has("No benefit")&&Canvas.Has("error unavailable"));
    Canvas.Save(L"FixtureMiss.png");
    Canvas.Click(Missed,EKey::Escape);
    FPanel Threshold;
    FClip D=C;
    D.Turns[0].Frame[0][TurnTicks].Distance=std::nextafter(1.,0.);
    assert(Threshold.Open(D));Threshold.Handle(EKey::C);
    for(int I=0;I<TurnTicks;++I)Threshold.Handle(EKey::Right);
    assert(!Threshold.Passed(EArm::Split)); // use the measurement before display rounding
    Canvas.Render(Threshold);assert(Canvas.Has("<1.00000"));
    auto& One=D.Turns[0];
    for(int I=2;I<=TurnTicks;++I){
        One.Frame[0][I].Primary=0;
        One.Frame[0][I].Second=false;
    }
    FPanel Brief;
    Brief.TextScale=2;assert(Brief.Open(D));Brief.Handle(EKey::C);
    for(int I=0;I<TurnTicks;++I)Brief.Handle(EKey::Right);
    Canvas.Render(Brief);assert(Canvas.Has("only one tick"));
    std::printf("PASS %d extra software frames across history, missing events, refusals and miss, minimum fit %.2f%%\n",
        Canvas.Frames,100.*Canvas.MinFit);
    assert(Canvas.MinFit>.97f);
}

#ifdef TIP_VIEW_RECORDING
// In the combined tree exercise the recorded poses directly. The tests
// generating these turn frames independently check the native solver.
void Recording()
{
    auto C=Chain();
    assert(LumeTipTrials::Read(C,{5,6,7,8})&&C.TurnCount==2);
    FPanel P;
    P.TextScale=2;
    assert(P.Open(C));
    FTipCanvas Canvas(1280,720);
    Canvas.Render(P);Canvas.Save(L"Split154.png");
    Canvas.Click(P,EKey::Tab);Canvas.Save(L"Spread292.png");
    Canvas.Click(P,EKey::Tab);Canvas.Save(L"Loss308.png");
    Canvas.Click(P,EKey::C);
    for(int Test=0;Test<2;++Test){
        assert(P.Trials()&&P.Index()==Test&&P.Step()==0&&P.Turn()->Actor.Id==(Test?49:46));
        assert(Canvas.Has("Recorded start")&&Canvas.Has(Test?"Reed 54":"Reed 76")&&!Canvas.Has("71013"));
        for(int I=0;I<=TurnTicks;++I){
            if(I)P.Handle(EKey::Right);
            for(int Arm=0;Arm<4;Arm++){
                P.Handle(EKey(int(EKey::One)+Arm));Canvas.Render(P);
                assert(Canvas.Has("Two contacts")==(!Arm&&I&&(!Test||I<=12)));
                assert(Canvas.Has("Released at step 13")==bool(Test&&I>=13));
                assert(Canvas.Has("stop at release")==bool(Test&&I>=13));
                assert(Canvas.Has("all met the goal")==bool(!Test&&I==16));
                assert(Canvas.Has("only 12 ticks")==bool(Test&&I==16));
                assert(Canvas.Has("No benefit")==bool(Test&&I==16));
                assert(P.Step()==I&&P.Arm()==EArm(Arm));
                if(!Arm&&I==1&&!Test)Canvas.Save(L"Grip46.png");
                if(!Arm&&I==13&&Test)Canvas.Save(L"Release49.png");
                if(!Arm&&I==16)Canvas.Save(Test?L"Result49.png":L"Result46.png");
            }
        }
        Canvas.Click(P,EKey::Tab);
    }
    Canvas.Click(P,EKey::B);
    assert(P.Birth()->Child.Id==308&&Canvas.Has("71013")&&!Canvas.Has("71038"));
    std::printf("PASS 136 recorded poses across two turns and four arms, release at 13, minimum fit %.2f%%\n",
        100.*Canvas.MinFit);
    assert(Canvas.MinFit>.97f);
}
#endif
}

int main()
{
    const auto C=Fixture();
    Validate(C);
    Navigate(C);
    Follow();
    Gdiplus::GdiplusStartupInput Setup;
    ULONG_PTR Token=0;
    assert(Gdiplus::GdiplusStartup(&Token,&Setup,nullptr)==Gdiplus::Ok);
    for(float Size:{1.f,2.f}){
        Layout(C,1280,720,Size);
        Layout(C,1920,1080,Size);
    }
    Limits(C);
#ifdef TIP_VIEW_RECORDING
    Recording();
#endif
    Gdiplus::GdiplusShutdown(Token);
    std::printf("PASS panel %zu bytes\n",sizeof(LumeTips::FPanel));
}
