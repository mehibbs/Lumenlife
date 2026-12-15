// Only the frame source and renderer are substitutes. Exercise the exported
// stage observer, live ledger, interpolation copy and counters on a short run.
#include "../ShoreReplay/Standalone.h"
#include "LumeClock.cpp"
#include "LifeLedger.cpp"
#include "LessonMemory.cpp"
#include "SiteMemory.cpp"
#include "FastClock.h"
#include "LiveTrace.h"

using uint64 = uint64_t;
struct FFixtureViewport
{
    void GetViewportSize(int& X, int& Y) const
    {
        X = 1920;
        Y = 1080;
    }
};
namespace FPlatformMemory
{
struct FFixtureStats
{
    uint64 UsedPhysical = 1, UsedVirtual = 1;
};
FFixtureStats GetStats() { return {}; }
}
namespace FPlatformMisc
{
bool Complete = false;
void RequestExit(bool) { Complete = true; }
void RequestExitWithStatus(bool, int Code) { std::exit(Code); }
}
struct FExit {};
template<class Callable>
struct TExit
{
    Callable Call;
    ~TExit() { Call(); }
};
template<class Callable>
TExit<Callable> operator+(FExit, Callable Call) { return {Call}; }
#define ON_SCOPE_EXIT const auto Guard = FExit{} + [&]()

struct FFixture
{
    FLumeClock Simulation;
    FLumeFastClock FastClock;
    FFixtureViewport Viewport;
    FFixtureViewport* Observer = &Viewport;
    bool bBench = true, bLiveTrial = true, bProof = false, bWalkthrough = false;
    bool bFreeze = false, bAudio = false, bNative = false, bShowcase = false;
    int RenderScale = 75, QualityTier = 2;
    double Rate = 10.;

    void Tick(double FrameStart, float DeltaSeconds)
    {
        float SeaStep = 0.f;
        const float Dt = FMath::Clamp(DeltaSeconds, .0001f, .25f);
        constexpr int ReturnFirst = 980;
        constexpr double ReturnSeconds = .25;
// Use the versioned export on the include path, bypassing the local template.
#include <LiveProbe.inl>
        SeaStep = FastClock.Step(FrameStart, Dt, !bBench && Rate == 10.);
        if (!bBench)
        {
            Simulation.Seek(Simulation.Cursor() + SeaStep * Rate * 16.);
            Simulation.Render();
        }
    }
};

int main(int argc, char** argv)
{
    assert(argc == 2 || argc == 3);
    FCommandLine::Flags = "-LumeLiveCheck";
    assert(FS::create_directory(FPaths::ProjectSavedDir().c_str()));
    FFixture Stage;
    assert(Stage.Simulation.ResetRules(71038, unsigned(std::atoi(argv[1]))));
    Stage.Simulation.Seek(980);
    Stage.Simulation.Render();
    for (int frame = 1; frame <= 91; ++frame)
        Stage.Tick(frame / 32., 1.f / 32.f);
    if (argc == 3)
    {
        assert(std::string(argv[2]) == "Stall");
        Stage.Tick(91. / 32. + .375, .375f);
        assert(FPlatformMisc::Complete && Stage.Simulation.Cursor() == 1045.);
        FCommandLine::Flags = "-LumeBench";
        assert(!Stage.Simulation.Export(true).IsEmpty());
        return 0;
    }
    for (int frame = 92; frame <= 98; ++frame)
        Stage.Tick(frame / 32., 1.f / 32.f);
    assert(FPlatformMisc::Complete && Stage.Simulation.Cursor() == 1020.);
}
