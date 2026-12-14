#include "Landfall.h"
#include "Camera/CameraComponent.h"

namespace
{
static_assert(FLumeFrame::Width == LumeWatch::Width && FLumeFrame::Depth == LumeWatch::Depth);

LumeWatch::FRun WatchRun(const FLumeClock& Clock)
{
    const FGuid Guid = Clock.Ledger.RunId();
    return {Guid.A, Guid.B, Guid.C, Guid.D};
}
}

LumeWatch::FSubject ALumeStage::WatchSubject(int32 Id) const
{
    const FLumeFrame& Frame = Simulation.Frame;
    const FLumeBody* Body = Frame.Get(Id);
    if (!Body)
        return {};
    const FVector& Point = Body->Position;
    return {{WatchRun(Simulation), Frame.Epoch, Body->Id, Body->Birth},
        {Point.X, Point.Y, Point.Z}, Body->Radius, Body->Ground};
}

void ALumeStage::BeginWatch(bool Opening)
{
    using namespace LumeWatch;
    const FLumeFrame& Frame = Simulation.Frame;
    const FSubject SubjectBody = WatchSubject(Frame.Focus);
    const bool FollowChoice = bFrameChoice && SubjectBody.Life.Id && !Opening && Shot == int32(EShot::Close);
    bFrameChoice = false;
    bOrbiting = false;
    bAutoCamera = false;
    const double Ocean = 1. - FMath::SmoothStep(160., 179., double(Frame.Time));
    const bool Empty = !SubjectBody.Life.Id;
    if (SubjectBody.Life.Id)
    {
        LumeWatch::FPoint Aim = SubjectBody.Aim();
        if (Opening && !Frame.bWild)
            Aim = {PreviousAim.X, PreviousAim.Y, PreviousAim.Z};
        CloseView = {Aim, Zoom * SubjectBody.Radius, Yaw, FMath::Max(Pitch, Ocean * 38.),
            57., 0., SubjectBody.Radius, EShot::Close};
    }
    else
    {
        LumeWatch::FPoint Centre;
        Centre.Z = Frame.Surface(Centre.X, Centre.Y) + 42.;
        CloseView = {Centre, 1200., 18., 68., 57., 0., 100., EShot::Close};
    }
    const FRun Run = WatchRun(Simulation);
    PlayerView.Begin(Run, CloseView, SubjectBody.Life);
    if (FollowChoice)
        PlayerView.Follow(SubjectBody);
    else if (Shot == int32(EShot::Horizon) && SubjectBody.Life.Id)
        PlayerView.Frame(Horizon(CloseView, Ocean));
    else if (Empty || Shot == int32(EShot::Aerial))
        PlayerView.Frame({});
    Shot = int32(PlayerView.Requested().Shot);
}

void ALumeStage::InspectLife(int32 Id)
{
    const auto SubjectBody = WatchSubject(Id);
    if (PlayerView.State().Run != WatchRun(Simulation))
        BeginWatch();
    PlayerView.Inspect(SubjectBody.Life);
    Simulation.Frame.Focus = SubjectBody.Life.Id;
    bFrameChoice = false;
    bOrbiting = false;
    DiscoveryLeft = 0.f;
    ExitWindow = 0.f;
}

void ALumeStage::WatchAction(FKey Key)
{
    using LumeWatch::EMode;
    const EMode Mode = WatchMode();
    const bool WasOrbiting = bOrbiting;
    bOrbiting = false;
    bFrameChoice = false;
    if (Key == EKeys::Five && Mode != EMode::Follow)
    {
        const auto Selected = WatchSubject(Simulation.Frame.Focus);
        if (!Selected.Life.Id || !PlayerView.Follow(Selected))
        {
            Note(TEXT("Select a living Lume first"));
            return;
        }
        bCut = true;
    }
    else if (Key == EKeys::Six && Mode != EMode::StayHere)
        PlayerView.StayHere();
    else if (Key == EKeys::Seven && Mode != EMode::Still)
        PlayerView.Still();
    else
    {
        PlayerView.Release();
        bOrbiting = Key == EKeys::C && !WasOrbiting;
    }
    Shot = int32(PlayerView.Requested().Shot);
}

