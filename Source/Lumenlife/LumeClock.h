#pragma once
#include "CoreMinimal.h"
#include "LumeFrame.h"
#include "LumenCore.h"

// All mutation is single-threaded on the game clock. Bodies are interpolated
// between neighbouring real ticks, including over wraps and slot compaction.
class FLumeClock
{
    struct FStamp
    {
        int32 Tick=0;
        TArray<uint8> Data;
    };
    TArray<FStamp> Rewind;
    TArray<uint8> Active, Preview, LookAhead;
    TUniquePtr<LLPicture> Now, Next;
    int32 Neighbours[256]{};
    int32 LastTick=INDEX_NONE;
    bool bLastPreview=false;
    void Store();
    FString SnapshotJson() const;
    const TArray<uint8>& Source() const {return bPreview?Preview:Active;}
    bool bPreview=false;
    bool bShore=true;
    double At=0;
public:
    FLumeFrame Frame;
    void Reset(uint32 Seed);
    void Seek(double Tick);
    void Render();
    bool InPast() const{return bPreview;}
    double Cursor() const{return At;}
    int32 Present() const{return ll_tick(Active.GetData());}
    int32 Oldest() const{return FMath::Max(Rewind[0].Tick,Present()-4800);}
    const LLPicture& Sample() const{return *Now;}
    uint32 StateHash() const{return ll_hash(Source().GetData());}
    int32 Score() const;
    static constexpr int32 MaxReplayTicks=7*24*60*60*16;
    bool CanResume() const{return Frame.Tick<=MaxReplayTicks;}
    FString Export() const;
    bool ResumeLatest();
};
