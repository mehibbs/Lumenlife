#include "../ShoreReplay/Standalone.h"
#include "LumeClock.cpp"
#include "LifeLedger.cpp"
#include "LessonMemory.cpp"
#include "SiteMemory.cpp"
#include "JustNow.h"
#include "WatchView.h"

// Same private test access as the other clock fixtures. Check the actual
// working context, including random state, even during an early dismissal.
struct FDistrictSession
{
    static const TArray<uint8>& Active(const FLumeClock& Clock) { return Clock.Active; }
    static const TArray<uint8>& Source(const FLumeClock& Clock) { return Clock.Source(); }
    static const LLHistory& History(const FLumeClock& Clock) { return *Clock.LiveNotes; }
};

// Stand in only for the component transform, keyboard and Slate focus.
using FTransform = std::array<double, 7>;
class SWidget {};
enum class EFocusCause { Navigation };
enum class EKeys { Invalid, Left, Right, LeftShift, RightShift, Enter, Escape, Tab, H, BackSpace, R, J, SpaceBar, PageUp, End };
struct FKey
{
    EKeys Code;
    FKey(EKeys Value = EKeys::Invalid) : Code(Value) {}
    bool IsValid() const { return Code != EKeys::Invalid; }
    bool operator==(FKey Other) const { return Code == Other.Code; }
};
struct FSlateApplication
{
    static FSlateApplication& Get()
    {
        static FSlateApplication Slate;
        return Slate;
    }
    TSharedPtr<SWidget> Widget;
    auto GetKeyboardFocusedWidget() const { return Widget; }
    void SetKeyboardFocus(TSharedPtr<SWidget> Other, EFocusCause) { Widget = Other; }
};
struct FScreenshotRequest
{
    static bool IsScreenshotRequested() { return false; }
};
template<class T> TSharedPtr<T> MakeShared() { return std::make_shared<T>(); }
template<class T> struct TWeakPtr
{
    std::weak_ptr<T> Stored;
    void operator=(TSharedPtr<T> Value) { Stored = Value; }
    auto Pin() const { return Stored.lock(); }
};
template<int> struct TInlineAllocator {};
template<class T, class> using TActions = TArray<T>;
#define TArray TActions
#include "JustNowSession.h"
#undef TArray

struct FInput
{
    FKey Pressed;
    bool Shift = false;
    bool WasInputKeyJustPressed(FKey Key) const { return Key == Pressed; }
    bool IsInputKeyDown(FKey Key) const { return Shift && Key == EKeys::LeftShift; }
};
struct ALumeStage
{
    FLumeClock Simulation;
    LumeWatch::TCamera<FTransform> PlayerView;
    TSharedPtr<FJustNowSession> JustNow;
    FInput Input;
    FInput* Observer = &Input;
    bool bFreeze = false, bHiddenUI = false, bOrbiting = false, bRefreshSea = false, bCut = false, bPhoto = false;
    double Rate = 3.;
    float DisplayGain = .625f;
    TArray<FKey> Hits;
    void Note(const char*) {}
    void Sound() {}
    void FinishCamera() {}
    void ClearContacts(int Tick) const { assert(Tick == Simulation.Frame.Tick); }
    void OpenJustNow();
    bool LeaveJustNow();
    void SeekForViewer(double Target, bool Live)
    {
        assert(!JustNow && bFreeze != Live);
        Simulation.Seek(Target);
        Simulation.Render();
    }
    void JustNowInput(FKey Button);
    void UpdateJustNow(float DeltaSeconds);
    void Press(FKey Key)
    {
        Input.Pressed = Key;
        JustNowInput({});
        Input.Pressed = {};
    }
};
#include "JustNowStage.inl"

