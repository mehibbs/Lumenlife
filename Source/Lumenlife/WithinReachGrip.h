#pragma once
#include "LumeShore.h"
#include <cmath>

namespace LumeReach
{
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
    if(F.Rules!=LL_RULE_WORKING_SHORE_V1)return {1,Held};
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
}
