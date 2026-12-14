#pragma once
#include "LifeLedger.h"

class FLumeClock;

namespace LumeBlueprint
{
// A dated pickup that survived the end of its tick. Tip 1 is the single
// terminal of the bound pair in rules 100, 101 and 110. It has no left/right side.
struct FReceipt
{
    FGuid Run{};
    uint32 Rules=0,Seed=0;
    int32 Era=0,Id=0,Birth=0,Tick=0;
    int32 Piece=0,Born=0,Revision=0,GrabTick=0,Pair=0,Tip=0;
    int32 Released=0,Cause=0; // LL_SHORE_RELEASE_*, zero until observed
};

enum class ECoverage : uint8 { RecordOnly, Clipped, Complete };

struct FMember
{
    FLifeRow Life;
    LLBlueprintBirth Instruction{}; // version zero for a life without the growth rule
    // Counts for this branch, including this animal in Living. LostAt is
    // the exclusive death of the last member, zero while anyone survives.
    int32 Children=0,Living=0,LostAt=0;
    // Inclusive interval of completed ticks available for pickups. Empty
    // receipts mean observed zero only over this interval.
    ECoverage Coverage=ECoverage::RecordOnly;
    int32 From=0,Through=0;
    FReceipt Juvenile,Adult;
};

struct FView
{
    FGuid Run{};
    uint32 Rules=0,Seed=0;
    int32 Tick=0,Count=0;
    FMember Members[3]; // youngest admitted, then parent and grandparent
};

// Single game thread. For a live query pass the same paused clock on every
// call. For the recording omit the clock entirely. No save or live seek.
class FRecord
{
public:
    static constexpr int32 RecordingFirst=3853,RecordingThrough=5507,SliceTicks=64;
    FRecord();
    ~FRecord();
    FRecord(FRecord&&);
    FRecord& operator=(FRecord&&);
    bool BeginRecording(); // Sea 71038, rule 100, through Fenn's adult release
    bool Begin(const FLumeClock& Clock,int32 Id);
    // False invalidates the request. While true, check Ready() after each slice.
    bool Advance(const FLumeClock* Clock=nullptr);
    void Cancel();
    bool Ready() const;
    int32 ScannedTick() const;
    // A grip on FirstCopyTick has no replayable preceding tick.
    int32 FirstCopyTick() const; // INDEX_NONE for a ledger-only rule
    // Ledger facts are available back to admission, even before FirstCopyTick.
    bool ReadAt(int32 Tick,FView& Out,const FLumeClock* Clock=nullptr) const;
    // Each result is a disposable ll_size() copy. RecordingFirst..RecordingThrough
    // covers all five preceding ticks and pickups. Live copies use the rewind ring.
    bool CopyAt(int32 Tick,TArray<uint8>& Out,const FLumeClock* Clock=nullptr) const;
    // Compare the entire receipt as visible at Cursor, including its release.
    bool Resolve(const FReceipt& Key,int32 Cursor,const FLumeClock* Clock=nullptr) const;
private:
    struct FState;
    TUniquePtr<FState> State;
};
}
