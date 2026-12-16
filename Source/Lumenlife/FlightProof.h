#pragma once

#include "Landfall.h"
#include "Camera/CameraComponent.h"
#include "InputKeyEventArgs.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

struct FLumeFlightProof
{
    FTransform PreviousEye = FTransform::Identity;
    bool OriginalWeather = false;

    // Inject at the controller, then inspect the component after the next
    // input and camera passes. Only the isolated paired visit requests this.
    bool Check(int32 ProofFrames, ALumeStage& Stage, ALandfallController& Controller, UCameraComponent& Camera)
    {
        const auto Key = [&](FKey Code, bool Down)
        {
            Controller.InputKey(FInputKeyEventArgs::CreateSimulated(Code, Down ? IE_Pressed : IE_Released, Down ? 1.f : 0.f));
        };
        const FTransform Eye = Camera.GetComponentTransform();
        const FVector Delta = Eye.GetLocation() - PreviousEye.GetLocation();
        const auto MoveMouse = [&]()
        {
            Controller.InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX, IE_Axis, 36.f));
            Controller.InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseY, IE_Axis, 24.f));
        };
        const auto Moved = [&](FVector Direction, bool Looking = false)
        {
            return Stage.Flying() == Looking && Controller.bShowMouseCursor != Looking &&
                Stage.WatchMode() == LumeWatch::EMode::FreeRoam
                && Stage.bCalm == OriginalWeather && FVector::DotProduct(Delta, Direction) > 0.;
        };
        switch (ProofFrames)
        {
        case 2:
            OriginalWeather = Stage.bCalm;
            PreviousEye = Eye;
            Key(EKeys::W, true);
            break;
        case 3: Key(EKeys::W, false); break;
        case 4:
            if (!Moved(Eye.GetUnitAxis(EAxis::X))) return false;
            PreviousEye = Eye;
            Key(EKeys::S, true);
            break;
        case 5: Key(EKeys::S, false); break;
        case 6:
            if (!Moved(-Eye.GetUnitAxis(EAxis::X)) || Stage.Flash == TEXT("World saved")) return false;
            PreviousEye = Eye;
            Key(EKeys::A, true);
            break;
        case 7: Key(EKeys::A, false); break;
        case 8:
            if (!Moved(-Eye.GetUnitAxis(EAxis::Y)) || Stage.Wild.Open) return false;
            PreviousEye = Eye;
            Key(EKeys::D, true);
            break;
        case 9: Key(EKeys::D, false); break;
        case 10:
            if (!Moved(Eye.GetUnitAxis(EAxis::Y))) return false;
            PreviousEye = Eye;
            MoveMouse();
            break;
        case 11: Key(EKeys::RightMouseButton, true); break;
        case 12:
            if (!Eye.Equals(PreviousEye, 1.e-5) || !Stage.Flying() || Controller.bShowMouseCursor) return false;
            MoveMouse();
            break;
        case 14:
            if (!Eye.GetLocation().Equals(PreviousEye.GetLocation(), 1.e-5) ||
                Eye.Rotator().Yaw == PreviousEye.Rotator().Yaw || Eye.Rotator().Pitch == PreviousEye.Rotator().Pitch)
                return false;
            FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Flight.png")), false, false);
            PreviousEye = Eye;
            Key(EKeys::W, true);
            break;
        case 15: Key(EKeys::W, false); break;
        case 16:
            if (!Moved(Eye.GetUnitAxis(EAxis::X), true)) return false;
            PreviousEye = Eye;
            Key(EKeys::LeftControl, true);
            break;
        case 17:
            // Both events reach the same input pass. S must still save.
            Key(EKeys::S, true);
            Key(EKeys::LeftControl, false);
            break;
        case 18: Key(EKeys::S, false); break;
        case 19:
            if (Stage.Flash != TEXT("World saved") || !Eye.Equals(PreviousEye, 1.e-5)) return false;
            Key(EKeys::Escape, true);
            break;
        case 20:
            Key(EKeys::Escape, false);
            Key(EKeys::RightMouseButton, false);
            break;
        case 21:
            if (Stage.Flying() || !Controller.bShowMouseCursor) return false;
            Key(EKeys::Five, true);
            break;
        case 22: Key(EKeys::Five, false); break;
        case 23:
            if (Stage.WatchMode() != LumeWatch::EMode::Follow) return false;
            Key(EKeys::RightMouseButton, true);
            break;
        case 25:
            if (!Stage.Flying()) return false;
            Key(EKeys::F1, true);
            break;
        case 26: Key(EKeys::F1, false); break;
        case 27:
            if (!Stage.bHelp || Stage.Flying() || !Controller.bShowMouseCursor) return false;
            FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("FlightHelp.png")), false, false);
            Key(EKeys::Escape, true);
            break;
        case 28:
            Key(EKeys::RightMouseButton, false);
            Key(EKeys::Escape, false);
            break;
        case 29:
            if (Stage.bHelp || Stage.Flying() || !Controller.bShowMouseCursor) return false;
            Key(EKeys::RightMouseButton, true);
            break;
        case 31:
            if (!Stage.Flying()) return false;
            Key(EKeys::LeftMouseButton, true);
            break;
        case 32:
            Key(EKeys::LeftMouseButton, false);
            Key(EKeys::RightMouseButton, false);
            break;
        case 33:
            // Follow has centred the Lume. Overlapping subjects may offer a choice.
            if (Stage.Flying() || !Controller.bShowMouseCursor || (!Stage.bPanel && !Stage.FrondPicker)) return false;
            Key(EKeys::Escape, true);
            break;
        case 34: Key(EKeys::Escape, false); break;
        case 35:
            if (Stage.bPanel || Stage.FrondPicker) return false;
            PreviousEye = Eye;
            Key(EKeys::E, true);
            break;
        case 36: Key(EKeys::E, false); break;
        case 37:
            if (!Moved(FVector::UpVector)) return false;
            PreviousEye = Eye;
            Key(EKeys::Q, true);
            break;
        case 38: Key(EKeys::Q, false); break;
        case 39:
            if (!Moved(-FVector::UpVector)) return false;
            Key(EKeys::RightMouseButton, true);
            break;
        case 40:
            if (!Stage.Flying() || Controller.bShowMouseCursor) return false;
            PreviousEye = Eye;
            Key(EKeys::RightMouseButton, false);
            MoveMouse();
            break;
        case 42:
            if (Stage.Flying() || !Controller.bShowMouseCursor || !Eye.Equals(PreviousEye, 1.e-5)) return false;
            Key(EKeys::RightMouseButton, true);
            break;
        case 44:
            if (!Stage.Flying()) return false;
            Stage.ExploreActivationChanged(false);
            Stage.ExploreActivationChanged(true);
            break;
        case 45:
            if (Stage.Flying() || !Controller.bShowMouseCursor) return false;
            Key(EKeys::RightMouseButton, false);
            Stage.Flash.Reset();
            Key(EKeys::RightControl, true);
            Key(EKeys::S, true);
            Key(EKeys::RightControl, false);
            break;
        case 46: Key(EKeys::S, false); break;
        case 47:
            if (Stage.Flying() || !Controller.bShowMouseCursor ||
                Stage.Flash != TEXT("World saved") || !Eye.Equals(PreviousEye, 1.e-5)) return false;
            break;
        }
        return true;
    }
};