void ALumeStage::WatchPreset(bool VisitShore)
{
    using namespace LumeWatch;
    if (PlayerView.State().Run != WatchRun(Simulation))
        BeginWatch();
    const FView Current = PlayerView.Requested();
    if (Current.Shot == EShot::Close)
        CloseView = Current;
    if (VisitShore && Current.Shot != EShot::Shore)
    {
        const auto& LandingMark = Simulation.Record().marks[LL_LANDFALL];
        if (!LandingMark.tick)
        {
            Note(TEXT("The shore is still unnamed"));
            return;
        }
        VisitReach();
        const double X = LandingMark.x * 10.;
        const double Y = LandingMark.y * 10.;
        PlayerView.Frame(Shore({X, Y, Simulation.Frame.Surface(X, Y)}, Current.Radius));
    }
    else if (Current.Shot == EShot::Close)
    {
        const double Ocean = 1. - FMath::SmoothStep(160., 179., double(Simulation.Frame.Time));
        PlayerView.Frame(Horizon(Current, Ocean));
    }
    else if (Current.Shot == EShot::Horizon)
        PlayerView.Frame({});
    else
        PlayerView.Frame(CloseView);
    Shot = int32(PlayerView.Requested().Shot);
    bOrbiting = false;
    bFrameChoice = false;
    bCut = true;
}

void ALumeStage::MoveWatch(const LumeWatch::FControls& Controls, double Seconds)
{
    const auto Motion = Controls.Motion(PlayerView.State().View, Seconds);
    const auto Surface = [this](double X, double Y) { return Simulation.Frame.Surface(X, Y); };
    if (!PlayerView.Move(Motion, Surface))
        return;
    Shot = int32(PlayerView.Requested().Shot);
    Idle = 0.f;
    bOrbiting = false;
    bFrameChoice = false;
    bCut = false;
}

void ALumeStage::PlayerCamera(float DeltaSeconds, double Ocean)
{
    using namespace LumeWatch;
    if (bFrameChoice || PlayerView.State().Run != WatchRun(Simulation))
        BeginWatch();
    // Explicit films and studies borrow the component. The live camera
    // stays intact, including a terrain-adjusted lens and its exact optics.
    const auto& State = PlayerView.State();
    if (!Wild.Open && !Simulation.Review && !bLibrary && DeltaSeconds > 0.f)
    {
        if (State.Mode == EMode::Follow && !State.Material.Id)
            PlayerView.Track(WatchSubject(State.Selected.Id));
        else if (bOrbiting && !bFreeze)
        {
            FView OrbitView = State.View;
            OrbitView.Heading += 8. * DeltaSeconds;
            PlayerView.Frame(OrbitView);
        }
        PlayerView.Expose(float(-.72 + .61 * (1. - Simulation.Frame.Daylight) * (1. - Ocean)));
    }
    if (PlayerView.NeedsPlacement())
    {
        const FView View = PlayerView.Requested();
        Shot = int32(View.Shot);
        PlaceCamera(View, Ocean, 0., true);
    }
    else if (State.HasLens)
    {
        const auto& Held = State.Lens;
        if (!Held.World.Equals(Lens->GetComponentTransform(), 0.))
            Lens->SetWorldTransform(Held.World);
        Lens->SetFieldOfView(Held.Fov);
        auto& Post = Lens->PostProcessSettings;
        Post.DepthOfFieldFocalDistance = Held.FocalDistance;
        Post.DepthOfFieldFstop = Held.Aperture;
        Post.AutoExposureBias = Held.ExposureBias;
    }
    FinishCamera();
}

void ALumeStage::FinishWeave()
{
    EndWeave();
    // EndWeave chooses a guest for the authored introduction. A replay
    // from the current sea has its own exact return point instead.
    bFrameChoice = false;
    if (bReplayWeave)
    {
        Simulation.Frame.Focus = BeforeWeave;
        Shot = int32(PlayerView.State().View.Shot);
    }
    else
        BeginWatch();
}
