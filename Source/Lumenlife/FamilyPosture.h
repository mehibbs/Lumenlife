#pragma once
#include "FamilyBodies.h"
#include "WithinReachGrip.h"
#include <vector>

namespace LumeBodies
{
// A plan view in native lengths, looking down with the animal facing right.
// A limb without a recorded endpoint leaves no mark on the diagram.
enum class EUse { Foot, Paddle, Grip };
struct FMark
{
    int Pair=0;
    EUse Use=EUse::Foot;
    float Forward=0,Side=0;
};

struct FPosture
{
    int Tick=0,Pair=0,Piece=0,Supports=0;
    float Radius=0,Tilt=0,Load=0,Slip=0,Propulsion=0,Support=0,Stroke=0,Applied=0;
    std::vector<FMark> Marks;
    bool Valid() const {return Radius>0;}

    float Extent() const
    {
        float Result=Radius;
        for(const auto& P:Marks)
            Result=std::max(Result,std::max(std::abs(P.Forward),std::abs(P.Side)));
        return Result;
    }
};

struct FRecord : FLine
{
    FPosture Current,Earlier;
    float Extent() const {return std::max(Current.Extent(),Earlier.Extent());}

    template<class Source>
    void ReadPosture(const Source& Clock)
    {
        Current={};Earlier={};
        if(!Count||Members[0].Death||!LumeReach::HasLoadModel(Rules)||Tick<Clock.Oldest())return;
        LLShoreBody Body{};
        const int Id=Members[0].Id;
        if(!Clock.ReadBodyAt(Id,Tick,Body)||!ObserveBody(Body,false))return;
        if(Clock.ReadOppositeLoad(Id,Tick,Body)&&Body.scope.tick>=Clock.Oldest())ObserveBody(Body,true);
    }

