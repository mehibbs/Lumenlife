// Compile the same unmodified live and restore paths as TasteReplay.
#include "../ShoreReplay/Standalone.h"
#include "../Performance100/LiveTrace.h"
#include "FastForward.h"
#include "LumeClock.cpp"
#include "LifeLedger.cpp"
#include "LessonMemory.cpp"
#include "SiteMemory.cpp"
#include <chrono>

#ifdef NDEBUG
#error The probe requires assertions
#endif

// Test-only friend used by the other standalone clock probes. Include every
// retained byte, even for ordinary wild where CopyShore is unavailable.
struct FDistrictSession
{
    static const auto& Image(const FLumeClock& Clock) { return Clock.Source(); }

    static void MatchStamps(const FLumeClock& Actual, const FLumeClock& Expected)
    {
        auto Compare = [](const auto& Left, const auto& Right)
        {
            assert(Left.Num() == Right.Num());
            for (int Index = 0; Index < Left.Num(); ++Index)
            {
                assert(Left[Index].Tick == Right[Index].Tick);
                assert(Left[Index].Data == Right[Index].Data);
                assert(!std::memcmp(Left[Index].Notes.Get(), Right[Index].Notes.Get(), sizeof(LLHistory)));
            }
        };
        Compare(Actual.Rewind, Expected.Rewind);
        Compare(Actual.Reel, Expected.Reel);
        assert(Actual.Oldest() == Expected.Oldest());
        assert(Actual.Site.Tick == Expected.Site.Tick && Actual.Site.Piece == Expected.Site.Piece);
    }
};