namespace
{
void RenderAt(FLumeClock& Clock, double Cursor)
{
    Clock.Seek(Cursor);
    Clock.Render();
    Clock.Frame.Focus = Clock.Frame.Bodies.IsEmpty() ? 0 : Clock.Frame.Bodies[0].Id;
}

void Exercise(FLumeClock& Clock, double Cursor, bool Cancel)
{
    RenderAt(Clock, Cursor);
    const auto Live = FDistrictSession::Active(Clock);
    const auto Before = FDistrictSession::Source(Clock);
    const auto History = MakeUnique<LLHistory>(FDistrictSession::History(Clock));
    const auto Shown = MakeUnique<LLHistory>(Clock.Record());
    const int Focus = Clock.Frame.Focus;
    const int Count = Clock.Ledger.Num();
    const bool Past = Clock.InPast();
    FJustNow Clip;
    assert(Clip.Open(Clock));
    assert(Clip.First == std::max(Clock.Oldest(), Clock.Frame.Tick - 96));
    assert(Clip.Last == Clock.Frame.Tick && Clip.Origin == Cursor && Clip.FromPast == Past);
    assert(Clip.Start(Clock) == (Clip.First < Clip.Last));
    if (Clip.Replay)
    {
        assert(Clock.Frame.Tick == Clip.First && Clock.Cursor() == Clip.First);
        assert(Clip.Advance(Clock, .015625));
        assert(Clock.Cursor() == Clip.First + .25);
        assert(FDistrictSession::Active(Clock) == Live && Clock.Ledger.Num() == Count);
        if (!Cancel)
        {
            assert(Clip.Advance(Clock, 300.) && !Clip.Playing && Clock.Cursor() == Clip.Last);
            assert(Clip.PauseAt(Clock, Clip.Last + 200.) && Clock.Cursor() == Clip.Last);
            assert(Clip.PauseAt(Clock, Clip.First - 200.) && Clock.Cursor() == Clip.First);
            assert(Clip.Start(Clock) && Clip.Advance(Clock, 6.) && Clock.Cursor() == Clip.Last);
        }
    }
    assert(Clip.Back(Clock));
    assert(Clock.Cursor() == Cursor && Clock.InPast() == Past && Clock.Frame.Focus == Focus);
    assert(FDistrictSession::Active(Clock) == Live && FDistrictSession::Source(Clock) == Before);
    assert(!std::memcmp(History.Get(), &FDistrictSession::History(Clock), sizeof(LLHistory)));
    assert(!std::memcmp(Shown.Get(), &Clock.Record(), sizeof(LLHistory)));
}

void Routes()
{
    ALumeStage Stage;
    auto& Clock = Stage.Simulation;
    assert(Clock.Reset(709, true));
    RenderAt(Clock, 9600.25);
    const auto& Body = Clock.Frame.Bodies[0];
    const int Selected = Body.Id;
    const auto Run = Clock.Ledger.RunId();
    const LumeWatch::FRun Key{Run.A, Run.B, Run.C, Run.D};
    Stage.PlayerView.Begin(Key, {}, {Key, Clock.Frame.Epoch, Selected, Body.Birth});
    const FTransform Pose{.1, .2, .3, .4, .5, .6, .7};
    assert(Stage.PlayerView.Placed({Pose, 57.f, 810.f, 4.f, -.323f}, 810., 65.));
    Stage.PlayerView.Still();
    Stage.bHiddenUI = true;
    const auto Widget = MakeShared<SWidget>();
    FSlateApplication::Get().Widget = Widget;
    Stage.OpenJustNow();
    assert(Stage.JustNow && Stage.bFreeze && !Stage.bHiddenUI);
    Stage.Press(EKeys::Right);
    assert(Clock.Frame.Focus != Selected && Stage.JustNow->Clip.Selected == Clock.Frame.Focus);
    Stage.Press(EKeys::Enter);
    assert(Stage.JustNow->Clip.Playing && Clock.Cursor() == 9504.);
    Stage.UpdateJustNow(.25f);
    assert(Clock.Cursor() == 9504.);
    Stage.UpdateJustNow(.25f);
    assert(Clock.Cursor() == 9508.);
    Stage.bPhoto = true;
    Stage.UpdateJustNow(.25f);
    assert(Clock.Cursor() == 9508.);
    Stage.bPhoto = false;
    Stage.Press(EKeys::SpaceBar);
    Stage.Press(EKeys::Left);
    assert(!Stage.JustNow->Clip.Playing && Clock.Cursor() == 9507.);
    Stage.Press(EKeys::H);
    assert(Stage.bHiddenUI);
    Stage.Press(EKeys::Escape);
    assert(!Stage.JustNow->Clip.Replay && !Stage.bHiddenUI && Clock.Cursor() == 9600.25);
    Stage.Input.Shift = true;
    Stage.Press(EKeys::Tab);
    Stage.Input.Shift = false;
    FSlateApplication::Get().Widget = MakeShared<SWidget>();
    Stage.Press(EKeys::Enter);
    assert(!Stage.JustNow && !Stage.bFreeze && Stage.bHiddenUI && Stage.Rate == 3.);
    assert(Stage.DisplayGain == .625f && Clock.Frame.Focus == Selected && Clock.Cursor() == 9600.25);
    assert(FSlateApplication::Get().Widget == Widget && Stage.bRefreshSea);
    assert(Stage.PlayerView.State().Lens.World == Pose && Stage.PlayerView.State().Mode == LumeWatch::EMode::Still);

    RenderAt(Clock, 9440.375);
    Stage.bFreeze = true;
    Stage.Rate = .25;
    Stage.OpenJustNow();
    Stage.JustNowInput(EKeys::J);
    Stage.UpdateJustNow(.1f);
    Stage.UpdateJustNow(.1f);
    Stage.JustNowInput(EKeys::BackSpace);
    assert(!Stage.JustNow && Stage.bFreeze && Stage.Rate == .25 && Stage.bHiddenUI);
    assert(Clock.Cursor() == 9440.375 && Clock.Present() == 9600 && Clock.InPast());
    Stage.OpenJustNow();
    Stage.Press(EKeys::PageUp);
    assert(!Stage.JustNow && Stage.bFreeze && Clock.Cursor() == 9280.375 && Clock.InPast());
    Stage.OpenJustNow();
    Stage.Press(EKeys::End);
    assert(!Stage.JustNow && !Stage.bFreeze && Clock.Cursor() == 9600. && !Clock.InPast());
    std::puts("PASS actual keyboard and virtual-button handlers, photo hold, moved selection, focus and paused replay return");
}
}

