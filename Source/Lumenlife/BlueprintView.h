#pragma once
#include "FamilyBodies.h"
#include "GrowthRules.h"
#include "FlowPanel.h"
#include "LumeBlueprint.h"
#include "LumeFrame.h"
#include "WithinReach.h"

namespace LumeBlueprint
{
using LumeReach::FSea;
using LumeReach::FPoint;
using LumeFlow::FShot;

// The host verifies the run and supplies a bounded cut. No actor slots,
// borrowed samples, clocks or pointers into the ledger survive a frame.
enum class EKey { None, Left, Right, Space, J, A, R, B, M, C, G, V, One, Two, Three, Tab, Escape, End, I };
enum class EResult { Unknown, SameReed, Miss, Blocked, OtherReed };
enum class EChange { Reach, Growth };

// Both trials use one post-turn, pre-movement pose. Gap is distance to
// the shaft minus pickup radius in native units. Tangency is a miss.
struct FTrial
{
    FPoint Hand,Nearest;
    float Radius=0,Gap=0;
    EResult Result=EResult::Unknown;
};
struct FTest
{
    FPoint Shoulder,A,B; // front attachment and ends of the unhauled reed
    FTrial Original,Copy;
    int Donor=0; // parent serial for reach, zero for constructed growth
    EChange Change=EChange::Reach;
    float From=0,To=0;
};
struct FGrip
{
    int Tick=0,Piece=0,Born=0,Revision=0,Pair=0,Tip=1;
    int Released=0,Cause=0; // optional, LL_SHORE_RELEASE_* at the end of this hold
    float Grasp=-1,Carry=-1; // paid on this tick, negative for unavailable
    FTest Test,Growth;
    float Pressure=-2; // actual command in [-1,1], -2 if unrecorded
};
struct FClip
{
    FSea Sea;
    LumeBodies::FLine Family; // as of Through, empty for a missing life
    int First=0,Through=0,Initial=0,LostAt=0; // zero Initial opens at Through
    bool Archived=false,Verified=false,RecordOnly=false,Interrupted=false;
    FGrip Grips[3][2]{}; // first verified fresh grip in the window, young then mature
    FGrip Attempts[2]{}; // independent free-hand readings for the selected life
    LLBlueprintBirth Instructions[3]{}; // rule 110 only, in Family order
    float Pace[3]{-1,-1,-1}; // gene[0] positions the front attachment
    bool Valid() const;
};

// Unloaded lengths in native units, facing right from the body centre.
// A pickup radius is independent of both tissue width and reed width.
struct FHandShape
{
    float Stage=0,Radius=0,Shoulder=0,Target=0,Extension=0,PickupRadius=0;
    int Units=0;
    float Width() const {return 2*PickupRadius;}
};

struct FPose
{
    FPoint Centre,Shoulder,Target,Hand,A,B;
    float Radius=0,Heading=0,Width=0;
    double BodyZ=0,HandZ=0,AZ=0,BZ=0;
    int Piece=0,Born=0,Revision=0,Since=0,Pair=0;
    bool Bound=false;
};

class FPanel
{
    FClip Clip;
    FPose Pose;
    int At=0,Selected=0;
    double Fraction=0;
    bool Leaving=false,Playing=false,FamilyPage=false,Modelling=false,Above=false;
    EKey Copy=EKey::None;
    EKey Unavailable=EKey::None;
    void Seek(int Tick);
    int Start() const;
    int Last() const;
public:
    float TextScale=1;
    bool Reduced=false;
    bool Open(const FClip& C);
    bool Enabled(EKey Key) const;
    void Handle(EKey Key);
    void Advance(float Seconds);
    void Close();
    bool Active() const {return Clip.Verified;}
    bool Returning() const {return Leaving;}
    bool Running() const {return Playing;}
    bool Overhead() const {return Above;}
    bool Bodies() const {return FamilyPage;}
    bool Matched() const {return Modelling;}
    bool Comparing() const {return Copy!=EKey::None;}
    bool Growing() const {return Copy==EKey::G;}
    int Tick() const {return At;}
    int Index() const {return Selected;}
    int Id() const {return Clip.Family.Members[Selected].Id;}
    int Birth() const {return Clip.Family.Members[Selected].Birth;}
    int Piece() const {return Pose.Piece;}
    const FSea& Sea() const {return Clip.Sea;}
    const FPose& Frame() const {return Pose;}
    bool HasFrame() const {return Pose.Radius>0;}
    bool NeedsFrame() const;
    bool Present(const FSea& Source,const FLumeFrame& Frame);
    FShot Camera(double Aspect) const;
    float Scale() const {return std::isfinite(TextScale)?std::clamp(TextScale,1.f,2.f):1.f;}
    float Split() const {return .43f+.05f*(Scale()-1.f);}
    bool Archived() const {return Clip.Archived;}
    bool Endless() const {return LumeHasGrowth(Clip.Sea.Rules);}
    bool RecordOnly() const {return Clip.RecordOnly;}
    bool Interrupted() const {return Clip.Interrupted;}
    int LostAt() const {return !Selected&&Clip.LostAt<=At?Clip.LostAt:0;}
    int First() const {return Clip.First;}
    EKey Missing() const {return Unavailable;}
    LumeBodies::FLine Family() const;
    LLBlueprintBirth Instruction(int Member) const;
    FHandShape Shape(int Member,bool Matched,EKey Swap=EKey::None) const;
    int Observed(int Member,bool Adult) const;
    FGrip Grip() const;
    FGrip Attempt() const;
    FGrip Measurement() const; // only at the exact test tick
};
}

#include "BlueprintViewArt.inl"
