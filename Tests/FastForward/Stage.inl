// Compile FastForwardStage.cpp with only its engine-facing dependencies
// replaced. The session, camera state, clock, ledger and simulation are real.
namespace FPlatformTime
{
    double TestSeconds = 10.;
    double Seconds() { return TestSeconds; }
}
struct FDelegateHandle
{
    bool Bound = false;
    bool IsValid() const { return Bound; }
    void Reset() { Bound = false; }
};
struct FSignal
{
    std::function<void(bool)> Send;
    template<class T>
    FDelegateHandle AddUObject(T* Owner, void (T::*Fn)())
    {
        Send = [=](bool) { (Owner->*Fn)(); };
        return {true};
    }
    template<class T, class F>
    FDelegateHandle AddWeakLambda(T*, F Function)
    {
        Send = Function;
        return {true};
    }
    void Remove(FDelegateHandle) { Send = {}; }
};
namespace FCoreDelegates
{
    FSignal ApplicationWillEnterBackgroundDelegate;
}
struct FSlateApplication
{
    FSignal Changed;
    static FSlateApplication& Get()
    {
        static FSlateApplication Slate;
        return Slate;
    }
    static bool IsInitialized() { return true; }
    bool IsActive() const { return true; }
    FSignal& OnApplicationActivationStateChanged() { return Changed; }
};
struct FViewport
{
    bool Focus = true;
    bool HasFocus() const { return Focus; }
    bool HasMouseCapture() const { return false; }
};
struct UGameViewportClient
{
    FViewport* Viewport;
    bool bDisableWorldRendering = false;
};
struct FPointer
{
    UGameViewportClient* Value = nullptr;
    UGameViewportClient* Get() const { return Value; }
    void Reset() { Value = nullptr; }
    bool IsValid() const { return Value != nullptr; }
    explicit operator bool() const { return IsValid(); }
    void operator=(UGameViewportClient* Ptr) { Value = Ptr; }
};
struct AActor {};
namespace EEndPlayReason { enum Type { Exit }; }

struct ALumeStage
{
    FLumeClock Simulation;
    FLumeFastForwardSession FastTravel;
    FLumeFastClock FastClock;
    LumeWatch::TCamera<int> PlayerView;
    LumeWatch::TCamera<int>::FSnapshot TravelView;
    FDelegateHandle TravelBackground, TravelActivation;
    FPointer TravelViewport, TravelProof;
    FViewport Screen;
    UGameViewportClient TestClient{&Screen};
    TArray<int> Hits;
    struct { bool Open = false, Playback = false; } Wild;
    bool bProof = false, bBench = false, bWalkthrough = false, bGallery = false, bAudioProof = false;
    bool bRefreshSea = false, bLibrary = false, bHelp = false, bMixOpen = false, bJournal = false;
    bool JustNow = false, bPhoto = false;
    bool bWorks = false, SettingsMenu = false, bExplorerClip = false, Meals = false, Tips = false;
    bool Blueprint = false, Renewal = false, District = false, Passage = false, Flow = false, Reach = false;
    bool bAutoCamera = false, bTravelPaused = false, bTravelHidden = false, bTravelWorldDisabled = false;
    bool bFreeze = false, bHiddenUI = false, bOrbiting = false, bCut = false, bFrameChoice = false, bPanel = false;
    int32 PrimeLeft = 0, LastKeep = -1, SavedTick = 0, StoryTick = 0, Landing = 0, Hero = 0, Family = 0;
    int64 TravelInterruptedUs = 0;
    int64 TravelStoppedUs = 0;
    double Genesis = -1., Film = -1., AgeFilm = -1., TravelRate = 1., Rate = 3.;
    float AutoElapsed = 0.f, DisplayGain = 1.f, ExitWindow = 0.f, Idle = 0.f, StoryDelay = 0.f;
    float DiscoveryLeft = 0.f, FlashTime = 0.f, Welcome = 0.f;
    bool Exploring() const { return false; }
    bool Learning() const { return false; }
    bool Mapping() const { return false; }
    ALumeStage* GetWorld() const { return const_cast<ALumeStage*>(this); }
    UGameViewportClient* GetGameViewport() { return &TestClient; }
    LumeWatch::EMode WatchMode() const { return PlayerView.State().Mode; }
    void Sound() {}
    void AutoSave() { SavedTick = Simulation.Frame.Tick; }
    void ClearContacts(int Tick) { assert(Tick == Simulation.Present()); }
    void OpenExplorer(int Id, bool) { Family = Id; }
    static int64 TravelNowUs();
    bool CanFastTravel() const;
    void OpenFastTravel();
    void InterruptFastTravel();
    bool TravelLostFocus() const;
    void RestoreTravelViewport();
    void EndFastTravel(AActor*, EEndPlayReason::Type);
    void HandleFastTravel(FLumeFastForwardSession::EAction Action);
    void UpdateFastTravel();
    void Press(FKey Key)
    {
        HandleFastTravel(FastTravel.Input(Simulation, [Key](FKey Code) { return Code == Key; }, TravelNowUs()));
    }
};

