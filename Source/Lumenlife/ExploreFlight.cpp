#include "ExploreFlight.h"
#include "Landfall.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerInput.h"
#include "KeyState.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
bool HeldAtPress(const FKeyState* Modifier, uint32 Press)
{
    if (!Modifier)
        return false;

    // Unreal numbers all transitions in a frame in arrival order. The
    // first transition after S tells us the state just before it changed.
    const auto Later = [Press](uint32 Event) { return Event > Press; };
    const uint32* Down = Modifier->EventCounts[IE_Pressed].FindByPredicate(Later);
    const uint32* Up = Modifier->EventCounts[IE_Released].FindByPredicate(Later);
    if (Down || Up)
        return Up && (!Down || *Up < *Down);
    return Modifier->bDown;
}
}

// Deactivation and reactivation can both happen between game ticks.
void ALumeStage::ExploreActivationChanged(bool Active)
{
    if (!Active)
    {
        bStartFlight = false;
        MouseLook(false);
    }
}

void ALumeStage::MouseLook(bool Enable)
{
    if (bMouseLook == Enable)
        return;
    bMouseLook = Enable;
    Idle = 0.f;
    Observer->bShowMouseCursor = !Enable;
    if (Enable)
    {
        StopDirector();
        bOrbiting = false;
        PlayerView.Release();
        FInputModeGameOnly Mode;
        Mode.SetConsumeCaptureMouseDown(false);
        Observer->SetInputMode(Mode);
    }
    else
    {
        FInputModeGameAndUI Mode;
        Mode.SetLockMouseToViewportBehavior(EMouseLockMode::LockOnCapture);
        Mode.SetHideCursorDuringCapture(false);
        Observer->SetInputMode(Mode);
    }
}

// Route focus changes before the HUD hit test or any modal input handler.
bool ALumeStage::FlightInput()
{
    const auto Pressed = [this](FKey Key) { return Observer->WasInputKeyJustPressed(Key); };
    const bool Ctrl = Observer->IsInputKeyDown(EKeys::LeftControl) || Observer->IsInputKeyDown(EKeys::RightControl);
    // Releasing Ctrl first must not turn a save into backward movement.
    const UPlayerInput* Keys = Observer->PlayerInput;
    const FKeyState* Back = Keys ? Keys->GetKeyState(EKeys::S) : nullptr;
    if (Back && !Back->EventCounts[IE_Pressed].IsEmpty())
    {
        const uint32 Press = Back->EventCounts[IE_Pressed].Last();
        bSaveChord = HeldAtPress(Keys->GetKeyState(EKeys::LeftControl), Press)
            || HeldAtPress(Keys->GetKeyState(EKeys::RightControl), Press);
    }
    else if (!Observer->IsInputKeyDown(EKeys::S))
        bSaveChord = false;

    static const bool Offscreen = FParse::Param(FCommandLine::Get(), TEXT("RenderOffscreen"));
    if (!Offscreen && TravelLostFocus())
    {
        MouseLook(false);
        return true;
    }
    if (Genesis >= 0. || Film >= 0. || AgeFilm >= 0. || bTideChoice || bHelp || bMixOpen ||
        SettingsMenu || Investigation || JustNow || FrondPicker || Revisit || Learning() || Mapping())
    {
        MouseLook(false);
        return false;
    }
    // Release before a widget takes keyboard focus. Do not take it back
    // when a panel closes until the player asks to fly again.
    for (const FKey& Key : {EKeys::F1, EKeys::Slash, EKeys::F5, EKeys::F6, EKeys::F9, EKeys::F10, EKeys::F12,
        EKeys::Enter, EKeys::I, EKeys::B, EKeys::G, EKeys::F, EKeys::Nine, EKeys::BackSpace,
        EKeys::Period, EKeys::Comma, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::J,
        EKeys::X, EKeys::V, EKeys::C, EKeys::Y})
    {
        if (Pressed(Key))
        {
            bStartFlight = false;
            MouseLook(false);
            return false;
        }
    }
    if (Pressed(EKeys::Escape))
    {
        bStartFlight = false;
        const bool Captured = bMouseLook;
        MouseLook(false);
        return Captured;
    }
    if (Pressed(EKeys::LeftMouseButton))
    {
        bStartFlight = false;
        if (!bMouseLook)
            return false;
        int32 Width = 0;
        int32 Height = 0;
        Observer->GetViewportSize(Width, Height);
        MouseLook(false);
        PickSubject(.5f * Width, .5f * Height);
        return true;
    }
    const bool Toggle = Pressed(EKeys::RightMouseButton);
    const bool Travel = !Ctrl && (Pressed(EKeys::W) || Pressed(EKeys::A) || (Pressed(EKeys::S) && !bSaveChord) ||
        Pressed(EKeys::D) || Pressed(EKeys::Q) || Pressed(EKeys::E));
    if (Toggle || (!bMouseLook && (Travel || bStartFlight)))
    {
        bStartFlight = false;
        if (bMouseLook || PlayerView.State().HasLens)
        {
            bPanel = false;
            bJournal = false;
            bFamily = false;
            bWorks = false;
            MouseLook(!bMouseLook);
        }
        else
            bStartFlight = true;
        return Toggle;
    }
    return false;
}

