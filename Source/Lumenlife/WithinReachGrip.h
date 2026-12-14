#pragma once
#include "LumeShore.h"
#include <algorithm>
#include <cmath>

namespace LumeReach
{
inline bool HasLoadModel(unsigned Rules)
{
    return Rules==LL_RULE_WORKING_SHORE_V2||Rules==LL_RULE_SHORE_FIXED||Rules==LL_RULE_SHORE_MARKER;
}

inline bool SameBody(const LLShoreBody& Body,unsigned Seed,unsigned Rules,int Era,int Tick,int Id,int Birth,int Pairs)
{
    const auto& Scope=Body.scope;
    const auto& G=Body.grip;
    if(!HasLoadModel(Rules)||Scope.version!=LL_SHORE_BODY_ABI||!Scope.complete||!Body.poseValid||
        Scope.rules!=Rules||Scope.seed!=Seed||Scope.epoch!=Era||Scope.tick!=Tick||
        G.id!=Id||G.birth!=Birth||G.pairs!=Pairs||Pairs<2||Pairs>LL_SHORE_PAIRS||
        G.boundPair<0||G.boundPair>Pairs||G.activePair<0||G.activePair>Pairs)return false;
    // A free hand may have no current reading. A grasp must be bound.
    if(G.activePair)return G.activePair==G.boundPair&&G.reed.slot>0&&G.reed.born>=0&&G.reed.born<=Tick;
    return !G.reed.slot;
}

// In the projections side zero is the positive (-sin,cos) side. The mesh
// walks the negative side first. Preserve both shares in shallow water.
struct FContact
{
    int Kind=LL_SHORE_NO_CONTACT;
    float X=0,Y=0,Support=0,Stroke=0;
};
inline FContact ContactFor(const LLShoreBody& Body,int Index,int Half)
{
    if(Index<0||Index>=Body.grip.pairs||Index>=LL_SHORE_PAIRS||(Half!=0&&Half!=1))return {};
    const auto& P=Body.pair[Index];
    const int Side=1-Half;
    const int Kind=P.contact[Side];
    if(Kind<LL_SHORE_FOOT||Kind>LL_SHORE_GRASP||!std::isfinite(P.x[Side])||!std::isfinite(P.y[Side])||
        !(P.support[Side]>=0&&P.support[Side]<=1&&P.stroke[Side]>=0&&P.stroke[Side]<=1))return {};
    if(Index+1==Body.grip.activePair){
        if(Kind!=LL_SHORE_GRASP||P.support[Side]||P.stroke[Side])return {};
    }else if(Kind==LL_SHORE_GRASP||!(P.support[Side]+P.stroke[Side]>0))return {};
    return {Kind,P.x[Side],P.y[Side],P.support[Side],P.stroke[Side]};
}

struct FPad
{
    double X=0,Y=0,Z=0;
    float Weight=0;
    bool Visible=false;
};

// The model stores completed XY in simulation units. Hold the measured
// stance rigid about the body only while the clock interpolates that body.
// Mesh detail changes tessellation, never the endpoint or trunk direction.
struct FStance
{
    float Along=1,Rise=0,TurnCos=1,TurnSin=0;
    void Set(const LLShoreBody& Pose,float Heading)
    {
        Along=std::cos(Pose.tilt);Rise=std::sin(Pose.tilt);
        TurnCos=std::cos(Heading-Pose.angle);TurnSin=std::sin(Heading-Pose.angle);
    }
    template<class Body,class Frame>
    FPad Place(const Body& B,const Frame& F,int Index,int Half,float Radius,double PaddleZ) const
    {
        const auto& Pose=B.ShoreBody;
        const auto Pad=ContactFor(Pose,Index,Half);
        if(Pad.Kind!=LL_SHORE_FOOT&&Pad.Kind!=LL_SHORE_PADDLE)return {};
        const double DX=10.*(Pad.X-double(Pose.x)),DY=10.*(Pad.Y-double(Pose.y));
        FPad P;
        P.X=B.Position.X+TurnCos*DX-TurnSin*DY;
        P.Y=B.Position.Y+TurnSin*DX+TurnCos*DY;
        P.Weight=Pad.Support/(Pad.Support+Pad.Stroke);
        const float Sole=.063f*Radius;
        P.Z=Pad.Support>0?F.Surface(P.X,P.Y)+Sole:std::max(double(F.Bed(P.X,P.Y)+Sole),PaddleZ);
        P.Visible=true;
        return P;
    }
};

// The binding can be visible while the hand is free. A loaded pose also
// requires the reciprocal hold on this particular incarnation of the reed.
struct FHand
{
    int Pair=0;
    bool Loaded=false;
    float X=0,Y=0;
    bool UseSample=false;
};

template<class Body,class Frond,class Frame>
FHand HandFor(const Body& B,const Frond* Reed,const Frame& F)
{
    const bool Held=Reed&&Reed->Owner==B.Id;
    if(F.Rules!=LL_RULE_WORKING_SHORE_V1&&!HasLoadModel(F.Rules))return {1,Held};
    if(!B.bHasShoreGrip)return {};
    const LLShoreGrip& G=B.ShoreGrip;
    if(G.id<=0||G.id!=B.Id||G.birth!=B.Birth||G.pairs!=B.Pairs||G.boundPair<=0||G.boundPair>B.Pairs)return {};
    if(!Held||G.activePair!=G.boundPair||B.Holding<=0||G.reed.slot!=B.Holding||
       Reed->Id!=G.reed.slot||Reed->Born!=G.reed.born||!std::isfinite(G.loadedX)||!std::isfinite(G.loadedY))
        return {G.boundPair,false};
    // The clock only interpolates compatible material poses. Between
    // completed samples follow that pose's grip offset, never a stale XY.
    return {G.boundPair,true,G.loadedX,G.loadedY,F.Time*float(LL_SHORE_HZ)==float(F.Tick)};
}

// An unoccupied pair can contribute to stance or swimming even when no
// material is currently bound to the sensor. Check the body independently.
template<class Body,class Frame>
const LLShoreBody* PoseFor(const Body& B,const Frame& F,const FHand& Hand)
{
    if(!B.bHasShoreBody||!HasLoadModel(F.Rules))return nullptr;
    const auto& P=B.ShoreBody;
    if(!SameBody(P,F.Seed,F.Rules,F.Epoch,F.Tick,B.Id,B.Birth,B.Pairs)||
       P.grip.reed.slot!=B.Holding||bool(P.grip.activePair)!=Hand.Loaded||
       !(P.radius>0&&std::isfinite(P.radius)&&std::isfinite(P.angle)&&std::isfinite(P.tilt)&&
         std::isfinite(P.x)&&std::isfinite(P.y)&&P.slip>=0&&P.slip<=1))return nullptr;
    if(Hand.Loaded&&(P.grip.activePair!=Hand.Pair||P.grip.reed.born!=B.ShoreGrip.reed.born))return nullptr;
    return &P;
}
}
