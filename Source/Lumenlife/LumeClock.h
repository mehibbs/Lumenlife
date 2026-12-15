#pragma once
#include "CoreMinimal.h"
#include "LumeFrame.h"
#include "LumeFlow.h"
#include "LumeFooting.h"
#include "LumenCore.h"
#include "LumeHistory.h"
#include "LumeInquiry.h"
#include "LumeFaces.h"
#include "LifeLedger.h"

namespace LumeSiblings {struct FGroup;}

struct FLessonClip
{
    struct FBranch {
        TArray<uint8> Data;
        TUniquePtr<LLHistory> Notes;
        LL6Trial Trial{};
        TArray<LL6Moment> Path;
    };
    FBranch Branches[3]; // regular, omission, independent verification
    TArray<LL6Key> Choices;
    int32 Index=0,End=0,Start=0,FirstMove=0,FirstSplit=0;
    double Position=0;
    bool Playing=false,Compare=false,Failed=false;
    bool Cinema=false;
    int32 Showing=-1;
    LL6Key Key() const{return Choices[Index];}
    int32 AtTick() const{return FMath::FloorToInt(Position);}
    bool Ready() const{return !Failed&&Branches[0].Trial.moment.tick>=End;}
    const LL6Moment& Moment(int32 Side,int32 Tick) const{return Branches[Side].Path[Tick-Start];}
};

struct FSeaSave
{
    FString Leaf;
    FDateTime When;
    uint32 Seed=0;
    int32 Tick=0,Focus=0;
    uint32 Rules=LL_RULE_UNKNOWN;
    bool bWild=false,bAuto=false,bSocial=false;
};

// One light moved by one continuous grip. FirstHaul.before and .after
// bracket the first actual displacement. StartGap is measured a tick earlier
// from the holder's feeding radius. StartHeight is terrain minus water level
// at the light. Geometry remains in native units throughout.
struct FLightEncounter
{
    int32 First=0,Last=0,Through=0,Holder=0,Piece=0,Born=0,HeldSince=0,Pair=0,Revision=0,Pushes=0;
    LLShoreLight Light{};
    LLShoreEffect FirstEffect{},LastEffect{};
    LLShoreHaul FirstHaul{},LastHaul{};
    float StartGap=0,StartHeight=0;
    int32 ReleaseTick=0,ReleaseCause=LL_SHORE_UNKNOWN,Interrupted=0,MealTick=0,Eater=0,Expired=0;
    float Absorbed=0;
    bool bFirstLight=false,bHeldBefore=false,bAmbiguous=false;
    bool bForeign=false,bOtherHold=false,bImpossible=false,bUnresolved=false,bContested=false;
};

// Callers own the scan. No observation data is stored in the live world,
// saves or rewind ring. Only a verified endpoint publishes chronological rows.
struct FLightIndex
{
    static constexpr int32 MaxRows=64,SliceTicks=160;
    FGuid Run;
    uint32 Seed=0,Rules=0;
    int32 Id=0,Focus=0,Era=0,Birth=0,Entered=0,Death=0;
    int32 Start=0,Through=0,Scanned=0,DistinctLights=0,Excluded=0;
    bool bReady=false,bGap=false,bClipped=false,bTruncated=false;
    TArray<FLightEncounter> Rows;
private:
    friend class FLumeClock;
    struct FScan
    {
        struct FSingle { LLShoreLight Key{};float X=0,Y=0; };
        TArray<uint8> Data;
        LLShoreTick Step{};
        LLPicture Before{};
        FSingle Singles[320]{};
        LLShoreLight Seen[320]{};
        TArray<FLightEncounter> Pending;
        bool Advance(FLightIndex& Index,const FLumeFrame& Frame);
    };
    TUniquePtr<FScan> Scan;
    double Cursor=0;
    int32 Live=0;
};

