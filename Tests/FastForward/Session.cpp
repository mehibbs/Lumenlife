#include "../ShoreReplay/Standalone.h"
#include "LumeClock.cpp"
#include "LifeLedger.cpp"
#include "LessonMemory.cpp"
#include "SiteMemory.cpp"

enum class EKeys
{
    AnyKey, Escape, SpaceBar, Enter, Home, Eight, Left, Right, Up, Down, T, H, D, C, S, F5, F8, One
};
using FKey = EKeys;
#include "FastForwardSession.h"
#include "JustNow.h"
#include "FastClock.h"
#include "WatchView.h"
#include <functional>
#define UE_ARRAY_COUNT(A) std::size(A)
#include "LumeNames.h"
#include "BlueprintView.h"
#include "../BlueprintView/Canvas.h"

#ifdef NDEBUG
#error Assertions required
#endif

struct FDistrictSession
{
    static void Equal(const FLumeClock& Clock, const FLumeClock& Reference)
    {
        assert(Clock.Active == Reference.Active);
        assert(!std::memcmp(&Clock.Record(), &Reference.Record(), sizeof(LLHistory)));
        assert(Clock.Ledger.Complete() && Clock.Ledger.Num() == Reference.Ledger.Num());
        assert(Clock.Site.Tick == Reference.Site.Tick && Clock.Oldest() == Reference.Oldest());
    }
};

namespace
{
using FSession = FLumeFastForwardSession;
using EAction = FSession::EAction;
using EReason = FSession::EReason;
using EDuration = FSession::EDuration;

struct FDriver
{
    FLumeClock Clock;
    FSession Session;
    int64 Now = 0;
    float Elapsed = 0.f;
    bool Stop = false;
    int Saves = 0;

    EAction Key(FKey Pressed)
    {
        return Session.Input(Clock, [Pressed](FKey Key) { return Key == Pressed; }, Now);
    }

