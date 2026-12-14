#include "Landfall.h"
#include "RevisitSession.h"
#include "Camera/CameraComponent.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// -LumeProof -LumeDirectorProof. Exercise the live buttons, stage input
// and camera component in ordinary wild, with one explicit native step.
void ALumeStage::DirectorTest()
{
    using LumeWatch::EMode;
    if (Draws < 45 || FScreenshotRequest::IsScreenshotRequested()) return;
    constexpr int32 Finn = 105;
    constexpr int32 Reed = 118;
    const auto& Frame = Simulation.Frame;
    const FString Folder = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("PatientCamera"));
    const auto Fail = [&](const TCHAR* Reason)
    {
        const FString Report = FString::Printf(TEXT("LUMEN_DIRECTOR_FAILED step=%d %s"), Capture, Reason);
        UE_LOG(LogTemp, Error, TEXT("%s"), *Report);
        FFileHelper::SaveStringToFile(Report, *FPaths::Combine(Folder, TEXT("Failure.txt")));
        FPlatformMisc::RequestExitWithStatus(false, 9);
    };
    const auto Click = [&](FKey Key)
    {
        for (const auto& Hit : Hits)
        {
            if (Hit.Key != Key) continue;
            const auto Centre = Hit.Area.GetCenter();
            const FKey Found = PickAction(float(Centre.X), float(Centre.Y));
            if (Found != Key) return false;
            Act(Found);
            return true;
        }
        return false;
    };
    const auto KeyEvent = [this](FKey Key, EInputEvent Event, float Amount)
    {
        Observer->InputKey(FInputKeyEventArgs::CreateSimulated(Key, Event, Amount));
    };
    const auto Photo = [&](const TCHAR* File)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(Folder, File), false, false);
    };
    static LumeWatch::TCamera<FTransform>::FSnapshot Caller, Directed;
    static FRevisitMark Place;
    const auto Matches = [&](const auto& View)
    {
        const auto& Post = Lens->PostProcessSettings;
        return Lens->GetComponentTransform().Equals(View.Lens.World, 1.e-6) &&
            Lens->FieldOfView == View.Lens.Fov && Post.DepthOfFieldFocalDistance == View.Lens.FocalDistance &&
            Post.DepthOfFieldFstop == View.Lens.Aperture;
    };
    const auto RibVisible = [&]()
    {
        const auto* Piece = SelectedFrond();
        if (!Piece || Piece->Id != Reed || Piece->Born != 4058) return false;
        int32 Width = 0, Height = 0;
        Observer->GetViewportSize(Width, Height);
        for (float Along : {0.f, 1.f})
        {
            FVector2D Pixel;
            if (!Observer->ProjectWorldLocationToScreen(FLumeWorks::SpinePoint(Frame, *Piece, Along), Pixel) ||
                Pixel.X < .05 * Width || Pixel.X > .95 * Width || Pixel.Y < .05 * Height || Pixel.Y > .95 * Height)
                return false;
        }
        return Width > 0 && Height > 0;
    };
    switch (Capture)
    {
    case 0:
        if (!IFileManager::Get().MakeDirectory(*Folder, true) || Frame.Seed != 71003 || Frame.Tick != 12584 ||
            !bFreeze || Directing() || Simulation.StateHash() != 3372576946u || Simulation.TideHash() != 3923410349u)
            return Fail(TEXT("initial wild state"));
        for (int32 I = 0; I < Frame.Bodies.Num() && Frame.Focus != Finn; ++I)
            Act(EKeys::Tab);
        Act(EKeys::Five);
        break;
    case 1:
        Caller = PlayerView.Capture();
        if (Frame.Focus != Finn || WatchMode() != EMode::Follow || !Click(EKeys::Comma))
            return Fail(TEXT("Watch for me button on a swimmer"));
        break;
    case 2:
        if (!Directing() || Matches(Caller) || !bFreeze || Frame.Tick != 12584 || Rate != 1.)
            return Fail(TEXT("animal framing without clock change"));
        Photo(TEXT("Animal.png"));
        break;
    case 3:
        if (!Click(EKeys::Comma)) return Fail(TEXT("Back to view button"));
        break;
    case 4:
        if (Directing() || !Matches(Caller) || WatchMode() != EMode::FreeRoam)
            return Fail(TEXT("back without resuming follow"));
        Act(EKeys::Seven);
        Act(EKeys::Comma);
        if (Directing() || WatchMode() != EMode::Still) return Fail(TEXT("Still lost priority"));
        Act(EKeys::Seven);
        KeyEvent(EKeys::Comma, IE_Pressed, 1.f);
        break;
    case 5:
        Inputs(.125f);
        KeyEvent(EKeys::Comma, IE_Released, 0.f);
        break;
    case 6:
        if (!Directing()) return Fail(TEXT("keyboard entry"));
        Directed = PlayerView.Capture();
        KeyEvent(EKeys::Q, IE_Pressed, 1.f);
        break;
    case 7:
        Inputs(.125f);
        KeyEvent(EKeys::Q, IE_Released, 0.f);
        break;
    case 8:
        if (Directing() || Matches(Directed) || WatchMode() != EMode::FreeRoam)
            return Fail(TEXT("turn takeover"));
        Act(EKeys::Five);
        break;
    case 9:
        Act(EKeys::Nine);
        Act(EKeys::Enter);
        break;
    case 10:
        if (!SelectedFrond() || SelectedFrond()->Id != Reed || !Click(EKeys::Six) || !ReadMarkedPlace(Place))
            return Fail(TEXT("mark from held frond"));
        break;
    case 11:
        if (!Click(EKeys::Comma)) return Fail(TEXT("watch a marked place"));
        break;
    case 12:
        Caller = PlayerView.Capture();
        if (!Directing() || Caller.View.Aim.X != Place.Then.Place.Centre.X ||
            Caller.View.Aim.Y != Place.Then.Place.Centre.Y)
            return Fail(TEXT("place anchor"));
        Act(EKeys::Escape);
        if (Directing() || !Matches(Caller)) return Fail(TEXT("Escape keeps the shot"));
        Act(EKeys::Comma);
        break;
    case 13:
        Directed = PlayerView.Capture();
        if (!Directing() || !RibVisible() || SelectedFrond()->Owner != Finn)
            return Fail(TEXT("held rib"));
        Photo(TEXT("Held.png"));
        break;
    case 14:
        Act(EKeys::SpaceBar);
        if (Directing()) return Fail(TEXT("play did not interrupt the director"));
        Advance(.0625f);
        Act(EKeys::SpaceBar);
        break;
    case 15:
        if (Directing() || !Matches(Directed) || !RibVisible() || SelectedFrond()->Owner ||
            Frame.Tick != 12585 || Frame.Get(Finn) || !bFreeze)
            return Fail(TEXT("release changed the held composition"));
        Photo(TEXT("Joined.png"));
        break;
    case 16:
        Caller = PlayerView.Capture();
        if (!Click(EKeys::Comma)) return Fail(TEXT("explicit restart on joined frond"));
        break;
    case 17:
        if (!Directing() || !RibVisible()) return Fail(TEXT("joined frond after restart"));
        Act(EKeys::Comma);
        break;
    case 18:
        if (!Matches(Caller) || Simulation.Cursor() != 12585. || Directing())
            return Fail(TEXT("return rewound live time or lost the lens"));
        Act(EKeys::Comma);
        break;
    case 19:
        if (!Directing()) return Fail(TEXT("watch joined frond"));
        Directed = PlayerView.Capture();
        KeyEvent(EKeys::MiddleMouseButton, IE_Pressed, 1.f);
        KeyEvent(EKeys::MouseX, IE_Axis, 32.f);
        break;
    case 20:
        Inputs(.125f);
        KeyEvent(EKeys::MiddleMouseButton, IE_Released, 0.f);
        break;
    case 21:
        if (Directing() || Matches(Directed) || WatchMode() != EMode::FreeRoam)
            return Fail(TEXT("middle drag takeover"));
        Caller = PlayerView.Capture();
        Photo(TEXT("Manual.png"));
        break;
    case 22:
        if (Directing() || !Matches(Caller) || !Click(EKeys::Comma))
            return Fail(TEXT("delayed movement after manual takeover"));
        break;
    case 23:
        Caller = PlayerView.Capture();
        if (!Directing() || !Click(EKeys::Enter) || !Investigation || !JustNow || Directing())
            return Fail(TEXT("Look closer did not take over"));
        break;
    case 24:
        Act(EKeys::Escape);
        if (Investigation || JustNow || Directing())
            return Fail(TEXT("observation return resumed direction"));
        break;
    case 25:
        if (!Matches(Caller) || Directing()) return Fail(TEXT("observation moved the held view"));
        Act(EKeys::Comma);
        break;
    case 26:
        if (!Directing()) return Fail(TEXT("watch before Guide"));
        Caller = PlayerView.Capture();
        Act(EKeys::Zero);
        if (Directing() || !GuideOpen()) return Fail(TEXT("Guide did not take over"));
        break;
    case 27:
        Act(EKeys::Escape);
        if (GuideOpen() || Directing()) return Fail(TEXT("Guide dismissal resumed direction"));
        break;
    case 28:
        if (Directing() || !Matches(Caller)) return Fail(TEXT("Guide moved the held view"));
        Act(EKeys::Comma);
        break;
    case 29:
        Caller = PlayerView.Capture();
        Act(EKeys::F8);
        if (Directing() || !bPhoto || !FScreenshotRequest::IsScreenshotRequested())
            return Fail(TEXT("photo did not take over"));
        break;
    case 30:
        if (Directing() || !Matches(Caller)) return Fail(TEXT("photo drift"));
        Act(EKeys::Comma);
        break;
    case 31:
        Caller = PlayerView.Capture();
        Act(EKeys::C);
        if (Directing() || !Orbiting()) return Fail(TEXT("manual orbit did not take over"));
        Act(EKeys::C);
        if (Orbiting() || Directing()) return Fail(TEXT("leaving orbit resumed direction"));
        break;
    default:
    {
        if (Directing() || !Matches(Caller) || !bFreeze || Rate != 1. || Frame.Tick != 12585 ||
            Simulation.StateHash() != 884318756u || Simulation.TideHash() != 1857522478u)
            return Fail(TEXT("delayed cut or native change"));
        const FString Report = FString::Printf(TEXT("LUMEN_DIRECTOR_DONE seed=%u tick=%d world=%u tide=%u"),
            Frame.Seed, Frame.Tick, Simulation.StateHash(), Simulation.TideHash());
        if (!FFileHelper::SaveStringToFile(Report, *FPaths::Combine(Folder, TEXT("Verified.txt"))))
            return Fail(TEXT("verification record"));
        UE_LOG(LogTemp, Display, TEXT("%s"), *Report);
        FPlatformMisc::RequestExit(false);
        return;
    }
    }
    ++Capture;
}
