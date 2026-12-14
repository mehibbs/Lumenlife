#pragma once
#include "CoreMinimal.h"
#include "LumeBlueprint.h"
#include "LumeLives.h"
#include "LumeSocial.h"
#include "LumenCore.h"

namespace LumeBlueprint
{
// Costs and completed poses belong only to the actual step. The zero-d
// comparison ends at pickup. It cannot tell us how long a grip would last.
struct FLineOutcome
{
    LLShoreEffort Cost{};       // actual effort on the attempt tick
    LLShoreGrip Completed{};    // after motion and haul on that same tick
    LLBlueprintBody Body{};
    int32 HeldTicks=0,Released=0,Cause=0;
    double GripTotal=0,CarryTotal=0; // through release inclusive, one tick on a miss
};

// A fixed native recording, with no player clock, save path or world handle.
// Nothing is exposed until the last checkpoint and the admission stream agree.
class FLineReplay
{
public:
    static constexpr uint32 Seed=71038;
    static constexpr int32 SliceTicks=64,Through=4699;

    bool Begin()
    {
        Cancel();
        auto S=MakeUnique<FState>();
        S->Work=MakeUnique<FScan>();
        auto& W=*S->Work;
        W.World.SetNumUninitialized(ll_size());
        if(!ll_init_rules(W.World.GetData(),Seed,LL_RULE_BLUEPRINT)||
           !ll_lives_init(W.World.GetData(),&W.Notes,&W.Watch,&Admit,S.Get()))return false;
        State=MoveTemp(S);
        return true;
    }
    bool Advance()
    {
        if(!State)return false;
        if(Ready())return true;
        if(!Slice()){Cancel();return false;}
        return true;
    }
    void Cancel(){State.Reset();}
    bool Ready() const{return State&&!State->Work;}
    FGuid RunId() const{return State?State->Run:FGuid{};}
    int32 ScannedTick() const{return Ready()?Through:State?State->Work->Notes.tick:0;}

    // Valid until Cancel or Begin. Birth order is #39, #47, #52.
    const LLBlueprintBirth* Birth(int32 Index) const
    {
        return Ready()&&Index>=0&&Index<3?&State->Births[Index]:nullptr;
    }
    // Attempt order is #47 on reed 157, then #52 on reed 111.
    const LLBlueprintPickup* Pickup(int32 Index) const
    {
        return Ready()&&Index>=0&&Index<2?&State->Pickups[Index]:nullptr;
    }
    const FLineOutcome* Outcome(int32 Index) const
    {
        return Ready()&&Index>=0&&Index<2?&State->Outcomes[Index]:nullptr;
    }

private:
    struct FScan
    {
        TArray<uint8> World,Probe;
        LLLifeWatch Watch{};
        LLHistory Notes{};
        LLShoreTick Shore{};
        int32 Checked=0;
    };
    struct FState
    {
        FGuid Run=FGuid::NewGuid();
        TUniquePtr<FScan> Work;
        LLBlueprintBirth Births[3]{};
        LLBlueprintPickup Pickups[2]{};
        FLineOutcome Outcomes[2]{};
    };
    TUniquePtr<FState> State;

    static int Admit(void* User,int Tick,int Id,const LLEntry* Entry)
    {
        if(!Entry||(Id!=39&&Id!=47&&Id!=52))return 1;
        auto& S=*static_cast<FState*>(User);
        const int I=Id==39?0:Id==47?1:2;
        auto& B=S.Births[I];
        const auto* World=S.Work->World.GetData();
        LLBlueprintBirth Parent{};
        if(B.version||Tick!=(I==0?1388:I==1?2812:4133)||Tick!=Entry->birth||Entry->epoch!=1||
           Entry->parent!=(I==0?32:S.Births[I-1].id)||!ll_blueprint_birth(World,Id,&B)||
           !ll_blueprint_birth(World,Entry->parent,&Parent))return 0;
        return B.version==LL_BLUEPRINT_ABI&&B.rules==LL_RULE_BLUEPRINT&&B.seed==Seed&&B.epoch==1&&
            B.id==Id&&B.birth==Tick&&B.parent==Entry->parent&&B.origin==39&&B.parentOrigin==Parent.origin&&
            B.parentOrigin==(I?39:32)&&B.inherited==Parent.units&&B.inherited==(I?2:1)&&
            B.delta==(I?0:1)&&B.operation==(I?LL_BLUEPRINT_COPY:LL_BLUEPRINT_CHANGE)&&
            B.units==2&&B.applied==2&&B.mutationKey==(I==0?2133296961u:I==1?824769307u:3962914024u);
    }

