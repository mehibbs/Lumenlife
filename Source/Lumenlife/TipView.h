#pragma once
#include "WithinReach.h"
#include <algorithm>

namespace LumeTips
{
using LumeReach::FPoint;
using LumeReach::FSea;
using LumeReach::FLife;

constexpr int MaxBirths=12,MaxTurns=4,TurnTicks=16;
enum class EKey { None, Left, Right, Space, B, C, Tab, One, Two, Three, Four, Escape, End };
enum class EArm { Split, Single, Muted, Half };
enum class EEdit { Copy, Split, Loss, Spread, RefusedSplit, RefusedLoss };
enum class EStop { Complete, Interrupted, Dead };

// Each card is a dated record on its own verified rule 110 genealogy.
// Key[1]==0 denotes one tip. On loss the survivor moves to Key[0].
struct FMember
{
    int Id=0,Birth=0,Death=0; // zero Death means no death seen by Through
    int Key[2]{};
    int Spread=0; // signed half-spread in eighths of a body radius
};
struct FBirth
{
    FSea Sea;
    int Through=0;
    FMember Parent,Child;
    EEdit Edit=EEdit::Copy;
    int Added() const;
    int Lost() const;
};

// Native XY in one common coordinate system. The two Anchor positions are
// indexed like Tip, on the same shaft A..B. Primary is 1 or 2, zero if free.
// Second means the other tip actually bore on the shaft during this step.
struct FPose
{
    FPoint Centre,Shoulder,Tip[2],A,B,Anchor[2];
    int Primary=0;
    bool Second=false;
    double Cost=0,Error=-1; // cumulative effort and absolute angular error (radians, -1 if unavailable)
    double Distance=-1; // measured displacement in radii, -1 uses the shaft midpoint
};

// A matched turn on disposable copies. A constructed layout has no implied
// recorded action. Set Sea, Actor and the shaft key only for a dated source.
// Frame[arm][0] is the common start, [1..Steps] are completed steps.
struct FTurn
{
    FSea Sea;
    FLife Actor;
    int Tick=0,Piece=0,Born=0,Revision=0;
    bool Constructed=true,HasHalf=false;
    int Spread=0,Steps=TurnTicks;
    float Radius=0,Width=0;
    EStop Stop=EStop::Complete;
    // Split, single, second contact muted at equal force, optional half force.
    FPose Frame[4][TurnTicks+1]{};
    int Arms() const {return HasHalf?4:3;}
};

// Host verifies checkpoints, actor, origin keys, contact solves and paired
// inputs before setting Verified. No borrowed world or solver state.
struct FClip
{
    bool Verified=false,Interrupted=false;
    int BirthCount=0,TurnCount=0;
    FBirth Births[MaxBirths]{};
    FTurn Turns[MaxTurns]{};
    bool Valid() const;
};

class FPanel
{
    FClip Clip;
    int BirthIndex=0,TurnIndex=0,At=0;
    EArm Selected=EArm::Split;
    bool Comparing=false,Leaving=false,Playing=false;
    double Fraction=0;
public:
    float TextScale=1;
    bool Reduced=false;
    bool Open(const FClip& C);
    bool Enabled(EKey Key) const;
    void Handle(EKey Key);
    void Advance(float Seconds);
    void Close();
    bool Active() const {return Clip.Verified&&!Leaving;}
    bool Returning() const {return Leaving;}
    bool Running() const {return Playing;}
    bool Trials() const {return Comparing;}
    int NextEdit() const; // another edited child in this cut, or -1
    bool Interrupted() const {return Clip.Interrupted;}
    float Scale() const {return std::isfinite(TextScale)?std::clamp(TextScale,1.f,2.f):1.f;}
    int Index() const {return Comparing?TurnIndex:BirthIndex;}
    int Count() const {return Comparing?Clip.TurnCount:Clip.BirthCount;}
    int Step() const {return At;}
    EArm Arm() const {return Selected;}
    const FBirth* Birth() const;
    const FTurn* Turn() const;
    const FPose* Pose(EArm Arm) const;
    double Moved(EArm Arm) const; // distance of shaft centre in body radii
    int Held(EArm Arm) const;
    bool Passed(EArm Arm) const; // completed 16 ticks holding and moved >= one radius
};
}
