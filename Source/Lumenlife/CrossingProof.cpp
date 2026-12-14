#include "Landfall.h"
#include "CrossingPanel.h"
#include "Camera/CameraComponent.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Use the same menu, hit areas and branch changes available in play.
// Return to a fractional rewind cursor with the original sea intact.
void ALumeStage::CrossingTest()
{
    const FString Dir=FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("CrossingStudy")));
    const auto Fail=[&](const TCHAR* Why){
        const FString Error=FString::Printf(TEXT("Step %d, tick %d, %s"),Capture,Passage?Passage->Tick():-1,Why);
        FFileHelper::SaveStringToFile(Error,*FPaths::Combine(Dir,TEXT("Failure.txt")));
        UE_LOG(LogTemp,Error,TEXT("%s"),*Error);
        FPlatformMisc::RequestExitWithStatus(false,8);
    };
    if(FScreenshotRequest::IsScreenshotRequested()){Draws=0;return;}
    if(Capture!=26&&Draws<(Capture?6:60))return;
    if(Passage&&!Passage->Active()&&Capture!=2){
        if(Draws>650)return Fail(TEXT("Replay timeout"));
        return;
    }
    Draws=0;
    const auto Click=[&](FKey K){
        for(const auto& H:Hits)if(H.Key==K){
            const auto P=H.Area.GetCenter();
            if(PickAction(P.X,P.Y)==K){Act(K);return true;}
        }
        return false;
    };
    const auto Snap=[&](const TCHAR* Name){
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(Dir,FString(Name)+TEXT(".png")),false,false);
    };
    static uint32 World,Tide;
    static int32 Focus,Event;
    static double Speed;
    static FGuid Run;
    static FTransform Pose;
    static bool Mute;
    if(Capture>0&&(Simulation.Frame.Focus!=Focus||Simulation.Present()!=9700||Simulation.Cursor()!=9600.375||
       Simulation.StateHash()!=World||Simulation.TideHash()!=Tide||Simulation.Ledger.RunId()!=Run||
       bSilent!=Mute||Rate!=Speed||!bFreeze||!bLibrary))return Fail(TEXT("Host changed"));
    if(Capture>=4&&Capture<=25&&(!Passage||!Passage->HasFrame()))return Fail(TEXT("Missing traveller"));
    switch(Capture++){
    case 0:
        IFileManager::Get().MakeDirectory(*Dir,true);
        Simulation.Seek(9700);Simulation.Seek(9600.375);Simulation.Render();
        Act(EKeys::Home);Focus=Simulation.Frame.Focus;World=Simulation.StateHash();Tide=Simulation.TideHash();
        Run=Simulation.Ledger.RunId();Mute=bSilent;Speed=Rate;
        Snap(TEXT("Menu"));break;
    case 1:
        if(!Click(EKeys::H)||!Passage||Flow)return Fail(TEXT("Study entry"));
        break;
    case 2:
        if(!Passage||Passage->Active())return Fail(TEXT("Loading state"));
        Act(EKeys::Escape);break;
    case 3:
        Pose=Lens->GetComponentTransform();
        if(Passage||!Click(EKeys::H))return Fail(TEXT("Cancel and reopen"));
        break;
    case 4:
        Event=Passage->Location().Event;
        if(Passage->FreeView()||Passage->Tick()!=Passage->Location().First||
           Passage->Frame().Actual.TrailCount||Passage->Frame().Free.OutcomeTick)
            return Fail(TEXT("Start"));
        Snap(TEXT("Start"));break;
    case 5:
        for(int T=Passage->Tick();T<Event;T++)Act(EKeys::Right);
        break;
    case 6:
        if(Passage->Tick()!=Event||Passage->Frame().Actual.Relief<=0||Passage->Frame().Free.Relief!=0||
           Passage->Frame().Actual.Energy<=0||!Passage->Frame().Touches(184))return Fail(TEXT("First bearing"));
        Snap(TEXT("Contact"));break;
    case 7:
        if(!Click(EKeys::V)||!Passage->Overhead())return Fail(TEXT("Overhead"));
        Snap(TEXT("Above"));break;
    case 8:
        if(!Click(EKeys::C)||!Passage->FreeView()||Passage->Tick()!=Event)return Fail(TEXT("Switch"));
        Snap(TEXT("Copy"));break;
    case 9:
        if(!Passage->Frame().FreeView||Passage->Frame().Selected().Relief!=0)return Fail(TEXT("Copy moved"));
        Act(EKeys::Two);Act(EKeys::SpaceBar);break;
    case 10:
        if(!Passage->AtEnd()){--Capture;return;}
        if(Passage->Running()||Passage->Frame().Free.SupportedPassage()||Passage->Frame().Actual.SupportedPassage()||
           Passage->Frame().Actual.OutcomeTick!=23781||Passage->Frame().Free.OutcomeTick!=23783||
           Passage->Frame().Actual.Outcome!=LumeCrossing::EOutcome::Crossed||
           Passage->Frame().Actual.Energy>=Passage->Frame().Free.Energy)return Fail(TEXT("Comparison"));
        Snap(TEXT("Route"));break;
    case 11:
        for(int T=Passage->Tick();T>=Event;T--)Act(EKeys::Left);
        break;
    case 12:
        if(Passage->Tick()!=Event-1||Passage->Frame().Free.OutcomeTick>Event-1||
           !Click(EKeys::Tab))return Fail(TEXT("Rewind or next"));
        break;
    case 13:
        if(Passage->Location().Event==Event||Passage->FreeView()||Passage->Frame().Actual.TrailCount)
            return Fail(TEXT("Stale route"));
        Snap(TEXT("Second"));break;
    case 14:
        for(int T=Passage->Tick();T<Passage->Location().Last;T++)Act(EKeys::Right);
        break;
    case 15:
        if(!Passage->AtEnd()||Passage->Frame().Actual.Holding!=173||
           Passage->Frame().Actual.Outcome!=LumeCrossing::EOutcome::AlongBank||
           Passage->Frame().Actual.Energy<=Passage->Frame().Free.Energy||
           Passage->Frame().Actual.OutcomeTick!=10414||Passage->Frame().Free.OutcomeTick!=10414)
            return Fail(TEXT("Second route"));
        Snap(TEXT("Arrival"));break;
    case 16:
        Act(EKeys::Tab);break;
    case 17:
        Act(EKeys::V);
        for(int T=Passage->Tick();T<Passage->Location().Last;T++)Act(EKeys::Right);
        break;
    case 18:
        if(Passage->Frame().Actual.Outcome!=LumeCrossing::EOutcome::TurnedBack||
           Passage->Frame().Actual.OutcomeTick!=7219||Passage->Frame().Free.OutcomeTick!=7220||
           Passage->Frame().Actual.Holding!=93)return Fail(TEXT("Return to same bank"));
        Snap(TEXT("Retreat"));break;
    case 19:
        Act(EKeys::Tab);break;
    case 20:
        Act(EKeys::V);
        for(int T=Passage->Tick();T<Passage->Location().Last;T++)Act(EKeys::Right);
        break;
    case 21:
        if(Passage->Frame().Actual.OutcomeTick!=26570||Passage->Frame().Free.OutcomeTick!=26570||
           Passage->Frame().Actual.Outcome!=LumeCrossing::EOutcome::Crossed)return Fail(TEXT("Same arrival"));
        Snap(TEXT("SameTime"));break;
    case 22:
        Act(EKeys::Tab);break;
    case 23:
        Act(EKeys::V);
        for(int T=Passage->Tick();T<17662;T++)Act(EKeys::Right);
        break;
    case 24:
        if(Passage->Frame().Actual.SupportedPassage()||Passage->Frame().Actual.OutcomeTick!=17661||
           Passage->Frame().Free.OutcomeTick!=17662)return Fail(TEXT("Partial passage"));
        Snap(TEXT("Partial"));break;
    case 25:
        Act(EKeys::End);break;
    case 26:
        if(Passage||CrossingStudy||!Pose.Equals(Lens->GetComponentTransform()))return Fail(TEXT("Return"));
        if(!Simulation.Library().IsEmpty())return Fail(TEXT("Unexpected save"));
        if(!FFileHelper::SaveStringToFile(TEXT("PASS FOOTING"),*FPaths::Combine(Dir,TEXT("Verified.txt"))))
            return Fail(TEXT("Proof output"));
        FPlatformMisc::RequestExitWithStatus(false,0);break;
    default:break;
    }
}