#include "TravelStage.inl"

void CheckStage()
{
    ALumeStage Stage;
    assert(Stage.Simulation.ResetRules(709, LL_RULE_WILD));
    Stage.Simulation.Render();
    Stage.Simulation.Frame.Focus = 1;
    Stage.PlayerView.Begin({1, 0, 0, 0}, {});
    assert(Stage.PlayerView.Placed({77, 60.f, 100.f, 2.f, .5f}, 1200., 42.));
    assert(Stage.CanFastTravel());
    Stage.bPhoto = true;
    assert(!Stage.CanFastTravel());
    Stage.bPhoto = false;
    Stage.Wild.Open = true;
    assert(!Stage.CanFastTravel());
    Stage.Wild.Open = false;
    Stage.OpenFastTravel();
    assert(Stage.bFreeze && !Stage.CanFastTravel());
    Stage.Press(EKeys::Escape);
    assert(!Stage.bFreeze && Stage.Rate == 3. && !Stage.TestClient.bDisableWorldRendering);

    Stage.OpenFastTravel();
    Stage.Press(EKeys::Right);
    Stage.Press(EKeys::Enter);
    assert(Stage.TestClient.bDisableWorldRendering && Stage.FastTravel.Running());
    FPlatformTime::TestSeconds += .03125;
    Stage.UpdateFastTravel();
    assert(Stage.Simulation.Present() == 150 && Stage.Simulation.Frame.Tick == 0);
    auto& Activation = FSlateApplication::Get().Changed;
    Activation.Send(false);
    FPlatformTime::TestSeconds += 5.;
    Activation.Send(true);
    Stage.UpdateFastTravel();
    assert(Stage.Simulation.Frame.Tick == 150 && Stage.StoryTick == 150 && Stage.Rate == 1.);
    assert(Stage.bFreeze && !Stage.TestClient.bDisableWorldRendering && !Activation.Send);
    assert(Stage.PlayerView.State().Lens.World == 77 && Stage.FastTravel.Report().ActiveSeconds == .03125);
    Stage.Press(EKeys::F5);
    assert(!Stage.FastTravel.Active() && Stage.Family == 1 && Stage.bFreeze);

    // A Just now card owns the clock even at its live endpoint, where
    // InPast alone cannot distinguish inspection from normal playback.
    FJustNow Clip;
    const auto Digest = Stage.Simulation.StateHash();
    assert(Clip.Open(Stage.Simulation));
    Stage.JustNow = true;
    assert(!Stage.CanFastTravel() && Clip.Start(Stage.Simulation));
    assert(Stage.Simulation.Frame.Tick == 54 && !Stage.CanFastTravel());
    assert(Clip.Advance(Stage.Simulation, 6.) && !Stage.Simulation.InPast());
    assert(!Stage.CanFastTravel() && Clip.Back(Stage.Simulation));
    Stage.JustNow = false;
    assert(Stage.CanFastTravel() && Stage.Simulation.StateHash() == Digest);
    std::puts("PASS fast-forward stop, Just now replay, live endpoint ownership and return");

    Stage.OpenFastTravel();
    Stage.Press(EKeys::Enter);
    Stage.Screen.Focus = false;
    Stage.UpdateFastTravel();
    assert(!Stage.FastTravel.Running() && !Stage.TestClient.bDisableWorldRendering);
    Stage.Screen.Focus = true;
    Stage.Press(EKeys::Enter);
    Stage.TestClient.bDisableWorldRendering = true;
    Stage.OpenFastTravel();
    Stage.Press(EKeys::Enter);
    Stage.EndFastTravel(nullptr, EEndPlayReason::Exit);
    assert(!Stage.FastTravel.Active() && Stage.TestClient.bDisableWorldRendering);
    assert(!Activation.Send && !FCoreDelegates::ApplicationWillEnterBackgroundDelegate.Send);
    std::puts("PASS stage gating, viewport ownership, transient focus loss, held lens, Family and teardown");
}
