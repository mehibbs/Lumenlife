#include "../../Source/Lumenlife/WithinReach.h"
#include "../../Source/Lumenlife/FastClock.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include "Camera.h"
#include "Preview.h"
#include "Archive.h"
#include "Attempts.h"
#include "Study.h"
#ifdef NDEBUG
#error Assertions required
#endif
using namespace LumeReach;

// Synthetic records only. No trajectory here is an example from a sea.
static const FSea Sea{{1,2,3,4},17,100,2};
static const FWindow Window{Sea,90,200,true};
static const FSubject Subject{Sea,{7,-8,2},23,5,2,70,3,14,89,9};
static const FPass Move{
    {Subject,100,{{13,10},{10,10},{30,10},{30,12}},true},
    {Subject,100,{{13,11},{10,11},{30,11},{30,13}},true},
    EPass::Displaced};

static FFollow Meal()
{
    FFollow F;
    F.Subject=Subject;F.PassTick=100;F.Through=196;
    F.FixedMatch=true;F.WithMove=true;
    F.Death=104;F.End=EEnd::Eaten;F.EndTick=105;
    F.Eater={25,103,103};F.Absorbed=4.5f;
    return F;
}

static void Visibility()
{
    const auto F=Meal();
    assert(!Read(Window,100,nullptr).HasOutline());
    assert(Read(Window,99,&Move,&F).Pass==EPass::Unknown);
    const auto Now=Read(Window,100,&Move,&F);
    assert(Now.HasOutline()&&Now.Subject.Pair==3&&Now.Before.B.Y==10&&Now.After.B.Y==11);
    assert(Now.Reach==EReach::Unknown&&Now.End==EEnd::Unknown&&!Now.Death&&!Now.Eater.Id);
    const auto Next=Read(Window,101,&Move,&F);
    assert(Next.Reach==EReach::Gained&&!Next.Death&&!Next.Eater.Id);
    const auto Loss=Read(Window,104,&Move,&F);
    assert(Loss.Death==104&&!Loss.EndTick&&!Loss.Eater.Id&&!Loss.Absorbed);
    const auto Other=Read(Window,105,&Move,&F);
    assert(Other.End==EEnd::Eaten&&Other.Eater.Id==25&&!Other.HolderAte()&&Other.Absorbed==4.5f);
    assert(!Read(Window,103,&Move,&F).Death); // rewind after seeing the death
    FWindow W=Window;W.First=101;
    assert(Read(W,105,&Move,&F).Pass==EPass::Unknown);
    W=Window;W.Through=104;
    assert(Read(W,105,&Move,&F).Pass==EPass::Unknown);
    W=Window;W.Verified=false;
    assert(Read(W,105,&Move,&F).Pass==EPass::Unknown);
    W=Window;W.Sea.Run[3]++;
    assert(Read(W,105,&Move,&F).Pass==EPass::Unknown);
    W=Window;W.Sea.Rules=LL_RULE_WORKING_SHORE_V2;
    assert(W.Covers(W.Sea,100)&&!W.Covers(Window.Sea,100));
    for(const unsigned OtherRule:{0u,1u,2u,3u,4u,10101u,10102u}){
        W=Window;W.Sea.Rules=OtherRule;
        assert(!W.Covers(W.Sea,100));
    }
}

static void Discontinuities()
{
    FSample Prior=Move.Before;
    --Prior.Tick;
    assert(CanBlend(Window,Prior,Move.After));
    assert(!CanBlend(Window,Move.Before,Move.After));
    const auto Exclude=[&](auto Change){
        auto P=Move;
        Change(P.After);
        assert(!CanBlend(Window,Prior,P.After));
        const auto R=Read(Window,105,&P);
        assert(!R.HasOutline()&&!R.Subject.Holder.Id&&!R.Tick);
    };
    Exclude([](auto& S){++S.Subject.Sea.Run[0];});
    Exclude([](auto& S){++S.Subject.Sea.Seed;});
    Exclude([](auto& S){++S.Subject.Sea.Rules;});
    Exclude([](auto& S){++S.Subject.Sea.Era;});
    Exclude([](auto& S){++S.Subject.Holder.Id;});
    Exclude([](auto& S){++S.Subject.Holder.Birth;});
    Exclude([](auto& S){++S.Subject.Holder.Entered;});
    Exclude([](auto& S){++S.Subject.Piece;});
    Exclude([](auto& S){++S.Subject.Born;});
    Exclude([](auto& S){++S.Subject.Revision;});
    Exclude([](auto& S){++S.Subject.Pair;});
    Exclude([](auto& S){++S.Subject.HeldSince;});
    Exclude([](auto& S){++S.Subject.Light;});
    Exclude([](auto& S){++S.Subject.LightBorn;});
    Exclude([](auto& S){++S.Subject.LightGeneration;});
    Exclude([](auto& S){S.HeldAndVerified=false;});
    Exclude([](auto& S){++S.Tick;});
    Exclude([](auto& S){S.Pose.Grip.X=std::numeric_limits<float>::quiet_NaN();});
    Exclude([](auto& S){S.Pose.B=S.Pose.A;});
    auto P=Move;
    P.Kind=EPass::NearMiss;
    assert(Read(Window,100,&P).Pass==EPass::Excluded);
    P.After.Pose.Light=P.Before.Pose.Light;
    const auto F=Meal();
    const auto Miss=Read(Window,105,&P,&F);
    assert(Miss.Pass==EPass::NearMiss&&Miss.HasOutline()&&!Miss.EndTick&&Miss.Reach==EReach::Unknown);
    FPanel Near;
    assert(Near.View.Open(EEntry::Home,Window,&P,&F));
    Near.View.Input(EKey::Right);
    Near.HasContact=true;Near.OffMealTick=105;Near.OffEater=7;
    ShoreCanvas::FCanvas Surface;
    Surface.Draw(Near);
    assert(Surface.Says(L"stayed in place")&&!Surface.Says(L"moved the light"));
    Near.View.Input(EKey::F7);Surface.Draw(Near);
    assert(!Surface.Says(L"Contact point")&&Surface.Says(L"Light before"));
    Near.View.Input(EKey::Escape);
    for(int I=0;I<5;I++)Near.View.Input(EKey::Right);
    Surface.Draw(Near);
    assert(!Surface.Says(L"Without this push")&&!Surface.Says(L"ate the light"));
    P.After.Pose=P.Before.Pose;
    assert(Read(Window,100,&P).Pass==EPass::Excluded); // stationary overlap
}

