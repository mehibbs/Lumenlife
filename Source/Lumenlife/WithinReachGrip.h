#pragma once
#include "LumeShore.h"
#include "GrowthRules.h"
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
    const bool Growing=LumeHasGrowth(F.Rules);
    if(!Growing&&F.Rules!=LL_RULE_WORKING_SHORE_V1&&!HasLoadModel(F.Rules))return {1,Held};
    if(!B.bHasShoreGrip)return {};
    const LLShoreGrip& G=B.ShoreGrip;
    if(G.id<=0||G.id!=B.Id||G.birth!=B.Birth||G.pairs!=B.Pairs||G.boundPair<=0||G.boundPair>B.Pairs)return {};
    const bool Sample=F.Time*float(LL_SHORE_HZ)==float(F.Tick);
    if(Growing){
        if(G.boundPair!=1||B.Pairs<2||B.Pairs>LL_SHORE_PAIRS||G.reed.slot!=B.Holding||
           !std::isfinite(G.handX)||!std::isfinite(G.handY))return {};
        if(!B.Holding){
            if(G.activePair||G.reed.born||G.loadedX||G.loadedY||G.grabOffset||G.slipX||G.slipY)return {};
            return {1,false,G.handX,G.handY,Sample};
        }
    }
    if(!Held||G.activePair!=G.boundPair||B.Holding<=0||G.reed.slot!=B.Holding||
       Reed->Id!=G.reed.slot||Reed->Born!=G.reed.born||!std::isfinite(G.loadedX)||!std::isfinite(G.loadedY))
        return Growing?FHand{}:FHand{G.boundPair,false};
    // The clock only interpolates compatible material poses. Between
    // completed samples follow that pose's grip offset, never a stale XY.
    return {G.boundPair,true,G.loadedX,G.loadedY,Sample};
}

// The growing hand has a single front target and no measured 101 feet or tilt.
// X/Y are the midpoint of the two opposed palms, in centimetres. Span
// separates the tissue symmetrically without changing that midpoint.
struct FGrowthHand
{
    bool Valid=false,Loaded=false;
    double X=0,Y=0,SpanX=0,SpanY=0;

    template<class Frame>
    FPad Tip(const Frame& F,float Radius,int Half) const
    {
        if(!Valid||(Half!=0&&Half!=1))return {};
        const double Sign=Half?1.:-1.;
        const double PX=X+Sign*SpanX,PY=Y+Sign*SpanY;
        return {PX,PY,F.Surface(PX,PY)+.34f*Radius,0,true};
    }
};

