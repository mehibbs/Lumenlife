#pragma once
#include "WithinReach.h"
#include <algorithm>

namespace LumeReach
{
enum class EMedium { Unknown, Deep, Shallows, Coast, Upland };
enum class EPossession { Unknown, Unavailable, Loose, Held, Other };

struct FAttemptStep
{
    EPossession Possession=EPossession::Unknown;
    bool HasEffort=false,HasMotion=false;
    float Grip=0,Carry=0; // energy debited in this tick, before any release
    float Moved=0; // distance this reed displaced this single light in this tick
};

struct FProgress
{
    EPossession Possession=EPossession::Unknown;
    bool HasEffort=false,HasMotion=false;
    int Pushes=0,ReleaseTick=0,Through=0;
    double Grip=0,Carry=0,Moved=0;
};

// One opportunity for a specific animal and light. A further displacement
// in this hold is a step of the same attempt, not another opportunity.
struct FAttempt
{
    FSubject Subject;
    int Index=0,Count=0,First=0; // zero-based index, First is the first action tick
    float Gap=0; // distance to the light minus feeding radius at First-1
    bool HasGap=false;
    EMedium Medium=EMedium::Unknown;
    EPossession Start=EPossession::Unknown;
    FPoint StartLight;
    bool HasStartLight=false;
    std::array<FAttemptStep,FollowTicks+1> Steps{}; // index T-First

    bool Valid(const FWindow& W,const FPass* Pass) const
    {
        if(Index<0||Index>=Count||First<=0||!W.Covers(Subject.Sea,First-1)||First>W.Through||
           (HasGap&&!std::isfinite(Gap))||
           (HasStartLight&&!StartLight.Finite()))return false;
        if(!Subject.Piece){
            return !Pass&&Start==EPossession::Unavailable&&!Subject.Pair&&!Subject.HeldSince&&
                !Subject.Born&&!Subject.Revision&&Subject.Holder.KnownAt(First-1)&&
                Subject.Light>0&&Subject.LightBorn>=0&&Subject.LightBorn<First&&Subject.LightGeneration;
        }
        if(!Subject.PresentAt(First-1))return false;
        if(Start==EPossession::Held&&!Subject.KnownAt(First-1))return false;
        if(!Pass)return Subject.Pair?Subject.KnownAt(First):!Subject.HeldSince;
        const auto R=Read(W,First,Pass);
        return R.HasOutline()&&R.Tick==First&&R.Subject.Same(Subject)&&
            (!HasStartLight||StartLight.Same(R.Before.Light));
    }

    bool SameEpisode(const FAttempt& B) const
    {
        const auto& Other=B.Subject;
        return First>0&&B.First>0&&std::abs(First-B.First)<=FollowTicks&&
            Subject.Sea.Same(Other.Sea)&&Subject.Holder.Same(Other.Holder)&&
            Subject.Light==Other.Light&&Subject.LightBorn==Other.LightBorn&&
            Subject.LightGeneration==Other.LightGeneration;
    }

    // The displayed endpoint is also the limit for the totals. Missing
    // charges withhold the sum rather than making an attempt look cheaper.
    FProgress Progress(int Cursor,const FReading& Result) const
    {
        FProgress P;
        if(First<=0||Cursor<First-1)return P;
        if(Cursor==First-1){P.Possession=Start;return P;}
        int Last=std::min(Cursor-First,FollowTicks);
        if(Result.EndTick>=First)Last=std::min(Last,Result.EndTick-First);
        if(Result.Death>=First)Last=std::min(Last,Result.Death-First);
        P.Through=First+Last;
        P.Possession=Steps[Last].Possession;
        P.HasEffort=P.HasMotion=true;
        for(int I=0;I<=Last;I++){
            const auto& S=Steps[I];
            const auto Prior=I?Steps[I-1].Possession:Start;
            if(!P.ReleaseTick&&Prior==EPossession::Held&&S.Possession==EPossession::Loose)
                P.ReleaseTick=First+I;
            if(S.HasEffort&&std::isfinite(S.Grip)&&std::isfinite(S.Carry)&&S.Grip>=0&&S.Carry>=0){
                P.Grip+=S.Grip;P.Carry+=S.Carry;
            }else P.HasEffort=false;
            if(S.HasMotion&&std::isfinite(S.Moved)&&S.Moved>=0){
                P.Moved+=S.Moved;
                if(S.Moved>0)++P.Pushes;
            }else P.HasMotion=false;
        }
        if(!P.HasEffort)P.Grip=P.Carry=0;
        if(!P.HasMotion){P.Pushes=0;P.Moved=0;}
        return P;
    }
};

// An observed meal also matters when the animal did not pick up the reed.
// Only the selected light is followed. Do not infer a causal reach change
// from the result of a multi-push episode.
inline FReading AttemptFacts(const FSubject& Subject,int First,int Cursor,const FFollow& F,FReading R)
{
    if(Cursor<First)return {};
    R.Reach=EReach::Unknown;
    R.Subject=Subject;R.Tick=First;
    if(F.PassTick!=First||!Subject.Same(F.Subject)||F.Through<First)return R;
    const auto Seen=[&](int T){return T>=First&&T<=Cursor&&T<=F.Through&&T-First<=FollowTicks;};
    if(Seen(F.Death))R.Death=F.Death;
    if(Seen(F.Interrupted)&&(!Seen(F.EndTick)||F.Interrupted<=F.EndTick)){
        R.End=EEnd::Ambiguous;R.EndTick=F.Interrupted;
        return R;
    }
    if(!Seen(F.EndTick)||(F.Interrupted&&F.Interrupted<First))return R;
    if(F.End==EEnd::Eaten){
        if((R.HasOutline()&&F.EndTick==First)||!F.Eater.KnownAt(F.EndTick)||
           !std::isfinite(F.Absorbed)||F.Absorbed<0)return R;
        if(F.Eater.Id==Subject.Holder.Id&&
           (!F.Eater.Same(Subject.Holder)||(R.Death&&R.Death<F.EndTick)))return R;
        R.Eater=F.Eater;R.Absorbed=F.Absorbed;
    }else if(F.End==EEnd::Uneaten){
        if(F.EndTick-First!=FollowTicks)return R;
    }else if(F.End!=EEnd::Expired&&F.End!=EEnd::Ambiguous)return R;
    R.End=F.End;R.EndTick=F.EndTick;
    return R;
}
}
