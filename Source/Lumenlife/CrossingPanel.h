#pragma once
#include "FlowPanel.h"

namespace LumeCrossing
{
using LumeFlow::EKey;
using LumeFlow::FPoint;
using LumeFlow::FSea;
using LumeFlow::FPiece;
using LumeFlow::FShot;

struct FLife
{
    int Id=0,Birth=0,Entered=0;
    bool Same(const FLife& B) const {return Id==B.Id&&Birth==B.Birth&&Entered==B.Entered;}
};
struct FClip
{
    FSea Sea;
    FLife Traveller;
    int First=0,Event=0,Last=0;
    FPoint Centre; // location of the study, independent of the traveller
    float Heading=0,Radius=0; // forward yaw in radians and site radius in native units
    bool Verified=false,Matched=false;
    bool Valid() const
    {
        return Verified&&Sea.Same(Sea)&&(Sea.Rules==104||Sea.Rules==10401)&&
            Traveller.Id>0&&Traveller.Birth<=Traveller.Entered&&Traveller.Entered>=0&&
            Traveller.Entered<=First&&First<=Event&&Event<=Last&&First<Last&&
            Centre.Valid()&&std::isfinite(Heading)&&Radius>0&&std::isfinite(Radius);
    }
};

enum class EOutcome { Unknown, AlongBank, TurnedBack, Crossed, Interrupted, Dead };
struct FTrailPoint
{
    int Tick=0;
    FPoint Position;
    bool Shaded=false,Supported=false,Windward=false,Uncovered=false;
};
struct FPath
{
    FLife Traveller;
    FPoint Position; // body centre at the completed tick, including rendered height
    float Radius=0;
    bool Verified=false;
    float Energy=-1,Shade=-1; // cumulative expenditure and shade savings, never netted again
    float Relief=-1,Slip=-1; // instantaneous fractions for this step
    int Holding=-1; // -1 unknown, zero free, otherwise the held reed slot
    FTrailPoint Trail[128]{}; // oldest first, at most through the selected tick
    int TrailCount=0;
    EOutcome Outcome=EOutcome::Unknown;
    int OutcomeTick=0,EntryBank=0,ExitBank=0;
    bool ContinuousSupport=false,ConnectedSpan=false,Guest=false;

    bool Alive() const {return Verified&&Outcome!=EOutcome::Dead;}
    bool SupportedPassage() const
    {
        return Verified&&Outcome==EOutcome::Crossed&&EntryBank>0&&ExitBank>0&&
            EntryBank!=ExitBank&&ContinuousSupport&&ConnectedSpan&&Guest;
    }
};
struct FContact
{
    int Slot=0,Born=0,Revision=0,Pair=0,Side=0;
    FPoint Point; // measured pre-move footprint at this tick
    bool Verified=false;
};
struct FFrame
{
    FSea Sea;
    int Tick=0;
    bool Verified=false,FreeView=false;
    FPath Actual,Free; // Free omits only this traveller's relief and share of wear
    FPiece Pieces[8]{};
    FContact Contacts[8]{};
    bool HasGap=false,Disconnected=false;
    FPoint EdgeA,EdgeB;
    float Opening=0;

    const FPath& Selected() const {return FreeView?Free:Actual;}
    const FPath& Other() const {return FreeView?Actual:Free;}
    const FPiece* Piece(int Slot) const
    {
        for(const auto& P:Pieces)if(P.Verified&&P.Slot==Slot)return &P;
        return nullptr;
    }
    bool Touches(int Slot) const
    {
        for(const auto& C:Contacts)if(C.Verified&&C.Slot==Slot)return true;
        return false;
    }
};

class FPanel
{
    FClip Clip;
    FFrame Sample;
    double At=0,Hold=0;
    bool Playing=false,Slow=true,Above=false,Compare=false,Leaving=false;

    void Seek(double Next)
    {
        if(int(Next)!=Tick())Sample={};
        At=Next;
    }
    static float Quantity(float X){return X>=0&&std::isfinite(X)?X:-1.f;}
    static float Fraction(float X){return X>=0&&X<=1?X:-1.f;}

