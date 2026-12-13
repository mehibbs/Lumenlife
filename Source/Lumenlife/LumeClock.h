#pragma once
#include "CoreMinimal.h"
#include "LumeFrame.h"
#include "LumenCore.h"
#include "LumeHistory.h"

// All mutation is single-threaded on the game clock. Bodies are interpolated
// between neighbouring real ticks, including over wraps and slot compaction.
class FLumeClock
{
    struct FStamp
    {
        int32 Tick=0;
        TArray<uint8> Data;
        TUniquePtr<LLHistory> Notes;
    };
    TArray<FStamp> Rewind;
    // A few retained observer snapshots let a shared site outlive the
    // ordinary five-minute replay ring. No duplication of the live world.
    TArray<FStamp> Reel;
    void Preserve(int32 Site);
    void Pin(int32 Tick);
    TUniquePtr<LLHistory> LiveNotes, PastNotes;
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
    struct FSite {
        int32 Tick=0,Piece=0,Link=0,Use=0,Maker=0,Guest=0,Members=0,Builders=0,Visitors=0;
        double X=0.,Y=0.;
        bool HasLink=false,HasUse=false;
    } Site;
    void ShowReel(double Tick);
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
    const LLHistory& Record() const {return bPreview?*PastNotes:*LiveNotes;}
    const LLPerson* Person(int32 Id) const {
        const LLHistory& H=Record();
        for(int32 J=0;J<H.count;++J)if(H.people[J].id==Id)return H.people+J;
        return nullptr;
    }
    int32 Score() const;
    static constexpr int32 MaxReplayTicks=7*24*60*60*16;
    bool CanResume() const{return Frame.Tick<=MaxReplayTicks;}
    FString Export() const;
    bool ResumeLatest();
};
