#include "Landfall.h"
#include "HabitControls.h"
#include "GuideHost.h"
#include "Camera/CameraComponent.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// -LumeProof -LumeHabitProof. Read the previous draw's actual hit rectangles.
// Only the host date and speed are supplied. All study changes go through Act.
void ALumeStage::HabitTest()
{
    using LumeHabit::EPage;
    if (FScreenshotRequest::IsScreenshotRequested() || Draws < (Capture ? 6 : 45))
        return;
    Draws = 0;
    const FString Folder = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("HabitProof")));
    const auto Fail = [&](const TCHAR* Reason)
    {
        const FString Message = FString::Printf(TEXT("LUMEN_HABIT_FAILED step=%d %s"), Capture, Reason);
        FFileHelper::SaveStringToFile(Message, *FPaths::Combine(Folder, TEXT("Failure.txt")));
        UE_LOG(LogTemp, Error, TEXT("%s"), *Message);
        FPlatformMisc::RequestExitWithStatus(false, 9);
    };
    const auto Click = [&](FKey Code)
    {
        for (const auto& Hit : Hits)
        {
            if (Hit.Key != Code) continue;
            const FVector2D Point = Hit.Area.GetCenter();
            const FKey Found = PickAction(float(Point.X), float(Point.Y));
            if (Found != Code) return false;
            Act(Found);
            return true;
        }
        return false;
    };
    const auto ShotOf = [&](const TCHAR* Name)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(Folder, Name), false, false);
    };
    static FGuid Run;
    static uint32 World, Tide;
    static int32 Focus, MenuIndex, MenuSize;
    static LumeWatch::TCamera<FTransform>::FSnapshot Saved;
    const auto Unchanged = [&]()
    {
        const auto& Optics = Lens->PostProcessSettings;
        return Simulation.Ledger.RunId() == Run && Simulation.StateHash() == World && Simulation.TideHash() == Tide
            && Simulation.Present() == 416 && Simulation.Cursor() == 385.5 && Simulation.InPast()
            && Simulation.Frame.Focus == Focus && Simulation.Frame.Seed == 709 && Rate == 3.
            && WatchMode() == Saved.Mode && Saved.HasLens && Lens->GetComponentTransform().Equals(Saved.Lens.World, 1.e-6)
            && Lens->FieldOfView == Saved.Lens.Fov && Optics.DepthOfFieldFocalDistance == Saved.Lens.FocalDistance
            && Optics.DepthOfFieldFstop == Saved.Lens.Aperture && Optics.AutoExposureBias == Saved.Lens.ExposureBias;
    };
    if (Capture > 1 && (!Unchanged() || !bLibrary || !bFreeze || !bSavedPause ||
        SeaIndex != MenuIndex || Seas.Num() != MenuSize || ReplaceAction.IsValid()))
        return Fail(TEXT("changed world, lens or menu"));
    if (Capture >= 3 && Capture <= 7 && !Habit)
        return Fail(TEXT("recording closed unexpectedly"));
    switch (Capture)
    {
    case 0:
    {
        if (!IFileManager::Get().MakeDirectory(*Folder, true) || Simulation.Present() != 416)
            return Fail(TEXT("host setup"));
        const uint32 Live = Simulation.StateHash();
        Act(EKeys::Home);
        Act(EKeys::A);
        if (!Habit || bSavedPause || !bFreeze) return Fail(TEXT("running host pause"));
        Act(EKeys::Escape);
        if (Habit || !bLibrary || !bFreeze) return Fail(TEXT("running host menu"));
        Act(EKeys::Home);
        if (bFreeze || bLibrary || Simulation.StateHash() != Live) return Fail(TEXT("running host resume"));
        Simulation.Seek(385.5);
        Simulation.Render();
        Rate = 3.;
        bFreeze = true;
        Act(EKeys::Home);
        break;
    }
    case 1:
        Saved = PlayerView.Capture();
        Run = Simulation.Ledger.RunId();
        World = Simulation.StateHash();
        Tide = Simulation.TideHash();
        Focus = Simulation.Frame.Focus;
        MenuIndex = SeaIndex;
        MenuSize = Seas.Num();
        if (!bLibrary || !Unchanged()) return Fail(TEXT("Worlds entry"));
        Act(EKeys::N);
        Act(EKeys::A);
        if (Habit || ReplaceAction != EKeys::N) return Fail(TEXT("replacement prompt bypassed"));
        Act(EKeys::Escape);
        ShotOf(TEXT("Worlds.png"));
        break;
    case 2:
        if (!Click(EKeys::A) || !Habit || Habit->Index() || Habit->Page() != EPage::Recording)
            return Fail(TEXT("recording entry"));
        ShotOf(TEXT("Recording.png"));
        break;
    case 3:
        if (!Click(EKeys::Right) || Habit->Current().Tick != 1222 || Habit->Current().Score() != -1)
            return Fail(TEXT("contrary approach"));
        Act(EKeys::C);
        if (Habit->Page() != EPage::Cue || Habit->Current().WithoutLight <= 0)
            return Fail(TEXT("cue reversal"));
        ShotOf(TEXT("Reversal.png"));
        break;
    case 4:
        if (!Click(LumeHabit::ApproachKey(5)) || Habit->Current().Tick != 1792 || !Click(EKeys::W)
            || Habit->Page() != EPage::Weights || Habit->Current().Birth >= 0)
            return Fail(TEXT("first later turn"));
        ShotOf(TEXT("Birth.png"));
        break;
    case 5:
        Act(EKeys::Right);
        if (Habit->Current().Tick != 1870 || Habit->Current().LightSlot != 82 ||
            !Click(EKeys::C) || Habit->Page() != EPage::Cue || Habit->Current().WithoutLight <= 0)
            return Fail(TEXT("second later turn"));
        ShotOf(TEXT("Removed.png"));
        break;
    case 6:
        if (!Click(EKeys::D) || Habit->Page() != EPage::Delay) return Fail(TEXT("delayed comparison"));
        Act(EKeys::S);
        Act(EKeys::N);
        Act(EKeys::Eight);
        Act(EKeys::Zero);
        Act(EKeys::Period);
        Act(EKeys::Comma);
        Act(EKeys::Nine);
        Act(EKeys::Enter);
        if (!Habit || Habit->Page() != EPage::Delay || Habit->Index() != 6 ||
            CanOpenGuide() || GuideOpen() || Directing() || FrondPicker || JustNow || Investigation ||
            Revisit || FastTravel.Active() || ReplaceAction.IsValid())
            return Fail(TEXT("input leaked"));
        ShotOf(TEXT("Delay.png"));
        break;
    case 7:
        if (!Click(EKeys::R) || Habit->Index() != 6 || !Click(EKeys::Left) || Habit->Index() != 5 ||
            !Click(EKeys::Escape) || Habit || !bLibrary || !Unchanged())
            return Fail(TEXT("pointer return"));
        ShotOf(TEXT("Return.png"));
        break;
    case 8:
        if (!Click(EKeys::Zero) || !GuideOpen() || Habit)
            return Fail(TEXT("Guide unavailable after returning to Worlds"));
        break;
    case 9:
        if (!Click(EKeys::A) || Habit || !GuideOpen() || !Guide->Shelf.All)
            return Fail(TEXT("Guide lost its All pages shortcut"));
        Act(EKeys::Escape);
        if (GuideOpen() || !bLibrary || !Unchanged())
            return Fail(TEXT("Guide return"));
        break;
    case 10:
        Act(EKeys::A);
        if (!Habit || Habit->Index() || Habit->Page() != EPage::Recording) return Fail(TEXT("keyboard reopen"));
        Act(EKeys::Left);
        Act(EKeys::Tab);
        if (Habit->Index() != 6 || Habit->Page() != EPage::Weights) return Fail(TEXT("keyboard comparison"));
        Act(EKeys::Escape);
        if (Habit || !bLibrary || !Unchanged()) return Fail(TEXT("keyboard return"));
        break;
    default:
    {
        Act(EKeys::Home);
        if (bLibrary || !bFreeze || !Unchanged()) return Fail(TEXT("world return"));
        const FString Report = FString::Printf(
            TEXT("LUMEN_HABIT_DONE seed=709 tick=385.5 world=%u tide=%u recording=71001 id=8 turns=7"), World, Tide);
        if (!FFileHelper::SaveStringToFile(Report, *FPaths::Combine(Folder, TEXT("Verified.txt"))))
            return Fail(TEXT("verification receipt"));
        UE_LOG(LogTemp, Display, TEXT("%s"), *Report);
        FPlatformMisc::RequestExit(false);
        return;
    }
    }
    ++Capture;
}
