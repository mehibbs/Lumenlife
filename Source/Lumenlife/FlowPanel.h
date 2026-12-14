#pragma once
#include <algorithm>
#include <array>
#include <cmath>

// Values from one reconstructed location. XY and rendered heights use native
// lengths. No simulation, clock, scratch buffer or actor is owned by the HUD.
namespace LumeFlow
{
struct FPoint
{
    float X=0,Y=0,Z=0;
    bool Valid() const {return std::isfinite(X)&&std::isfinite(Y)&&std::isfinite(Z);}
};
struct FSea
{
    std::array<unsigned,4> Run{};
    unsigned Seed=0,Rules=0;
    int Era=0;
    bool Same(const FSea& B) const
    {
        return Run!=std::array<unsigned,4>{}&&Run==B.Run&&Seed==B.Seed&&Rules==B.Rules&&Era>0&&Era==B.Era;
    }
};
struct FLight
{
    int Slot=0,Born=0;
    unsigned Generation=0;
    bool Same(const FLight& L) const {return Slot==L.Slot&&Born==L.Born&&Generation==L.Generation;}
};
struct FClip
{
    FSea Sea;
    FLight Light;
    int First=0,Event=0,Last=0;
    FPoint Centre;
    float Heading=0,Radius=0;
    bool Verified=false,Matched=false;
    int Mover=0,Released=0; // verified last holder and release tick at this location
    bool Valid() const
    {
        return Verified&&Sea.Same(Sea)&&Sea.Rules==103&&Light.Slot>0&&Light.Generation&&
            Light.Born>=0&&Light.Born<=First&&First<=Event&&Event<=Last&&First<Last&&
            Centre.Valid()&&std::isfinite(Heading)&&Radius>0&&std::isfinite(Radius);
    }
};

enum class EState { Missing, Moving, Eaten, Expired, Interrupted, Uneaten };
struct FPath
{
    FLight Light;
    EState State=EState::Missing;
    FPoint Position;
    int EndTick=0,Eater=0;
    float Absorbed=0;
    bool Guest=false,Interrupted=false;
    FPoint Trail[12]{}; // consecutive verified samples, oldest first through Tick-1
    int TrailCount=0;
    bool PresentAt(int Tick) const
    {
        return State==EState::Moving||(State==EState::Uneaten&&EndTick==Tick);
    }
};
struct FPiece
{
    int Slot=0,Born=0,Revision=0,GrabTick=0;
    FPoint A,B; // projected spine endpoints
    float Wear=-1;
    bool Verified=false,Stationary=false;
    bool Valid(int Tick) const
    {
        return Verified&&Stationary&&Slot>0&&Born>=0&&Born<=Tick&&Revision>=0&&GrabTick>=0&&
            (!GrabTick||(GrabTick>=Born&&GrabTick<=Tick))&&A.Valid()&&B.Valid()&&(A.X!=B.X||A.Y!=B.Y);
    }
};
struct FFrame
{
    FSea Sea;
    int Tick=0;
    bool Verified=false,FreeView=false;
    FPath Actual,Free;
    // Geometry is exclusively from the selected, displayed copy at Tick.
    FPiece Pieces[2]{};
    FPoint FlowAt;
    float DX=0,DY=0;
    bool HasFlow=false;
    FPoint Contact;
    int ContactPiece=0; // nonzero only for a verified wet contact on this tick
    FPoint EdgeA,EdgeB;
    float Opening=0;
    bool HasGap=false;

    const FPath& Selected() const {return FreeView?Free:Actual;}
    const FPath& Other() const {return FreeView?Actual:Free;}
};

enum class EKey { None, Left, Right, Space, One, Two, V, C, Tab, Escape, End };
struct FShot
{
    double X=0,Y=0,Z=0,Distance=0,Heading=0,Altitude=0,Fov=0;
    bool Valid() const {return Distance>0&&std::isfinite(Distance);}
};

class FPanel
{
    FClip Clip;
    FFrame Sample;
    double At=0,Hold=0;
    bool Playing=false,Slow=true,Above=false,Compare=false,Leaving=false;

