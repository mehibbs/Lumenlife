#include "Landfall.h"
#include "FrondSession.h"
#include "Camera/CameraComponent.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// -LumeProof -LumeFrondProof. Use the real HUD targets and the same projected
// world click as Inputs. Only the opening date and elapsed steps are supplied.
void ALumeStage::FrondTest()
{
    using LumeWatch::EMode;
    if (Draws < 45 || FScreenshotRequest::IsScreenshotRequested())
        return;
    constexpr int32 Finn = 105;
    constexpr int32 Reed = 118;
    const FString Folder = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("FrondFollow"));
    const auto Fail = [&](const TCHAR* Reason)
    {
        const FString Report = FString::Printf(TEXT("LUMEN_FROND_FAILED step=%d %s"), Capture, Reason);
        UE_LOG(LogTemp, Error, TEXT("%s"), *Report);
        FFileHelper::SaveStringToFile(Report, *FPaths::Combine(Folder, TEXT("Failure.txt")));
        FPlatformMisc::RequestExitWithStatus(false, 9);
    };
    const auto Click = [&](FKey Key)
    {
        for (const FObserverHit& Hit : Hits)
        {
            if (Hit.Key != Key)
                continue;
            const FVector2D Centre = Hit.Area.GetCenter();
            if (PickAction(float(Centre.X), float(Centre.Y)) != Key)
                continue;
            Act(Key);
            return true;
        }
        return false;
    };
    const auto Photo = [&](const TCHAR* File)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(Folder, File), false, false);
    };
    static LumeWatch::TCamera<FTransform>::FSnapshot Original, Joined;
    static LumeWatch::FPoint Anchor;
    const auto Held = [&](const auto& Saved)
    {
        return Lens->GetComponentTransform().Equals(Saved.Lens.World, 1.e-6)
            && Lens->FieldOfView == Saved.Lens.Fov
            && Lens->PostProcessSettings.DepthOfFieldFocalDistance == Saved.Lens.FocalDistance
            && Lens->PostProcessSettings.DepthOfFieldFstop == Saved.Lens.Aperture
            && Lens->PostProcessSettings.AutoExposureBias == Saved.Lens.ExposureBias;
    };
    const auto& Frame = Simulation.Frame;
    const auto* Piece = SelectedFrond();
    const auto TipsInFrame = [&]()
    {
        int32 Width = 0;
        int32 Height = 0;
        Observer->GetViewportSize(Width, Height);
        for (float Along : {0.f, 1.f})
        {
            FVector2D Pixel;
            if (!Piece || !Observer->ProjectWorldLocationToScreen(FLumeWorks::SpinePoint(Frame, *Piece, Along), Pixel)
                || Pixel.X < .05 * Width || Pixel.X > .95 * Width || Pixel.Y < .05 * Height || Pixel.Y > .95 * Height)
                return false;
        }
        return Width > 0 && Height > 0;
    };
    switch (Capture)
    {
    case 0:
        if (!IFileManager::Get().MakeDirectory(*Folder, true) || Frame.Seed != 71003 || Frame.Tick != 12584
            || !Frame.Get(Finn) || Frame.Get(Finn)->Holding != Reed || !bFreeze
            || Simulation.StateHash() != 3372576946u || Simulation.TideHash() != 3923410349u)
            return Fail(TEXT("ordinary sea before the release"));
        for (int32 I = 0; I < Frame.Bodies.Num() && Frame.Focus != Finn; ++I)
            Act(EKeys::Tab);
        Act(EKeys::Five);
        break;
    case 1:
        Original = PlayerView.Capture();
        if (Frame.Focus != Finn || WatchMode() != EMode::Follow || !Click(EKeys::Nine))
            return Fail(TEXT("open from the holder"));
        break;
    case 2:
        if (!FrondPicker || FrondPicker->Choices.Items.front().Material.Id != Reed || !Click(EKeys::Right))
            return Fail(TEXT("held piece first"));
        break;
    case 3:
        if (!Click(EKeys::Right))
            return Fail(TEXT("change filter"));
        break;
    case 4:
        if (!FrondPicker || !FrondPicker->Choices.Count() || !Click(FWildlife::RowKey(0)))
            return Fail(TEXT("pick loose frond"));
        break;
    case 5:
        if (!Piece || !LumeFrond::Loose(*Piece) || !Held(Original) || Frame.Focus
            || WatchMode() != EMode::FreeRoam || !Click(EKeys::Five))
            return Fail(TEXT("loose selection moved the lens or follow unavailable"));
        break;
    case 6:
        if (WatchMode() != EMode::Follow || Held(Original) || !Click(EKeys::BackSpace))
            return Fail(TEXT("loose follow and return"));
        break;
    case 7:
        if (!Held(Original) || Frame.Focus != Finn || !bFreeze || WatchMode() != EMode::Follow)
            return Fail(TEXT("exact paused return"));
        Act(EKeys::Nine);
        Act(EKeys::Enter);
        break;
    case 8:
        if (!Piece || Piece->Id != Reed || !Held(Original) || !Click(EKeys::Five))
            return Fail(TEXT("keyboard selection of held material"));
        break;
    case 9:
    {
        if (!Piece || Piece->Id != Reed || Piece->Born != 4058 || Piece->Owner != Finn || WatchMode() != EMode::Follow)
            return Fail(TEXT("identity before release"));
        // Drop the selection by cycling to a life. Pick the same material
        // from a real point on the projected rib, with no ID passed to input.
        FVector2D Pixel;
        if (!Observer->ProjectWorldLocationToScreen(FLumeWorks::SpinePoint(Frame, *Piece, .75f), Pixel)
            || PickAction(float(Pixel.X), float(Pixel.Y)).IsValid())
            return Fail(TEXT("rib point unavailable"));
        Act(EKeys::Tab);
        PickSubject(float(Pixel.X), float(Pixel.Y));
        if (FrondPicker)
        {
            const auto& Choices = FrondPicker->Choices;
            if (!Choices.Overlap || FrondSelected())
                return Fail(TEXT("ambiguous click changed the inspection"));
            for (int32 I = 0; I < Choices.Count() && Choices.Items[Choices.Index].Material.Id != Reed; ++I)
                Act(EKeys::Down);
            Act(EKeys::Enter);
        }
        if (!SelectedFrond() || SelectedFrond()->Id != Reed || WatchMode() != EMode::FreeRoam)
            return Fail(TEXT("projected rib selection"));
        Act(EKeys::Five);
        break;
    }
    case 10:
        if (!TipsInFrame())
            return Fail(TEXT("held rib tips clipped"));
        Anchor = PlayerView.State().View.Aim;
        Photo(TEXT("Held.png"));
        break;
    case 11:
        Act(EKeys::SpaceBar);
        Advance(.0625f);
        Act(EKeys::SpaceBar);
        break;
    case 12:
        Joined = PlayerView.Capture();
        if (Frame.Tick != 12585 || Frame.Focus || Frame.Get(Finn) || !Piece || Piece->Id != Reed
            || Piece->Born != 4058 || Piece->Owner || Piece->Revision != 2 || LumeFrond::Loose(*Piece)
            || (Piece->Links[0] != 115 && Piece->Links[1] != 115 && Piece->Links[2] != 115) || !TipsInFrame()
            || Joined.View.Aim.X != Anchor.X || Joined.View.Aim.Y != Anchor.Y || WatchMode() != EMode::Follow
            || Simulation.StateHash() != 884318756u || Simulation.TideHash() != 1857522478u)
            return Fail(TEXT("owner loss or join moved the material target"));
        Photo(TEXT("Joined.png"));
        break;
    case 13:
        Act(EKeys::Enter);
        Act(EKeys::Enter);
        if (!JustNow || !SelectedFrond() || SelectedFrond()->Owner != Finn)
            return Fail(TEXT("Just now before the release"));
        break;
    case 14:
        Act(EKeys::BackSpace);
        break;
    case 15:
        if (JustNow || Frame.Tick != 12585 || !bFreeze || !Held(Joined) || !Joined.Material.Same(PlayerView.State().Material)
            || WatchMode() != EMode::Follow)
            return Fail(TEXT("return to joined frond"));
        Observer->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Q, IE_Pressed, 1.f));
        break;
    case 16:
        Inputs(.125f);
        Observer->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Q, IE_Released, 0.f));
        break;
    default:
    {
        if (Held(Joined) || WatchMode() != EMode::FreeRoam || !Piece || Piece->Id != Reed || Frame.Tick != 12585)
            return Fail(TEXT("manual takeover"));
        const FString Report = FString::Printf(TEXT("LUMEN_FROND_DONE seed=%u piece=%d born=%d tick=%d world=%u tide=%u"),
            Frame.Seed, Piece->Id, Piece->Born, Frame.Tick, Simulation.StateHash(), Simulation.TideHash());
        if (!FFileHelper::SaveStringToFile(Report, *FPaths::Combine(Folder, TEXT("Verified.txt"))))
            return Fail(TEXT("verification output"));
        UE_LOG(LogTemp, Display, TEXT("%s"), *Report);
        FPlatformMisc::RequestExit(false);
        return;
    }
    }
    ++Capture;
}