// A selected traveller at a completed tick, including the tick of death.
// Read one-based foot and held slots only against this same frozen bearing
// array. bMasked applies only to this actor, including its tick of death.
struct FFootingSample
{
    LLShoreScope Scope{};
    LLFootingActor Actor{};
    int32 Level=0,Pieces=0;
    bool bMasked=false;
};

// A single completed step in the archive. Paths use native XY. A recorded
// drift can stall. An unrecorded drift does not establish an endpoint.
struct FFlowSample
{
    LLShoreScope Scope{};
    LLShoreLight Light{};
    int32 Expiry=0,Piece=0,Born=0,Revision=0,GrabTick=0,Kind=0,Contenders=0,Limit=0;
    float StartX=0,StartY=0,FreeX=0,FreeY=0,DriftX=0,DriftY=0,EndX=0,EndY=0;
    int32 Eater=0;
    float Absorbed=0;
    bool bHasDrift=false,bHasEndpoint=false,bObstructed=false,bHeldMove=false;
    bool bMeal=false,bExpired=false,bAmbiguous=false,bRegripped=false;
    LLFlowPath Path{}; // frozen contact geometry, only with bHasDrift
    LLShoreEffect HeldMove{}; // subsequent sweep, only with bHeldMove
};

// Only the game thread projects pictures. In Explore the clock is a read-only
// projector. Local stepping and rewind are confined to standalone diagnostics.
class FLumeClock
{
    friend struct FEngineObservation;
    friend struct FReedSession;
    friend struct FShoreStudySession;
    friend struct FCrossingSession;
    friend struct FRenewalSession;
    friend struct FDistrictSession;
    friend struct FBlueprintSession;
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
    struct FBookmark { LL6Key Key{}; FStamp Stamp; };
    TArray<FBookmark> Bookmarks;
    const FStamp* LessonSource(const LL6Key& Key) const;
    FString PinList() const;
    bool RestorePins(const FString& Text,int32 Limit);
    void Preserve(int32 Site);
    void Pin(int32 Tick);
    TUniquePtr<LLHistory> LiveNotes, PastNotes;
    TArray<uint8> Active, Preview, LookAhead;
    TUniquePtr<LLPicture> Now, Next;
    int32 Neighbours[LL_LIVES_SLOTS]{};
    int32 LastTick=INDEX_NONE;
    bool bLastPreview=false;
    void Store();
    void RenderPicture(FLessonClip::FBranch* Footage,bool bPrepared,
                       const LLPicture* Previous=nullptr,float PreviousWeight=0.f);
    FString SnapshotJson(int32 Focus) const;
    const TArray<uint8>& Source() const {return bPreview?Preview:Active;}
    bool bPreview=false;
    bool bShore=true;
    bool bStudy=false; // Supplied pictures only, including the standalone engine's observations.
    FGuid DistrictRun{};
    double At=0;
public:
    struct FSite {
        int32 Tick=0,Piece=0,Link=0,Use=0,Maker=0,Guest=0,Members=0,Builders=0,Visitors=0;
        double X=0.,Y=0.;
        bool HasLink=false,HasUse=false;
    } Site;
    void ShowReel(double Tick);
    TSharedPtr<struct FPlaceView> ReadPlaces() const;
    FLumeFrame Frame;
    FLifeLedger Ledger;
    // An unavailable rule leaves the current run and observer state intact.
    bool ResetRules(uint32 Seed,uint32 Rules);
    // Disposable projector only. The archive owns the native trajectory.
    bool ResetStudy(uint32 Seed,uint32 Rules);
    // Project one verified Places sample into an empty or disposable clock.
    // A failed lookup leaves the last published frame and the player intact.
    bool ProjectDistrict(const FPlaceView& View,int32 Id,int32 Tick,FLumeClock& Camera) const;
    // For ll_footing_masked_step pass its exact omission key. The tick
    // records whether it took effect but does not store the selected ID.
    static bool ReadFootingSample(const LLFootingTick& Footing,const LLShoreTick& Shore,
                                  int32 Id,int32 Birth,FFootingSample& Out,const LLFootingOmit* Omit=nullptr);
    // Key must belong to the caller's contiguous observation of this light.
    // bExpired marks the scheduled boundary. Verify survival through the
    // preceding tick on that copy before attributing a loss to expiry.
    static bool ReadFlowSample(const LLFlowTick& Flow,const LLShoreTick& Shore,
                               LLShoreLight Key,FFlowSample& Out);
    bool Reset(uint32 Seed,bool Wild=false,bool Social=false,bool Working=false);
    TArray<FLumeBody> Forebears(int32 Id) const;
    void Seek(double Tick);
    void Render(FLessonClip::FBranch* Footage=nullptr);
    void LeaveFootage();
    bool InPast() const{return bPreview;}
    bool IsProjection() const{return bStudy;}
    double Cursor() const{return At;}
    int32 Present() const{return ll_tick(Active.GetData());}
    int32 Oldest() const{return bStudy?Present():FMath::Max(Rewind[0].Tick,Present()-4800);}
    const LLPicture& Sample() const{return *Now;}
    void ObserveSiblings(LumeSiblings::FGroup& Group) const;
    bool Mind(int32 Id,LLMind& Out) const{return ll_mind(Source().GetData(),Id,&Out)!=0;}
    bool HasSocialMemory() const{return ll_is_social(Source().GetData())!=0;}
    bool IsWorkingShore() const{return Frame.Rules==LL_RULE_WORKING_SHORE_V1||Frame.Rules==LL_RULE_WORKING_SHORE_V2;}
    bool IsBlueprint() const{return Frame.Rules==LL_RULE_BLUEPRINT||Frame.Rules==LL_RULE_TASTE;}
    // Completed samples of a visible life in this run. The comparison
    // returns the tick immediately before its most recent load transition.
    bool ReadBodyAt(int32 Id,int32 Tick,LLShoreBody& Out) const;
    bool ReadOppositeLoad(int32 Id,int32 Tick,LLShoreBody& Out) const;
    // Caller-owned observation copies. Retain Ledger.RunId() with any results.
    bool CopyShore(TArray<uint8>& Out) const;
    bool CopyShoreAt(int32 Tick,TArray<uint8>& Out) const;
    // Call until bReady. False clears the index after invalidation or a gap.
    bool ReadLightEncounters(int32 Id,FLightIndex& Out) const;
    uint32 SocialHash() const{return ll_social_hash(Source().GetData());}
    bool ShoreHashes(LLShoreHashes& Out) const;
    // Like the native query, a disabled extension returns true with hash zero.
    bool BlueprintHash(uint32& Out) const;
    bool TasteHash(uint32& Out) const;
    bool Remember(int32 Id,int32 Tick,LLSocialView& View) const;
    bool Encounters(const LLSocialView& View,LLFaceHistory& Out) const;
    uint32 StateHash() const{return ll_hash(Source().GetData());}
    uint32 TideHash() const{return ll_tide_hash(Source().GetData());}
    const LLHistory& Record() const {return bPreview?*PastNotes:*LiveNotes;}
    const LLPerson* Person(int32 Id) const {
        const LLHistory& H=Record();
        for(int32 J=0;J<H.count;++J)if(H.people[J].id==Id)return H.people+J;
        return nullptr;
    }
    int32 Score() const;
    static constexpr int32 MaxReplayTicks=7*24*60*60*16;
    bool CanResume() const{return !bStudy&&Frame.Tick>=0&&Frame.Tick<=MaxReplayTicks;}
    FString Export(bool Auto=false) const;
    TArray<FSeaSave> Library() const;
    bool Restore(const FSeaSave& Save);
    bool ResumeLatest();
    TUniquePtr<FLessonClip> Review;
    bool StartReview(int32 Preferred=0,bool Local=false,int32 Offset=0);
    void DevelopReview(float Dt);
    bool IsPinned(int32 Sequence) const;
    bool TogglePin(const LL6Key& Key);
};
