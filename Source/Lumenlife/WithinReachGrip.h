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
};

template<class Body,class Frond>
FHand HandFor(const Body& B,const Frond* Reed)
{
    const bool Held=Reed&&Reed->Owner==B.Id;
    if(!B.bHasShoreGrip)return {1,Held};
    const LLShoreGrip& G=B.ShoreGrip;
    if(G.id<=0||G.id!=B.Id||G.birth!=B.Birth||G.pairs!=B.Pairs||G.boundPair<=0||G.boundPair>B.Pairs)return {};
    if(!Held||G.activePair!=G.boundPair||B.Holding<=0||G.reed.slot!=B.Holding||
       Reed->Id!=G.reed.slot||Reed->Born!=G.reed.born||!std::isfinite(G.loadedX)||!std::isfinite(G.loadedY))
        return {G.boundPair,false};
    return {G.boundPair,true,G.loadedX,G.loadedY};
}
}