    bool ObserveBody(const LLShoreBody& Body,bool Previous)
    {
        Earlier={};
        if(!Previous)Current={};
        const auto& M=Members[0];
        const int At=Body.scope.tick;
        const auto& G=Body.grip;
        if(!Count||M.Death||At<M.Entered||At>Tick||
           !LumeReach::SameBody(Body,Seed,Rules,Era,At,M.Id,M.Birth,M.Pairs)||
           (Previous?(!Current.Valid()||At>=Tick||bool(Current.Pair)==bool(G.activePair)):At!=Tick))return false;
        if(Body.birth.version!=LL_SHORE_BODY_ABI||
           (M.HasBody&&(Body.birth.reach!=M.Reach||Body.birth.power!=M.Power))||
           (M.HasBias&&(!Body.birth.hasBias||Body.birth.bias!=M.Bias))||
           !(Body.radius>0&&std::isfinite(Body.radius)&&Body.propulsion>=0&&Body.propulsion<=1&&
             Body.slip>=0&&Body.slip<=1&&Body.load>=0&&std::isfinite(Body.load)&&
             Body.support>=0&&std::isfinite(Body.support)&&std::isfinite(Body.tilt)&&
             Body.appliedBias>=-1&&Body.appliedBias<=1))return false;
        FPosture P;
        P.Radius=Body.radius;P.Tick=At;P.Pair=G.activePair;P.Piece=G.reed.slot;
        P.Load=Body.load;P.Tilt=Body.tilt;P.Slip=Body.slip;P.Propulsion=Body.propulsion;
        P.Support=Body.support;P.Applied=Body.appliedBias;
        const float C=std::cos(Body.angle),S=std::sin(Body.angle);
        P.Marks.reserve(2*G.pairs);
        for(int I=0;I<G.pairs;I++){
            bool Planted=false;
            for(int Side=0;Side<2;Side++){
                const auto Point=LumeReach::ContactFor(Body,I,Side);
                if(Point.Kind==LL_SHORE_NO_CONTACT)return false;
                Planted|=Point.Support>0;
                P.Stroke+=Point.Stroke;
                const auto Use=Point.Kind==LL_SHORE_GRASP?EUse::Grip:Point.Kind==LL_SHORE_FOOT?EUse::Foot:EUse::Paddle;
                const float X=Point.X-Body.x,Y=Point.Y-Body.y;
                if(!std::isfinite(X)||!std::isfinite(Y)||!std::isfinite(C)||!std::isfinite(S))return false;
                P.Marks.push_back({I+1,Use,X*C+Y*S,Y*C-X*S});
            }
            if(Planted)++P.Supports;
        }
        if(P.Supports!=Body.supportCount)return false;
        (Previous?Earlier:Current)=std::move(P);
        return true;
    }
};

// Paint geometry is built once per selected tick. Dots, chevrons and a
// diamond distinguish contacts without relying on their colours.
enum class EStroke { Radius, Heading, Foot, Paddle, Grip, Tilt, Birth, Display, Actual };
struct FPoint {float X,Y;};
inline std::array<FPoint,33> Ring(FPoint P,float Radius)
{
    std::array<FPoint,33> Points;
    for(int I=0;I<=32;I++){
        const float A=I*.19634954f;
        Points[I]={P.X+Radius*std::cos(A),P.Y+Radius*std::sin(A)};
    }
    return Points;
}

// One scale for all three lives and both display modes. Even in a legacy
// sea we can compare model radii without fabricating a historical pose.
template<class Stroke>
void DrawGrowth(const FLine& Line,int Index,bool Matched,Stroke Paint)
{
    if(Index<0||Index>=Line.Count)return;
    float Largest=0;
    for(int I=0;I<Line.Count;I++)Largest=std::max(Largest,Line.Members[I].Radius(1));
    const float Scale=63/Largest;
    const FPoint Centre{76,80};
    const float Shown=Line.Radius(Index,Matched)*Scale;
    const float Actual=Line.Radius(Index,false)*Scale;
    Paint(EStroke::Birth,Ring(Centre,Line.Members[Index].Radius(0)*Scale));
    Paint(EStroke::Display,Ring(Centre,Shown));
    Paint(EStroke::Heading,std::array<FPoint,2>{{Centre,{Centre.X+Shown,Centre.Y}}});
    if(Matched&&std::abs(Actual-Shown)>.5f){
        const auto Rim=Ring(Centre,Actual);
        for(int I=0;I<32;I+=2)Paint(EStroke::Actual,std::array<FPoint,2>{{Rim[I],Rim[I+1]}});
    }
}

template<class Stroke>
void Draw(const FPosture& Pose,float Extent,Stroke Line)
{
    if(!Pose.Valid()||!(Extent>=Pose.Extent()))return;
    const float Scale=65.f/Extent;
    const float R=Scale*Pose.Radius;
    const FPoint Centre{90,80};
    Line(EStroke::Radius,Ring(Centre,R));
    Line(EStroke::Heading,std::array<FPoint,3>{{{90+.6f*R,80-.2f*R},{90+R,80},{90+.6f*R,80+.2f*R}}});
    for(const auto& M:Pose.Marks){
        const float X=Centre.X+M.Forward*Scale,Y=Centre.Y-M.Side*Scale;
        const EStroke Ink=M.Use==EUse::Grip?EStroke::Grip:M.Use==EUse::Foot?EStroke::Foot:EStroke::Paddle;
        const float Length=std::hypot(M.Forward,M.Side);
        if(Length>Pose.Radius){
            const float T=Pose.Radius/Length;
            Line(Ink,std::array<FPoint,2>{{{90+(X-90)*T,80+(Y-80)*T},{X,Y}}});
        }
        if(M.Use==EUse::Foot)Line(Ink,Ring({X,Y},3.f));
        else if(M.Use==EUse::Paddle)Line(Ink,std::array<FPoint,3>{{{X-4,Y-4},{X+2,Y},{X-4,Y+4}}});
        else Line(Ink,std::array<FPoint,5>{{{X-6,Y},{X,Y-6},{X+6,Y},{X,Y+6},{X-6,Y}}});
    }
    // A separate side elevation shows measured trunk pitch. The contact
    // coordinates above are planar and carry no terrain height.
    const float DX=37*std::cos(Pose.Tilt),DY=37*std::sin(Pose.Tilt);
    Line(EStroke::Radius,std::array<FPoint,2>{{{187,80},{277,80}}});
    Line(EStroke::Tilt,std::array<FPoint,2>{{{232-DX,80+DY},{232+DX,80-DY}}});
    Line(EStroke::Tilt,Ring({232+DX,80-DY},3));
}
}