namespace
{
using EState = FLumeFastForward::EState;
constexpr auto Image = &FDistrictSession::Image;
static_assert(LL_SHORE_HZ == FLumeFastForward::TicksPerSecond);

// Frozen 11.2 TastePerformance candidate rows (3ccbf0c), including the
// untimed 160..416 preparation. Digests cover context followed by history.
struct FWindow
{
    unsigned Seed;
    unsigned Rule;
    int First;
    int Last;
    unsigned Opening;
    unsigned Stamp;
    unsigned Replay;
    unsigned Final;
    unsigned Decisions;
};

constexpr FWindow Smoke[] = {
    {91932, LL_RULE_WILD, 160, 416, 293976932u, 957672914u, 2972692047u, 106376592u, 1318},
    {91638, LL_RULE_TASTE, 160, 416, 3953349241u, 3917780983u, 692008229u, 1586764366u, 1278}
};
constexpr FWindow Historical[] = {
    {91932, LL_RULE_WILD, 9600, 11760, 2930745605u, 2816114349u, 228893794u, 1916242453u, 1728},
    {91638, LL_RULE_TASTE, 9600, 11760, 173284253u, 564313571u, 3271312796u, 2162932212u, 17019}
};

unsigned Checkpoint(const FLumeClock& Clock)
{
    unsigned Hash = 2166136261u;
    for (uint8 Value : Image(Clock))
        Hash = (Hash ^ Value) * 16777619u;
    const auto* Notes = reinterpret_cast<const uint8*>(&Clock.Record());
    for (size_t Index = 0; Index < sizeof(LLHistory); ++Index)
        Hash = (Hash ^ Notes[Index]) * 16777619u;
    return Hash;
}

void Open(FLumeClock& Clock, const FWindow& Window)
{
    assert(Clock.ResetRules(Window.Seed, Window.Rule));
    Clock.Seek(Window.First);
    assert(Clock.Present() == Window.First && Checkpoint(Clock) == Window.Opening);
}

void MatchLedger(const FLifeLedger& Ledger, const FLumeClock& Reference)
{
    assert(Ledger.Complete() && Reference.Ledger.Complete());
    assert(Ledger.Num() == Reference.Ledger.Num() && Ledger.Num() == Reference.Record().serial);
    // As in Performance107, exclude the two padding bytes after the flags.
    static_assert(sizeof(FLifeRow) == 112 && offsetof(FLifeRow, bHasBias) == 109);
    constexpr auto ValueBytes = offsetof(FLifeRow, bHasBias) + sizeof(bool);
    const int Tick = Reference.Present();
    for (int Id = 1; Id <= Ledger.Num(); ++Id)
    {
        FLifeRow Left, Right;
        assert(Ledger.ReadOne(Id, Tick, Left) && Reference.Ledger.ReadOne(Id, Tick, Right));
        assert(!std::memcmp(&Left, &Right, ValueBytes));
        LLBlueprintBirth Actual{}, Expected{};
        assert(Ledger.ReadInstruction(Id, Tick, Actual) == Reference.IsBlueprint());
        assert(Reference.Ledger.ReadInstruction(Id, Tick, Expected) == Reference.IsBlueprint());
        assert(!std::memcmp(&Actual, &Expected, sizeof(Expected)));
    }
}

void Match(const FLumeClock& Clock, const FLumeClock& Reference)
{
    assert(!Clock.InPast() && Clock.Cursor() == Reference.Present());
    assert(Clock.Present() == Reference.Present() && Clock.Record().tick == Clock.Present());
    assert(Image(Clock) == Image(Reference));
    auto Copy = Image(Clock);
    assert(ll_valid(Copy.GetData()));
    assert(!std::memcmp(&Clock.Record(), &Reference.Record(), sizeof(LLHistory)));
    MatchLedger(Clock.Ledger, Reference);
    FDistrictSession::MatchStamps(Clock, Reference);
}

void CheckReturn(FLumeClock& Clock, const FWindow& Window)
{
    // TastePerformance sampled 240 ticks before the endpoint. Its short
    // control starts off the stamp grid, the full window lands on it.
    constexpr int CheckpointLead = 240;
    const int Stamp = Window.Last - CheckpointLead;
    Clock.Seek(Stamp);
    assert(Clock.InPast() && Checkpoint(Clock) == Window.Stamp);
    FLumeFastForward Advance;
    assert(Advance.Start(Clock, 100, 1, 0) == EState::Invalid);
    Clock.Seek(Stamp + 159);
    assert(Checkpoint(Clock) == Window.Replay);
    Clock.Seek(Window.Last);
    Clock.Render();
    assert(!Clock.InPast() && Clock.Frame.Tick == Window.Last && Checkpoint(Clock) == Window.Final);
}

void CheckRestore(FLumeClock& Clock, FLumeClock& Reference)
{
    const FString Path = Clock.Export();
    assert(!Path.IsEmpty());
    const auto Saves = Clock.Library();
    const auto* Entry = Saves.FindByPredicate([&](const FSeaSave& Item)
    {
        return Item.Leaf == FPaths::GetCleanFilename(Path);
    });
    const auto Run = Clock.Ledger.RunId();
    assert(Entry && Clock.Restore(*Entry) && Run != Clock.Ledger.RunId());
    Match(Clock, Reference);
    const int Continued = Reference.Present() + 161;
    Clock.Seek(Continued);
    Reference.Seek(Continued);
    Match(Clock, Reference);
}

void Describe(const FLumeClock& Clock, Live100Counts Order)
{
    LLShoreHashes Shore{};
    uint32 Blueprint = 0;
    uint32 Taste = 0;
    assert(Clock.ShoreHashes(Shore) && Clock.BlueprintHash(Blueprint) && Clock.TasteHash(Taste));
    std::printf("PASS seed %u rule %u tick %d lives %d deaths %d site %d rng %u world %u tide %u "
                "social %u rules %u body %u lights %u blueprint %u taste %u history %u",
                Clock.Frame.Seed, Clock.Frame.Rules, Clock.Present(), Clock.Ledger.Num(),
                Clock.Record().deaths, Clock.Site.Tick, live100_rng(Image(Clock).GetData()),
                Clock.StateHash(), Clock.TideHash(), Clock.SocialHash(), Shore.rules, Shore.body, Shore.lights,
                Blueprint, Taste, live100_history(&Clock.Record()));
    if (Order.ticks)
        std::printf(" decisions %u sequence %u", Order.decisions, Order.sequence);
    std::puts("");
}

void AdvanceTo(FLumeClock& Clock, int Speed, int EndTick)
{
    FLumeFastForward Advance;
    const int Duration = EndTick - Clock.Present();
    assert(Advance.Start(Clock, Speed, Duration, 0) == EState::Running);
    for (int Frame = 1; Advance.State() == EState::Running; ++Frame)
    {
        assert(Frame <= Duration);
        Advance.BeginFrame(Frame * 16667LL);
        while (Advance.AdvanceSlice(Clock))
            assert(Clock.Record().tick == Clock.Present());
    }
    assert(Advance.State() == EState::Complete && Clock.Present() == EndTick);
    assert(!Advance.AdvanceSlice(Clock));
}

void CheckParity(const FWindow& Window, bool Trace)
{
    FLumeClock Reference;
    Open(Reference, Window);
    live100_begin(Image(Reference).GetData());
    while (Reference.Present() < Window.Last)
        Reference.Seek(Reference.Present() + 1);
    const auto Expected = live100_counts();
    if (Trace)
    {
        assert(Expected.ticks == unsigned(Window.Last - Window.First));
        assert(Expected.decisions == Window.Decisions);
    }
    else
        assert(!Expected.ticks && !Expected.decisions);
    CheckReturn(Reference, Window);

    FLumeClock Clock;
    for (int Speed : {100, 300})
    {
        Open(Clock, Window);
        Clock.Seek(Window.First + .75);
        live100_begin(Image(Clock).GetData());
        FLumeFastForward Advance;
        assert(Advance.Start(Clock, Speed, FLumeFastForward::Continuous, 0) == EState::Running);
        Advance.BeginFrame(20000);
        assert(Advance.AdvanceSlice(Clock));
        Advance.Cancel();
        assert(!Advance.AdvanceSlice(Clock) && Clock.Present() == Window.First + FLumeFastForward::SliceTicks);
        // Refresh the paused picture one tick before the next stamp. The
        // render lookahead must never appear in the live decision trace.
        AdvanceTo(Clock, Speed, Window.First + 159);
        Clock.Render();
        assert(Clock.Frame.Tick == Clock.Present());
        AdvanceTo(Clock, Speed, Window.Last);
        const auto Actual = live100_counts();
        assert(Actual.ticks == Expected.ticks && Actual.decisions == Expected.decisions);
        assert(Actual.sequence == Expected.sequence);
        Match(Clock, Reference);
        CheckReturn(Clock, Window);
        std::printf("%dx ", Speed);
        Describe(Clock, Actual);
    }
    if (!Trace)
        CheckRestore(Clock, Reference);
}

#include "Throughput.inl"
}

