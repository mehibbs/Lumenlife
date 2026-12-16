#include "../ShoreReplay/Standalone.h"
#include "LumeClock.cpp"
#include "LifeLedger.cpp"
#include "LessonMemory.cpp"
#include "SiteMemory.cpp"
#include "FieldGuideClock.cpp"
#include "GuideFilm.h"
#include "PatientCamera.h"

using FTransform = int;
#include "RevisitSession.h"

struct FPatientSession;
enum class EKeys { Invalid, Escape, Comma, Zero, AnyKey, LeftMouseButton, F8, Eight, C, SpaceBar, Seven, Tab,
                   Enter, LeftAlt, RightAlt, BackSpace, Home, Left, Right, MouseScrollUp, MouseScrollDown,
                   F1, F2, F3, F4, F5, F6, F7, F11, R, W, D, A, Nine, Period };
struct FKey
{
    EKeys Code;
    FKey(EKeys Value = EKeys::Invalid) : Code(Value) {}
    bool IsValid() const { return Code != EKeys::Invalid; }
    bool operator==(FKey Other) const { return Code == Other.Code; }
    bool operator!=(FKey Other) const { return Code != Other.Code; }
};
#define UE_ARRAY_COUNT(A) std::size(A)
#include "HabitControls.h"
template<class T> auto MakeShared() { return std::make_shared<T>(); }
template<class T> struct THandle : TSharedPtr<T>
{
    using TSharedPtr<T>::operator=;
    void Reset() { this->reset(); }
};

struct ALumeStage
{
    FLumeClock Simulation;
    LumeWatch::TCamera<FTransform> PlayerView;
    THandle<FPatientSession> Patient;
    THandle<LumeHabit::FView> Habit;
    THandle<FRevisitSite> MarkedPlace;
    FVector OrbitPoint, PreviousAim;
    TArray<int> Hits;
    struct FTravel
    {
        bool Open = false;
        bool Active() const { return Open; }
    } FastTravel;
    struct FAtlas { bool Open = false, Playback = false; } Wild;
    struct FViewport
    {
        FKey Down;
        bool ReportsAnyKey = true;
        bool WasInputKeyJustPressed(FKey Key) const
        {
            return Down.IsValid() && (Down == Key || (ReportsAnyKey && Key == EKeys::AnyKey));
        }
        bool IsInputKeyDown(FKey Key) const { return Down == Key; }
        void GetViewportSize(int& X, int& Y) const
        {
            X = 1920;
            Y = 1080;
        }
    } Viewport;
    FViewport* Observer = &Viewport;
    bool DeskVisit = false;
    bool bTideChoice = false;
    bool bStartFlight = false;
    float Idle = 0.f;
    void ReturnToDesk() { DeskVisit = false; }
    bool bReducedMotion = false, bAutoCamera = false, bOrbiting = false, bFrameChoice = false, bGallery = false;
    bool bPanel = false, bJournal = false, bWorks = false, bHelp = false, bMixOpen = false, bLibrary = false;
    bool Investigation = false, JustNow = false, FrondPicker = false, Revisit = false, SettingsMenu = false;
    bool bPhoto = false, bExplorerClip = false, Shelf = false;
    bool bProof = false, bAudioProof = false, bBench = false, bWalkthrough = false, bRefreshSea = false;
    bool bObservationProof = false, bDirectorProof = false, bHabitProof = false;
    FKey GuideProof, ReplaceAction;
    bool Meals = false, Tips = false, Blueprint = false, District = false, Renewal = false, Passage = false;
    bool Flow = false, Reach = false, bFreeze = true, bCut = false, bHiddenUI = false;
    int PrimeLeft = 0, Shot = 0;
    double Genesis = -1., Film = -1., AgeFilm = -1., Rate = 1.;
    bool Mapping() const { return false; }
    bool Learning() const { return false; }
    bool Exploring() const { return false; }
    bool GuideOpen() const { return Shelf; }
    bool Directing() const { return bool(Patient); }
    bool CanOpenGuide() const;
    void OpenGuide()
    {
        assert(!Directing());
        Shelf = true;
    }
    void GuideInput(FKey) { assert(!Directing()); }
    void RevisitInput(FKey) { assert(!Directing()); }
    void Photograph() { assert(!Directing()); }
    bool CanRevisit() const { return MarkedPlace && MarkedPlace->Then.Visible(Simulation); }
    LumeWatch::FRun FrondRun() const { return LumeRevisit::RunOf(Simulation); }
    LumeWatch::EMode WatchMode() const { return PlayerView.State().Mode; }
    std::string Flash;
    double FlashTime = 0.;
    void Note(const char* Value)
    {
        Flash = Value;
        FlashTime = 4.;
    }

