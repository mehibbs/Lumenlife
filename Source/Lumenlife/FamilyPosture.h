#pragma once
#include "FamilyBodies.h"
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
    float Radius=0,Tilt=0,Load=0,Slip=0,Propulsion=0;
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
};

// Paint geometry is built once per selected tick. Dots, chevrons and a
// diamond distinguish contacts without relying on their colours.
enum class EStroke { Radius, Heading, Foot, Paddle, Grip, Tilt };
struct FPoint {float X,Y;};
template<class Stroke>
void Draw(const FPosture& Pose,float Extent,Stroke Line)
{
    if(!Pose.Valid()||!(Extent>=Pose.Extent()))return;
    const float Scale=65.f/Extent;
    const float R=Scale*Pose.Radius;
    const FPoint Centre{90,80};
    const auto Ring=[&](FPoint P,float Radius,EStroke Ink){
        std::array<FPoint,33> Points;
        for(int I=0;I<=32;I++){
            const float A=I*.19634954f;
            Points[I]={P.X+Radius*std::cos(A),P.Y+Radius*std::sin(A)};
        }
        Line(Ink,Points);
    };
    Ring(Centre,R,EStroke::Radius);
    Line(EStroke::Heading,std::array<FPoint,3>{{{90+.6f*R,80-.2f*R},{90+R,80},{90+.6f*R,80+.2f*R}}});
    for(const auto& M:Pose.Marks){
        const float X=Centre.X+M.Forward*Scale,Y=Centre.Y-M.Side*Scale;
        const EStroke Ink=M.Use==EUse::Grip?EStroke::Grip:M.Use==EUse::Foot?EStroke::Foot:EStroke::Paddle;
        const float Length=std::hypot(M.Forward,M.Side);
        if(Length>Pose.Radius){
            const float T=Pose.Radius/Length;
            Line(Ink,std::array<FPoint,2>{{{90+(X-90)*T,80+(Y-80)*T},{X,Y}}});
        }
        if(M.Use==EUse::Foot)Ring({X,Y},3.f,Ink);
        else if(M.Use==EUse::Paddle)Line(Ink,std::array<FPoint,3>{{{X-4,Y-4},{X+2,Y},{X-4,Y+4}}});
        else Line(Ink,std::array<FPoint,5>{{{X-6,Y},{X,Y-6},{X+6,Y},{X,Y+6},{X-6,Y}}});
    }
    // A separate side elevation shows measured trunk pitch. The contact
    // coordinates above are planar and carry no terrain height.
    const float DX=37*std::cos(Pose.Tilt),DY=37*std::sin(Pose.Tilt);
    Line(EStroke::Radius,std::array<FPoint,2>{{{187,80},{277,80}}});
    Line(EStroke::Tilt,std::array<FPoint,2>{{{232-DX,80+DY},{232+DX,80-DY}}});
    Ring({232+DX,80-DY},3,EStroke::Tilt);
}
}
