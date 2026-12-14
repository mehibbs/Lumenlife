#include "Landfall.h"
#include "FlowPanel.h"
#include "Camera/CameraComponent.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Enter through Home with a fractional cursor behind live time. Especially
// at the end of a trial, changing copies must never seek the player's world.
void ALumeStage::FlowTest()
{
    using namespace LumeFlow;
    const FString Dir=FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("DriftStudy")));
    const auto Fail=[&](const TCHAR* Why){
        const FString Error=FString::Printf(TEXT("Step %d, tick %d, %s"),Capture,Flow?Flow->Tick():-1,Why);
        FFileHelper::SaveStringToFile(Error,*FPaths::Combine(Dir,TEXT("Failure.txt")));
        UE_LOG(LogTemp,Error,TEXT("%s"),*Error);
        FPlatformMisc::RequestExitWithStatus(false,8);
    };
    if(FScreenshotRequest::IsScreenshotRequested()){Draws=0;return;}
    // Inspect the first frame back, before the ordinary camera can ease
    // toward the animal behind the open world menu.
    if(Capture!=31&&Draws<(Capture?6:60))return;
    if(Flow&&!Flow->Active()&&Capture!=2){
        if(Draws>600)return Fail(TEXT("Replay timeout"));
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
    static int32 Focus,Event,Seed;
    static uint32 World,Tide;
    static FGuid Run;
    static FTransform Pose;
    static bool Mute;
    static double Speed;
    if(Capture>0&&(Simulation.Frame.Focus!=Focus||Simulation.Present()!=9700||Simulation.Cursor()!=9600.375||
         Simulation.StateHash()!=World||Simulation.TideHash()!=Tide||Simulation.Ledger.RunId()!=Run||
         bSilent!=Mute||Rate!=Speed||!bFreeze||!bLibrary))return Fail(TEXT("Host changed"));
    if(Capture>=4&&Capture<=30&&(!Flow||!Flow->HasFrame()))return Fail(TEXT("Missing projected frame"));
    switch(Capture++){
    case 0:
        IFileManager::Get().MakeDirectory(*Dir,true);
        Simulation.Seek(9700);Simulation.Seek(9600.375);Simulation.Render();
        Act(EKeys::Home);
        Focus=Simulation.Frame.Focus;World=Simulation.StateHash();Tide=Simulation.TideHash();
        Run=Simulation.Ledger.RunId();Mute=bSilent;Speed=Rate;
        Snap(TEXT("Menu"));break;
    case 1:
        if(!Click(EKeys::G)||!Flow)return Fail(TEXT("Drift study entry"));
        break;
    case 2:
        if(!Flow||Flow->Active())return Fail(TEXT("Loading state"));
        Act(EKeys::Escape);break;
    case 3:
        Pose=Lens->GetComponentTransform();
        if(Flow||!Click(EKeys::G))return Fail(TEXT("Cancel and reopen"));
        break;
    case 4:
        if(Flow->FreeView()||Flow->Tick()!=Flow->Location().First||Flow->Frame().Actual.State!=EState::Moving)
            return Fail(TEXT("Incoming light"));
        Event=Flow->Location().Event;Seed=Flow->Location().Sea.Seed;
        Snap(TEXT("Approach"));break;
    case 5:
        for(int T=Flow->Tick();T<Event;T++)Act(EKeys::Right);
        break;
    case 6:
        if(Flow->Tick()!=Event||!Flow->Frame().ContactPiece||!Flow->Frame().HasFlow)
            return Fail(TEXT("Contact"));
        Snap(TEXT("Contact"));break;
    case 7:
        if(!Click(EKeys::V)||!Flow->Overhead())return Fail(TEXT("Bank to overhead"));
        Snap(TEXT("Above"));break;
    case 8:
        if(!Click(EKeys::C)||!Flow->FreeView()||Flow->Tick()!=Event)return Fail(TEXT("Matched copy"));
        Snap(TEXT("Copy"));break;
    case 9:
        if(!Flow->Frame().FreeView||Flow->Frame().ContactPiece)return Fail(TEXT("Mask"));
        Act(EKeys::Two);Act(EKeys::SpaceBar);break;
    case 10:
        if(!Flow->AtEnd()){--Capture;return;}
        if(Flow->Running()||Flow->Tick()!=Event+95)return Fail(TEXT("End of comparison"));
        if(Flow->Frame().Actual.State!=EState::Uneaten||Flow->Frame().Free.State!=EState::Uneaten||
           Flow->Frame().Free.Position.X==Flow->Frame().Actual.Position.X)return Fail(TEXT("Retention"));
        Snap(TEXT("CopyEnd"));break;
    case 11:
        Act(EKeys::C);
        if(Flow->FreeView()||!Flow->AtEnd())return Fail(TEXT("Same end tick"));
        Snap(TEXT("OriginalEnd"));break;
    case 12:
        for(int T=Flow->Tick();T>=Event;T--)Act(EKeys::Left);
        break;
    case 13:
        if(Flow->Frame().Tick!=Event-1||Flow->Frame().Actual.EndTick||Flow->Frame().Free.EndTick)
            return Fail(TEXT("Future visible"));
        if(!Click(EKeys::Tab))return Fail(TEXT("Switch"));
        break;
    case 14:
        if((Flow->Location().Event==Event&&int32(Flow->Location().Sea.Seed)==Seed)||
           Flow->Tick()!=Flow->Location().First||Flow->FreeView())return Fail(TEXT("Stale study"));
        for(int T=Flow->Tick();T<Flow->Location().Event;T++)Act(EKeys::Right);
        break;
    case 15:
        Snap(TEXT("NextSite"));break;
    case 16:
        for(int T=Flow->Tick();T<8989;T++)Act(EKeys::Right);
        break;
    case 17:
        if(Flow->Tick()!=8989||Flow->Frame().Actual.Eater!=61||!Flow->Frame().Actual.Guest||
           Flow->Frame().Free.State!=EState::Moving)return Fail(TEXT("Earlier feeding"));
        Snap(TEXT("Guest"));break;
    case 18:
        Act(EKeys::Right);Act(EKeys::Right);break;
    case 19:
        if(Flow->Frame().Free.Eater!=61||Flow->Frame().Free.EndTick!=8991||
           Flow->Frame().Actual.Absorbed!=Flow->Frame().Free.Absorbed)return Fail(TEXT("Matched feeding"));
        Snap(TEXT("Both"));break;
    case 20:
        Act(EKeys::Tab);break;
    case 21:
        if(Flow->Location().Sea.Seed!=71001)return Fail(TEXT("Third sea"));
        for(int T=Flow->Tick();T<22502;T++)Act(EKeys::Right);
        break;
    case 22:
        if(Flow->Frame().Actual.Eater!=237||Flow->Frame().Free.Eater!=237||
           Flow->Frame().Actual.EndTick!=22501||Flow->Frame().Free.EndTick!=22502)
            return Fail(TEXT("Second guest"));
        Act(EKeys::Tab);break;
    case 23:
        if(Flow->Location().Sea.Seed!=709)return Fail(TEXT("Fourth sea"));
        for(int T=Flow->Tick();T<Flow->Location().Event;T++)Act(EKeys::Right);
        break;
    case 24:
        if(Flow->Frame().ContactPiece!=161||Flow->Location().Mover!=176)
            return Fail(TEXT("Last mover"));
        Act(EKeys::Tab);break;
    case 25:
        if(Flow->Location().Event!=17915)return Fail(TEXT("Opening site"));
        Act(EKeys::V);
        for(int T=Flow->Tick();T<17968;T++)Act(EKeys::Right);
        break;
    case 26:
        if(!Flow->Frame().HasGap||Flow->Frame().Pieces[1].Slot!=42||
           !FMath::IsNearlyEqual(Flow->Frame().Opening,23.803f,.01f)||
           !Flow->Frame().Actual.PresentAt(17968))return Fail(TEXT("Wet opening"));
        Snap(TEXT("Passage"));break;
    case 27:
        Act(EKeys::Tab);break;
    case 28:
        if(Flow->Location().Sea.Seed!=71024||Flow->Location().Mover!=262)return Fail(TEXT("Downstream site"));
        for(int T=Flow->Tick();T<Flow->Location().Last;T++)Act(EKeys::Right);
        break;
    case 29:
        if(Flow->Frame().Actual.State!=EState::Uneaten||Flow->Frame().Free.Eater!=303||
           Flow->Frame().Free.EndTick!=23580||!FMath::IsNearlyEqual(Flow->Frame().Free.Absorbed,12.76614f,.001f))
            return Fail(TEXT("Downstream loss"));
        Snap(TEXT("Downstream"));break;
    case 30:
        Act(EKeys::End);break;
    case 31:
        if(Flow||ShoreStudy)return Fail(TEXT("Study still open"));
        if(!Pose.Equals(Lens->GetComponentTransform()))return Fail(TEXT("Camera not restored"));
        if(!Simulation.Library().IsEmpty())return Fail(TEXT("Unexpected save"));
        if(!FFileHelper::SaveStringToFile(TEXT("PASS DRIFT"),*FPaths::Combine(Dir,TEXT("Verified.txt"))))
            return Fail(TEXT("Proof output"));
        FPlatformMisc::RequestExitWithStatus(false,0);break;
    default:break;
    }
}
