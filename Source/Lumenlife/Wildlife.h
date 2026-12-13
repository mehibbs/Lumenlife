#pragma once
#include "LumeFrame.h"
#include "InputCoreTypes.h"

// A short field guide to the current view. Every row is a recorded encounter.
// Store a copy of the selection while the clock seeks inside its replay.
struct FWildlife
{
    static constexpr int32 Rows=6;
    bool Open=false, Playback=false, Playing=false, Captions=true, Personal=false;
    bool Hunts=false;
    int32 Findings=0;
    bool WasPaused=false, WasHidden=false;
    int32 Focus=0, Index=0, Ancestor=0, Start=0, Stop=0;
    double Origin=0.,ViewHeading=0.,ViewRadius=0.,ViewAltitude=0.;
    int32 ScreenLeft=0;
    FVector Viewpoint=FVector::ZeroVector;
    TArray<FLumeBody> Ancestors;
    TArray<FLumeBeat> Choices;
    TArray<int32> Highlights;
    int32 Scene=0;

    void Collect(const FLumeFrame& Frame,int32 Oldest);
    int32 Reversal(int32 Choice) const;
    static const FLumeBeat* ReturnDrain(const FLumeFrame& Frame,const FLumeBeat& Event);
    static FString Describe(const FLumeBeat& Beat,uint32 Seed);
    static const TCHAR* Kind(int32 Code);
    static FKey RowKey(int32 Row);
};
