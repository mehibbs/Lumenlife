#include "../ShoreReplay/Standalone.h"
#include "LumeClock.cpp"
#include "LifeLedger.cpp"
#include "LessonMemory.cpp"
#include "SiteMemory.cpp"
#include "JustNow.h"
#include "FrondFollow.h"

using FTransform = std::array<double, 7>;
#include "FrondSession.h"
template<class T> TSharedPtr<T> MakeShared() { return std::make_shared<T>(); }
struct FDistrictSession
{
    static const TArray<uint8>& Active(const FLumeClock& Clock) { return Clock.Active; }
};

// Only the player input, sound and lens component are stand-ins here.
struct FKey
{
    int Value;
    FKey(int Code = 0) : Value(Code) {}
    bool IsValid() const { return Value != 0; }
    bool operator==(FKey Other) const { return Value == Other.Value; }
};
namespace EKeys
{
enum { Nine = 9, Escape, Enter, Up, Down, MouseScrollUp, MouseScrollDown, Tab, PageUp, PageDown, Left, Right };
}
struct FWildlife { static FKey RowKey(int Row) { return Row + 1; } };
struct FObserver
{
    bool WasInputKeyJustPressed(FKey) const { return false; }
    void GetViewportSize(int& Width, int& Height) const
    {
        Width = 1280;
        Height = 720;
    }
};
FString LumeName(int, uint32) { return "Lume"; }
struct ALumeStage
{
    FLumeClock Simulation;
    LumeWatch::TCamera<FTransform> PlayerView;
    LumeWatch::FView CloseView;
    TSharedPtr<FFrondPicker> FrondPicker;
    TSharedPtr<FFrondReturn> BeforeFrond;
    TArray<FKey> Hits;
    FObserver Controller;
    FObserver* Observer = &Controller;
    bool bPanel = true, bWorks = false, bJournal = false, bFamily = false, bFrameChoice = false;
    bool bOrbiting = false, bFreeze = true, bHiddenUI = false, bRefreshSea = false, bCut = false;
    int LiveFocus = 0, Shot = 0;
    double Rate = .25;
    float Idle = 0.f, DiscoveryLeft = 0.f, DisplayGain = 1.f;
    void Note(const char*) {}
    void Sound() {}
    void InspectLife(int Id) { Simulation.Frame.Focus = Id; }
    bool FrondSelected() const { return PlayerView.State().Material.Id > 0; }
    LumeWatch::FSubject WatchSubject(int Id) const
    {
        const auto* Body = Simulation.Frame.Get(Id);
        if (!Body)
            return {};
        return {{FrondRun(), Simulation.Frame.Epoch, Id, Body->Birth}, {}, Body->Radius, Body->Ground};
    }
    LumeWatch::FRun FrondRun() const;
    const FLumeFrond* SelectedFrond() const;
    FString FrondStatus(const FLumeFrond&) const;
    void SelectFrond(LumeWatch::FMaterial);
    void ReturnFromFrond();
    void FollowFrond();
    void UpdateFrond();
    void BrowseFronds();
    void ShowFrondPicker(const TSharedPtr<FFrondPicker>&);
    void FrondInput(FKey);
};
#include "FrondStage.inl"

