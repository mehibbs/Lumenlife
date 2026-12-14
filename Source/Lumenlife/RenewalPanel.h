#pragma once
#include "FlowPanel.h"
#include <limits>

// A list of dated observations at one fixed site. Only the host reads a sea
// or projects a frame. Never advance the player's clock to fill an interval.
namespace LumeRenewal
{
using LumeFlow::FPoint;
using LumeFlow::FSea;
using LumeFlow::FPiece;
using LumeFlow::FShot;

enum class EKey { None, Left, Right, Space, PageUp, PageDown, V, Tab, Escape, End };
enum class EKind { Move, Hold, Release, Join, Rejoin, Break, Loss, Guest, Death, Leave, Enter };
enum class ERelation { Unknown, Child, Descendant, SameLine, OtherLine, NotDescendant };
enum class EInterval { Skipped, Observed, Empty, Missing };
enum class EReason { None, DeathRelease, NoLoss, MakerAlive, Generation, NoLivingWork, NoLinkedBenefit, Missing, Replacement };
enum ECause : unsigned { Motor=1, Strain=2, Starved=4, Age=8, Controls=16, Rejoin=32 };

struct FLife
{
    // Founders can predate the first observation. Zero is a real birth tick.
    static constexpr int UnknownBirth=std::numeric_limits<int>::lowest();
    int Id=0,Born=UnknownBirth,Died=0,Generation=-1;
};
struct FEvent
{
    int First=0,Tick=0,Last=0; // one continuous range, inclusive, possibly just Tick
    EKind Kind=EKind::Move;
    FLife Actor;
    int Piece=0,Peer=0; // slots, zero if absent. Peer on a release is a verified new link.
    unsigned Causes=0; // simultaneous native flags on this release
    ERelation Relation=ERelation::Unknown;
    int Related=0; // Actor's relation to this individual
    float Saving=-1; // observed incremental guest energy, never total shade
    EInterval Interval=EInterval::Skipped; // exclusive of both event ticks
    EReason Reason=EReason::None;
    bool Verified=false,Cumulative=true; // cumulative through Tick or just this step

    bool IsRelease() const
    {
        return Kind==EKind::Release||Kind==EKind::Join||Kind==EKind::Rejoin||
            (Kind==EKind::Move&&Causes);
    }
    bool AtDeath() const
    {
        return IsRelease()&&Actor.Died>0&&Actor.Died==Tick;
    }
    bool Valid() const
    {
        if(!Verified||First<0||First>Tick||Tick>Last||Actor.Id<0||Actor.Born>Tick||
           Actor.Died<0||(Actor.Died&&Actor.Died<Tick)||Piece<0||Peer<0||
           (Peer&&(!Piece||Peer==Piece)))return false;
        switch(Kind){
        case EKind::Death:return Actor.Id&&Tick>0&&(!Actor.Died||Actor.Died==Tick);
        case EKind::Break:return Piece&&Peer;
        case EKind::Loss:return true; // independent evidence of lost service
        case EKind::Guest:case EKind::Leave:case EKind::Enter:return Actor.Id>0;
        case EKind::Join:case EKind::Rejoin:return Actor.Id&&Piece&&Peer;
        case EKind::Release:case EKind::Hold:case EKind::Move:return Actor.Id&&Piece;
        default:return false;
        }
    }
};
struct FClip
{
    FSea Sea;
    FPoint Centre;
    float Heading=0,Radius=0; // radians, native units
    bool Verified=false;
    int Count=0,Initial=0; // zero-based selection
    FEvent Events[16]{};

