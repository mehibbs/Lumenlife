#pragma once
#include "LumenCore.h"
#include "LumeFrame.h"
#include "ProjectTaste.inl"

// Build just the picture fields consumed by the projection. The complete
// body and material interpolation is covered separately in Hands.cpp.
inline FLumeFrame ReadFrame(std::vector<uint8>& World)
{
    const auto Original=World;
    auto Picture=std::make_unique<LLPicture>();
    ll_view(World.data(),Picture.get());
    FLumeFrame Frame;
    Frame.Seed=Picture->seed;
    Frame.Rules=ll_rules(World.data());
    Frame.Tick=Picture->tick;
    Frame.Epoch=Picture->epoch;
    Frame.Time=Frame.Tick/16.f;
    Frame.bWild=true;
    Frame.Level=Picture->level;
    Frame.Bodies.resize(Picture->count);
    Frame.Food.resize(Picture->numFood);
    for(int I=0;I<Picture->count;++I){
        const auto& A=Picture->actors[I];
        Frame.Bodies[I].Id=A.id;
        Frame.Bodies[I].Birth=A.birthTick;
        Frame.Bodies[I].Parent=A.parent;
    }
    for(int I=0;I<Picture->numFood;++I){
        const auto& L=Picture->food[I];
        Frame.Food[I].Type=L.kind;
        Frame.Food[I].Position=FVector(10.*L.x,10.*L.y,0);
    }
    ProjectTaste(World.data(),Frame);
    assert(World==Original);
    return Frame;
}