int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    Routes();
    for (uint32 Rule : {LL_RULE_SHORE, LL_RULE_WILD, LL_RULE_SOCIAL, LL_RULE_WORKING_SHORE_V1,
                        LL_RULE_WORKING_SHORE_V2, LL_RULE_BLUEPRINT, LL_RULE_TASTE})
    {
        FLumeClock Clock;
        assert(Clock.ResetRules(709, Rule));
        Exercise(Clock, 0., false);
        Exercise(Clock, 33.375, true);
        Exercise(Clock, 277.2, false);
        Exercise(Clock, 161.75, true);
        std::printf("PASS rule %u, zero and short history, completed and interrupted fractional return\n", Rule);
    }
    FLumeClock Clock;
    assert(Clock.Reset(709, true));
    Exercise(Clock, 9600.125, false);
    Exercise(Clock, 4800.25, false);
    Exercise(Clock, 4808.75, true);
    RenderAt(Clock, 9600.125);
    FJustNow Clip;
    assert(Clip.Open(Clock));
    Clip.Select(Clock, 0);
    assert(!Clip.Marker.Kind);
    Clip.Select(Clock, 111);
    assert(!Clip.Marker.Kind && Clip.Start(Clock));
    assert(Clip.Advance(Clock, 6.) && Clip.Back(Clock));
    // Sea 709's recorded birth is outside the six seconds at 9600.
    // Stop on the actual event, then rewind before the newborn exists.
    RenderAt(Clock, 9465.125);
    assert(Clip.Open(Clock));
    Clip.Select(Clock, 121);
    assert(Clip.Marker.Kind == LL_BUD && Clip.Marker.Tick == 9465);
    assert(Clip.Marker.A == 121 && Clip.Marker.B == 111);
    assert(Clip.Start(Clock));
    assert(!Clock.Frame.Focus && !Clock.Frame.Get(121));
    assert(Clip.Advance(Clock, 6.) && Clock.Frame.Focus == 121);
    assert(Clip.Back(Clock) && Clock.Cursor() == 9465.125);
    assert(Clock.Reset(709, true));
    RenderAt(Clock, 9600.125);
    RenderAt(Clock, 9465.125);
    assert(!Clip.Advance(Clock, .25) && !Clip.Back(Clock) && Clock.Cursor() == 9465.125);
    std::puts("PASS rolling limit, selected marker, quiet selection and rejection after same-seed replacement");
}