    void ReadPath(const FPath& P,FPath& Out,bool Masked) const
    {
        if(!P.Verified||!P.Traveller.Same(Clip.Traveller))return;
        // Geography is supplied by the host's bank test. Never derive an
        // arrival, a retreat or a working span from the on-screen distance.
        if(P.OutcomeTick>0&&P.OutcomeTick>=Clip.First&&P.OutcomeTick<=Tick()){
            const bool Banks=P.EntryBank>0&&P.ExitBank>0;
            if((P.Outcome==EOutcome::Crossed&&Banks&&P.EntryBank!=P.ExitBank)||
               (P.Outcome==EOutcome::TurnedBack&&Banks&&P.EntryBank==P.ExitBank)||
               P.Outcome==EOutcome::AlongBank||P.Outcome==EOutcome::Dead||P.Outcome==EOutcome::Interrupted){
                Out.Outcome=P.Outcome;Out.OutcomeTick=P.OutcomeTick;
                Out.EntryBank=P.EntryBank;Out.ExitBank=P.ExitBank;
                if(P.Outcome==EOutcome::Crossed&&!Masked){
                    Out.ContinuousSupport=P.ContinuousSupport;
                    Out.ConnectedSpan=P.ConnectedSpan;Out.Guest=P.Guest;
                }
            }
        }
        if(Out.Outcome!=EOutcome::Dead){
            if(!P.Position.Valid()||!(P.Radius>0&&std::isfinite(P.Radius))){Out={};return;}
            Out.Position=P.Position;Out.Radius=P.Radius;Out.Holding=P.Holding;
            Out.Slip=Fraction(P.Slip);
            Out.Relief=Masked&&Tick()>=Clip.Event&&P.Relief>0?-1.f:Fraction(P.Relief);
        }
        Out.Traveller=P.Traveller;Out.Verified=true;
        Out.Energy=Quantity(P.Energy);Out.Shade=Quantity(P.Shade);
        if(P.TrailCount<0||P.TrailCount>128)return;
        for(int I=0;I<P.TrailCount;I++){
            auto Step=P.Trail[I];
            if(Step.Tick<Clip.First||Step.Tick>Tick()||!Step.Position.Valid()||
               (Out.Outcome==EOutcome::Dead&&Step.Tick>=Out.OutcomeTick))continue;
            if(Out.TrailCount&&Step.Tick<=Out.Trail[Out.TrailCount-1].Tick){Out.TrailCount=0;return;}
            if(Masked&&Step.Tick>=Clip.Event)Step.Supported=false;
            Out.Trail[Out.TrailCount++]=Step;
        }
    }
public:
    float TextScale=1;
    bool CanSwitch=false,Reduced=false;
    bool Open(const FClip& C)
    {
        Sample={};Clip={};Playing=Compare=Above=Leaving=false;Slow=true;Hold=At=0;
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
        if(Key==EKey::C)return Clip.Matched&&HasFrame()&&Sample.Other().Verified;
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
        default:break; // the host loads another verified event on Tab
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
        if(!Active()||Leaving||!F.Verified||!F.Sea.Same(Clip.Sea)||Tick()!=F.Tick||Compare!=F.FreeView){
            Sample={};return false;
        }
        FFrame Next;
        Next.Sea=F.Sea;Next.Tick=Tick();Next.FreeView=Compare;
        ReadPath(F.Actual,Next.Actual,false);
        if(Clip.Matched)ReadPath(F.Free,Next.Free,true);
        if(!Next.Selected().Verified){Sample={};return false;}
        Next.Disconnected=F.Disconnected;
        if(F.HasGap&&F.EdgeA.Valid()&&F.EdgeB.Valid()&&F.Opening>0&&std::isfinite(F.Opening)){
            Next.HasGap=true;Next.EdgeA=F.EdgeA;Next.EdgeB=F.EdgeB;Next.Opening=F.Opening;
        }
        if(!Compare&&Next.Actual.OutcomeTick==Tick()&&(Next.Disconnected||Next.HasGap))
            Next.Actual.ConnectedSpan=false;
        for(int I=0;I<8;I++){
            const auto& P=F.Pieces[I];
            if(!P.Valid(Tick())||P.Slot==Next.Selected().Holding)continue;
            bool Unique=true;
            for(int J=0;J<8;J++)if(I!=J&&F.Pieces[J].Verified&&P.Slot==F.Pieces[J].Slot)Unique=false;
            if(!Unique)continue;
            Next.Pieces[I]=P;Next.Pieces[I].Wear=Fraction(P.Wear);
        }
        if(Next.Selected().Alive())for(int I=0;I<8;I++){
            const auto& C=F.Contacts[I];
            if(!C.Verified||!C.Point.Valid()||C.Pair<1||C.Pair>4||C.Side<0||C.Side>1)continue;
            const auto* P=Next.Piece(C.Slot);
            if(!P||P->Born!=C.Born||P->Revision!=C.Revision)continue;
            bool Unique=true;
            for(int J=0;J<8;J++)if(I!=J&&F.Contacts[J].Verified&&
                F.Contacts[J].Pair==C.Pair&&F.Contacts[J].Side==C.Side)Unique=false;
            if(Unique)Next.Contacts[I]=C;
        }
        Next.Verified=true;
        Sample=Next;
        return true;
    }

