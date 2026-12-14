#include "../ShoreReplay/Standalone.h"
#include "LumeClock.cpp"
#include "LifeLedger.cpp"
#include "LessonMemory.cpp"
#include "SiteMemory.cpp"

// Only component and keyboard operations are substitutes. The observations,
// two dates, comparisons, clock, history and native state are the game code.
struct FTransform
{
    FVector Eye;
    double Heading = 0.;
    FVector GetLocation() const { return Eye; }
    void SetLocation(FVector Value) { Eye = Value; }
};
#include "RevisitSession.h"

struct FDistrictSession
{
    static const auto& Active(const FLumeClock& Clock) { return Clock.Active; }
    static const auto& Source(const FLumeClock& Clock) { return Clock.Source(); }
};
template<class T> auto MakeShared() { return std::make_shared<T>(); }
template<class T> struct THandle : TSharedPtr<T>
{
    using TSharedPtr<T>::operator=;
    void Reset() { this->reset(); }
};
struct FKey
{
    int Value;
    FKey(int Code = 0) : Value(Code) {}
    bool IsValid() const { return Value != 0; }
    bool operator==(FKey Other) const { return Value == Other.Value; }
};
namespace EKeys
{
enum { Escape = 1, Period, Enter, H, Left, Right, Up, Down };
}
struct FInput
{
    FKey Pressed;
    bool WasInputKeyJustPressed(FKey Key) const { return Key == Pressed; }
};
struct FCamera
{
    FTransform World;
    float Fov = 0.f;
    struct FPost
    {
        float DepthOfFieldFocalDistance = 0.f, DepthOfFieldFstop = 0.f, AutoExposureBias = 0.f;
    } PostProcessSettings;
    void SetWorldTransform(FTransform Value) { World = Value; }
    void SetFieldOfView(float Value) { Fov = Value; }
};
struct ALumeStage
{
    FLumeClock Simulation;
    LumeWatch::TCamera<FTransform> PlayerView;
    THandle<FRevisitSite> MarkedPlace;
    THandle<FRevisitSession> Revisit;
    FCamera Component;
    FCamera* Lens = &Component;
    FInput Input;
    FInput* Observer = &Input;
    bool bFreeze = false, bHiddenUI = false, bOrbiting = false, bCut = false, bRefreshSea = false;
    float DisplayGain = .8f;
    int Shot = 0;
    TArray<FKey> Hits;
    FVector OrbitPoint, PreviousAim;
    void Note(const char*) {}
    void Sound() {}
    void ClearContacts(int Tick) { assert(Tick == Simulation.Frame.Tick); }
    void FinishCamera() {}
    struct FAtlas { bool Open = false; } Wild;
    bool JustNow = false;
    double Genesis = -1., Film = -1., AgeFilm = -1.;
    bool CanRevisit() const;
    bool ReadMarkedPlace(FRevisitMark& Out) const;
    void MarkPlace();
    void ObservePlace();
    void OpenRevisit();
    void RevisitInput(FKey Button);
    void RevisitDate(bool Earlier);
    void CloseRevisit(bool Stay);
};
#include "RevisitStage.inl"