    bool Valid() const
    {
        if(!Verified||!Sea.Same(Sea)||!Sea.Rules||!Centre.Valid()||!std::isfinite(Heading)||
           !(Radius>0&&std::isfinite(Radius))||Count<=0||Count>16||Initial<0||Initial>=Count)return false;
        for(int I=0;I<Count;I++){
            const auto& E=Events[I];
            if(!E.Valid()||(I&&Events[I-1].Tick>E.Tick))return false;
        }
        return true;
    }
};
struct FFrame
{
    FSea Sea;
    int Tick=0;
    bool Verified=false,HasActor=false;
    int ActorId=0;
    FPoint Position;
    FPiece Pieces[2]{}; // current projected endpoints only, identified by the host
    int Holders[2]{};   // zero for a loose piece
};

class FPanel
{
    FClip Clip;
    FFrame Sample;
    int Selected=0;
    double At=0;
    bool Playing=false,Above=false,Leaving=false;

    void Seek(double Next)
    {
        if(int(Next)!=Tick())Sample={};
        At=Next;
    }
    void Choose(int I)
    {
        Selected=I;At=Event().Tick;Playing=false;Sample={};
    }
public:
    float TextScale=1;
    bool CanSwitch=false,Reduced=false;

    bool Open(const FClip& C)
    {
        Above=Leaving=false;
        if(!C.Valid()){Clip={};Choose(0);return false;}
        Clip=C;
        for(int I=0;I<Clip.Count;I++){
            auto& E=Clip.Events[I];
            if(E.Actor.Died>E.Tick)E.Actor.Died=0;
            if(E.Kind==EKind::Death)E.Actor.Died=E.Tick;
            if(!E.IsRelease()&&E.Kind!=EKind::Death)E.Causes=0;
            if(E.AtDeath())E.Reason=EReason::DeathRelease;
            if(E.Related<=0||E.Related==E.Actor.Id||!E.Actor.Id)E.Relation=ERelation::Unknown;
            if(E.Kind!=EKind::Guest||!(E.Saving>=0&&std::isfinite(E.Saving)))E.Saving=-1;
            if(!I||E.Tick-Clip.Events[I-1].Tick<2)E.Interval=EInterval::Skipped;
        }
        Choose(Clip.Initial);
        return true;
    }
    bool Active() const {return Clip.Verified;}
    bool Returning() const {return Leaving;}
    bool Running() const {return Playing;}
    bool Overhead() const {return Above;}
    int Tick() const {return int(At);}
    int Index() const {return Selected;}
    const FClip& Location() const {return Clip;}
    const FEvent& Event() const {return Clip.Events[Selected];}
    bool AtEnd() const {return Active()&&Tick()==Event().Last;}
    const FEvent* Visible() const
    {
        return Active()&&!Leaving&&Tick()>=Event().Tick?&Event():nullptr;
    }
    float Scale() const {return std::isfinite(TextScale)?std::clamp(TextScale,1.f,2.f):1.f;}
    bool HasFrame() const {return Sample.Verified;}
    const FFrame& Frame() const {return Sample;}
    bool Enabled(EKey Key) const
    {
        if(Leaving||Key==EKey::None)return false;
        if(Key==EKey::Escape||Key==EKey::End)return true;
        if(!Active())return false;
        switch(Key){
        case EKey::Left:return Tick()>Event().First;
        case EKey::Right:return !AtEnd();
        case EKey::PageUp:return Selected>0;
        case EKey::PageDown:return Selected+1<Clip.Count;
        case EKey::Space:return Event().Last>Event().First;
        case EKey::Tab:return CanSwitch;
        case EKey::V:return true;
        default:return false;
        }
    }
    void Input(EKey Key)
    {
        if(!Enabled(Key))return;
        switch(Key){
        case EKey::Escape:case EKey::End:Playing=false;Leaving=true;Sample={};break;
        case EKey::Left:case EKey::Right:
            Playing=false;Seek(Tick()+(Key==EKey::Left?-1:1));break;
        case EKey::PageUp:case EKey::PageDown:Choose(Selected+(Key==EKey::PageUp?-1:1));break;
        case EKey::Space:
            if(AtEnd())Seek(Event().First);
            Playing=!Playing;break;
        case EKey::V:Above=!Above;break;
        default:break; // Tab requests a different site from the host.
        }
    }
    void Advance(float Seconds)
    {
        if(!Playing||!std::isfinite(Seconds)||Seconds<=0)return;
        Seek(std::min(double(Event().Last),At+16.*Seconds));
        if(AtEnd())Playing=false;
    }
    bool Present(const FFrame& F)
    {
        if(!Active()||Leaving||!F.Verified||!Clip.Sea.Same(F.Sea)||F.Tick!=Tick()){
            Playing=false;Sample={};return false;
        }
        FFrame Next;
        Next.Sea=F.Sea;Next.Tick=Tick();Next.Verified=true;
        const auto& Life=Event().Actor;
        if(F.HasActor&&Life.Id&&F.ActorId==Life.Id&&Life.Born<=Tick()&&
           (!Life.Died||Life.Died>Tick())&&F.Position.Valid()){
            Next.ActorId=Life.Id;Next.Position=F.Position;Next.HasActor=true;
        }
        for(int I=0;I<2;I++){
            auto P=F.Pieces[I];
            const int Id=F.Holders[I];
            if((P.Slot!=Event().Piece&&P.Slot!=Event().Peer)||Id<0||
               (F.Pieces[1-I].Verified&&P.Slot==F.Pieces[1-I].Slot))continue;
            if(Id){
                // A held frond has a moving spine and a real grip tick.
                if(!P.Verified||P.Stationary||P.Slot<=0||P.Born<0||P.Revision<0||
                   P.GrabTick<=0||P.GrabTick<P.Born||P.GrabTick>Tick()||
                   !P.A.Valid()||!P.B.Valid()||(P.A.X==P.B.X&&P.A.Y==P.B.Y)||
                   (Id==Life.Id&&!Next.HasActor))continue;
            }else if(!P.Valid(Tick()))continue;
            if(!(P.Wear>=0&&P.Wear<=1))P.Wear=-1;
            Next.Pieces[I]=P;Next.Holders[I]=Id;
        }
        Sample=Next;
        return true;
    }