    bool CanDirect() const;
    bool InterruptDirector(FKey Button);
    void StopDirector(bool ReturnView = false);
    void ToggleDirector();
    void UpdateDirector(double Seconds);

    void Dispatch(FKey Button)
    {
        auto* PC = Observer;
#include "BeforeGuide.inl"
        // Exercise the same Key lambda on one of the later controls.
        if (Key(EKeys::SpaceBar)) assert(!Directing());
    }

    void Present()
    {
        assert(PlayerView.NeedsPlacement());
        const auto View = PlayerView.Requested();
        assert(PlayerView.Placed({PlayerView.State().Lens.World + 1, float(View.Fov), 1400.f, 3.f, -.3f},
            View.Distance, View.Altitude));
        bCut = false;
    }
};

#include "GuideGate.inl"
#include "PatientStage.inl"

// Start inside the shelf after a director view. Only Slate and the physical
// lens are stand-ins. The two records and playback come from the real book.
static void CheckStoryReturn(ALumeStage& Stage)
{
    constexpr auto Ok = LumeGuide::EResult::Ok;
    const auto Folder = FS::absolute("DirectorPage");
    LumeGuide::FGuide Book(Folder, true, TEST_GUIDE_SCHEMA);
    auto& Clock = Stage.Simulation;
    const auto Held = Stage.PlayerView.Capture();
    assert(Book.Prepare() == Ok && Stage.Shelf && Stage.bFreeze && !Stage.Directing());
    Book.Begin(Clock);
    const auto Here = Book.View(Clock, Clock.Frame.Tick, Clock.Frame.Tick);
    LumeGuide::FId Page{}, Entry{};
    assert(Book.Keep(Clock, Here, {LumeGuide::ESubject::Life, 105}, {}, Page, Entry) == Ok);
    assert(Book.Keep(Clock, Here, {LumeGuide::ESubject::Piece, 118}, {}, Page, Entry) == Ok);
    LumeGuide::FFilm Story;
    assert(Story.Open(Book, Page, &Here, Folder, true) == Ok);
    assert(Story.Show(1) == Ok && Story.PlayPage() == Ok && Story.PlaybackCount() == 2);
    Stage.ToggleDirector();
    for (FKey Key : {EKeys::Zero, EKeys::A, EKeys::Comma, EKeys::Nine, EKeys::Period, EKeys::Enter})
    {
        Stage.Dispatch(Key);
        assert(Stage.Shelf && !Stage.Habit && !Stage.Patient && Story.Playing());
    }
    assert(!Stage.Directing() && Story.Advance(7.) == Ok && Story.Index() == 1);
    Story.Stop();
    assert(Story.Advance(60.) == Ok && !Story.Playing() && Story.Index() == 1);
    assert(Story.BackToEdit() == Ok && Story.Index() == 1);
    Story.Close();
    Stage.UpdateDirector(.25);
    Stage.Shelf = false;
    Stage.UpdateDirector(15.);
    assert(!Stage.bCut && !Stage.Directing() && !Stage.PlayerView.NeedsPlacement());
    assert(Stage.PlayerView.State().Lens.World == Held.Lens.World && Stage.WatchMode() == Held.Mode);
    assert(Stage.bFreeze && Stage.Rate == 1. && Clock.Cursor() == 12584. && Clock.Frame.Focus == 0);
    assert(Clock.StateHash() == 3372576946u && Clock.TideHash() == 3923410349u);
    std::puts("PASS directed view to Guide to silent page, stop and return without a cut, clock change or automatic restart");
}