int main(int argc, char** argv)
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    assert(argc >= 2 && !FS::exists(*FPaths::ProjectSavedDir()));
    FCommandLine::Flags = "-LumeProof";
    const std::string Mode(argv[1]);
    if (Mode == "Measure" || Mode == "Hour")
    {
        assert(argc == 3);
        const int Speed = std::atoi(argv[2]);
        assert(Speed == 100 || Speed == 300);
        std::puts("seed,rule,first,last,round,layer,requestedX,elapsedUs,usPerTick,achievedX,"
                  "p95PollGapUs,maxPollGapUs,maxSliceUs,checkpoint");
        for (const auto& Window : Historical)
            RunWindow(Window, Speed, Mode == "Hour" ? 1 : 8, Mode == "Hour");
        return 0;
    }
    const bool Trace = Mode == "Trace";
    assert(Trace || Mode == "Check");
    const bool Full = argc == 3 && std::string(argv[2]) == "Verify";
    assert(argc == 2 || Full);
    for (const auto& Window : Full ? Historical : Smoke)
    {
        CheckParity(Window, Trace);
        if (!Trace)
        {
            RunWindow(Window, 100, 0, false);
            RunWindow(Window, 300, 0, false);
        }
    }
    std::puts(Trace ? "PASS ordered live decisions" : "PASS raw, ledger, seek, paced, stamps, rewind, restore and continuation");
}