static void Attribution()
{
    auto F=Meal();
    const auto See=[&](){return Read(Window,200,&Move,&F);};
    F.Subject.LightGeneration++;
    assert(!See().Eater.Id&&!See().Death&&See().Reach==EReach::Unknown);
    F=Meal();F.PassTick++;
    assert(!See().Eater.Id);
    F=Meal();F.FixedMatch=false;
    assert(See().Reach==EReach::Unknown&&See().End==EEnd::Eaten);
    F=Meal();F.WithoutMove=true;
    assert(See().Reach==EReach::Both);
    F.WithMove=false;
    assert(See().Reach==EReach::Lost);
    F.Eater=Subject.Holder;F.EndTick=101;
    assert(See().Reach==EReach::Lost&&See().HolderAte());
    F.WithoutMove=false;
    assert(See().Reach==EReach::Neither);
    F=Meal();F.Eater=Subject.Holder;
    assert(!See().Eater.Id); // died before the purported meal
    F.Death=0;F.Absorbed=0;
    assert(See().HolderAte()&&!See().Absorbed); // full at consumption
    F.EndTick=100;
    assert(See().End==EEnd::Unknown);
    F=Meal();F.Interrupted=103;
    assert(Read(Window,102,&Move,&F).End==EEnd::Unknown);
    assert(See().End==EEnd::Ambiguous&&!See().Eater.Id&&!See().Absorbed&&See().EndTick==103);
    F=Meal();F.Eater.Entered=106;
    assert(!See().Eater.Id);
    F=Meal();F.Absorbed=std::numeric_limits<float>::infinity();
    assert(!See().Eater.Id);
    F=Meal();F.End=EEnd::Expired;
    assert(See().End==EEnd::Expired&&!See().Eater.Id&&!See().Absorbed);
    F.End=EEnd::Uneaten;F.EndTick=195;
    assert(See().End==EEnd::Unknown);
    F.EndTick=196;
    assert(See().End==EEnd::Uneaten);
    F.Through=195;
    assert(See().End==EEnd::Unknown);
    F=Meal();F.Through=200;F.EndTick=197;
    assert(See().End==EEnd::Unknown);
    FPanel Complete;
    F=Meal();
    assert(Complete.View.Open(EEntry::Home,Window,&Move,&F));
    Complete.OffUneatenThrough=196;
    Complete.View.Input(EKey::Space);Complete.View.Advance(1.);Complete.View.Advance(30.);
    ShoreCanvas::FCanvas Surface;
    Surface.Draw(Complete);
    assert(Surface.Says(L"Without this push, no one ate"));
    Complete.View.Input(EKey::Left);Surface.Draw(Complete);
    assert(!Surface.Says(L"Without this push"));
}

static void FastForward()
{
    FLumeFastClock Clock;
    assert(Clock.Step(10.,.016f,true)==.016f);
    assert(Clock.Step(11.5,.25f,true)==1.5f);
    assert(Clock.Step(11.52,.02f,true)==.02f);
    assert(Clock.Step(12.,.25f,false)==.25f);
    assert(Clock.Step(13.,.25f,true)==.25f); // opening frame after a pause
    assert(Clock.Step(15.,.25f,true)==2.f);
    assert(Clock.Step(18.,.25f,true)==.25f); // long suspension
    assert(Clock.Step(17.,.25f,true)==.25f);
    assert(Clock.Step(18.,.25f,false)==.25f);
    puts("PASS fast clock, a short stall, pause, slow play, suspension and restart");
}

int main()
{
    FastForward();
    Visibility();Discontinuities();Attribution();Framing(Window,Move);
    Navigation(Window,Move,Meal());Controls(Window,Move);ReturnPath(Window,Move);
    Attempts(Window,Move,Meal());
    ShoreStudy::Check();
    Archive(709,10869,107,27,{270,10568,4},631505320u,1346826539u);
    Archive(71002,13315,122,63,{281,12353,8},2976901230u,1975200785u);
    Archive(71028,23838,302,51,{172,23526,18},3203702752u,522732108u);
    std::printf("PASS synthetic reed views, identity, exclusions, cursor, fixed reach and meals. Pass %zu B, follow %zu B, reading %zu B\n",
        sizeof(FPass),sizeof(FFollow),sizeof(FReading));
}
