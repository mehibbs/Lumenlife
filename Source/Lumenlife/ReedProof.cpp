#include "Landfall.h"
#include "WithinReachPanel.h"
#include "Camera/CameraComponent.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Exercise the same input dispatch and drawing paths as the player. The
// enclosing proof runs in a separate user directory, with no player saves.
void ALumeStage::ReedTest()
{
    const FString Dir=FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("WithinReach")));
    const auto Fail=[&](const TCHAR* Why){
        const FString Error=FString::Printf(TEXT("Step %d, tick %d, %s"),Capture,Simulation.Frame.Tick,Why);
        FFileHelper::SaveStringToFile(Error,*FPaths::Combine(Dir,TEXT("Failure.txt")));
        UE_LOG(LogTemp,Error,TEXT("%s"),*Error);
        FPlatformMisc::RequestExitWithStatus(false,8);
    };
    if(FScreenshotRequest::IsScreenshotRequested()){Draws=0;return;}
    if(Draws<(Capture?6:60))return;
    if(Reach&&!Reach->View.Active()&&Capture!=2){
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
    static uint32 World,Tide;
    static int32 Focus,Live;
    static double Cursor,Speed;
    static FGuid Run;
    static FTransform CameraPose;
    static bool Silent;
    const auto Remember=[&](){
        World=Simulation.StateHash();Tide=Simulation.TideHash();Focus=Simulation.Frame.Focus;
        Live=Simulation.Present();Cursor=Simulation.Cursor();Speed=Rate;Run=Simulation.Ledger.RunId();
        CameraPose=Lens->GetComponentTransform();Silent=bSilent;
    };
    const auto Unchanged=[&](){
        return Simulation.StateHash()==World&&Simulation.TideHash()==Tide&&Simulation.Frame.Focus==Focus&&
            Simulation.Present()==Live&&Simulation.Cursor()==Cursor&&Simulation.Ledger.RunId()==Run&&
            Rate==Speed&&Silent==bSilent;
    };
    using namespace LumeReach;
    if(Capture>=3&&Capture<=16&&!Unchanged())return Fail(TEXT("Archive changed its host sea"));
    if(Capture>=4&&Capture<=15&&!Reach)return Fail(TEXT("Archive unexpectedly closed"));
    switch(Capture++){
        case 0:
            IFileManager::Get().MakeDirectory(*Dir,true);
            if(Simulation.IsWorkingShore()||Simulation.HasSocialMemory())return Fail(TEXT("Default rules"));
            Act(EKeys::Home);Snap(TEXT("Worlds"));break;
        case 1:
            Remember();
            if(!bLibrary||!Click(EKeys::V)||!Reach)return Fail(TEXT("Home entry"));
            break;
        case 2:
            if(!Reach)return Fail(TEXT("Loading"));
            if(!Reach->View.Active()){Act(EKeys::Escape);break;}
            return Fail(TEXT("Opening completed before cancel"));
        case 3:
            if(Reach||!bLibrary||!Unchanged()||!Click(EKeys::V))return Fail(TEXT("Cancel and reopen"));
            break;
        case 4:
            if(Reach->View.Tick()!=23837||Reach->View.Facts().HasOutline()||!Reach->HasScene())return Fail(TEXT("Before"));
            Snap(TEXT("Before"));break;
        case 5:
            if(!Click(EKeys::Right)||Reach->View.Tick()!=23838||Reach->View.Facts().Reach!=EReach::Unknown)
                return Fail(TEXT("Pass"));
            Snap(TEXT("Contact"));break;
        case 6:
            if(!Reach->HasScene()||!Click(EKeys::B)||!Reach->View.Outline())return Fail(TEXT("Outline"));
            Snap(TEXT("Outline"));break;
        case 7:
            Act(EKeys::V);if(!Reach->View.Overhead())return Fail(TEXT("Overhead"));
            Snap(TEXT("Above"));break;
        case 8:
            Act(EKeys::F5);if(Reach->View.Current()!=EPage::Family)return Fail(TEXT("Family"));
            Snap(TEXT("Family"));break;
        case 9:
            Act(EKeys::F7);if(Reach->View.Current()!=EPage::Places)return Fail(TEXT("Places"));
            Snap(TEXT("Site"));break;
        case 10:
            Act(EKeys::Escape);Act(EKeys::Escape);Act(EKeys::Right);
            if(!Reach->View.Facts().HolderAte()||Reach->View.Facts().Reach!=EReach::Gained||
                Reach->ShowOffUneaten())return Fail(TEXT("Meal or future leak"));
            Snap(TEXT("Meal"));break;
        case 11:
            for(int I=0;I<95;I++)Act(EKeys::Right);
            if(!Reach->ShowOffUneaten()||Reach->View.Tick()!=23934)return Fail(TEXT("Six seconds"));
            Snap(TEXT("Comparison"));break;
        case 12:
            if(!Click(EKeys::Tab))return Fail(TEXT("Switch example"));
            break;
        case 13:
            Act(EKeys::Right);Act(EKeys::B);
            if(Reach->View.Tick()!=13315||Reach->View.Facts().Pass!=EPass::NearMiss)return Fail(TEXT("Near miss"));
            Snap(TEXT("Miss"));break;
        case 14:
            Act(EKeys::Tab);break;
        case 15:
            if(Reach->View.Tick()!=10868||Reach->Scene.Current.HeldAndVerified)return Fail(TEXT("False early grip"));
            Act(EKeys::Right);Act(EKeys::Right);
            if(!Reach->View.Facts().HolderAte()||Reach->ShowOffMeal())return Fail(TEXT("Too early"));
            Act(EKeys::Right);Act(EKeys::Right);
            if(!Reach->ShowOffMeal()||Reach->OffMealTick!=10872)return Fail(TEXT("Delayed meal"));
            Snap(TEXT("Timing"));break;
        case 16:
            if(!Reach)return Fail(TEXT("Return"));
            Act(EKeys::End);break;
        case 17:
            if(Reach||!bLibrary||!Unchanged()||!bFreeze||!CameraPose.Equals(Lens->GetComponentTransform()))
                return Fail(TEXT("Return to library"));
            if(!Click(EKeys::W)||!Simulation.IsWorkingShore())return Fail(TEXT("Working Shore entry"));
            BeginWild(709,false,LL_RULE_WORKING_SHORE_V1);
            Simulation.Seek(10872.25);Simulation.Render();Choose(107);bFreeze=true;
            Act(EKeys::B);Snap(TEXT("Notes"));break;
        case 18:
            Remember();
            if(!bWorks||!Click(EKeys::V)||!Reach||Reach->Archived)return Fail(TEXT("Live history entry"));
            break;
        case 19:
            if(!Reach||!Unchanged()||Reach->View.Tick()!=10868)return Fail(TEXT("Live readback"));
            Act(EKeys::Right);Act(EKeys::B);Snap(TEXT("Live"));break;
        case 20:
            if(!Reach||!Reach->HasScene()||!Reach->View.Outline())return Fail(TEXT("Live outline"));
            Act(EKeys::Two);Act(EKeys::SpaceBar);break;
        case 21:
            if(Reach){--Capture;return;}
            if(!Unchanged()||!bWorks||!bFreeze||!CameraPose.Equals(Lens->GetComponentTransform()))
                return Fail(TEXT("Completed return"));
            if(!Simulation.Library().IsEmpty())return Fail(TEXT("Unexpected preview save"));
            Simulation.Seek(10869);Simulation.Render();
            if(Simulation.Export().IsEmpty())return Fail(TEXT("Mid-carry export"));
            Simulation.Seek(10965);Simulation.Render();
            World=Simulation.StateHash();Tide=Simulation.TideHash();
            if(!Simulation.ResumeLatest()||!Simulation.IsWorkingShore()||Simulation.Frame.Tick!=10869||
               !Simulation.Frame.Get(107)||Simulation.Frame.Get(107)->Holding!=27)
                return Fail(TEXT("Mid-carry restore"));
            Simulation.Seek(10965);Simulation.Render();
            if(World!=Simulation.StateHash()||Tide!=Simulation.TideHash())
                return Fail(TEXT("Continued replay"));
            if(!FFileHelper::SaveStringToFile(TEXT("PASS 709 71002 71028"),*FPaths::Combine(Dir,TEXT("Verified.txt"))))
                return Fail(TEXT("Proof output"));
            FPlatformMisc::RequestExitWithStatus(false,0);break;
        default:break;
    }
}