void ALumeStage::FlyCamera(double Seconds)
{
    if (!bMouseLook || PlayerView.NeedsPlacement() || bFrameChoice || Seconds <= 0.)
        return;
    const auto Axis = [this](FKey Positive, FKey Negative)
    {
        return int32(Observer->IsInputKeyDown(Positive)) - int32(Observer->IsInputKeyDown(Negative));
    };
    const int32 Wheel = int32(Observer->WasInputKeyJustPressed(EKeys::MouseScrollUp))
        - int32(Observer->WasInputKeyJustPressed(EKeys::MouseScrollDown));
    if (Wheel)
    {
        bFlightSpeedHint = false;
        FlightSpeed = LumeWatch::AdjustFlightSpeed(FlightSpeed, Wheel);
        Note(FString::Printf(TEXT("Flight speed    %.1f m/s"), FlightSpeed / 100.));
    }
    LumeWatch::FFlightInput Input;
    Input.Forward = int32(Observer->IsInputKeyDown(EKeys::W))
        - int32(!bSaveChord && Observer->IsInputKeyDown(EKeys::S));
    Input.Right = Axis(EKeys::D, EKeys::A);
    Input.Up = Axis(EKeys::E, EKeys::Q);
    if (bFlightSpeedHint && (Input.Forward || Input.Right || Input.Up))
    {
        Note(TEXT("Scroll the mouse wheel to change flight speed"));
        bFlightSpeedHint = false;
    }
    Input.Fast = Observer->IsInputKeyDown(EKeys::LeftShift) || Observer->IsInputKeyDown(EKeys::RightShift);
    Observer->GetInputMouseDelta(Input.MouseX, Input.MouseY);
    if (!Input.Forward && !Input.Right && !Input.Up && !Input.MouseX && !Input.MouseY)
        return;

    auto Held = PlayerView.State().Lens;
    const FVector Eye = Held.World.GetLocation();
    const FRotator Aim = Held.World.Rotator();
    LumeWatch::FFlightPose Pose{{Eye.X, Eye.Y, Eye.Z}, Aim.Yaw, Aim.Pitch};
    const auto Surface = [this](double X, double Y) { return Simulation.Frame.Surface(X, Y); };
    Pose.Fly(Input, Seconds, FlightSpeed, Surface);
    const FVector Position(Pose.Eye.X, Pose.Eye.Y, Pose.Eye.Z);
    const FRotator Direction(Pose.Pitch, Pose.Yaw, 0.);
    Held.World = FTransform(Direction, Position);
    Held.FocalDistance = 0.f;
    Held.Aperture = 8.f;

    // The exact eye and orientation are authoritative. Keep a nearby point
    // for Stay here and a useful downward angle for the next Follow shot.
    auto View = PlayerView.State().View;
    View.Distance = 10. * View.Radius;
    const FVector Target = Position + Direction.Vector() * View.Distance;
    View.Aim.X = FMath::Clamp(Target.X, 0., LumeWatch::Width);
    View.Aim.Y = FMath::Clamp(Target.Y, 0., LumeWatch::Depth);
    View.Aim.Z = Surface(View.Aim.X, View.Aim.Y);
    View.Altitude = FMath::Clamp(-Pose.Pitch, 12., 80.);
    View.Heading = Pose.Yaw;
    View.Shift = 0.;
    View.Shot = LumeWatch::EShot::Close;
    if (PlayerView.Frame(View))
    {
        PlayerView.Placed(Held, View.Distance, View.Altitude);
        Shot = int32(View.Shot);
        OrbitPoint = FVector(View.Aim.X, View.Aim.Y, View.Aim.Z);
        PreviousAim = OrbitPoint;
        Idle = 0.f;
    }
}
