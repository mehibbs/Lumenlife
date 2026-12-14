// Included only by Probe.cpp. Round zero exercises all paths with synthetic
// frame times and no timer reads. Timed rounds use the uninstrumented core.
enum class ELayer { Raw, Ledger, Seek, Paced };

std::int64_t NowUs()
{
    using namespace std::chrono;
    return duration_cast<microseconds>(steady_clock::now().time_since_epoch()).count();
}

struct FResult
{
    std::int64_t ElapsedUs = 0;
    std::int64_t LongestSliceUs = 0;
    std::vector<std::int64_t> PollGaps;
};

void Pace(FLumeClock& Clock, int Speed, int Ticks, bool Timed, FResult& Result)
{
    // Native ceiling with a 5 ms host cadence. Skip missed host deadlines.
    // Measure available polling opportunities, not physical input latency.
    constexpr int FrameUs = 5000;
    FLumeFastForward Advance;
    assert(Advance.Start(Clock, Speed, Ticks, 0) == EState::Running);
    Result.PollGaps.reserve(Ticks);
    std::int64_t PreviousPoll = 0;
    std::int64_t NextFrame = FrameUs;
    const auto Start = Timed ? NowUs() : 0;
    while (Advance.State() == EState::Running)
    {
        auto Elapsed = Timed ? NowUs() - Start : NextFrame;
        while (Elapsed < NextFrame)
        {
            YieldProcessor();
            Elapsed = NowUs() - Start;
        }
        NextFrame = (Elapsed / FrameUs + 1) * FrameUs;
        Advance.BeginFrame(Elapsed);
        Result.PollGaps.push_back(Elapsed - PreviousPoll);
        PreviousPoll = Elapsed;
        while (Advance.AdvanceSlice(Clock))
        {
            const auto AfterSeek = Timed ? NowUs() - Start : Elapsed;
            const auto SliceUs = AfterSeek - PreviousPoll;
            Result.LongestSliceUs = std::max(Result.LongestSliceUs, SliceUs);
            Result.PollGaps.push_back(SliceUs);
            PreviousPoll = AfterSeek;
        }
    }
    Result.ElapsedUs = PreviousPoll;
    assert(Advance.State() == EState::Complete);
}

void RunLayer(const FWindow& Window, const FLumeClock& Reference, ELayer Layer, int Speed, int Round)
{
    const int Ticks = Reference.Present() - Window.First;
    const bool Timed = Round != 0;
    FResult Result;
    FLumeClock Clock;
    Open(Clock, Window);
    if (Layer == ELayer::Paced)
    {
        Pace(Clock, Speed, Ticks, Timed, Result);
        Match(Clock, Reference);
    }
    else
    {
        // Disposable native copies for the two costs below Seek. Only the
        // live path owns valid rewind stamps and a first-site reel.
        auto Data = Image(Clock);
        auto Notes = MakeUnique<LLHistory>(Clock.Record());
        const auto Start = Timed ? NowUs() : 0;
        for (int Done = 0; Done < Ticks; Done += FLumeFastForward::SliceTicks)
        {
            const int Count = std::min(FLumeFastForward::SliceTicks, Ticks - Done);
            if (Layer == ELayer::Raw)
                ll_step(Data.GetData(), Count);
            else if (Layer == ELayer::Ledger)
                Clock.Ledger.Advance(Data.GetData(), *Notes, Count);
            else
                Clock.Seek(Window.First + Done + Count);
        }
        Result.ElapsedUs = Timed ? NowUs() - Start : 0;
        if (Layer == ELayer::Seek)
            Match(Clock, Reference);
        else
        {
            assert(Data == Image(Reference));
            if (Layer == ELayer::Ledger)
            {
                assert(!std::memcmp(Notes.Get(), &Reference.Record(), sizeof(LLHistory)));
                MatchLedger(Clock.Ledger, Reference);
            }
        }
    }
    if (!Timed)
        return;

    assert(Result.ElapsedUs > 0);
    auto& Gaps = Result.PollGaps;
    std::sort(Gaps.begin(), Gaps.end());
    const auto P95 = Gaps.empty() ? 0 : Gaps[Gaps.size() * 95 / 100];
    const double Rate = 1000000.0 * Ticks / (LL_SHORE_HZ * Result.ElapsedUs);
    const char* Names[] = {"raw", "ledger", "seek", "paced"};
    const int Requested = Layer == ELayer::Paced ? Speed : 0;
    std::printf("%u,%u,%d,%d,%d,%s,%d,%lld,%.3f,%.3f,%lld,%lld,%lld,%u\n",
        Window.Seed, Window.Rule, Window.First, Reference.Present(), Round, Names[int(Layer)],
        Requested, Result.ElapsedUs, double(Result.ElapsedUs) / Ticks, Rate, P95,
        Gaps.empty() ? 0 : Gaps.back(), Result.LongestSliceUs, Checkpoint(Reference));
}

void RunWindow(const FWindow& Window, int Speed, int Rounds, bool Hour)
{
    FLumeClock Reference;
    Open(Reference, Window);
    Reference.Seek(Window.Last);
    assert(Checkpoint(Reference) == Window.Final);
    if (Hour)
        Reference.Seek(Window.First + LL_SHORE_HZ * 3600);

    std::array Layers = {ELayer::Raw, ELayer::Ledger, ELayer::Seek, ELayer::Paced};
    if (Window.Rule == LL_RULE_TASTE)
        std::reverse(Layers.begin(), Layers.end());
    for (int Round = 0; Round <= Rounds; ++Round)
    {
        for (ELayer Layer : Layers)
        {
            if (!Hour || Layer == ELayer::Paced)
                RunLayer(Window, Reference, Layer, Speed, Round);
        }
        std::reverse(Layers.begin(), Layers.end());
    }
}