namespace
{
void At(ALumeStage& Stage, double Tick)
{
    Stage.Simulation.Seek(Tick);
    Stage.Simulation.Render();
    Stage.ObservePlace();
}

void Mark(ALumeStage& Stage, double X, double Y)
{
    auto& Camera = Stage.PlayerView;
    Camera.Begin(LumeRevisit::RunOf(Stage.Simulation), {{10. * X, 10. * Y, 10.}, 900., 30., 60., 57.});
    assert(Camera.Placed({{{X, Y, 3000.}, 30.}, 57.f, 900.f, 4.f, -.5f}, 900., 60.));
    Camera.StayHere();
    Stage.MarkPlace();
    assert(Stage.CanRevisit() && Stage.MarkedPlace->Then.Area.Contains(X, Y));
}

const LumeRevisit::FChange& Find(const LumeRevisit::FComparison& Pair, int Slot)
{
    const auto Row = std::find_if(Pair.Differences.begin(), Pair.Differences.end(),
        [Slot](const auto& Item) { return Item.Before.Slot == Slot; });
    assert(Row != Pair.Differences.end());
    return *Row;
}

void EmptySite()
{
    ALumeStage Stage;
    assert(Stage.Simulation.Reset(709, true));
    At(Stage, 0.);
    Mark(Stage, 0., 0.);
    const auto& Site = *Stage.MarkedPlace;
    assert(Site.Then.Pieces.empty() && !Site.Then.Occupants);
    assert(Site.Then.Area.Contains(96., 0.) && !Site.Then.Area.Contains(96.001, 0.));
    At(Stage, 1.);
    At(Stage, 2.);
    assert(Site.Vacancy.EmptySince(2) == 0);
    At(Stage, 5.);
    assert(Site.Vacancy.EmptySince(5) < 0);
    At(Stage, 6.);
    assert(Site.Vacancy.EmptySince(6) == 5);
    At(Stage, 3.);
    assert(Site.Vacancy.EmptySince(3) < 0);
    Stage.OpenRevisit();
    assert(Stage.Revisit && Stage.Revisit->Pair.Differences.empty());
    Stage.RevisitInput(EKeys::Left);
    assert(Stage.Simulation.Cursor() == 0.);
    Stage.RevisitInput(EKeys::Enter);
    assert(Stage.Simulation.Cursor() == 3. && Stage.Simulation.InPast());
    assert(!Stage.bFreeze && Stage.PlayerView.State().Mode == LumeWatch::EMode::StayHere);
    std::puts("PASS bare inlet, inclusive radius, verified empty ticks, gap and rewound stay");
}

void Shore()
{
    ALumeStage Stage;
    auto& Clock = Stage.Simulation;
    assert(Clock.Reset(71003, true));
    At(Stage, 12584.375);
    constexpr int Reed = 118;
    const auto& Leaf = Clock.Sample().materials.pieces[Reed - 1];
    assert(Leaf.born == 4058 && Leaf.owner == 105);
    Mark(Stage, Leaf.x, Leaf.y);
    FRevisitMark Hook;
    assert(Stage.ReadMarkedPlace(Hook) && Hook.Then.Cursor == 12584.375 && Hook.Lens.Fov == 57.f);
    At(Stage, 12584.25);
    Stage.OpenRevisit();
    assert(!Stage.Revisit && !Stage.ReadMarkedPlace(Hook) && Hook.Then.Pieces.empty());
    At(Stage, 12585.5);
    Stage.OpenRevisit();
    assert(Stage.Revisit && Stage.Revisit->Available);
    const auto& Joined = Find(Stage.Revisit->Pair, Reed);
    assert(Joined.Placement() && !Joined.Moved() && Joined.Before.Holder == 105 && !Joined.After.Holder);
    assert(Joined.After.Revision == 2 && Joined.After.Placed == 12585 && Joined.After.Maker == 105);
    assert(Joined.Before.Links != Joined.After.Links);
    assert(Clock.StateHash() == 884318756u && Clock.TideHash() == 1857522478u);
    Stage.RevisitInput(EKeys::Escape);
    std::puts("PASS 71003 #118 at 12584.375 and 12585.5, release, new placement, new link, same centre");

    At(Stage, 16120.);
    At(Stage, 16045.625);
    Clock.Frame.Focus = 184;
    Stage.bFreeze = true;
    Stage.bHiddenUI = true;
    const auto Active = FDistrictSession::Active(Clock);
    const auto Before = FDistrictSession::Source(Clock);
    const auto History = MakeUnique<LLHistory>(Clock.Record());
    Stage.PlayerView.Release();
    assert(Stage.PlayerView.Frame({}));
    assert(Stage.PlayerView.Placed({{{5., 4., 3.}, 90.}, 70.f}, 16400., 81.));
    Stage.OpenRevisit();
    assert(Stage.Revisit && Stage.Revisit->Past && Stage.bFreeze && !Stage.bHiddenUI);
    const auto& Moved = Find(Stage.Revisit->Pair, Reed);
    assert(Moved.Moved() && Moved.Placement() && Moved.After.Revision == 3);
    assert(Moved.After.Maker == 184 && Moved.After.Placed == 16045);
    const auto& Lens = Stage.Component;
    assert(Lens.World.Heading == 30. && Lens.World.Eye.Z == 3000. && Lens.Fov == 57.f);
    const double X = Lens.World.Eye.X;
    Stage.Input.Pressed = EKeys::Left;
    Stage.RevisitInput({});
    assert(Stage.Revisit->Earlier && Clock.Cursor() == 12584.375 && Clock.Present() == 16120);
    assert(Clock.StateHash() == 3372576946u && Clock.TideHash() == 3923410349u);
    assert(FDistrictSession::Active(Clock) == Active && Lens.World.Eye.X == X && Lens.World.Heading == 30.);
    Stage.RevisitInput(EKeys::Right);
    assert(Clock.Cursor() == 16045.625 && !Stage.Revisit->Earlier);
    Stage.RevisitInput(EKeys::Left);
    Stage.RevisitInput(EKeys::Period);
    assert(!Stage.Revisit && Stage.bHiddenUI && Stage.bFreeze && Clock.Frame.Focus == 184);
    assert(Clock.Cursor() == 16045.625 && Clock.InPast() && Clock.Present() == 16120);
    assert(Stage.PlayerView.State().Lens.World.Heading == 90. && Stage.DisplayGain == .8f && Stage.bRefreshSea);
    assert(FDistrictSession::Active(Clock) == Active && FDistrictSession::Source(Clock) == Before);
    assert(!std::memcmp(History.Get(), &Clock.Record(), sizeof(LLHistory)));
    std::puts("PASS 71003 #118 moved by #184 at 16045, matched lens and exact paused replay return");

    At(Stage, 17385.);
    Stage.OpenRevisit();
    assert(Stage.Revisit && !Stage.Revisit->Available && Clock.Oldest() == 12585);
    Stage.RevisitInput(EKeys::Left);
    assert(!Stage.Revisit->Earlier && Clock.Cursor() == 17385.);
    assert(Clock.Reset(71003, true));
    At(Stage, 0.);
    assert(!Stage.Revisit && !Stage.MarkedPlace && !Stage.ReadMarkedPlace(Hook));
    std::puts("PASS expired picture, retained facts and discard on same-seed restart");
}
}

int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    EmptySite();
    Shore();
}