    EAction Step(int64 DeltaUs)
    {
        Now += DeltaUs;
        return Session.Update(Clock, [&]() { return Now; }, [&]() { return Stop; }, Elapsed, [&]()
        {
            ++Saves;
            assert(Clock.Frame.Tick == Clock.Present() && Clock.Sample().tick == Clock.Present());
            return !Clock.Export(true).IsEmpty();
        });
    }
};

void CheckRun(unsigned Seed, unsigned Rule, int Speed, bool Hour = false)
{
    const int End = Hour ? 57600 : 9600;
    FLumeClock Reference;
    assert(Reference.ResetRules(Seed, Rule));
    Reference.Seek(End);
    int Subject = 0;
    FLifeRow Selected;
    for (int Id = 1; Id <= Reference.Ledger.Num(); ++Id)
    {
        assert(Reference.Ledger.ReadOne(Id, End, Selected));
        if (Selected.Entered == 0 && Selected.Death)
        {
            Subject = Id;
            break;
        }
    }
    assert(Subject);
    FDriver Test;
    auto& Session = Test.Session;
    const auto& View = Session.Report();
    assert(Test.Clock.ResetRules(Seed, Rule));
    Test.Clock.Seek(.75);
    Test.Clock.Render();
    Session.Open(Test.Clock, Subject);
    assert(Test.Key(EKeys::S) == EAction::Saved && Test.Clock.Cursor() == .75);
    assert(Test.Key(Speed == 100 ? EKeys::Left : EKeys::Right) == EAction::None);
    if (Hour)
        Test.Key(EKeys::H);
    assert(Test.Key(EKeys::Enter) == EAction::Started && Test.Clock.Cursor() == 0.);
    assert(Session.Running() && View.Speed == Speed);
    Test.Elapsed = 119.75f;
    assert(Test.Step(10000) == EAction::None);
    assert(!Test.Clock.Frame.Tick && View.Current.Tick == Test.Clock.Present());
    while (Session.Running())
    {
        const auto Action = Test.Step(10000);
        assert(Action == (Session.Running() ? EAction::None : EAction::Stopped));
        assert(Test.Now <= End * 1000000LL / (Speed * 16));
    }
    assert(Test.Saves == 1 && View.Reason == EReason::Finished);
    assert(View.Current.Tick == End && Test.Clock.Frame.Tick == End);
    assert(View.Current.RewindTicks == 4800);
    assert(View.Current.DeathTick == Selected.Death && Session.SelectedId() == Subject);
    assert(View.Current.Alive == Reference.Record().count);
    assert(View.Current.Births == Reference.Record().births && View.Current.Deaths == Reference.Record().deaths);
    int InLine = 0;
    for (int Id = 1; Id <= Reference.Ledger.Num(); ++Id)
    {
        FLifeRow Row;
        assert(Reference.Ledger.ReadOne(Id, End, Row));
        if (Row.Root == Selected.Root && !Row.Death)
            ++InLine;
    }
    assert(InLine == View.Current.InLine && std::abs(View.ActualSpeed() - Speed) < .0001);
    assert(Session.SampleCount() == (Hour || Speed == 100 ? FSession::Capacity : 20));
    if (Hour && Seed == 91932 && Rule == LL_RULE_WILD)
        assert(View.Current.Era == 2 && View.Current.Births == 705 && Test.Clock.Ledger.Num() == 765);
    FDistrictSession::Equal(Test.Clock, Reference);
    assert(Test.Step(10000) == EAction::None && Test.Clock.Present() == End);
    assert(Test.Key(EKeys::F5) == EAction::Family && Session.SelectedId() == Subject && !Session.Active());
    const auto Library = Test.Clock.Library();
    const auto* Save = Library.FindByPredicate([&](const FSeaSave& Item)
    {
        return Item.bAuto && Item.Seed == Seed && Item.Rules == Rule && Item.Tick == 4 * Speed;
    });
    assert(Save && Test.Clock.Restore(*Save));
    Test.Clock.Seek(End);
    FDistrictSession::Equal(Test.Clock, Reference);
    std::printf("PASS %u %dx through %d, %d alive, %d births, %d deaths, site %d, #%d lost, line %d, autosave continuation\n",
                Seed, Speed, End, View.Current.Alive, View.Current.Births, View.Current.Deaths,
                Test.Clock.Site.Tick, Subject, InLine);
}

// Drive continuous play for two simulated hours. Use a synthetic frame clock
// so a slow test machine cannot change the expected stop or autosave tick.
void CheckContinuousReturn()
{
    constexpr int TicksPerSecond = 16;
    constexpr int Speed = 100;
    constexpr int End = 2 * 3600 * TicksPerSecond;
    constexpr int64 EndUs = 1000000LL * End / (Speed * TicksPerSecond);
    constexpr int SecondsUntilSave = 30;
    constexpr int SaveTick = SecondsUntilSave * Speed * TicksPerSecond;
    constexpr int StepUs = 10000;
    FDriver Test;
    assert(Test.Clock.ResetRules(91638, LL_RULE_TASTE));
    Test.Session.Open(Test.Clock, 1);
    Test.Key(EKeys::Left);
    Test.Key(EKeys::C);
    assert(Test.Key(EKeys::Enter) == EAction::Started);
    Test.Elapsed = 120.f - SecondsUntilSave;
    while (Test.Clock.Present() < End)
    {
        assert(Test.Step(StepUs) == EAction::None && Test.Session.Running());
        assert(Test.Now <= EndUs);
    }
    assert(Test.Saves == 1 && Test.Clock.Present() == End);
    assert(Test.Session.Interrupt(Test.Clock, Test.Now) == EAction::Stopped);
    FLumeClock Reference;
    assert(Reference.ResetRules(91638, LL_RULE_TASTE));
    Reference.Seek(End);
    FDistrictSession::Equal(Test.Clock, Reference);
    const auto Library = Test.Clock.Library();
    const auto* Autosave = Library.FindByPredicate([&](const FSeaSave& Item)
    {
        return Item.bAuto && Item.Seed == 91638 && Item.Rules == LL_RULE_TASTE && Item.Tick == SaveTick;
    });
    assert(Autosave && Test.Clock.Restore(*Autosave));
    Test.Clock.Seek(End);
    FDistrictSession::Equal(Test.Clock, Reference);
    std::printf("PASS Two Lights continuous to %d via autosave %d, world %u tide %u\n",
                End, Autosave->Tick, Test.Clock.StateHash(), Test.Clock.TideHash());
}

void CheckStops()
{
    FDriver Test;
    auto& Clock = Test.Clock;
    auto& Session = Test.Session;
    const auto& View = Session.Report();
    assert(Clock.ResetRules(709, LL_RULE_WILD));
    Clock.Seek(160);
    Clock.Render();
    Session.Open(Clock, 99999);
    assert(!Session.SelectedId());
    assert(View.Current.RewindTicks == 160);
    Test.Key(EKeys::H);
    assert(View.Span() == 57600);
    Test.Key(EKeys::D);
    assert(View.Span() == 345600);
    Test.Key(EKeys::Down);
    assert(View.Span() == FLumeClock::MaxReplayTicks - 160);
    Test.Key(EKeys::Down);
    assert(View.Duration == EDuration::TenMinutes);
    Test.Key(EKeys::Up);
    assert(View.Duration == EDuration::Continuous);
    assert(Test.Key(EKeys::Enter) == EAction::Started);
    assert(Test.Key(EKeys::One) == EAction::None && Test.Key(EKeys::F8) == EAction::None);
    int Polls = 0;
    auto Action = Session.Update(Clock, []() { return 40000LL; }, [&]() { return ++Polls == 2; },
                                 Test.Elapsed, []() { return false; });
    assert(Action == EAction::Stopped && View.Reason == EReason::Interrupted);
    assert(Clock.Frame.Tick == 176 && Clock.Present() == 176);
    assert(Test.Key(EKeys::F5) == EAction::None && Test.Key(EKeys::Enter) == EAction::Closed);

    Clock.Seek(176.75);
    Session.Open(Clock, 1);
    Test.Key(EKeys::Enter);
    assert(Session.Interrupt(Clock, 0) == EAction::Stopped && Clock.Cursor() == 176.);
    assert(Session.Interrupt(Clock, 0) == EAction::Closed && !Session.Active());

    Session.Open(Clock, 1);
    Test.Key(EKeys::Enter);
    Test.Step(300000);
    assert(Clock.Present() == 176);
    Test.Step(10000);
    assert(Clock.Present() == 192 && View.ActualSpeed() < 4.);
    assert(Test.Key(EKeys::SpaceBar) == EAction::Stopped && Clock.Frame.Tick == 192);
    Test.Key(EKeys::Escape);
    Session.Open(Clock, 1);
    Test.Key(EKeys::Enter);
    Test.Stop = true;
    assert(Test.Step(5000000) == EAction::Stopped && Clock.Present() == 192);
    Test.Stop = false;
    Test.Key(EKeys::Escape);
    Session.Open(Clock, 1);
    Test.Key(EKeys::Enter);
    assert(Clock.ResetRules(709, LL_RULE_WILD));
    Clock.Seek(192);
    assert(Test.Step(20000) == EAction::Replaced && !Session.Active() && !Session.SelectedId());
    assert(Clock.Present() == 192);
    Clock.Seek(191.75);
    Session.Open(Clock, 1);
    assert(View.Reason == EReason::Past && Test.Key(EKeys::Enter) == EAction::Cancelled);
    assert(Clock.Cursor() == 191.75);
    FLumeClock Study;
    assert(Study.ResetStudy(709, LL_RULE_WILD));
    Session.Open(Study, 1);
    assert(View.Reason == EReason::Unavailable && !Session.Running());
    std::puts("PASS choices, missing life, stop after one slice, stall, focus, reload, replay and study refusal");
}

void CheckSaves()
{
    FDriver Test;
    auto& Clock = Test.Clock;
    auto& Session = Test.Session;
    assert(Clock.ResetRules(709, LL_RULE_WILD));
    Clock.Seek(160);
    Session.Open(Clock, 1);
    IFileManager::Get().FailMove = true;
    assert(Test.Key(EKeys::S) == EAction::None && Session.Report().Save == FSession::ESave::Failed);
    assert(!Session.Running() && Clock.Present() == 160);
    Test.Key(EKeys::Enter);
    Test.Elapsed = 119.999f;
    assert(Test.Step(10000) == EAction::Stopped && Session.Report().Reason == EReason::AutoSaveFailed);
    IFileManager::Get().FailMove = false;
    Session.Reset();
    Session.Open(Clock, 1);
    Test.Key(EKeys::Enter);
    Test.Elapsed = 119.999f;
    Test.Now += 10000;
    const auto Result = Session.Update(Clock, [&]() { return Test.Now; }, [&]() { return Test.Stop; },
        Test.Elapsed, [&]()
        {
            Test.Now += 50000;
            Test.Stop = true;
            return !Clock.Export(true).IsEmpty();
        });
    assert(Result == EAction::Stopped && Clock.Frame.Tick == 192);
    assert(std::abs(Session.Report().ActiveSeconds - .06) < 1e-6);
    assert(std::abs(Test.Elapsed - .05f) < 1e-6f);
    std::puts("PASS failed manual save, failed autosave and stop during a save including its wall cost");
}

#include "Panel.inl"
#include "Stage.inl"
}

