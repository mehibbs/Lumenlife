#pragma once
#include "LumeShore.h"
#include <array>
#include <cmath>

// Read-only views of one observed pass. Positions are native XY, times are
// completed 16 Hz ticks. No world pointers, searches by proximity or stepping.
namespace LumeReach
{
constexpr int FollowTicks=LL_SHORE_OUTCOME_TICKS;

struct FSea
{
    std::array<unsigned,4> Run{};
    unsigned Seed=0,Rules=0;
    int Era=0;
    bool Same(const FSea& B) const
    {
        return Run!=std::array<unsigned,4>{}&&Run==B.Run&&Seed==B.Seed&&
            Rules&&Rules==B.Rules&&Era>0&&Era==B.Era;
    }
};

// One contiguous verified interval in a Working Shore sea. Through must be
// clipped to the selected moment, even when the live clock has gone further.
struct FWindow
{
    FSea Sea;
    int First=0,Through=0;
    bool Verified=false;
    bool Covers(const FSea& Source,int Tick) const
    {
        const bool Working=Sea.Rules==LL_RULE_WORKING_SHORE_V1||Sea.Rules==LL_RULE_WORKING_SHORE_V2;
        return Verified&&Working&&Sea.Same(Source)&&First>=0&&First<=Tick&&Tick<=Through;
    }
};

struct FLife
{
    int Id=0,Birth=0,Entered=0;
    bool KnownAt(int Tick) const {return Id>0&&Birth<=Entered&&Entered>=0&&Entered<=Tick;}
    bool Same(const FLife& B) const {return Id==B.Id&&Birth==B.Birth&&Entered==B.Entered;}
};

struct FSubject
{
    FSea Sea;
    FLife Holder;
    int Piece=0,Born=0,Revision=0,HeldSince=0,Pair=0;
    int Light=0,LightBorn=0;
    unsigned LightGeneration=0; // a slot can recycle twice in the same tick

    bool PresentAt(int Tick) const
    {
        return Holder.KnownAt(Tick)&&Piece>0&&Born>=0&&Born<=Tick&&Revision>=0&&
            Light>0&&LightGeneration&&LightBorn>=0&&LightBorn<=Tick;
    }
    bool KnownAt(int Tick) const
    {
        return PresentAt(Tick)&&Pair>0&&Holder.Entered<=HeldSince&&Born<=HeldSince&&HeldSince<=Tick;
    }
    bool SameTarget(const FSubject& B) const
    {
        return Sea.Same(B.Sea)&&Holder.Same(B.Holder)&&Piece==B.Piece&&Born==B.Born&&
            Revision==B.Revision&&Light==B.Light&&LightBorn==B.LightBorn&&LightGeneration==B.LightGeneration;
    }
    bool Same(const FSubject& B) const
    {
        return SameTarget(B)&&HeldSince==B.HeldSince&&Pair==B.Pair;
    }
};

struct FPoint
{
    float X=0,Y=0;
    bool Finite() const {return std::isfinite(X)&&std::isfinite(Y);}
    bool Same(FPoint B) const {return X==B.X&&Y==B.Y;}
};

struct FPose
{
    FPoint Grip,A,B,Light;
    bool Valid() const {return Grip.Finite()&&A.Finite()&&B.Finite()&&!A.Same(B)&&Light.Finite();}
    bool Same(const FPose& P) const {return Grip.Same(P.Grip)&&A.Same(P.A)&&B.Same(P.B)&&Light.Same(P.Light);}
};

struct FSample
{
    FSubject Subject;
    int Tick=0;
    FPose Pose;
    bool HeldAndVerified=false; // includes reciprocal grip, live single light and active pair
    bool Visible(const FWindow& W) const
    {
        return HeldAndVerified&&W.Covers(Subject.Sea,Tick)&&Subject.KnownAt(Tick)&&Pose.Valid();
    }
};

inline bool CanBlend(const FWindow& W,const FSample& A,const FSample& B)
{
    return A.Visible(W)&&B.Visible(W)&&B.Tick-A.Tick==1&&A.Subject.Same(B.Subject);
}

enum class EPass { Unknown, Excluded, NearMiss, Displaced };
struct FPass
{
    // Two boundaries of the SAME tick. A previous render frame is not the
    // pre-haul segment. NearMiss requires an explicit observation.
    FSample Before,After;
    EPass Kind=EPass::Unknown;
};

enum class EReach { Unknown, Gained, Lost, Both, Neither };
enum class EEnd { Unknown, Eaten, Expired, Uneaten, Ambiguous };
struct FFollow
{
    FSubject Subject;
    int PassTick=0,Through=0; // last contiguous observation of this pass
    bool FixedMatch=false,WithMove=false,WithoutMove=false;
    int Death=0; // witnessed death of the holder, never inferred from absence
    int EndTick=0;
    EEnd End=EEnd::Unknown;
    FLife Eater;
    float Absorbed=0;
    int Interrupted=0; // first unresolved displacement, even if a meal is recorded later
};

// Return only the facts visible now. Neither a future record nor a stale
// selection can supply a name, outline or outcome to a paused panel.
struct FReading
{
    EPass Pass=EPass::Unknown;
    EReach Reach=EReach::Unknown;
    EEnd End=EEnd::Unknown;
    int Tick=0,Death=0,EndTick=0;
    FLife Eater;
    float Absorbed=0;
    FSubject Subject;
    FPose Before,After;

