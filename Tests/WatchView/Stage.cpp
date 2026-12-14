// The same adapter as the game. Replace the UE data types and lens placement
// with a read-only frame and an opaque transform identifying each placement.
#include "WatchControls.h"
#include <cassert>
#include <cstdio>

using int32 = int;
using FVector = LumeWatch::FPoint;
#define TEXT(Value) Value
enum class EKeys { Five, Six, Seven, C, Escape };
using FKey = EKeys;
namespace FMath
{
    double Max(double A, double B) { return std::max(A, B); }
    double SmoothStep(double A, double B, double X)
    {
        const double T = std::clamp((X - A) / (B - A), 0., 1.);
        return T * T * (3. - 2. * T);
    }
}

struct FGuid
{
    unsigned A = 0, B = 1, C = 2, D = 3;
};
struct FLumeBody
{
    int Id, Birth;
    FVector Position;
    double Radius, Ground;
};
struct FLumeFrame
{
    static constexpr double Width = 18000., Depth = 11700.;
    int Focus = 7, Epoch = 1;
    bool bWild = true;
    float Time = 17.325f, Daylight = .5f;
    FLumeBody Bodies[2] = {{7, -15, {3500., 1200., 0.}, 80., 0.}, {8, 5, {4500., 1750., 0.}, 120., 0.}};
    const FLumeBody* Get(int Id) const
    {
        for (const auto& Body : Bodies)
            if (Id > 0 && Body.Id == Id)
                return &Body;
        return nullptr;
    }
    double Surface(double, double) const { return 0.; }
};
constexpr int LL_LANDFALL = 0;
struct FLumeClock
{
    FLumeFrame Frame;
    struct FLedger
    {
        FGuid Run;
        FGuid RunId() const { return Run; }
    } Ledger;
    struct FRecord
    {
        struct FMark { int tick = 3500, x = 300, y = 455; } marks[1];
    } History;
    const FRecord& Record() const { return History; }
    bool Review = false;
};
struct FTransform
{
    int Placement = 0;
    bool Equals(FTransform Other, double) const { return Placement == Other.Placement; }
};
struct FCamera
{
    FTransform Transform;
    float Fov = 0.f;
    struct FPost
    {
        float DepthOfFieldFocalDistance = 0.f, DepthOfFieldFstop = 0.f, AutoExposureBias = 0.f;
    } PostProcessSettings;
    FTransform GetComponentTransform() const { return Transform; }
    void SetWorldTransform(FTransform World) { Transform = World; }
    void SetFieldOfView(float Value) { Fov = Value; }
};
struct ALumeStage
{
    FLumeClock Simulation;
    LumeWatch::TCamera<FTransform> PlayerView;
    LumeWatch::FView CloseView;
    FCamera Component;
    FCamera* Lens = &Component;
    struct FAtlas { bool Open = false; } Wild;
    FVector PreviousAim;
    bool bFrameChoice = false, bAutoCamera = false, bOrbiting = false, bCut = false;
    bool bLibrary = false, bFreeze = false, bReplayWeave = false;
    int BeforeWeave = 0, Shot = 0, Placements = 0;
    double Yaw = 18., Pitch = 68., Zoom = 12.;
    float DiscoveryLeft = 0.f, ExitWindow = 0.f, Idle = 0.f;
    void Note(const char*) {}
    void FinishCamera() {}
    void EndWeave() { bFrameChoice = true; }
    void VisitReach() { Shot = 3; }
    void PlaceCamera(const LumeWatch::FView& View, double, double, bool Player)
    {
        assert(Player);
        Lens->Transform.Placement = ++Placements;
        Lens->SetFieldOfView(float(View.Fov));
        assert(PlayerView.Placed({Lens->Transform, Lens->Fov, 900.f, 3.f, -.72f}, View.Distance, View.Altitude));
    }
    LumeWatch::EMode WatchMode() const { return PlayerView.State().Mode; }
    LumeWatch::FSubject WatchSubject(int Id) const;
    void BeginWatch(bool Opening = false);
    void InspectLife(int Id);
    void WatchAction(FKey Key);
    void WatchPreset(bool VisitShore);
    void MoveWatch(const LumeWatch::FControls& Controls, double Seconds);
    void PlayerCamera(float DeltaSeconds, double Ocean);
    void FinishWeave();
};

#include "Adapter.inl"

int main()
{
    using LumeWatch::EMode;
    ALumeStage Stage;
    auto& Frame = Stage.Simulation.Frame;
    const auto Draw = [&] { Stage.PlayerCamera(.016f, 1.); };
    Stage.BeginWatch(true);
    Draw();
    Frame.Bodies[0].Position.X += 17.;
    Stage.InspectLife(8);
    Draw();
    assert(Stage.Placements == 1 && Stage.WatchMode() == EMode::FreeRoam && Frame.Focus == 8);
    Stage.WatchAction(EKeys::Five);
    Draw();
    assert(Stage.WatchMode() == EMode::Follow && Stage.PlayerView.State().View.Aim.X == 4500.);
    Frame.Bodies[1].Position.X += 300.;
    Stage.MoveWatch({1.}, .125);
    Draw();
    assert(Stage.WatchMode() == EMode::FreeRoam && Stage.PlayerView.State().View.Aim.X < 4600.);
    Stage.WatchAction(EKeys::Six);
    Stage.InspectLife(7);
    Draw();
    assert(Stage.Placements == 3 && Stage.WatchMode() == EMode::StayHere);
    Stage.WatchAction(EKeys::Seven);
    Stage.Wild.Open = true;
    Stage.Lens->Transform.Placement = -1;
    Stage.Lens->Fov = 24.f;
    Draw();
    assert(Stage.WatchMode() == EMode::Still && Stage.Lens->Transform.Placement == 3 && Stage.Lens->Fov == 57.f);
    Stage.Wild.Open = false;
    Stage.WatchPreset(true);
    Draw();
    assert(Stage.Shot == 3 && Stage.PlayerView.State().View.Aim.Y == 4550.);
    Stage.WatchPreset(false);
    Draw();
    assert(Stage.Shot == 0 && Stage.PlayerView.State().View.Aim.Y != 4550.);
    Stage.WatchAction(EKeys::Five);
    Draw();
    Frame.Bodies[0].Id = 0;
    Draw();
    assert(Stage.PlayerView.State().Lost && Stage.WatchMode() == EMode::FreeRoam && Stage.Placements == 6);
    Stage.WatchAction(EKeys::Seven);
    ++Stage.Simulation.Ledger.Run.D;
    Frame.Focus = 0;
    Frame.Bodies[1].Id = 0;
    Draw();
    assert(Stage.WatchMode() == EMode::FreeRoam && Stage.Shot == 2);
    Stage.WatchPreset(false);
    Draw();
    assert(Stage.Shot == 0);
    std::puts("PASS production stage adapter, selection, interruption, borrowed lens, shore, loss and empty reload");
}
