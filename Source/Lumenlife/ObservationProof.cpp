#include "Landfall.h"
#include "ObservationSession.h"
#include "GuideHost.h"
#include "ExplorerHost.h"
#include "FrondSession.h"
#include "PlaceView.h"
#include "Camera/CameraComponent.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// -LumeProof -LumeObservationProof. Pick from last paint's live hit grid.
void ALumeStage::ObservationTest()
{
    using LumeObservation::EPanel;
    if (Draws < 45 || FScreenshotRequest::IsScreenshotRequested()) return;
    const FString Folder = FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Observation"));
    const auto Fail = [&](const TCHAR* Reason){
        const FString Error = FString::Printf(TEXT("LUMEN_OBSERVATION_FAILED step=%d %s"),Capture,Reason);
        FFileHelper::SaveStringToFile(Error,*FPaths::Combine(Folder,TEXT("Failure.txt")));
        UE_LOG(LogTemp,Error,TEXT("%s"),*Error);
        FPlatformMisc::RequestExitWithStatus(false,9);
    };
    const auto Click = [&](FKey Key){
        for (const auto& Hit : Hits)
        {
            if (Hit.Key != Key) continue;
            const auto Point = Hit.Area.GetCenter();
            if (PickAction(float(Point.X),float(Point.Y)) != Key) continue;
            Act(Key);
            return true;
        }
        return false;
    };
    const auto ShotOf = [&](const TCHAR* Name){
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(Folder,Name),false,false);
    };
    const auto On = [&](EPanel Page){
        return JustNow && Investigation && Investigation->Route.Page.Panel == Page;
    };
    static LumeWatch::TCamera<FTransform>::FSnapshot View;
    static uint32 World = 0, Tide = 0;
    const auto Held = [&]{
        const auto& Post = Lens->PostProcessSettings;
        return Lens->GetComponentTransform().Equals(View.Lens.World,1.e-6)
            && Lens->FieldOfView == View.Lens.Fov && Post.AutoExposureBias == View.Lens.ExposureBias
            && Post.DepthOfFieldFocalDistance == View.Lens.FocalDistance && Post.DepthOfFieldFstop == View.Lens.Aperture;
    };
    switch (Capture)
    {
    case 0:
        if (!IFileManager::Get().MakeDirectory(*Folder,true) || Simulation.Frame.Seed != 71003)
            return Fail(TEXT("fixture"));
        Simulation.Seek(13894.25);
        Simulation.Render();
        InspectLife(148);
        Rate = 3.;
        break;
    case 1:
        World = Simulation.StateHash();
        Tide = Simulation.TideHash();
        View = PlayerView.Capture();
        if (Simulation.Frame.Focus != 148 || !View.HasLens || !Click(EKeys::Enter) || !On(EPanel::Card))
            return Fail(TEXT("visitor entry"));
        break;
    case 2:
        if (!Click(EKeys::Q) || !FrondPicker || !FrondPicker->Choices.Overlap) return Fail(TEXT("chooser"));
        Act(EKeys::Down);
        Act(EKeys::Up);
        if (Simulation.Frame.Focus != 148 || !Held()) return Fail(TEXT("preview changed the view"));
        break;
    case 3:
        ShotOf(TEXT("01-chooser.png"));
        break;
    case 4:
        Act(EKeys::Escape);
        Act(EKeys::Tab);
        Act(EKeys::Enter);
        if (!On(EPanel::Evidence) || Investigation->Route.Record.Placement.Frond.Piece != 118)
            return Fail(TEXT("keyboard evidence"));
        break;
    case 5:
        if (!Click(EKeys::F) || Investigation->Route.Record.Subject.Piece != 118) return Fail(TEXT("frond link"));
        break;
    case 6:
        if (!Click(EKeys::Y) || !On(EPanel::Source)) return Fail(TEXT("source"));
        break;
    case 7:
        if (!Click(EKeys::K) || !GuideOpen() || Guide->Shelf.Subject.Kind != LumeGuide::ESubject::Piece
            || Guide->Shelf.Subject.Key != 118 || Guide->Shelf.Life || Guide->CanLoad)
            return Fail(TEXT("selected frond in guide"));
        Act(EKeys::N);
        if (!Guide->Shelf.Entry() || Guide->Shelf.Entry()->Born != 4058 || Guide->Shelf.Entry()->Revision != 2)
            return Fail(TEXT("keep verified placement"));
        Act(EKeys::Escape);
        Act(EKeys::Escape);
        if (GuideOpen() || !On(EPanel::Source) || !Held() || Simulation.Cursor() != 13894.25)
            return Fail(TEXT("return from frond page"));
        ShotOf(TEXT("02-placement.png"));
        break;
    case 8:
        if (!Click(EKeys::M) || !On(EPanel::Timeline) || Simulation.Frame.Tick != 12585
            || Investigation->Route.Record.Placement.Visitor) return Fail(TEXT("placement cutoff"));
        break;
    case 9:
        if (!Click(EKeys::Left) || Investigation->Route.Record.Placement.Holder != 105
            || Investigation->Route.Record.Placement.Revision != 1) return Fail(TEXT("prior grip"));
        break;
    case 10:
        Act(EKeys::Escape);
        Act(EKeys::Escape);
        if (!On(EPanel::Evidence) || Simulation.Cursor() != 13894.25 || !Held()) return Fail(TEXT("timeline return"));
        break;
    case 11:
        if (!Click(EKeys::F7) || !Mapping()) return Fail(TEXT("Places entry"));
        break;
    case 12:
    {
        if (!Places || Places->Reader->Failed) return Fail(TEXT("Places unavailable"));
        if (!Places->Reader->Book.Ready) return;
        const auto& Choice = Places->Selection;
        const auto* Site = Choice.Current(Places->Reader->Book);
        if (!Site || Site->Uses[Choice.Visit].Id != 148 || Site->Uses[Choice.Visit].Tick != 13894
            || Site->Uses[Choice.Visit].Piece != 118) return Fail(TEXT("wrong site or visitor"));
        ShotOf(TEXT("03-visit.png"));
        break;
    }
    case 13:
        Act(EKeys::Escape);
        break;
    case 14:
        if (!On(EPanel::Evidence) || !Click(EKeys::V) || Simulation.Frame.Focus != 148)
            return Fail(TEXT("meet visitor"));
        break;
    case 15:
        if (!Click(EKeys::F5) || !Explorer || Explorer->Model->State.Selected != 148
            || Explorer->Model->Entry != 13894) return Fail(TEXT("dated family"));
        break;
    case 16:
    {
        auto& Slate = FSlateApplication::Get();
        const FKeyEvent Event(EKeys::F5,FModifierKeysState(),0,false,0,0);
        Slate.ProcessKeyDownEvent(Event);
        Slate.ProcessKeyUpEvent(Event);
        break;
    }
    case 17:
        if (Explorer) return Fail(TEXT("family did not close"));
        break;
    case 18:
        if (!On(EPanel::Evidence) || !Click(EKeys::K) || !GuideOpen() || Guide->Shelf.Life != 148)
            return Fail(TEXT("keep visitor"));
        Act(EKeys::Escape);
        if (GuideOpen() || !On(EPanel::Evidence) || !Held() || Simulation.Cursor() != 13894.25)
            return Fail(TEXT("return to visitor"));
        Act(EKeys::Z);
        Act(EKeys::Z);
        if (SessionNotes->Entries.size() != 1 || SessionNotes->Entries.front().Record.Subject.Life != 148)
            return Fail(TEXT("duplicate keep"));
        Act(EKeys::BackSpace);
        break;
    case 19:
        if (JustNow || Investigation || !Held() || !bFreeze || Rate != 3. || Simulation.Frame.Focus != 148
            || Simulation.Cursor() != 13894.25 || Simulation.StateHash() != World || Simulation.TideHash() != Tide)
            return Fail(TEXT("exact visitor return"));
        Act(EKeys::Enter);
        Act(EKeys::P);
        if (!On(EPanel::Kept)) return Fail(TEXT("session recall"));
        ShotOf(TEXT("04-kept.png"));
        break;
    case 20:
        Act(EKeys::BackSpace);
        Visit(709,9600,false,true);
        Simulation.Seek(9465.375);
        Simulation.Render();
        InspectLife(121);
        bFreeze = true;
        bHiddenUI = true;
        break;
    case 21:
        View = PlayerView.Capture();
        Act(EKeys::Enter);
        Act(EKeys::W);
        if (!On(EPanel::Evidence) || Investigation->Route.Record.Beat.Kind != LL_BUD || !SessionNotes->Entries.empty())
            return Fail(TEXT("birth and new run"));
        Act(EKeys::K);
        if (!GuideOpen() || Guide->Shelf.Subject.Kind != LumeGuide::ESubject::Event
            || Guide->Shelf.Subject.Key != Investigation->Route.Record.Ordinal || Guide->Shelf.Size())
            return Fail(TEXT("birth encounter in guide"));
        Act(EKeys::Escape);
        if (!On(EPanel::Evidence) || !Held() || Simulation.Cursor() != 9465.375)
            return Fail(TEXT("return from encounter"));
        break;
    case 22:
        if (!Click(EKeys::A) || !Wild.Open || !Wild.Choices.IsValidIndex(Wild.Index)
            || Wild.Choices[Wild.Index].A != 121 || Wild.Choices[Wild.Index].Tick != 9465)
            return Fail(TEXT("atlas birth"));
        break;
    case 23:
        Act(EKeys::Escape);
        break;
    case 24:
        if (!On(EPanel::Evidence) || !Click(EKeys::PageUp) || Simulation.Frame.Get(121)
            || Investigation->Route.Record.Present) return Fail(TEXT("future life at earlier tick"));
        break;
    case 25:
        Act(EKeys::BackSpace);
        break;
    default:
    {
        if (JustNow || Investigation || !Held() || !bFreeze || !bHiddenUI || Simulation.Frame.Focus != 121
            || Simulation.Cursor() != 9465.375 || Simulation.Present() != 9600) return Fail(TEXT("paused rewind return"));
        const FString Report = TEXT("LUMEN_OBSERVATION_DONE sea=71003 piece=118 visitor=148 birth=121 frames=4");
        if (!FFileHelper::SaveStringToFile(Report,*FPaths::Combine(Folder,TEXT("Verified.txt")))) return Fail(TEXT("receipt"));
        UE_LOG(LogTemp,Display,TEXT("%s"),*Report);
        FPlatformMisc::RequestExit(false);
        return;
    }
    }
    ++Capture;
}