    // Both lenses keep the same geographic pin. Fit only this frame's
    // material and the visible life, leaving room for the captions and dock.
    FShot Camera(double Aspect) const
    {
        if(!Active()||Leaving||!(Aspect>0&&std::isfinite(Aspect)))return {};
        FShot S;
        S.X=Clip.Centre.X;S.Y=Clip.Centre.Y;S.Z=Clip.Centre.Z;S.Heading=Clip.Heading;
        S.Altitude=Above?1.46:.40;S.Fov=Above?1.04:.92;
        const double C=std::cos(S.Heading),D=std::sin(S.Heading);
        const double Along=std::cos(S.Altitude),Rise=std::sin(S.Altitude);
        const double Slope=std::tan(S.Fov*.5);
        const double Wide=Slope*(.70-.16*(Scale()-1.));
        const double Tall=Slope*(.60-.25*(Scale()-1.))/Aspect;
        const double Span=Clip.Radius*(Above?1.:.44);
        S.Distance=Span*std::max(std::hypot(1./Wide,Along),Along+Rise/Tall);
        const auto Fit=[&](FPoint P){
            const double X=P.X-S.X,Y=P.Y-S.Y,Z=P.Z-S.Z;
            const double Forward=X*C+Y*D,Depth=Forward*Along-Z*Rise;
            const double Extent=std::max(std::abs(Y*C-X*D)/Wide,std::abs(Forward*Rise+Z*Along)/Tall);
            S.Distance=std::max(S.Distance,Extent*1.08+1.-Depth);
        };
        if(Sample.HasActor)Fit(Sample.Position);
        for(const auto& P:Sample.Pieces)if(P.Verified){Fit(P.A);Fit(P.B);}
        return S.Valid()?S:FShot{};
    }
};
}
