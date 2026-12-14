#include "LifeLedger.h"
#include <cmath>

namespace
{
// Valid only during the synchronous notification. A move or restore of the
// player clock must never leave a native context pointer in the ledger.
struct FLifeCapture
{
    FLifeLedger& Ledger;
    const void* World;
};
}

int FLifeLedger::Record(void* User,int Tick,int Id,const LLEntry* Entry)
{
    auto& Capture=*static_cast<FLifeCapture*>(User);
    auto& Ledger=Capture.Ledger;
    auto& Lives=Ledger.Rows;
    if(Id<=0)return 0;
    if(!Entry){
        if(Id>Lives.Num())return 0;
        FLifeRow& Row=Lives[Id-1];
        if(Row.Death||Tick<=Row.Entered)return 0;
        Row.Death=Tick;
        return 1;
    }

    if(Id!=Lives.Num()+1||Entry->birth>Tick||Entry->parent<0||Entry->parent>=Id)return 0;
    FLifeRow Row;
    Row.Id=Id;Row.Parent=Entry->parent;Row.Era=Entry->epoch;Row.Gen=Entry->gen;
    Row.Entered=Tick;Row.Birth=Entry->birth;Row.Root=Id;
    if(Row.Parent){
        const FLifeRow& Parent=Lives[Row.Parent-1];
        if(Parent.Era!=Row.Era||Parent.Death||Parent.Gen+1!=Row.Gen||Row.Birth!=Tick)return 0;
        Row.Root=Parent.Root;
    }else if(Row.Gen!=1)return 0;
    Row.Clan=Entry->clan;Row.Pairs=Entry->pairs;Row.Hue=Entry->hue;
    FMemory::Memcpy(Row.Gene,Entry->gene,sizeof Row.Gene);
    FMemory::Memcpy(Row.Wild,Entry->wild,sizeof Row.Wild);
    const LLShoreBirth& Body=Entry->shore;
    if(Body.version==LL_SHORE_BODY_ABI&&Body.reach>=.03f&&Body.reach<=.97f&&
       Body.power>=.03f&&Body.power<=.97f){
        Row.bHasBody=true;Row.Reach=Body.reach;Row.Power=Body.power;
        if(Body.hasBias==1&&Body.bias>=-1.f&&Body.bias<=1.f&&std::isfinite(Body.mutation)){
            Row.bHasBias=true;Row.Bias=Body.bias;
            Row.MutationKey=Body.mutationKey;Row.Mutation=Body.mutation;
        }
    }
    if(Ledger.Instructions){
        auto& InstructionsAtBirth=*Ledger.Instructions;
        LLBlueprintBirth B{};
        if(InstructionsAtBirth.Num()!=Lives.Num()||!ll_blueprint_birth(Capture.World,Id,&B)||
           B.version!=LL_BLUEPRINT_ABI||B.rules!=Ledger.InstructionRules||B.id!=Id||B.birth!=Row.Birth||
           B.epoch!=Row.Era||B.parent!=Row.Parent||B.applied!=B.units||
           B.units< -LL_BLUEPRINT_LIMIT||B.units>LL_BLUEPRINT_LIMIT||B.delta< -1||B.delta>1)return 0;
        if(Id==1)Ledger.InstructionSeed=B.seed;
        if(B.seed!=Ledger.InstructionSeed)return 0;
        if(Row.Parent){
            const auto& Parent=InstructionsAtBirth[Row.Parent-1];
            if(B.parentOrigin!=Parent.Origin||B.inherited!=Parent.Units||
               B.origin!=(B.delta?Id:Parent.Origin)||
               B.operation!=(B.delta?LL_BLUEPRINT_CHANGE:LL_BLUEPRINT_COPY))return 0;
        }else if(B.operation!=LL_BLUEPRINT_FOUNDER||B.origin!=Id||B.parentOrigin||
                 B.mutationKey||B.inherited||B.delta||B.units)return 0;
        InstructionsAtBirth.AddElement(FInstruction{B.origin,B.parentOrigin,B.mutationKey,
            static_cast<signed char>(B.inherited),static_cast<signed char>(B.delta),
            static_cast<signed char>(B.units),uint8(B.operation)});
    }
    Lives.AddElement(Row);
    return 1;
}

void FLifeLedger::Begin(void* World,LLHistory& History)
{
    Rows.Empty();
    Instructions.Reset();
    InstructionRules=ll_rules(World);
    if(InstructionRules==LL_RULE_BLUEPRINT||InstructionRules==LL_RULE_TASTE)
        Instructions=MakeUnique<FInstructions>();
    InstructionSeed=0;
    Run=FGuid::NewGuid();
    FLifeCapture Capture{*this,World};
    bComplete=ll_lives_init(World,&History,&Watch,&Record,&Capture)!=0;
}

void FLifeLedger::Advance(void* World,LLHistory& History,int32 Ticks)
{
    FLifeCapture Capture{*this,World};
    if(bComplete)bComplete=ll_lives_step(World,&History,Ticks,&Watch,&Record,&Capture)!=0;
    else ll_history_step(World,&History,Ticks);
}

bool FLifeLedger::ReadOne(int32 Id,int32 Tick,FLifeRow& Out) const
{
    Out={};
    if(!bComplete||Id<1||Id>Rows.Num()||Rows[Id-1].Entered>Tick)return false;
    Out=Rows[Id-1];
    if(Out.Death>Tick)Out.Death=0;
    return true;
}

bool FLifeLedger::ReadInstruction(int32 Id,int32 Tick,LLBlueprintBirth& Out) const
{
    Out={};
    FLifeRow Life;
    if(!Instructions||Instructions->Num()!=Rows.Num()||!ReadOne(Id,Tick,Life))return false;
    const auto& I=(*Instructions)[Id-1];
    Out={LL_BLUEPRINT_ABI,InstructionRules,InstructionSeed,Life.Era,Life.Id,Life.Birth,Life.Parent,
         I.Origin,I.ParentOrigin,I.Operation,I.Key,I.Inherited,I.Delta,I.Units,I.Units};
    return true;
}

void FLifeLedger::ReadAt(int32 Tick,TArray<FLifeRow>& Out) const
{
    // Rows are append-only in admission order. A rewind changes the visible
    // prefix and masks later deaths, without touching the forward record.
    int32 BeginIndex=0,EndIndex=Rows.Num();
    while(BeginIndex<EndIndex){
        const int32 Middle=BeginIndex+(EndIndex-BeginIndex)/2;
        if(Rows[Middle].Entered<=Tick)BeginIndex=Middle+1;
        else EndIndex=Middle;
    }
    Out.Reset(EndIndex);
    for(int32 Index=0;Index<EndIndex;Index++){
        FLifeRow& Row=Out.Add_GetRef(Rows[Index]);
        if(Row.Death>Tick)Row.Death=0;
    }
}
