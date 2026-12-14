#include "Landfall.h"
#include "JustNowSession.h"
#include "Camera/CameraComponent.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// -LumeProof -LumeWatchView -LumeSeed=709. Inspect the previous frame's
// camera component and hit list before issuing the next player action.
void ALumeStage::WatchViewTest()
{
    using LumeWatch::EMode;
    if (Draws < 45 || FScreenshotRequest::IsScreenshotRequested())
        return;
    const FString Folder = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("WatchView"));
    const auto Fail = [&](const TCHAR* Reason)
    {
        const FString Report = FString::Printf(TEXT("LUMEN_WATCH_VIEW_FAILED step=%d %s"), Capture, Reason);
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
            const FKey Found = PickAction(float(Centre.X), float(Centre.Y));
            if (Found != Key)
                return false;
            Act(Found);
            return true;
        }
        return false;
    };
    const auto KeyEvent = [this](FKey Key, EInputEvent Event, float Amount)
    {
        Observer->InputKey(FInputKeyEventArgs::CreateSimulated(Key, Event, Amount));
    };
    const auto& Frame = Simulation.Frame;
    static LumeWatch::TCamera<FTransform>::FSnapshot Saved;
    static double Cursor = 0.;
    static uint32 World = 0;
    static uint32 Tide = 0;
    static double PastCursor = 0.;
    static int32 PastFocus = 0;
    static uint32 PastWorld = 0;
    static uint32 PastTide = 0;
    const auto Held = [&]()
    {
        const auto& Post = Lens->PostProcessSettings;
        return Lens->GetComponentTransform().Equals(Saved.Lens.World, 1.e-6)
            && Lens->FieldOfView == Saved.Lens.Fov
            && Post.DepthOfFieldFocalDistance == Saved.Lens.FocalDistance
            && Post.DepthOfFieldFstop == Saved.Lens.Aperture;
    };
    switch (Capture)
    {
    case 0:
        if (!IFileManager::Get().MakeDirectory(*Folder, true) || Genesis < 0. || Frame.Seed != 709u)
            return Fail(TEXT("expected normal Sea 709 launch and writable proof folder"));
        for (int32 Step = 0; Step < 160 && Genesis >= 0.; ++Step)
            Advance(.25f);
        break;
    case 1:
        Saved = PlayerView.Capture();
        World = Simulation.StateHash();
        Tide = Simulation.TideHash();
        if (!Saved.HasLens || !Held() || Frame.Focus != 7 || Frame.Tick != 277
            || WatchMode() != EMode::FreeRoam || World != 15181611u || Tide != 2013595611u)
            return Fail(TEXT("normal handoff"));
        Advance(.25f);
        break;
    case 2:
        if (!Held() || Frame.Tick != 281)
            return Fail(TEXT("unrequested movement"));
        BeginTide(true, Frame.Seed);
        Act(EKeys::Enter);
        break;
    case 3:
        if (!Held() || Frame.Tick != 277 || Simulation.StateHash() != World || Simulation.TideHash() != Tide
            || WatchMode() != EMode::FreeRoam || PlayerView.State().Run == Saved.Run)
            return Fail(TEXT("skip differs from natural handoff"));
        Act(EKeys::Tab);
        break;
    case 4:
        if (!Held() || Frame.Focus == 7 || !Frame.Get(Frame.Focus) || !Click(EKeys::Five))
            return Fail(TEXT("inspection moved or follow button missing"));
        break;
    case 5:
        if (WatchMode() != EMode::Follow || Held())
            return Fail(TEXT("explicit follow"));
        Advance(.25f);
        break;
    case 6:
        Saved = PlayerView.Capture();
        Cursor = Simulation.Cursor();
        if (!Held() || Saved.View.Aim.X != WatchSubject(Frame.Focus).Position.X)
            return Fail(TEXT("tracking the selected life"));
        KeyEvent(EKeys::LeftShift, IE_Pressed, 1.f);
        KeyEvent(EKeys::Right, IE_Pressed, 1.f);
        break;
    case 7:
        Inputs(.125f);
        KeyEvent(EKeys::Right, IE_Released, 0.f);
        KeyEvent(EKeys::LeftShift, IE_Released, 0.f);
        break;
    case 8:
        if (WatchMode() != EMode::FreeRoam || Held() || Cursor != Simulation.Cursor() || !Click(EKeys::Six))
            return Fail(TEXT("shift pan moved time, missed takeover or missing Stay here"));
        Saved = PlayerView.Capture();
        Act(EKeys::Tab);
        Advance(.25f);
        break;
    case 9:
        if (WatchMode() != EMode::StayHere || !Held() || Saved.Selected.Id == Frame.Focus || !Click(EKeys::Seven))
            return Fail(TEXT("stay through selection or missing Still camera"));
        break;
    case 10:
        Saved = PlayerView.Capture();
        Cursor = Simulation.Cursor();
        World = Simulation.StateHash();
        Tide = Simulation.TideHash();
        Act(EKeys::A);
        Act(EKeys::Enter);
        if (!Wild.Playback)
            return Fail(TEXT("no atlas playback"));
        break;
    case 11:
        if (Held())
            return Fail(TEXT("atlas failed to borrow the lens"));
        Act(EKeys::Escape);
        Act(EKeys::Escape);
        break;
    case 12:
        if (!Held() || WatchMode() != EMode::Still || Saved.Selected.Id != Frame.Focus
            || Lens->PostProcessSettings.AutoExposureBias != Saved.Lens.ExposureBias
            || Simulation.Cursor() != Cursor || World != Simulation.StateHash() || Tide != Simulation.TideHash())
            return Fail(TEXT("exact return from replay"));
        KeyEvent(EKeys::MiddleMouseButton, IE_Pressed, 1.f);
        KeyEvent(EKeys::MouseX, IE_Axis, 32.f);
        break;
    case 13:
        Inputs(.125f);
        KeyEvent(EKeys::MiddleMouseButton, IE_Released, 0.f);
        break;
    case 14:
        if (Held() || WatchMode() != EMode::FreeRoam || Cursor != Simulation.Cursor())
            return Fail(TEXT("middle drag takeover"));
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(Folder, TEXT("FreeRoam.png")), false, false);
        break;
    case 15:
        // Open from a running sea with an inspector. Change the selection
        // on the card, take a photograph in motion and leave early.
        Saved = PlayerView.Capture();
        Act(EKeys::Three);
        Act(EKeys::I);
        if (!bPanel || !Click(EKeys::Enter) || !JustNow || !bFreeze || Simulation.Cursor() != Cursor)
            return Fail(TEXT("pointer entry into Look closer"));
        break;
    case 16:
        if (!Held() || !Click(EKeys::Right) || Saved.Selected.Id == Frame.Focus)
            return Fail(TEXT("move card selection without moving the lens"));
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(Folder, TEXT("LookCloser.png")), false, false);
        break;
    case 17:
        if (!Click(EKeys::J) || !JustNow || !JustNow->Clip.Playing || JustNow->Clip.Last - JustNow->Clip.First != 96)
            return Fail(TEXT("pointer entry into Just now"));
        break;
    case 18:
        if (!Held() || !JustNow || Frame.Tick != JustNow->Clip.First || !Simulation.InPast())
            return Fail(TEXT("first frame of recent replay"));
        if (!Click(EKeys::F8) || !bPhoto || !FScreenshotRequest::IsScreenshotRequested())
            return Fail(TEXT("photo during recent replay"));
        break;
    case 19:
        if (!JustNow || Frame.Tick != JustNow->Clip.First)
            return Fail(TEXT("photo moved the replay clock"));
        Act(EKeys::SpaceBar);
        break;
    case 20:
        if (!JustNow || JustNow->Clip.Playing || !Click(EKeys::BackSpace))
            return Fail(TEXT("early pointer return"));
        break;
    case 21:
        if (JustNow || !Held() || bFreeze || !bPanel || bHiddenUI || Rate != 3.
            || Saved.Selected.Id != Frame.Focus || Simulation.Cursor() != Cursor
            || World != Simulation.StateHash() || Tide != Simulation.TideHash())
            return Fail(TEXT("restore running inspector and exact fractional time"));
        Act(EKeys::I);
        Act(EKeys::Left);
        Act(EKeys::SpaceBar);
        Act(EKeys::Seven);
        Act(EKeys::H);
        break;
    case 22:
        if (!bFreeze || !bHiddenUI || !Simulation.InPast() || WatchMode() != EMode::Still)
            return Fail(TEXT("prepare hidden paused rewind"));
        Saved = PlayerView.Capture();
        PastCursor = Simulation.Cursor();
        PastFocus = Frame.Focus;
        PastWorld = Simulation.StateHash();
        PastTide = Simulation.TideHash();
        KeyEvent(EKeys::Enter, IE_Pressed, 1.f);
        break;
    case 23:
        Inputs(.016f);
        KeyEvent(EKeys::Enter, IE_Released, 0.f);
        if (!JustNow || bHiddenUI || !JustNow->Clip.FromPast || JustNow->Clip.Origin != PastCursor)
            return Fail(TEXT("keyboard entry from hidden replay"));
        break;
    case 24:
        Act(EKeys::Enter);
        if (!JustNow || !JustNow->Clip.Playing || JustNow->Clip.Last != FMath::FloorToInt(PastCursor))
            return Fail(TEXT("bound the clip to the viewed tick"));
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(Folder, TEXT("JustNow.png")), false, false);
        break;
    case 25:
        if (!JustNow || !Held() || Simulation.Cursor() > PastCursor || !bFreeze)
            return Fail(TEXT("recent playback escaped the paused view"));
        if (JustNow->Clip.Playing)
            return;
        if (Simulation.Cursor() != JustNow->Clip.Last)
            return Fail(TEXT("short replay stopped early"));
        Act(EKeys::Escape);
        break;
    case 26:
        if (!JustNow || JustNow->Clip.Replay || Simulation.Cursor() != PastCursor)
            return Fail(TEXT("back to the parent card"));
        Act(EKeys::Escape);
        break;
    case 27:
        if (JustNow || !Held() || !bFreeze || !bHiddenUI || bPanel || Rate != 3. || Frame.Focus != PastFocus
            || WatchMode() != EMode::Still || Lens->PostProcessSettings.AutoExposureBias != Saved.Lens.ExposureBias
            || !Simulation.InPast() || Simulation.Cursor() != PastCursor || Simulation.Present() != FMath::FloorToInt(Cursor)
            || Simulation.StateHash() != PastWorld || Simulation.TideHash() != PastTide)
            return Fail(TEXT("exact paused replay return"));
        Act(EKeys::H);
        Act(EKeys::Left);
        Act(EKeys::Enter);
        if (!JustNow || JustNow->Clip.First != Simulation.Oldest() || JustNow->Clip.First != JustNow->Clip.Last)
            return Fail(TEXT("no earlier history"));
        Act(EKeys::Escape);
        Act(EKeys::End);
        if (Simulation.StateHash() != World || Simulation.TideHash() != Tide)
            return Fail(TEXT("unchanged live source after the second return"));
        Cursor = Simulation.Cursor();
        break;
    default:
    {
        const FString Report = FString::Printf(TEXT("LUMEN_WATCH_VIEW_DONE seed=%u cursor=%.5f world=%u tide=%u"),
            Frame.Seed, Cursor, World, Tide);
        if (!FFileHelper::SaveStringToFile(Report, *FPaths::Combine(Folder, TEXT("Verified.txt"))))
            return Fail(TEXT("verification record"));
        UE_LOG(LogTemp, Display, TEXT("%s"), *Report);
        FPlatformMisc::RequestExit(false);
        return;
    }
    }
    ++Capture;
}