    // Native value records contain only 32-bit fields. Pin the full poses
    // as well as checking what changed and the actual contact separately.
    template<class T> static uint32 Digest(const T& Value)
    {
        const auto* Bytes=reinterpret_cast<const uint8*>(&Value);
        uint32 H=2166136261u;
        for(size_t I=0;I<sizeof(T);++I)H=(H^Bytes[I])*16777619u;
        return H;
    }
    struct FMark
    {
        int32 Tick;
        uint32 World,Tide,Body,Lights,Blueprint,History;
    };
    static constexpr FMark Marks[]={
        {1388,1728626967u,2903712946u,1067608323u,2313274642u,2514802918u,2773960008u},
        {2812,4137876185u,2665132321u,359917495u,2929204497u,986894817u,1427641668u},
        {3856,227554141u,2872113718u,3481649518u,2004020436u,3923767216u,4089197355u},
        {3857,980691589u,2441513576u,3481649518u,2004020436u,3923767216u,3763335458u},
        {3894,713265064u,951110564u,2305649u,1481398246u,378539358u,117071082u},
        {4133,3502259048u,4257378653u,3003736480u,1427858164u,3389464221u,3815522330u},
        {4698,3541009284u,1049182052u,3481649518u,170309345u,1068889018u,3364768623u},
        {4699,4223637421u,3963278256u,3481649518u,170309345u,1068889018u,1141204962u}
    };
    static constexpr int32 MarkCount=sizeof Marks/sizeof *Marks;
    static_assert(Marks[MarkCount-1].Tick==Through);
    static bool Verify(FScan& W,const FMark& M)
    {
        auto* D=W.World.GetData();
        LLShoreHashes H{};
        uint32 Blueprint=0;
        return ll_valid(D)&&ll_rules(D)==LL_RULE_BLUEPRINT&&ll_tick(D)==M.Tick&&
            ll_hash(D)==M.World&&ll_tide_hash(D)==M.Tide&&!ll_social_hash(D)&&
            ll_shore_hashes(D,&H)&&H.rules==655854939u&&H.body==M.Body&&H.lights==M.Lights&&
            ll_blueprint_hash(D,&Blueprint)&&Blueprint==M.Blueprint&&Digest(W.Notes)==M.History;
    }
    static bool Scope(const LLShoreScope& S,uint32 Version,int32 Tick)
    {
        return S.complete==1&&S.version==Version&&S.rules==LL_RULE_BLUEPRINT&&S.seed==Seed&&S.epoch==1&&S.tick==Tick;
    }

    bool Attempt(int I,int32 Tick)
    {
        auto& W=*State->Work;
        const auto& B=State->Births[I+1];
        auto& P=State->Pickups[I];
        auto& O=State->Outcomes[I];
        const int Piece=I?111:157;
        const int Winner=I?0:Piece;
        const int Held=Winner?1:0;
        const LLBlueprintSwap Mask{LL_BLUEPRINT_GROWTH,0};
        W.Probe=W.World;
        auto* D=W.Probe.GetData();
        if(!B.id||!ll_blueprint_step(D,B.id,Piece,&Mask,&P,&W.Shore)||
           !Scope(P.scope,LL_BLUEPRINT_ABI,Tick)||!P.observed||!P.compared||P.id!=B.id||
           P.shaft.reed.slot!=Piece||P.shaft.reed.born!=3852||P.shaft.revision!=I||P.shaft.owner||
           P.shaft.grabTick!=(I?4657:0)||P.disabled||P.holding||P.grip<=.15f||
           P.picked!=Winner||P.actual.winner!=Winner||P.comparison.winner!=(I?Piece:0)||
           P.actual.eligible!=Held||P.comparison.eligible!=1-Held||!P.actual.centreEligible||!P.comparison.centreEligible||
           Digest(P)!=(I?2908600009u:1222654364u))return false;
        const auto& A=P.actual.body;
        const auto& C=P.comparison.body;
        if(A.id!=B.id||A.birth!=B.birth||A.d!=float(B.applied)/float(LL_BLUEPRINT_DENOMINATOR)||C.d!=0||
           A.x!=C.x||A.y!=C.y||A.angle!=C.angle||A.reach!=C.reach||A.power!=C.power||A.stage!=C.stage)return false;
        if(!ll_blueprint_body(D,B.id,&O.Body)||!ll_shore_grip(D,B.id,&O.Completed)||
           O.Body.targetX!=O.Completed.handX||O.Body.targetY!=O.Completed.handY||
           O.Completed.reed.slot!=Winner||O.Completed.activePair!=Held||
           Digest(O.Completed)!=(I?2161621830u:2249507333u)||Digest(O.Body)!=(I?1315620760u:594802975u))return false;
        return true;
    }