    // Low view tracks only the traveller and this step's soles. The overhead
    // view is pinned to the study site and fits both measured route histories.
    FShot Camera(double Aspect) const
    {
        if(!Active()||Leaving||!(Aspect>0&&std::isfinite(Aspect)))return {};
        const auto& Path=Sample.Selected();
        const bool WideView=Above||!Path.Alive();
        const auto& Aim=WideView?Clip.Centre:Path.Position;
        FShot S;
        S.X=Aim.X;S.Y=Aim.Y;S.Z=Aim.Z;S.Heading=Clip.Heading;
        S.Altitude=WideView?1.44:.32;S.Fov=WideView?1.04:.93;
        const double C=std::cos(S.Heading),D=std::sin(S.Heading);
        const double Along=std::cos(S.Altitude),Rise=std::sin(S.Altitude);
        const double Slope=std::tan(S.Fov*.5),Wide=.88*Slope;
        const double Tall=Wide*(.72-.25*(Scale()-1.))/Aspect;
        // The transport wraps below two outcome lines. Leave extra room
        // on that side for real trajectory points and pre-move markers.
        const double Below=Slope*(.53-.33*(Scale()-1.))/Aspect;
        const auto Fit=[&](FPoint P,double Radius=0){
            const double X=P.X-S.X,Y=P.Y-S.Y,H=P.Z-S.Z;
            const double Forward=X*C+Y*D,Depth=Forward*Along-H*Rise;
            const double Vertical=Forward*Rise+H*Along;
            double Need=std::max((std::abs(Y*C-X*D)+Radius)/Wide,(std::abs(Vertical)+Radius)/Tall);
            if(WideView||!Radius)Need=std::max(Need,(Radius-Vertical)/Below);
            S.Distance=std::max(S.Distance,Need+Radius-Depth);
        };
        if(WideView){
            S.Distance=Clip.Radius*std::max(std::hypot(1./Wide,Along),Along+Rise/Tall);
            for(const auto* Route:{&Sample.Actual,&Sample.Free}){
                if(Route->Alive())Fit(Route->Position,Route->Radius);
                for(int I=0;I<Route->TrailCount;I++)Fit(Route->Trail[I].Position);
            }
            for(const auto& P:Sample.Pieces)if(P.Verified){Fit(P.A);Fit(P.B);}
            if(Sample.HasGap){Fit(Sample.EdgeA);Fit(Sample.EdgeB);}
        }else Fit(Path.Position,Path.Radius*1.25);
        for(const auto& Contact:Sample.Contacts)if(Contact.Verified)Fit(Contact.Point);
        return S.Valid()?S:FShot{};
    }
};
}