    bool HasOutline() const {return Pass==EPass::Displaced||Pass==EPass::NearMiss;}
    bool HolderAte() const {return End==EEnd::Eaten&&Eater.Same(Subject.Holder);}
};

inline FReading Read(const FWindow& W,int Cursor,const FPass* Pass,const FFollow* Follow=nullptr)
{
    FReading R;
    if(!Pass||!W.Covers(W.Sea,Cursor))return R;
    const auto& A=Pass->Before;
    const auto& B=Pass->After;
    if(B.Tick>Cursor||B.Tick<=0||!W.Covers(B.Subject.Sea,B.Tick)||Pass->Kind==EPass::Unknown)return R;
    R.Pass=EPass::Excluded;
    if(A.Tick!=B.Tick||!A.Visible(W)||!B.Visible(W)||!A.Subject.Same(B.Subject)||
       (Pass->Kind!=EPass::NearMiss&&Pass->Kind!=EPass::Displaced)||
       (A.Pose.A.Same(B.Pose.A)&&A.Pose.B.Same(B.Pose.B))||
       A.Pose.Light.Same(B.Pose.Light)!=(Pass->Kind==EPass::NearMiss))return R;
    R.Pass=Pass->Kind;R.Tick=B.Tick;R.Subject=B.Subject;R.Before=A.Pose;R.After=B.Pose;
    if(!Follow||Follow->PassTick!=R.Tick||!Follow->Subject.Same(R.Subject))return R;
    const FFollow& F=*Follow;
    if(F.Death>=R.Tick&&F.Death<=Cursor&&F.Death<=F.Through)R.Death=F.Death;
    if(Cursor==R.Tick||F.Through<=R.Tick||R.Pass!=EPass::Displaced)return R;
    if(F.FixedMatch&&(!R.Death||R.Death>R.Tick)){
        R.Reach=F.WithMove?(F.WithoutMove?EReach::Both:EReach::Gained):
            (F.WithoutMove?EReach::Lost:EReach::Neither);
    }
    const auto Observed=[&](int Tick){
        return Tick>R.Tick&&Tick<=Cursor&&Tick<=F.Through&&Tick-R.Tick<=FollowTicks;
    };
    if(F.Interrupted&&F.Interrupted<=R.Tick)return R;
    if(Observed(F.Interrupted)&&(!Observed(F.EndTick)||F.Interrupted<=F.EndTick)){
        R.End=EEnd::Ambiguous;R.EndTick=F.Interrupted;
        return R;
    }
    if(!Observed(F.EndTick))return R;
    if(F.End==EEnd::Eaten){
        if(!F.Eater.KnownAt(F.EndTick)||!std::isfinite(F.Absorbed)||F.Absorbed<0)return R;
        if(F.Eater.Id==R.Subject.Holder.Id&&
           (!F.Eater.Same(R.Subject.Holder)||(R.Death&&R.Death<F.EndTick)))return R;
        R.Eater=F.Eater;R.Absorbed=F.Absorbed;
    }else if(F.End==EEnd::Uneaten){
        if(F.EndTick-R.Tick!=FollowTicks)return R;
    }else if(F.End!=EEnd::Expired&&F.End!=EEnd::Ambiguous)return R;
    R.End=F.End;R.EndTick=F.EndTick;
    return R;
}
}
