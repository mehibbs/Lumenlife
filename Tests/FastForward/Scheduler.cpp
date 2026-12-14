#include "../../Source/Lumenlife/FastForward.h"

#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <limits>

#ifdef NDEBUG
#error These checks require assertions
#endif

namespace
{
using FAdvance = FLumeFastForward;
using EState = FAdvance::EState;

struct FTestClock
{
    static constexpr int MaxReplayTicks = 7 * 24 * 60 * 60 * 16;
    struct
    {
        bool Valid = true;
        bool Complete() const { return Valid; }
    } Ledger;

    int Tick = 0;
    int Calls = 0;
    bool Past = false;
    bool Study = false;
    bool Review = false;
    bool RefuseSeek = false;

    bool InPast() const { return Past; }
    bool CanResume() const { return !Study && Tick <= MaxReplayTicks; }
    int Present() const { return Tick; }

    void Seek(int Wanted)
    {
        assert(Wanted > Tick && Wanted <= MaxReplayTicks);
        assert(Wanted - Tick <= FAdvance::SliceTicks);
        ++Calls;
        if (!RefuseSeek)
            Tick = Wanted;
    }
};

void Frame(FAdvance& Advance, FTestClock& Clock, std::int64_t NowUs)
{
    Advance.BeginFrame(NowUs);
    while (Advance.AdvanceSlice(Clock))
    {
        // The host can poll input here.
    }
}

void CheckDuration(int Speed, int Minutes)
{
    constexpr int Start = 159;
    constexpr std::int64_t EpochUs = 9007199254740993LL;
    const int Ticks = Minutes * 60 * 16;
    const std::int64_t TotalUs = Minutes * 60LL * 1000000 / Speed;
    FTestClock Clock;
    FAdvance Advance;
    Clock.Tick = Start;
    assert(Advance.Start(Clock, Speed, Ticks, EpochUs) == EState::Running);
    assert(Advance.Target() == Start + Ticks);
    // A cadence that does not divide either tick rate.
    for (std::int64_t Elapsed = 0; Elapsed < TotalUs; Elapsed += 16667)
    {
        Frame(Advance, Clock, EpochUs + Elapsed);
        assert(Clock.Tick == Start + Elapsed * Speed * 16 / 1000000);
    }
    Frame(Advance, Clock, EpochUs + TotalUs - 1);
    assert(Clock.Tick == Start + Ticks - 1);
    Frame(Advance, Clock, EpochUs + TotalUs);
    assert(Clock.Tick == Start + Ticks && Advance.State() == EState::Complete);
    Frame(Advance, Clock, EpochUs + TotalUs + 20000);
    assert(Clock.Tick == Start + Ticks);
}

void CheckInterruptions()
{
    FTestClock Clock;
    FAdvance Advance;
    assert(Advance.State() == EState::Idle);
    assert(Advance.Start(Clock, 300, FAdvance::Continuous, 0) == EState::Running);
    Advance.BeginFrame(16667);
    assert(Advance.AdvanceSlice(Clock) && Clock.Tick == 16);
    Advance.Cancel();
    assert(!Advance.AdvanceSlice(Clock) && Advance.State() == EState::Cancelled);
    Frame(Advance, Clock, 5000000);
    assert(Clock.Calls == 1);

    assert(Advance.Start(Clock, 100, FAdvance::Continuous, 5000000) == EState::Running);
    Frame(Advance, Clock, 5000624);
    assert(Clock.Tick == 16);
    Frame(Advance, Clock, 5000625);
    assert(Clock.Tick == 17);
    Advance.BeginFrame(5040625);
    assert(Advance.AdvanceSlice(Clock) && Clock.Tick == 33);
    Frame(Advance, Clock, 5041250); // Unspent work expired at the frame boundary.
    assert(Clock.Tick == 34);
    Frame(Advance, Clock, 5101250);
    assert(Clock.Tick == 98); // 60 ms charged at the 40 ms cap.
    Advance.BeginFrame(5121874);
    Frame(Advance, Clock, 5221874); // A stalled frame itself cannot jump.
    Frame(Advance, Clock, 5221875);
    assert(Clock.Tick == 98);
    Frame(Advance, Clock, 5221874);
    assert(Advance.State() == EState::Cancelled && Clock.Tick == 98);

    assert(Advance.Start(Clock, 300, 5, 0) == EState::Running);
    Frame(Advance, Clock, std::numeric_limits<std::int64_t>::max());
    assert(Clock.Tick == 98);
    Advance.Cancel();
    assert(Advance.Start(Clock, 300, 5, 0) == EState::Running);
    Frame(Advance, Clock, 20000);
    assert(Clock.Tick == 103 && Advance.State() == EState::Complete);
}

void CheckActiveHitch(int Speed)
{
    FAdvance Advance;
    FTestClock Clock;
    assert(Advance.Start(Clock, Speed, FAdvance::Continuous, 0) == EState::Running);
    const int NormalTicks = Speed * 16 / 100;
    Frame(Advance, Clock, 10000);
    Frame(Advance, Clock, 810000);
    assert(Clock.Tick == NormalTicks);
    Frame(Advance, Clock, 820000);
    assert(Clock.Tick == 2 * NormalTicks);
    for (int FrameIndex = 83; FrameIndex <= 242; ++FrameIndex)
    {
        const int Before = Clock.Tick;
        Frame(Advance, Clock, FrameIndex * 10000LL);
        assert(Clock.Tick - Before == NormalTicks + NormalTicks / 2);
    }
    assert(Clock.Tick == 242 * NormalTicks);
    Frame(Advance, Clock, 3020000);
    Frame(Advance, Clock, 6020000);
    Frame(Advance, Clock, 6030000);
    Frame(Advance, Clock, 6040000);
    assert(Clock.Tick == 244 * NormalTicks);
    Frame(Advance, Clock, 6640000);
    Advance.Cancel();
    Frame(Advance, Clock, 6650000);
    assert(Clock.Tick == 244 * NormalTicks);
}

void CheckLimits()
{
    FTestClock Clock;
    FAdvance Advance;
    Clock.Tick = Clock.MaxReplayTicks - 17;
    assert(Advance.Start(Clock, 100, std::numeric_limits<int>::max(), 0) == EState::TooLong);
    assert(Advance.Start(Clock, 100, 18, 0) == EState::TooLong);
    assert(Advance.Start(Clock, 100, 17, 0) == EState::Running);
    assert(Advance.Target() == Clock.MaxReplayTicks);
    Frame(Advance, Clock, 40000);
    assert(Clock.Tick == Clock.MaxReplayTicks && Clock.Calls == 2);
    assert(Advance.State() == EState::LimitReached);
    assert(Advance.Start(Clock, 300, 1, 1) == EState::LimitReached);
    --Clock.Tick;
    assert(Advance.Start(Clock, 300, FAdvance::Continuous, 1) == EState::Running);
    Frame(Advance, Clock, 10000);
    assert(Clock.Tick == Clock.MaxReplayTicks && Advance.State() == EState::LimitReached);
}

void CheckRejections()
{
    FTestClock Clock;
    FAdvance Advance;
    assert(Advance.Start(Clock, 10, 1, 0) == EState::Invalid);
    assert(Advance.Start(Clock, 100, -1, 0) == EState::Invalid);
    assert(Advance.Start(Clock, 100, 1, -1) == EState::Invalid);
    Clock.Past = true;
    assert(Advance.Start(Clock, 100, 1, 0) == EState::Invalid);
    Clock.Past = false;
    Clock.Review = true;
    assert(Advance.Start(Clock, 100, 1, 0) == EState::Invalid);
    Clock.Review = false;
    Clock.Study = true;
    assert(Advance.Start(Clock, 100, 1, 0) == EState::Invalid);
    Clock.Study = false;
    Clock.Ledger.Valid = false;
    assert(Advance.Start(Clock, 100, 1, 0) == EState::Invalid);
    Clock.Ledger.Valid = true;
    assert(Advance.Start(Clock, 100, 5, 0) == EState::Running);
    ++Clock.Tick;
    Frame(Advance, Clock, 10000);
    assert(Advance.State() == EState::Cancelled && !Clock.Calls);
    assert(Advance.Start(Clock, 100, 5, 0) == EState::Running);
    Clock.RefuseSeek = true;
    Frame(Advance, Clock, 10000);
    assert(Advance.State() == EState::Invalid && Clock.Calls == 1);
}
}

int main()
{
    for (int Speed : {100, 300})
        for (int Minutes : {10, 60, 360})
            CheckDuration(Speed, Minutes);
    CheckInterruptions();
    CheckActiveHitch(100);
    CheckActiveHitch(300);
    CheckLimits();
    CheckRejections();
    std::puts("PASS 100x/300x exact durations, fractional pacing, stops, stalls, resume ceiling and refusals");
}
