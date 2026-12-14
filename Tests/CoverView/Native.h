#pragma once
#include "LumenCore.h"
#include "LumeBlueprint.h"
#include "LumeFrame.h"
template<class T> class TSharedPtr {};
#include "LumeWorks.h"
#include "LumeRings.h"
#include "WithinReachGrip.h"

struct FProcMeshTangent
{
    FProcMeshTangent(FVector,bool){}
};
#include "Geometry.inl"

// Read completed native poses only, in the same centimetres as LumeClock.
// Keep both hashes and the underlying context unchanged by observation.
class FSea
{
    std::vector<uint8> Data;
public:
    unsigned World=0,Tide=0;
    FSea(unsigned Seed,unsigned Rules):Data(ll_size())
    {
        assert(ll_init_rules(Data.data(),Seed,Rules));
    }

    LLBlueprintPickup Attempt(int Id,int Slot) const
    {
        auto Copy=Data;
        LLBlueprintPickup Action{};
        assert(ll_blueprint_step(Copy.data(),Id,Slot,nullptr,&Action,nullptr));
        assert(Action.scope.complete&&Action.observed&&Action.scope.tick==ll_tick(Data.data())+1);
        return Action;
    }

    FLumeFrame At(int Tick)
    {
        assert(Tick>=ll_tick(Data.data()));
        ll_step(Data.data(),Tick-ll_tick(Data.data()));
        World=ll_hash(Data.data());
        Tide=ll_tide_hash(Data.data());
        const auto Original=Data;
        auto Picture=std::make_unique<LLPicture>();
        ll_view(Data.data(),Picture.get());
        FLumeFrame F;
        F.Tick=Picture->tick;
        assert(F.Tick==Tick);
        F.Epoch=Picture->epoch;
        F.Time=Tick/16.f;
        F.Rules=ll_rules(Data.data());
        F.bWild=Picture->wild!=0;
        F.Seed=Picture->seed;
        F.Level=Picture->level;
        F.FirstLanding=Picture->firstLanding;
        F.Daylight=Picture->daylight;
        F.Height.resize(181*118);
        ll_map(Data.data(),F.Height.data());
        for(int I=0;I<Picture->count;++I){
            const auto& A=Picture->actors[I];
            auto& B=F.Bodies.emplace_back();
            B.Id=A.id;
            B.Birth=A.birthTick;
            B.Parent=A.parent;
            B.Pairs=A.pairs;
            B.Holding=A.holding;
            B.Reach=A.reach;
            B.Power=A.power;
            B.Grip=A.grip;
            B.Angle=A.angle;
            B.Radius=10*A.radius;
            B.Ground=A.ground;
            B.Position={10.f*A.x,10.f*A.y,F.Surface(10.f*A.x,10.f*A.y)};
            if(F.Rules!=LL_RULE_WILD&&ll_shore_body(Data.data(),B.Id,&B.ShoreBody)){
                B.bHasShoreBody=true;
                B.ShoreGrip=B.ShoreBody.grip;
                B.bHasShoreGrip=B.ShoreGrip.boundPair!=0;
            }
        }
        const LLMaterials& M=Picture->materials;
        for(int I=0;I<M.count;++I){
            const LLFrond& A=M.pieces[I];
            auto& P=F.Fronds.emplace_back();
            P.Id=I+1;
            P.Born=A.born;
            P.Owner=A.owner;
            P.Maker=A.maker;
            P.Uses=A.uses;
            P.User=A.user;
            P.HeldSince=A.grabTick;
            P.Revision=A.revision;
            P.Placed=A.placed;
            P.Angle=A.angle;
            P.Half=10*A.half;
            P.Width=10*A.width;
            P.GrabOffset=10*A.grabOffset;
            P.Age=(Tick-A.born)/16.f;
            P.Wear=A.wear;
            P.Wet=A.wet;
            P.bSite=M.sitePiece==P.Id;
            P.Position={10.*A.x,10.*A.y,F.Surface(10.*A.x,10.*A.y)};
            std::copy_n(A.links,MAT_LINKS,P.Links);
        }
        assert(Data==Original);
        std::printf("seed %u rule %u tick %d world %u tide %u\n",F.Seed,F.Rules,F.Tick,World,Tide);
        return F;
    }
};