    FPath Visible(const FPath& Source) const
    {
        if(!Source.Light.Same(Clip.Light))return {};
        if(Source.PresentAt(Tick())){
            if(!Source.Position.Valid())return {};
            FPath P;
            P.Light=Source.Light;P.State=Source.State;P.Position=Source.Position;
            P.Interrupted=Source.Interrupted;
            if(P.State==EState::Uneaten)P.EndTick=Source.EndTick;
            if(Source.TrailCount<0||Source.TrailCount>12||Source.TrailCount>Tick()-Clip.First)return P;
            for(int I=0;I<Source.TrailCount;I++){
                if(!Source.Trail[I].Valid())return P;
                P.Trail[I]=Source.Trail[I];
            }
            P.TrailCount=Source.TrailCount;
            return P;
        }
        if(Source.EndTick<Clip.First||Source.EndTick>Tick())return {};
        FPath P;
        P.Light=Source.Light;P.State=Source.State;P.EndTick=Source.EndTick;
        P.Interrupted=Source.Interrupted;
        if(P.State==EState::Eaten){
            if(Source.Eater<=0||!std::isfinite(Source.Absorbed)||Source.Absorbed<0)return {};
            P.Eater=Source.Eater;P.Absorbed=Source.Absorbed;
            P.Guest=!P.Interrupted&&Source.Guest&&HasMover()&&Clip.Released<=P.EndTick&&P.Eater!=Clip.Mover;
        }else if(P.State!=EState::Interrupted&&P.State!=EState::Expired&&P.State!=EState::Uneaten)return {};
        return P;
    }

    void Seek(double Next)
    {
        if(int(Next)!=Tick())Sample={};
        At=Next;
    }
public:
    float TextScale=1;
    bool Reduced=false,CanSwitch=false;

    // A failed switch clears the old scene. The host keeps the live frame
    // held until Returning() is handled, including the dismissal frame.
    bool Open(const FClip& C)
    {
        Sample={};Clip={};Playing=Above=Compare=Leaving=false;Slow=true;Hold=At=0;
        if(!C.Valid())return false;
        Clip=C;At=C.First;
        return true;
    }
    bool Active() const {return Clip.Verified;}
    bool Returning() const {return Leaving;}
    bool Running() const {return Playing;}
    bool FreeView() const {return Compare;}
    bool Overhead() const {return Above;}
    bool QuarterSpeed() const {return Slow;}
    int Tick() const {return int(At);}
    bool AtEnd() const {return Active()&&Tick()==Clip.Last;}
    bool HasMover() const {return Active()&&Clip.Mover>0&&Clip.Released>0&&Clip.Released<=Tick();}
    float Scale() const {return std::isfinite(TextScale)?std::clamp(TextScale,1.f,2.f):1.f;}
    const FClip& Location() const {return Clip;}
    bool HasFrame() const {return Sample.Verified;}
    const FFrame& Frame() const {return Sample;}
    bool Enabled(EKey Key) const
    {
        if(Leaving||Key==EKey::None)return false;
        if(Key==EKey::Escape||Key==EKey::End)return true;
        if(!Active())return false;
        if(Key==EKey::Left)return Tick()>Clip.First;
        if(Key==EKey::Right)return !AtEnd();
        if(Key==EKey::Tab)return CanSwitch;
        if(Key==EKey::C)return Clip.Matched;
        return true;
    }
    void Input(EKey Key)
    {
        if(!Enabled(Key))return;
        switch(Key){
        case EKey::Escape:case EKey::End:Playing=false;Leaving=true;Sample={};break;
        case EKey::Left:case EKey::Right:
            Playing=false;Hold=0;Seek(Tick()+(Key==EKey::Left?-1:1));break;
        case EKey::Space:
            if(AtEnd())Seek(Clip.First);
            Playing=!Playing;Hold=0;break;
        case EKey::One:case EKey::Two:Slow=Key==EKey::One;break;
        case EKey::V:Above=!Above;break;
        case EKey::C:Playing=false;Hold=0;Compare=!Compare;Sample={};break;
        default:break; // the host loads a new event on Tab
        }
    }
    void Advance(double Seconds)
    {
        if(!Playing||!std::isfinite(Seconds)||Seconds<=0)return;
        const double Pause=std::min(Seconds,Hold);
        Hold-=Pause;Seconds-=Pause;
        const bool Before=Tick()<Clip.Event;
        Seek(std::min(double(Before?Clip.Event:Clip.Last),At+Seconds*(Slow?4.:16.)));
        if(AtEnd())Playing=false;
        else if(Before&&Tick()==Clip.Event)Hold=1.25;
    }

