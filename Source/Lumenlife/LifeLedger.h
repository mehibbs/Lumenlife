#pragma once
#include "CoreMinimal.h"
#include "Containers/ChunkedArray.h"
#include "LumeLives.h"

// Entered is the first tick in the sea. Founders can have an earlier Birth.
struct FLifeRow
{
    int32 Id=0,Parent=0,Root=0,Era=0,Gen=0,Entered=0,Birth=0,Death=0,Clan=0,Pairs=0;
    float Hue=0.f,Gene[6]{},Wild[5]{};
};

class FLifeLedger
{
    TChunkedArray<FLifeRow,1024*sizeof(FLifeRow)> Rows;
    LLLifeWatch Watch{};
    FGuid Run;
    bool bComplete=false;
    static int Record(void* User,int Tick,int Id,const LLEntry* Entry);

public:
    void Begin(void* World,LLHistory& History);
    void Advance(void* World,LLHistory& History,int32 Ticks);
    // Dense ID order. Out[Id-1] contains only facts visible at Tick.
    void ReadAt(int32 Tick,TArray<FLifeRow>& Out) const;
    bool Complete() const{return bComplete;}
    FGuid RunId() const{return Run;}
    int32 Num() const{return Rows.Num();}
};