template<class Body,class Frond,class Frame>
FGrowthHand GrowthHandFor(const Body& B,const Frond* Reed,const Frame& F)
{
    if(!LumeHasGrowth(F.Rules)||!B.bHasShoreBody)return {};
    const FHand Hand=HandFor(B,Reed,F);
    const auto& P=B.ShoreBody;
    const auto& S=P.scope;
    const auto& G=P.grip;
    const auto& H=B.ShoreGrip;
    const float Clock=F.Time*float(LL_SHORE_HZ);
    if(!Hand.Pair||S.version!=LL_SHORE_BODY_ABI||S.complete!=1||S.rules!=F.Rules||
       S.seed!=F.Seed||S.epoch!=F.Epoch||S.tick!=F.Tick||S.epoch<1||S.tick<0||B.Birth>S.tick||
       !(Clock>=float(S.tick)&&Clock<=float(double(S.tick)+1.))||
       P.birth.version!=LL_SHORE_BODY_ABI||P.birth.reach!=B.Reach||P.birth.power!=B.Power||
       G.id!=H.id||G.birth!=H.birth||G.pairs!=H.pairs||G.boundPair!=1||G.activePair!=H.activePair||
       G.reed.slot!=H.reed.slot||G.reed.born!=H.reed.born||G.handX!=H.handX||G.handY!=H.handY||
       G.loadedX!=H.loadedX||G.loadedY!=H.loadedY||G.grabOffset!=H.grabOffset||
       G.slipX!=H.slipX||G.slipY!=H.slipY||!std::isfinite(G.slipX)||!std::isfinite(G.slipY)||
       !(B.Reach>=.03f&&B.Reach<=.97f&&B.Power>=.03f&&B.Power<=.97f&&B.Grip>=-1&&B.Grip<=1&&
         P.growth>=0&&P.growth<=1&&P.radius>0&&P.radius<=17&&B.Radius>0&&B.Radius<=170&&
         P.x>=0&&P.x<=1800&&P.y>=0&&P.y<=1170&&B.Position.X>=0&&B.Position.X<=18000&&
         B.Position.Y>=0&&B.Position.Y<=11700&&std::isfinite(B.Position.Z)&&
         std::abs(P.angle)<=3.141593f&&std::abs(B.Angle)<=6.283186f))return {};

    const double DX=double(G.handX)-P.x,DY=double(G.handY)-P.y;
    const double Length2=DX*DX+DY*DY;
    if(!(Length2>0&&Length2<=4.*P.radius*P.radius))return {};
    FGrowthHand Result{true,Hand.Loaded,10.*Hand.X,10.*Hand.Y};
    const double SideX=-std::sin(B.Angle),SideY=std::cos(B.Angle);
    const bool Moved=B.Position.X!=10.f*P.x||B.Position.Y!=10.f*P.y||B.Angle!=P.angle||B.Radius!=10.f*P.radius;
    if(!Hand.Loaded){
        // Carry the measured displacement with the interpolated body.
        // No lookahead into another life, a pickup or a future instruction.
        if(Reed)return {};
        if(Moved){
            const double Scale=double(B.Radius)/P.radius;
            const double C=std::cos(B.Angle-P.angle),D=std::sin(B.Angle-P.angle);
            Result.X=B.Position.X+Scale*(C*DX-D*DY);
            Result.Y=B.Position.Y+Scale*(D*DX+C*DY);
        }
        Result.SpanX=.12*B.Radius*SideX;
        Result.SpanY=.12*B.Radius*SideY;
    }else{
        if(!Reed||B.Holding>F.Fronds.Num()||Reed->Revision<0||Reed->Born<0||Reed->HeldSince<Reed->Born||
           Reed->HeldSince<B.Birth||Reed->HeldSince>S.tick||Reed->GrabOffset!=10.f*G.grabOffset||
           !(Reed->Half>=140&&Reed->Half<=270&&Reed->Width>=60&&Reed->Width<=100&&
             std::abs(Reed->GrabOffset)<=Reed->Half&&std::abs(Reed->Angle)<=6.283186f&&
             Reed->Position.X>=0&&Reed->Position.X<=18000&&Reed->Position.Y>=0&&Reed->Position.Y<=11700))return {};
        const double C=std::cos(Reed->Angle),D=std::sin(Reed->Angle);
        const double X=Reed->Position.X+Reed->GrabOffset*C,Y=Reed->Position.Y+Reed->GrabOffset*D;
        // At a release boundary the clock freezes both poses up to the
        // next whole tick. Keep the measured point even on subframes.
        // The native short sine and the mesh axis differ by up to about
        // 0.3 cm at an end stop. Do not add a second slip correction.
        const bool OnAxis=std::abs(Result.X-X)<=.32&&std::abs(Result.Y-Y)<=.32;
        if(!Moved&&Hand.UseSample&&!OnAxis)return {};
        if(Moved||!OnAxis){Result.X=X;Result.Y=Y;}
        const double Room=Reed->Half-std::abs(Reed->GrabOffset);
        const double Span=(C*SideX+D*SideY)*std::min(.17*B.Radius,Room);
        Result.SpanX=C*Span;
        Result.SpanY=D*Span;
    }
    return Result;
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
