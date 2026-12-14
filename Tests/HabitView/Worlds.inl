// Exercise the merged menu and modal gates, including the route back
// through Worlds. No filesystem, world creation or save action is allowed.
namespace HabitMenuTest
{
using LumeHabit::FView;
using LumeHabit::EPage;
using HabitPanelTest::FBounds;
enum : uint32 { LL_RULE_REFERENCE = 1, LL_RULE_WORKING_SHORE_V1 = 100,
    LL_RULE_WORKING_SHORE_V2 = 101, LL_RULE_BLUEPRINT = 110, LL_RULE_TASTE = 112 };

struct FSeaSave
{
    uint32 Rules = 3, Seed = 709;
    int Tick = 385, Focus = 7;
    bool bSocial = false, bWild = true, bAuto = false;
    FKey When;
};

struct FSeas : std::vector<FSeaSave>
{
    using std::vector<FSeaSave>::vector;
    int Num() const { return int(size()); }
    bool IsEmpty() const { return empty(); }
    bool IsValidIndex(int Index) const { return Index >= 0 && Index < Num(); }
};

struct FWildlife
{
    bool Open = false;
    static FKey RowKey(int Row) { return EKeys(int(EKeys::One) + Row); }
};

struct FClock
{
    struct
    {
        uint32 Rules = 3;
        int Tick = 385;
        bool bWild = true;
        FSeas Bodies;
    } Frame;
    FSeas Library() const { return FSeas(7); }
    int Present() const { return 416; }
    bool CanResume() const { return true; }
    bool InPast() const { return true; }
    bool HasSocialMemory() const { return false; }
    bool IsWorkingShore() const { return false; }
    FString Export() const { std::abort(); }
};

template<class T> auto MakeShared() { return std::make_unique<T>(); }

struct ALumeStage
{
    FClock Simulation;
    FWildlife Wild;
    FSeas Seas;
    FString WorldLabel = TEXT("Sea 709");
    FString SaveError;
    FKey ReplaceAction, Pressed, Route;
    int SeaIndex = 0, SeaRows = 5, LastKeep = -1;
    int Genesis = -1, Film = -1, AgeFilm = -1, ExitWindow = 0, DisplayGain = 1, Welcome = 0;
    bool bLibrary = false, bFreeze = false, bSavedPause = false, bHiddenUI = false, bHelp = false;
    bool bWorks = false, Guide = false, Revisit = false;
    struct : std::unique_ptr<FView>
    {
        using std::unique_ptr<FView>::operator=;
        void Reset() { reset(); }
    } Habit;
    struct { void Reset() {} } Hits;
    struct { bool WasInputKeyJustPressed(FKey) const { return false; } } Input;
    decltype(Input)* Observer = &Input;

    bool GuideOpen() const { return Guide; }
    // Leave this permissive so the real precedence of Zero is tested.
    bool CanOpenGuide() const { return !Guide && !ReplaceAction.IsValid(); }
    void OpenGuide() { Guide = true; }
    void GuideInput(FKey Button) { if (Button == EKeys::Escape) Guide = false; }
    void RevisitInput(FKey) { std::abort(); }
    void Photograph() { std::abort(); }
    void Sound() {}
    void AutoSave() {}
    void BindGuideSave(const FString&) { std::abort(); }
    void OpenMeals() { Route = EKeys::F; }
    void OpenTips() { Route = EKeys::K; }
    void OpenBlueprint() { Route = EKeys::U; }
    void OpenCrossing() { Route = EKeys::H; }
    void OpenFlow() { Route = EKeys::G; }
    void OpenReed(bool FromMenu) { assert(FromMenu); Route = EKeys::V; }
    bool LibraryInput(FKey Button);
    void Act(FKey Button)
    {
        const bool Fullscreen = false;
        const auto Key = [Button](FKey Code){ return Code == Button; };
#include "MenuInput.inl"
        Route = Button;
    }
};

#include "LibraryInput.inl"
    // No tested route should commit a world replacement.
    std::abort();
}

