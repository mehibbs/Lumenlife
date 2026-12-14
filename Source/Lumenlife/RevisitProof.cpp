#include "Landfall.h"
#include "RevisitSession.h"
#include "Camera/CameraComponent.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// -LumeProof -LumeRevisitProof. Start in ordinary 71003 before Finn's
// release. Choose the rib, mark the place and leave it through player input.
void ALumeStage::RevisitTest()
{
    if (Draws < 45 || FScreenshotRequest::IsScreenshotRequested())
        return;
    const FString Folder = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Revisit"));
    const auto Fail = [&](const TCHAR* Reason)
    {
        const FString Detail = FString::Printf(TEXT("LUMEN_REVISIT_FAILED step=%d %s"), Capture, Reason);
        UE_LOG(LogTemp, Error, TEXT("%s"), *Detail);
        FFileHelper::SaveStringToFile(Detail, *FPaths::Combine(Folder, TEXT("Failure.txt")));
        FPlatformMisc::RequestExitWithStatus(false, 9);
    };
    const auto Click = [&](FKey Key)
    {
        for (const auto& Hit : Hits)
        {
            if (Hit.Key != Key)
                continue;
            const auto Centre = Hit.Area.GetCenter();
            const FKey Found = PickAction(float(Centre.X), float(Centre.Y));
            if (Found == Key)
            {
                Act(Found);
                return true;
            }
        }
        return false;
    };
    const auto Matches = [&](const auto& View)
    {
        const auto& Post = Lens->PostProcessSettings;
        return Lens->GetComponentTransform().Equals(View.World, 1.e-6) && Lens->FieldOfView == View.Fov
            && Post.DepthOfFieldFocalDistance == View.FocalDistance && Post.DepthOfFieldFstop == View.Aperture
            && Post.AutoExposureBias == View.ExposureBias;
    };
    const auto Photo = [&](const TCHAR* Name)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(Folder, Name), false, false);
    };
    const auto ShowReed = [&]() -> const LumeRevisit::FChange*
    {
        if (!Revisit || Revisit->Earlier)
            return nullptr;
        const auto& Changes = Revisit->Pair.Differences;
        for (size_t I = 0; I < Changes.size(); ++I)
        {
            const auto& Item = Changes[Revisit->Row];
            if (Item.Before.Slot == 118 && Item.Before.Born == 4058 && Item.After.Born == 4058)
                return &Item;
            Act(EKeys::Down);
        }
        return nullptr;
    };
    const auto& Frame = Simulation.Frame;
    static FRevisitMark SavedPlace;
    static LumeWatch::TCamera<FTransform>::FSnapshot Caller;
    static uint32 World = 0, Tide = 0;
    switch (Capture)
    {
    case 0:
        if (!IFileManager::Get().MakeDirectory(*Folder, true) || Frame.Seed != 71003 || Frame.Tick != 12584
            || !bFreeze || CanRevisit() || Simulation.StateHash() != 3372576946u || Simulation.TideHash() != 3923410349u)
            return Fail(TEXT("opening"));
        for (int32 I = 0; I < Frame.Bodies.Num() && Frame.Focus != 105; ++I)
            Act(EKeys::Tab);
        Act(EKeys::Nine);
        Act(EKeys::Enter);
        Act(EKeys::Five);
        break;
    case 1:
        if (!SelectedFrond() || SelectedFrond()->Id != 118 || !Click(EKeys::Six)
            || !ReadMarkedPlace(SavedPlace) || !Matches(SavedPlace.Lens))
            return Fail(TEXT("mark from Follow frond"));
        break;
    case 2:
        Act(EKeys::V);
        Act(EKeys::SpaceBar);
        Advance(.0625f);
        Act(EKeys::SpaceBar);
        break;
    case 3:
        Caller = PlayerView.Capture();
        if (Matches(SavedPlace.Lens) || Frame.Tick != 12585 || !Click(EKeys::Period))
            return Fail(TEXT("leave and revisit via the painted control"));
        break;
    case 4:
    {
        const auto* Change = ShowReed();
        if (!Change || Change->Moved() || !Change->Placement() || Change->After.Revision != 2
            || Change->Before.Holder != 105 || Change->After.Holder || Change->Before.Links == Change->After.Links
            || !Matches(SavedPlace.Lens) || Simulation.StateHash() != 884318756u || Simulation.TideHash() != 1857522478u)
            return Fail(TEXT("same centre and changed placement"));
        Photo(TEXT("Joined.png"));
        break;
    }
    case 5:
        if (!Click(EKeys::Left))
            return Fail(TEXT("earlier picture"));
        break;
    case 6:
        if (!Revisit || !Revisit->Earlier || Frame.Tick != 12584 || !Matches(SavedPlace.Lens)
            || Simulation.Present() != 12585 || Simulation.StateHash() != 3372576946u)
            return Fail(TEXT("matched earlier lens"));
        Photo(TEXT("Held.png"));
        break;
    case 7:
        if (!Click(EKeys::Escape))
            return Fail(TEXT("return from earlier picture"));
        break;
    case 8:
        if (Revisit || !Matches(Caller.Lens) || Frame.Tick != 12585 || !bFreeze
            || !Caller.Material.Same(PlayerView.State().Material))
            return Fail(TEXT("return to caller"));
        Act(EKeys::Left);
        break;
    case 9:
        if (CanRevisit() || Click(EKeys::Period))
            return Fail(TEXT("future mark visible in rewind"));
        Act(EKeys::Period);
        if (Revisit)
            return Fail(TEXT("future mark opened by keyboard"));
        Act(EKeys::End);
        Act(EKeys::SpaceBar);
        Observer->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Period, IE_Pressed, 1.f));
        break;
    case 10:
        Inputs(.125f);
        Observer->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Period, IE_Released, 0.f));
        if (!Revisit)
            return Fail(TEXT("keyboard revisit"));
        Act(EKeys::Enter);
        break;
    case 11:
        if (Revisit || !Matches(SavedPlace.Lens) || !bFreeze || WatchMode() != LumeWatch::EMode::StayHere)
            return Fail(TEXT("keep the marked lens"));
        Act(EKeys::Four);
        break;
    case 12:
        if (Frame.Tick < 16045)
        {
            Advance(float(FMath::Min(.25, (16045. - Simulation.Cursor()) / 160.)));
            return;
        }
        Act(EKeys::SpaceBar);
        World = Simulation.StateHash();
        Tide = Simulation.TideHash();
        Act(EKeys::Period);
        break;
    case 13:
    {
        const auto* Change = ShowReed();
        if (!Change || !Change->Moved() || Change->After.Revision != 3 || Change->After.Maker != 184
            || Change->After.Placed != 16045 || Frame.Tick != 16045 || !Matches(SavedPlace.Lens))
            return Fail(TEXT("later movement by Nola"));
        Photo(TEXT("Moved.png"));
        break;
    }
    case 14:
        Act(EKeys::Left);
        Act(EKeys::Escape);
        if (Frame.Tick != 16045 || Simulation.StateHash() != World || Simulation.TideHash() != Tide)
            return Fail(TEXT("native state after return"));
        Act(EKeys::Home);
        Act(EKeys::R);
        Act(EKeys::Enter);
        break;
    default:
    {
        if (Frame.Seed != 71003 || Frame.Tick != 0 || CanRevisit() || MarkedPlace || Revisit)
            return Fail(TEXT("same-seed restart kept the mark"));
        const FString Report = FString::Printf(TEXT("LUMEN_REVISIT_DONE seed=%u tick=16045 world=%u tide=%u"), Frame.Seed, World, Tide);
        if (!FFileHelper::SaveStringToFile(Report, *FPaths::Combine(Folder, TEXT("Verified.txt"))))
            return Fail(TEXT("verification record"));
        UE_LOG(LogTemp, Display, TEXT("%s"), *Report);
        FPlatformMisc::RequestExit(false);
        return;
    }
    }
    ++Capture;
}