int main(int argc, char** argv)
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    assert(!FS::exists(*FPaths::ProjectSavedDir()));
    FCommandLine::Flags = "-LumeProof";
    CheckStage();
    CheckStops();
    CheckSaves();
    if (argc == 2 && std::string(argv[1]) == "AllRules")
    {
        constexpr unsigned Rules[] = {LL_RULE_WILD, LL_RULE_SOCIAL, LL_RULE_WORKING_SHORE_V1,
                                      LL_RULE_WORKING_SHORE_V2, LL_RULE_BLUEPRINT, LL_RULE_TASTE};
        for (const unsigned Rule : Rules)
        {
            std::printf("Checking rule %u\n", Rule);
            for (const unsigned Seed : {91932u, 91638u})
                for (const int Speed : {100, 300})
                    CheckRun(Seed, Rule, Speed, true);
        }
        CheckContinuousReturn();
        CheckPanel();
        return 0;
    }
    CheckRun(91932, LL_RULE_WILD, 100);
    CheckRun(91638, LL_RULE_TASTE, 300);
    if (argc == 2 && std::string(argv[1]) == "Hour")
    {
        CheckRun(91932, LL_RULE_WILD, 300, true);
        CheckRun(91638, LL_RULE_WILD, 100, true);
    }
    CheckPanel();
}