static void CheckTargets(ALumeStage* A, float W, float H)
{
    const auto& Sim = A->Simulation;
    const auto& F = Sim.Frame;
    const float K = std::min(W / 1440.f, H / 810.f);
    std::vector<FKey> Keys;
    std::vector<FBounds> Bounds;
    const auto Target = [&](float X, float Y, float Width, float Height, FKey Code)
    {
        if (Width >= 1280 || Code == EKeys::AnyKey) return false;
        const FBounds Area{X, Y, Width * K, Height * K};
        assert(X >= 0 && X + Area.Width <= W && Y >= 0 && Y + Area.Height <= H);
        for (const auto& Other : Bounds) assert(!Area.Intersects(Other));
        Bounds.push_back(Area);
        Keys.push_back(Code);
        return false;
    };
    const auto Button = [&](const FString&, float X, float Y, float Span, FKey Key, bool = false)
    {
        Target(X, Y, Span, 38, Key);
    };
    const auto Draw = [](auto...){};
    const auto Box = Draw, DrawRect = Draw, Fit = Draw, Label = Draw;
    const auto Alpha = [](int Ink, float){ return Ink; };
    const auto Clock = [](int){ return FString(TEXT("00:24")); };
    constexpr int Navy = 1, Panel = 2, Mint = 3, White = 4, Gold = 5, Gray = 6, Petrol = 7;
    const auto Render = [&]()
    {
#include "SeaLibrary.inl"
    };
    Render();
    for (FKey Key : {EKeys::Home, EKeys::Zero, EKeys::N, EKeys::R, EKeys::B, EKeys::W, EKeys::P,
        EKeys::E, EKeys::J, EKeys::V, EKeys::G, EKeys::H, EKeys::U, EKeys::K, EKeys::F, EKeys::A,
        EKeys::T, EKeys::D, EKeys::Up, EKeys::Down, EKeys::Enter})
        assert(std::count(Keys.begin(), Keys.end(), Key) == 1);
}

static void Exercise(bool Paused)
{
    ALumeStage Stage;
    Stage.bFreeze = Paused;
    Stage.Act(EKeys::A);
    assert(!Stage.Habit && Stage.Route == EKeys::A);
    Stage.Act(EKeys::Home);
    Stage.Act(EKeys::Up);
    assert(Stage.bLibrary && Stage.bFreeze && Stage.SeaIndex == 6);
    CheckTargets(&Stage, 1280, 720);
    CheckTargets(&Stage, 1920, 1080);
    CheckTargets(&Stage, 2560, 1080);
    Stage.Act(EKeys::N);
    Stage.Act(EKeys::A);
    Stage.Act(EKeys::Zero);
    assert(Stage.ReplaceAction == EKeys::N && !Stage.Habit && !Stage.Guide);
    Stage.Act(EKeys::Escape);
    Stage.Act(EKeys::Zero);
    Stage.Act(EKeys::A);
    assert(Stage.Guide && !Stage.Habit);
    Stage.Act(EKeys::Escape);
    Stage.Act(EKeys::A);
    Stage.Act(EKeys::Left);
    Stage.Act(EKeys::C);
    Stage.Act(EKeys::Zero);
    assert(!Stage.Guide && Stage.Habit && Stage.Habit->Current().Tick == 1870);
    assert(Stage.Habit->Page() == EPage::Cue);
    Stage.Act(EKeys::Escape);
    assert(!Stage.Habit && Stage.bLibrary && Stage.bFreeze && Stage.SeaIndex == 6);
    Stage.Act(EKeys::Zero);
    assert(Stage.Guide && !Stage.Habit);
    Stage.Act(EKeys::Escape);
    for (FKey Key : {EKeys::F, EKeys::K, EKeys::U, EKeys::H, EKeys::G, EKeys::V})
    {
        Stage.Act(Key);
        assert(!Stage.Habit && Stage.Route == Key);
    }
    Stage.Act(EKeys::Home);
    assert(!Stage.bLibrary && Stage.bFreeze == Paused && Stage.SeaIndex == 6);
}
}

static void CheckWorlds()
{
    HabitMenuTest::Exercise(false);
    HabitMenuTest::Exercise(true);
    std::puts("PASS Worlds routes, Guide isolation, save selection, replacement prompt and pause restoration");
}
