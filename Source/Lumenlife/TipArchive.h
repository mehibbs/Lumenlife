#pragma once
#include "CoreMinimal.h"
#include "TipView.h"
#include "LumenCore.h"
#include "LumeSocial.h"
#include "../../LumenCore/Core/tip_line.h"

// Reconstruct one unmodified sea in cancellable slices. Terminal edits
// are a separate projection and never enter the replay's native state.
class FTipArchive
{
    struct FPin
    {
        int Tick,Era,Lives;
        unsigned World,Tide,Body,Lights,Growth;
    };
    // Rule 110 rows in the field audit and inheritance tables.
    static constexpr FPin Pins[]={
        {1920,1,40,4095762527u,1601869732u,680851209u,2241990727u,3472376745u},
        {9600,2,122,1246009983u,2260855073u,3100415493u,1642853688u,1579550484u},
        {11520,2,141,4166574533u,1546513867u,2794804178u,1844731876u,2503251372u},
        {28800,2,399,795985814u,2640003596u,2323260218u,3473506778u,802132994u}
    };
    static constexpr unsigned Seed=71013;
    struct FRead
    {
        TArray<uint8> World;
        LLHistory Notes{};
        LLLifeWatch Watch{};
        LLTipLife Rows[400]{};
        LLTipLine Line{};
        int Next=0;
    };
    TUniquePtr<FRead> State;
    FGuid Run{};
    bool Verified(const FPin& P) const
    {
        auto* Data=State->World.GetData();
        LLShoreHashes H{};
        unsigned Growth=0;
        return State->Notes.tick==P.Tick&&State->Notes.serial==P.Lives&&State->Notes.epoch==P.Era&&
            ll_valid(Data)&&ll_tick(Data)==P.Tick&&ll_rules(Data)==LL_RULE_BLUEPRINT&&
            ll_hash(Data)==P.World&&ll_tide_hash(Data)==P.Tide&&!ll_social_hash(Data)&&
            ll_shore_hashes(Data,&H)&&H.rules==655854939u&&H.body==P.Body&&H.lights==P.Lights&&
            ll_blueprint_hash(Data,&Growth)&&Growth==P.Growth;
    }
    bool Chain(LumeTips::FClip& Out) const
    {
        using LumeTips::EEdit;
        // Keep all the links between a coincident split and the loss of
        // the original. The selection was made after surveying this sea.
        constexpr int Ids[]={146,154,171,180,186,203,224,252,282,292,308};
        constexpr int At[]={12465,13434,13997,14475,15622,16841,18653,20684,21506,22497};
        static_assert(std::size(Ids)==std::size(At)+1&&std::size(At)<=LumeTips::MaxBirths);
        const auto Member=[](const LLTipLineEvent& E){
            return LumeTips::FMember{E.id,E.birth,E.death,{E.key[0],E.key[1]},E.halfSpread};
        };
        for(int I=0;I<int(std::size(At));++I){
            const auto& Line=State->Line;
            LLTipLineEvent P{},C{};
            if(!ll_tip_line_query(&Line,Line.run,At[I],Ids[I],&P)||
               !ll_tip_line_query(&Line,Line.run,At[I],Ids[I+1],&C)||
               C.parent!=P.id||P.epoch!=2||C.epoch!=2||P.death||C.death||C.birth!=At[I]||
               C.root!=79||C.rejected||C.key[0]!=(I==9?154:79)||C.key[1]!=(I==9?0:154)||
               C.halfSpread!=(I==8?-1:0))return false;
            const EEdit Edit=C.accepted?(C.proposal==LL_TIP_LINE_SPLIT?EEdit::Split:EEdit::Loss):
                C.separationChanged?EEdit::Spread:EEdit::Copy;
            if(Edit!=(I==0?EEdit::Split:I==8?EEdit::Spread:I==9?EEdit::Loss:EEdit::Copy))return false;
            const LumeTips::FSea Sea{{Run.A,Run.B,Run.C,Run.D},Seed,LL_RULE_BLUEPRINT,2};
            Out.Births[I]={Sea,At[I],Member(P),Member(C),Edit};
        }
        Out.BirthCount=int(std::size(At));
        return true;
    }
public:
    void Cancel(){State.Reset();}
    bool Begin()
    {
        State=MakeUnique<FRead>();
        Run=FGuid::NewGuid();
        auto& S=*State;
        S.World.SetNumUninitialized(ll_size());
        auto* Data=S.World.GetData();
        LLTipLineWatch Reader{&S.Line,Data};
        if(ll_tip_line_init(&S.Line,S.Rows,int(std::size(S.Rows)),Seed,Run.A?Run.A:1u,LL_TIP_LINE_MUTABLE)&&
           ll_init_rules(Data,Seed,LL_RULE_BLUEPRINT)&&ll_lives_init(Data,&S.Notes,&S.Watch,ll_tip_line_sink,&Reader)&&
           ll_tip_line_finish(&S.Line,&S.Notes))return true;
        Cancel();return false;
    }
    int Tick() const{return State?State->Notes.tick:0;}
    // Publish once, after the entire reconstruction has been checked.
    bool Advance(LumeTips::FClip& Out)
    {
        if(!State||Out.BirthCount||Out.Verified)return false;
        auto& S=*State;
        auto* Data=S.World.GetData();
        LLTipLineWatch Reader{&S.Line,Data};
        const auto& Pin=Pins[S.Next];
        const int Steps=std::min(128,Pin.Tick-S.Notes.tick);
        if(Steps<=0||!ll_lives_step(Data,&S.Notes,Steps,&S.Watch,ll_tip_line_sink,&Reader)||
           !ll_tip_line_finish(&S.Line,&S.Notes)){Cancel();return false;}
        if(S.Notes.tick<Pin.Tick)return true;
        if(!Verified(Pin)){Cancel();return false;}
        if(++S.Next<int(std::size(Pins)))return true;
        const bool Complete=Chain(Out);
        Cancel();
        if(!Complete)Out={};
        return Complete;
    }
};