int main()
{
    using namespace LumeWatch;
    ALumeStage Stage;
    auto& Clock = Stage.Simulation;
    auto& View = Stage.PlayerView;
    assert(Clock.Reset(71003, true));
    Clock.Seek(12584.);
    Clock.Render();
    const FRun Run = Stage.FrondRun();
    constexpr int Finn = 105;
    Clock.Frame.Focus = Finn;
    const auto* Body = Clock.Frame.Get(Finn);
    assert(Body && Body->Holding == 118 && Clock.StateHash() == 3372576946u);
    const FLife Life{Run, Clock.Frame.Epoch, Finn, Body->Birth};
    View.Begin(Run, {}, Life);
    Stage.Present();
    const auto Original = View.Capture();
    Stage.DeskVisit = true;
    Stage.bTideChoice = true;
    Stage.Dispatch(EKeys::Zero);
    assert(!Stage.Shelf && !Stage.CanOpenGuide() && !Stage.bStartFlight);
    Stage.Dispatch(EKeys::Enter);
    assert(Stage.bStartFlight && !Stage.bTideChoice && Stage.DeskVisit);
    Stage.Dispatch(EKeys::F11);
    assert(!Stage.DeskVisit && View.State().Lens.World == Original.Lens.World);
    Stage.bStartFlight = false;
    std::puts("PASS opening choice requests flight and F11 returns to Simulate without a camera cut");
    Stage.ToggleDirector();
    assert(Stage.Patient);
    Stage.UpdateDirector(.02);
    assert(Stage.bCut);
    Stage.Present();
    Stage.ToggleDirector();
    assert(!Stage.Patient && View.State().Lens.World == Original.Lens.World && Stage.bFreeze);
    assert(Clock.Cursor() == 12584. && Stage.Rate == 1. && Clock.TideHash() == 3923410349u);
    View.Still();
    Stage.ToggleDirector();
    assert(!Stage.Patient && Stage.WatchMode() == EMode::Still);
    View.Release();
    Stage.bReducedMotion = true;
    Stage.ToggleDirector();
    assert(!Stage.Patient);
    Stage.bReducedMotion = false;
    std::puts("PASS stage animal entry, composition return, Still and reduced motion");

    for (bool* Modal : {&Stage.Shelf, &Stage.bPhoto, &Stage.bOrbiting, &Stage.bExplorerClip,
                        &Stage.Investigation, &Stage.JustNow, &Stage.Revisit, &Stage.FrondPicker, &Stage.FastTravel.Open,
                        &Stage.Wild.Open, &Stage.bLibrary, &Stage.SettingsMenu, &Stage.bJournal})
    {
        Stage.ToggleDirector();
        assert(Stage.Patient);
        *Modal = true;
        Stage.UpdateDirector(.25);
        *Modal = false;
        Stage.UpdateDirector(15.);
        assert(!Stage.Patient && !View.NeedsPlacement());
    }
    Stage.ToggleDirector();
    assert(View.Move({10., 25., 5.}, [](double, double) { return 0.; }));
    const auto Manual = View.Requested();
    Stage.UpdateDirector(.125);
    assert(!Stage.Patient && View.NeedsPlacement() && View.Requested().Heading == Manual.Heading);
    Stage.Present();
    Stage.UpdateDirector(20.);
    assert(!View.NeedsPlacement() && Stage.WatchMode() == EMode::FreeRoam);
    std::puts("PASS modal handoff and manual takeover without a delayed request");

    for (const auto KeyCode : {EKeys::Zero, EKeys::Eight, EKeys::C, EKeys::F8, EKeys::Tab, EKeys::SpaceBar,
                               EKeys::Escape, EKeys::Seven, EKeys::LeftMouseButton})
    for (const bool Keyboard : {true, false})
    {
        Stage.ToggleDirector();
        assert(Stage.Patient);
        Stage.Viewport.Down = Keyboard ? KeyCode : EKeys::Invalid;
        const bool Consumed = Stage.InterruptDirector(Keyboard ? FKey{} : FKey(KeyCode));
        assert(Stage.FlashTime == 0.);
        Stage.Viewport.Down = {};
        assert(Consumed == (KeyCode == EKeys::Escape) && !Stage.Patient);
        Stage.UpdateDirector(20.);
        assert(!View.NeedsPlacement() && View.State().View.Heading == Manual.Heading);
    }
    Stage.ToggleDirector();
    Stage.Viewport.Down = EKeys::LeftMouseButton;
    assert(!Stage.InterruptDirector(EKeys::Comma) && Stage.Patient);
    Stage.Viewport.Down = {};
    Stage.Note("Newer message");
    Stage.StopDirector();
    assert(Stage.Flash == "Newer message" && Stage.FlashTime > 0.);
    std::puts("PASS keyboard and HUD dispatch: Guide, fast-forward, orbit, photo, select, play, Escape, Still and explicit return");

    Stage.Viewport.ReportsAnyKey = false;
    for (auto Control : {EKeys::Zero, EKeys::SpaceBar, EKeys::F8, EKeys::C, EKeys::Eight})
    {
        Stage.ToggleDirector();
        assert(Stage.Patient);
        Stage.Viewport.Down = Control;
        Stage.Dispatch({});
        Stage.Viewport.Down = {};
        assert(!Stage.Patient && Stage.Shelf == (Control == EKeys::Zero));
        Stage.Shelf = false;
        Stage.UpdateDirector(60.);
        assert(!View.NeedsPlacement());
    }
    Stage.Viewport.ReportsAnyKey = true;
    std::puts("PASS merged input order, Guide entry already released, individual keys without AnyKey");

    Stage.bProof = true;
    Stage.bHabitProof = true;
    Stage.bLibrary = true;
    assert(Stage.CanOpenGuide());
    Stage.Habit = MakeShared<LumeHabit::FView>();
    assert(!Stage.CanOpenGuide());
    Stage.ToggleDirector();
    for (FKey KeyCode : {EKeys::Comma, EKeys::Nine, EKeys::Period, EKeys::Enter})
        Stage.Dispatch(KeyCode);
    Stage.Dispatch(EKeys::Left);
    Stage.Viewport.Down = EKeys::Zero;
    Stage.Dispatch({});
    Stage.Viewport.Down = {};
    assert(!Stage.Patient && !Stage.Shelf && Stage.Habit && Stage.Habit->Current().Tick == 1870);
    Stage.Dispatch(EKeys::Escape);
    assert(!Stage.Habit && Stage.bLibrary && Stage.bFreeze);
    Stage.Dispatch(EKeys::Zero);
    assert(Stage.Shelf && !Stage.Patient && Clock.Cursor() == 12584. && Clock.StateHash() == 3372576946u);
    Stage.Shelf = false;
    Stage.bLibrary = false;
    Stage.bHabitProof = false;
    Stage.bProof = false;
    Stage.FrondPicker = true;
    assert(!Stage.CanOpenGuide());
    Stage.FrondPicker = false;
    Stage.Investigation = true;
    assert(!Stage.CanOpenGuide());
    Stage.JustNow = true;
    assert(Stage.CanOpenGuide());
    Stage.JustNow = false;
    Stage.Investigation = false;
    std::puts("PASS Habit holds the director and Guide keys until return to Worlds");

    const FMaterial Key{Run, 118, 4058};
    assert(View.InspectFrond(Key));
    Clock.Frame.Focus = 0;
    const auto& Piece = Clock.Frame.Fronds[Key.Id - 1];
    assert(View.FollowFrond({Key, {Piece.Position.X, Piece.Position.Y, Piece.Position.Z}, Piece.Half}, 16./9.));
    Stage.Present();
    View.StayHere();
    Stage.MarkedPlace = MakeShared<FRevisitSite>();
    const auto Place = View.Place(Clock.Frame.Epoch);
    assert(Stage.MarkedPlace->Then.Read(Clock, Place));
    Stage.ToggleDirector();
    Stage.UpdateDirector(.02);
    Stage.Present();
    assert(Stage.Patient && View.State().View.Aim.X == Place.Centre.X && View.State().View.Aim.Y == Place.Centre.Y);
    Stage.Dispatch(EKeys::Zero);
    assert(Stage.Shelf && !Stage.Patient && Stage.WatchMode() == EMode::StayHere);
    CheckStoryReturn(Stage);
    assert(!View.NeedsPlacement() && !Stage.Patient && View.State().Material.Same(Key));
    View.Release();
    const auto Caller = View.Capture();
    Stage.ToggleDirector();
    Stage.UpdateDirector(.02);
    Stage.Present();
    const auto Directed = View.Capture();
    assert(Stage.Patient && Directed.Material.Same(Key) && Directed.View.Distance != Caller.View.Distance);
    Stage.bFreeze = false;
    Clock.Seek(12585.);
    Clock.Render();
    Stage.UpdateDirector(.0625);
    assert(Stage.Patient && !View.NeedsPlacement() && View.State().Lens.World == Directed.Lens.World);
    Stage.ToggleDirector();
    assert(!Stage.Patient && View.State().Lens.World == Caller.Lens.World && View.State().Material.Same(Key));
    assert(!Stage.bFreeze && Stage.Rate == 1. && Clock.Cursor() == 12585. && Clock.Present() == 12585);
    assert(Clock.StateHash() == 884318756u && Clock.TideHash() == 1857522478u);
    std::puts("PASS stage marked place, #118 release and live return at the advanced native tick");

    Clock.Seek(12584.);
    Clock.Render();
    // Use an independent live run for the loss test. Direction must never
    // restart on a rewound sample or leak into a reload of the same seed.
    assert(!Stage.CanDirect());
    assert(Clock.Reset(71003, true));
    Clock.Seek(12584.);
    Clock.Render();
    Clock.Frame.Focus = Finn;
    const auto Fresh = Stage.FrondRun();
    View.Begin(Fresh, Original.View, {Fresh, Clock.Frame.Epoch, Finn, Life.Birth});
    Stage.Present();
    Stage.ToggleDirector();
    Stage.UpdateDirector(.02);
    Stage.Present();
    const auto Last = View.Capture();
    Clock.Seek(12585.);
    Clock.Render();
    assert(!Clock.Frame.Get(Finn));
    Clock.Frame.Focus = 0;
    View.Track({});
    for (double Seconds : {.0625, .5, 2., 15.})
    {
        Stage.UpdateDirector(Seconds);
        const auto& Held = View.State();
        assert(!Stage.Patient && !Stage.bCut && !Stage.bOrbiting && !View.NeedsPlacement());
        assert(Held.Mode == EMode::FreeRoam && Held.Lens.World == Last.Lens.World);
        assert(Held.View.Heading == Last.View.Heading && Held.View.Altitude == Last.View.Altitude &&
            Held.View.Distance == Last.View.Distance && Held.View.Fov == Last.View.Fov);
        assert(Held.View.Aim.X == Last.View.Aim.X && Held.View.Aim.Y == Last.View.Aim.Y && Held.View.Aim.Z == Last.View.Aim.Z);
    }
    assert(Clock.StateHash() == 884318756u && Clock.TideHash() == 1857522478u);
    std::puts("PASS no lens drift or pending takeover after Finn dies, unchanged 71003 state and tide");
}