namespace
{
void HitTests()
{
    auto Project = [](float U) { return LumeFrond::FPixel{U * 200., 30. * U, true}; };
    const auto Hit = LumeFrond::NearestRib(150., 22.5, Project);
    assert(Hit.Pixels == 0. && Hit.Along == .75f);
    assert(LumeFrond::NearestRib(250., 30., Project).Pixels == 50.);
    auto Gap = [](float U) { return LumeFrond::FPixel{U * 200., 0., U < .3f || U > .7f}; };
    assert(LumeFrond::NearestRib(100., 0., Gap).Pixels > 40.);
    std::puts("PASS projected segment, exposed tip, clamped end and gap behind camera");
}

void Crossing()
{
    using LumeWatch::EMode;
    ALumeStage Stage;
    auto& Clock = Stage.Simulation;
    auto& View = Stage.PlayerView;
    auto& Frame = Clock.Frame;
    constexpr int Finn = 105;
    constexpr int Reed = 118;
    assert(Clock.Reset(71003, true));
    Clock.Seek(12584.25);
    Clock.Render();
    Frame.Focus = Finn;
    assert(Frame.Get(Finn) && Frame.Get(Finn)->Holding == Reed);
    assert(Clock.StateHash() == 3372576946u && Clock.TideHash() == 3923410349u);
    const auto Before = FDistrictSession::Active(Clock);
    View.Begin(Stage.FrondRun(), {}, Stage.WatchSubject(Finn).Life);
    const FTransform Lens{1., 2., 3., .1, .2, .3, .4};
    assert(View.Placed({Lens, 57.f, 905.f, 3.f, -.72f}, 905., 40.));
    Stage.BrowseFronds();
    assert(Stage.FrondPicker && Stage.FrondPicker->Choices.Items.front().Material.Id == Reed);
    Stage.FrondInput(EKeys::Right);
    Stage.FrondInput(EKeys::Right);
    assert(!Stage.FrondPicker->Choices.Items.empty());
    Stage.FrondInput(EKeys::Enter);
    assert(Stage.SelectedFrond() && LumeFrond::Loose(*Stage.SelectedFrond()));
    assert(Frame.Focus == 0 && View.State().Mode == EMode::FreeRoam && !View.NeedsPlacement());
    Stage.FollowFrond();
    assert(View.State().Mode == EMode::Follow);
    Stage.ReturnFromFrond();
    assert(Frame.Focus == Finn && Stage.bFreeze && Stage.bPanel && Stage.Rate == .25);
    assert(!Stage.FrondSelected() && View.State().Lens.World == Lens && Clock.Cursor() == 12584.25);
    Stage.BrowseFronds();
    Stage.FrondInput(FWildlife::RowKey(0));
    const auto Key = View.State().Material;
    assert(Key.Id == Reed && Key.Born == 4058 && Stage.SelectedFrond()->Owner == Finn);
    Stage.FollowFrond();
    const auto Pre = View.Requested();
    assert(View.Placed({Lens, 57.f}, Pre.Distance, Pre.Altitude));
    Clock.Seek(9410.);
    Clock.Render();
    Stage.UpdateFrond();
    const auto Pickup = View.Requested().Aim;
    assert(Stage.SelectedFrond() && Stage.SelectedFrond()->Owner == Finn);
    assert(Pickup.X != Pre.Aim.X || Pickup.Y != Pre.Aim.Y);
    assert(Pickup.X == Stage.SelectedFrond()->Position.X && Pickup.Y == Stage.SelectedFrond()->Position.Y);
    Clock.Seek(12584.25);
    Clock.Render();
    Stage.UpdateFrond();
    assert(View.Requested().Aim.X == Pre.Aim.X && View.Requested().Aim.Y == Pre.Aim.Y);
    assert(View.Placed({Lens, 57.f}, Pre.Distance, Pre.Altitude));
    assert(Before == FDistrictSession::Active(Clock));
    std::printf("PASS 71003 held #%d at %d, world %u tide %u, loose selection and exact return\n",
        Key.Id, Frame.Tick, Clock.StateHash(), Clock.TideHash());
    Clock.Seek(12585.);
    Clock.Render();
    const auto After = FDistrictSession::Active(Clock);
    Stage.UpdateFrond();
    const auto* Joined = Stage.SelectedFrond();
    assert(Joined && !Joined->Owner && !Frame.Get(Finn) && !LumeFrond::Loose(*Joined));
    assert(Clock.StateHash() == 884318756u && Clock.TideHash() == 1857522478u);
    assert(std::find(std::begin(Joined->Links), std::end(Joined->Links), 115) != std::end(Joined->Links));
    assert(View.State().Mode == EMode::Follow && View.State().Material.Same(Key));
    const auto Post = View.Requested();
    assert(Post.Aim.X == Pre.Aim.X && Post.Aim.Y == Pre.Aim.Y && Post.Distance == Pre.Distance);
    assert(View.Placed({Lens, 57.f}, Post.Distance, Post.Altitude));
    const auto Saved = View.Capture();
    const auto Place = View.Place(Frame.Epoch);
    View.StayHere();
    Stage.UpdateFrond();
    assert(View.State().Mode == EMode::StayHere && !View.NeedsPlacement());
    assert(Place.Run == Key.Run && Place.Era == 1 && Place.Centre.X == Post.Aim.X);
    assert(View.Restore(Saved));
    FJustNow Clip;
    assert(Clip.Open(Clock) && Clip.Start(Clock));
    assert(Clip.PauseAt(Clock, 12584.) && Stage.SelectedFrond()->Owner == Finn);
    assert(Clip.Back(Clock) && View.Restore(Saved) && !Stage.SelectedFrond()->Owner);
    assert(View.State().Mode == EMode::Follow && Clock.Cursor() == 12585.);
    assert(After == FDistrictSession::Active(Clock));
    std::printf("PASS 71003 join #118 to #115 at %d, world %u tide %u, Just now and exact return\n",
        Frame.Tick, Clock.StateHash(), Clock.TideHash());

    auto Picker = MakeShared<FFrondPicker>();
    Picker->Choices.Overlap = true;
    Picker->Choices.Items = {{1, {}, 3.}, {0, Key, 1.}};
    Picker->Choices.Order();
    Stage.ShowFrondPicker(Picker);
    Stage.FrondInput(EKeys::Down);
    Stage.FrondInput(EKeys::Escape);
    assert(View.State().Material.Same(Key) && View.State().Mode == EMode::Follow);
    assert(View.Move({15., -11.}, [](double, double){ return 0.; }));
    Stage.UpdateFrond();
    assert(View.State().Mode == EMode::FreeRoam && View.Requested().Aim.X == Post.Aim.X + 15.);
    Stage.ReturnFromFrond();
    assert(!Frame.Focus && !Stage.FrondSelected() && Clock.Cursor() == 12585. && View.State().Lens.World == Lens);
    assert(View.Restore(Saved));
    auto Reused = Key;
    ++Reused.Born;
    assert(!LumeFrond::Find(Frame, Stage.FrondRun(), Reused));
    View.TrackFrond({Reused, {}, 100.});
    assert(View.State().Lost && !View.NeedsPlacement());
    assert(View.Restore(Saved));
    Clock.Seek(13881.);
    Clock.Render();
    Stage.UpdateFrond();
    // Ivy receives shade here. She does not hold the piece.
    assert(Frame.Get(148) && Stage.SelectedFrond() && Stage.SelectedFrond()->Owner == 0);
    assert(Stage.SelectedFrond()->Revision == 2 && View.State().Material.Same(Key));
    assert(Clock.StateHash() == 3229501191u && Clock.TideHash() == 1010037237u);
    assert(View.State().Mode == EMode::Follow && !Frame.Focus);
    assert(!LumeFrond::Find(Frame, {}, Key));
    std::puts("PASS overlap cancel, manual takeover, live return, slot replacement and unheld #118 at 13881");
}
}

int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    HitTests();
    Crossing();
}