    bool Present(const FFrame& F)
    {
        if(!Active()||Leaving||!F.Verified||!F.Sea.Same(Clip.Sea)||F.Tick!=Tick()||F.FreeView!=Compare){
            Sample={};return false;
        }
        FFrame Shown;
        Shown.Sea=F.Sea;Shown.Tick=Tick();Shown.FreeView=Compare;
        Shown.Actual=Visible(F.Actual);
        if(Clip.Matched)Shown.Free=Visible(F.Free);
        if(Shown.Selected().State==EState::Missing){Sample={};return false;}
        for(int I=0;I<2;I++){
            const auto& Reed=F.Pieces[I];
            if(!Reed.Valid(Tick()))continue;
            Shown.Pieces[I]=Reed;
            if(!(Reed.Wear>=0&&Reed.Wear<=1))Shown.Pieces[I].Wear=-1;
        }
        if(Shown.Pieces[0].Slot==Shown.Pieces[1].Slot)Shown.Pieces[0]=Shown.Pieces[1]={};
        if(F.HasGap&&Shown.Pieces[0].Verified&&Shown.Pieces[1].Verified&&F.EdgeA.Valid()&&F.EdgeB.Valid()&&
           std::isfinite(F.Opening)&&F.Opening>=0){
            Shown.HasGap=true;Shown.EdgeA=F.EdgeA;Shown.EdgeB=F.EdgeB;Shown.Opening=F.Opening;
        }
        const bool Drift=Shown.Selected().PresentAt(Tick())||
            (Shown.Selected().State==EState::Eaten&&Shown.Selected().EndTick==Tick());
        if(Drift&&F.HasFlow&&F.FlowAt.Valid()&&std::isfinite(F.DX)&&std::isfinite(F.DY)&&(F.DX!=0||F.DY!=0)){
            Shown.HasFlow=true;Shown.FlowAt=F.FlowAt;Shown.DX=F.DX;Shown.DY=F.DY;
        }
        if(Drift&&Tick()>=Clip.Event&&F.ContactPiece>0&&F.Contact.Valid()&&F.Contact.Z>=0){
            for(const auto& Reed:Shown.Pieces)if(Reed.Slot==F.ContactPiece){
                Shown.ContactPiece=Reed.Slot;Shown.Contact=F.Contact;
            }
        }
        Shown.Verified=true;
        Sample=Shown;
        return true;
    }

    // The gap stays at a fixed bank location as the light drifts. Fit the
    // site's horizontal disk, then widen only for measured outlying points.
    // Angles are radians, Fov is horizontal and lengths are native units.
    FShot Camera(double Aspect) const
    {
        if(!Active()||Leaving||!(Aspect>0&&std::isfinite(Aspect)))return {};
        FShot S;
        S.X=Clip.Centre.X;S.Y=Clip.Centre.Y;S.Z=Clip.Centre.Z;
        S.Heading=Clip.Heading;S.Altitude=Above?1.43:.36;S.Fov=Above?1.02:.92;
        const double C=std::cos(S.Heading),D=std::sin(S.Heading);
        const double Along=std::cos(S.Altitude),Rise=std::sin(S.Altitude);
        const double Slope=std::tan(.5*S.Fov);
        const double Wide=.89*Slope,Tall=(.66-.21*(Scale()-1.))*Slope/Aspect;
        S.Distance=Clip.Radius*std::max(std::hypot(1./Wide,Along),Along+Rise/Tall);
        const auto Fit=[&](FPoint P){
            const double X=P.X-S.X,Y=P.Y-S.Y,H=P.Z-S.Z;
            const double Forward=X*C+Y*D,Depth=Forward*Along-H*Rise;
            const double Need=std::max(std::abs(Y*C-X*D)/Wide,std::abs(Forward*Rise+H*Along)/Tall);
            S.Distance=std::max(S.Distance,Need-Depth);
        };
        for(const auto& Reed:Sample.Pieces)if(Reed.Verified){Fit(Reed.A);Fit(Reed.B);}
        if(Sample.HasGap){Fit(Sample.EdgeA);Fit(Sample.EdgeB);}
        if(Sample.ContactPiece)Fit(Sample.Contact);
        if(Sample.HasFlow)Fit(Sample.FlowAt);
        for(const auto* Path:{&Sample.Actual,&Sample.Free})if(Path->PresentAt(Tick())){
            Fit(Path->Position);
            for(int I=0;I<Path->TrailCount;I++)Fit(Path->Trail[I]);
        }
        return S.Valid()?S:FShot{};
    }
};
}