    bool Observe(int I,int32 Tick)
    {
        auto& W=*State->Work;
        auto& O=State->Outcomes[I];
        const bool First=Tick==3857||Tick==Through;
        if(First){
            if(!Attempt(I,Tick))return false;
        }else if(!ll_shore_step(W.Probe.GetData(),&W.Shore))return false;
        const auto& Step=W.Shore;
        const auto& P=State->Pickups[I];
        const int Held=P.picked?1:0;
        if(!Scope(Step.scope,LL_SHORE_ABI,Tick)||Step.efforts<1||Step.efforts>LL_LIVES_SLOTS||
           Step.hauls<0||Step.hauls>MAT_MAX)return false;
        int Costs=0,Hauls=0;
        for(int J=0;J<Step.efforts;++J){
            const auto& E=Step.effort[J];
            if(E.id!=P.id)continue;
            if(++Costs!=1||E.piece!=P.picked||E.pair!=Held||!(E.grip>=0&&E.carry>=0))return false;
            if(First){
                if(Digest(E)!=(I?1696575842u:889823948u))return false;
                O.Cost=E;
            }
            O.GripTotal+=E.grip;
            O.CarryTotal+=E.carry;
        }
        for(int J=0;J<Step.hauls;++J){
            const auto& H=Step.haul[J];
            if(H.holder!=P.id)continue;
            if(!Held||++Hauls!=1||H.pair!=1||H.reed.slot!=P.picked||H.reed.born!=P.shaft.reed.born)return false;
            const auto& Reed=ll_materials(W.Probe.GetData())->pieces[P.picked-1];
            if(Reed.grabTick!=P.scope.tick||Reed.born!=H.reed.born||Reed.revision!=H.revision)return false;
            if(Tick<3894){
                if(H.release!=LL_SHORE_HELD||Reed.owner!=P.id||H.revision!=P.shaft.revision)return false;
                ++O.HeldTicks;
            }else{
                LLShoreGrip Free{};
                if(H.release!=LL_SHORE_RELEASE_GRIP||Reed.owner||!ll_shore_grip(W.Probe.GetData(),P.id,&Free)||
                   Free.activePair||Free.reed.slot)return false;
                O.Released=Tick;O.Cause=H.release;
            }
        }
        return Costs==1&&Hauls==Held;
    }

    bool Slice()
    {
        auto& W=*State->Work;
        const int32 End=FMath::Min(Through,W.Notes.tick+SliceTicks);
        for(int32 T=W.Notes.tick+1;T<=End;++T){
            const bool Probing=(T>=3857&&T<=3894)||T==Through;
            if(Probing&&!Observe(T==Through?1:0,T))return false;
            if(!ll_lives_step(W.World.GetData(),&W.Notes,1,&W.Watch,&Admit,State.Get())||
               W.Notes.tick!=T||W.Notes.epoch!=1)return false;
            if(T==Marks[W.Checked].Tick){
                if(!Verify(W,Marks[W.Checked])||(Probing&&W.World!=W.Probe))return false;
                ++W.Checked;
            }
        }
        if(End==Through){
            const auto& Hold=State->Outcomes[0];
            const auto& Miss=State->Outcomes[1];
            if(W.Checked!=MarkCount||!State->Births[0].id||
               Hold.HeldTicks!=37||Hold.Released!=3894||Hold.GripTotal!=0.0021318511790013872||
               Hold.CarryTotal!=0.07020848523825407||Miss.GripTotal!=Miss.Cost.grip||Miss.CarryTotal!=0)return false;
            State->Work.Reset();
        }
        return true;
    }
};
}
