#include "Landfall.h"
#include "TipView.h"
#include "Camera/CameraComponent.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

void ALumeStage::TipTest()
{
    using LumeTips::EArm;
    const FString Dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("TipStudy"));
    const auto Fail=[&](const TCHAR* Why){
        const FString Error=FString::Printf(TEXT("Step %d, %s"),Capture,Why);
        FFileHelper::SaveStringToFile(Error,*(Dir/TEXT("Failure.txt")));
        UE_LOG(LogTemp,Error,TEXT("%s"),*Error);
        FPlatformMisc::RequestExitWithStatus(false,8);
    };
    if(FScreenshotRequest::IsScreenshotRequested()){Draws=0;return;}
    if(Draws<(Capture?7:60))return;
    if(Tips&&!Tips->Active()&&Capture!=2){
        if(Draws>700)return Fail(TEXT("Reading family timed out"));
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
        FScreenshotRequest::RequestScreenshot(Dir/(FString(Name)+TEXT(".png")),false,false);
    };
    static FTransform LensAtEntry;
    static bool ReadingShown=false;
    static FGuid Run;
    static uint32 World,Tide,Instruction;
    static int32 Focus;
    uint32 Current=0;
    if(Capture>0&&(!bLibrary||!bFreeze||Rate!=3.||Simulation.Ledger.RunId()!=Run||
       Simulation.Present()!=4699||Simulation.Cursor()!=3857.5||Focus!=Simulation.Frame.Focus||
       Simulation.StateHash()!=World||Simulation.TideHash()!=Tide||
       !Simulation.BlueprintHash(Current)||Current!=Instruction))return Fail(TEXT("Player sea changed"));
    if(Capture>=4&&Capture<=20&&(!Tips||!Tips->Active()))return Fail(TEXT("Study unavailable"));
    switch(Capture++){
    case 0:
        IFileManager::Get().MakeDirectory(*Dir,true);
        if(!VisitYael())return Fail(TEXT("Player setup"));
        Simulation.Seek(4699);Simulation.Seek(3857.5);Simulation.Render();Choose(47);
        Run=Simulation.Ledger.RunId();Rate=3.;World=Simulation.StateHash();Tide=Simulation.TideHash();
        Focus=Simulation.Frame.Focus;
        if(!Simulation.BlueprintHash(Instruction)||!Instruction)return Fail(TEXT("Player hand"));
        Act(EKeys::Home);break;
    case 1:
        LensAtEntry=Lens->GetComponentTransform();
        if(!Click(EKeys::K))return Fail(TEXT("Home"));
        break;
    case 2:
        if(!Tips||Tips->Active())return Fail(TEXT("Pending family"));
        if(!ReadingShown){
            ReadingShown=true;
            Snap(TEXT("Reading"));
            --Capture;
        }else Act(EKeys::Escape);
        break;
    case 3:
        if(Tips||TipStudy)return Fail(TEXT("Cancellation"));
        Act(EKeys::K);break;
    case 4:
        if(!Tips->Birth()||Tips->Count()!=10||Tips->Birth()->Added()!=154||
           Tips->Birth()->Child.Spread||Tips->Birth()->Parent.Id!=146)return Fail(TEXT("Split"));
        Snap(TEXT("Split"));break;
    case 5:
        if(!Click(EKeys::Right)||Tips->Birth()->Child.Id!=171)return Fail(TEXT("Copy"));
        Snap(TEXT("Copy"));break;
    case 6:
        Act(EKeys::Tab);
        if(Tips->Birth()->Child.Id!=292||Tips->Birth()->Child.Spread!=-1)return Fail(TEXT("Spread"));
        Snap(TEXT("Spread"));break;
    case 7:
        Act(EKeys::Right);
        if(Tips->Birth()->Lost()!=79||Tips->Birth()->Child.Key[0]!=154)return Fail(TEXT("Loss"));
        Snap(TEXT("Loss"));break;
    case 8:
        if(!Click(EKeys::C)||!Tips->Turn()||Tips->Step()||Tips->Count()<2)return Fail(TEXT("Turn"));
        Snap(TEXT("Start"));break;
    case 9:
        for(int I=0;I<8;++I)Act(EKeys::Right);
        if(Tips->Step()!=8)return Fail(TEXT("Stepping"));
        Snap(TEXT("SplitTurn"));break;
    case 10:
        if(!Click(EKeys::Two)||Tips->Arm()!=EArm::Single||Tips->Step()!=8)return Fail(TEXT("Single"));
        Snap(TEXT("Single"));break;
    case 11:
        Act(EKeys::Three);
        if(Tips->Arm()!=EArm::Muted||Tips->Step()!=8)return Fail(TEXT("Equal force"));
        Snap(TEXT("Muted"));break;
    case 12:
        Act(EKeys::Four);
        if(Tips->Arm()!=EArm::Half||Tips->Step()!=8)return Fail(TEXT("Half force"));
        Snap(TEXT("Half"));break;
    case 13:
        Act(EKeys::One);
        for(int I=0;I<8;++I)Act(EKeys::Right);
        if(Tips->Step()!=16||Tips->Arm()!=EArm::Split)return Fail(TEXT("Finish"));
        Snap(TEXT("Finish"));break;
    case 14:
        Act(EKeys::Tab);
        if(Tips->Step()||Tips->Index()!=1)return Fail(TEXT("Next example"));
        Snap(TEXT("Second"));break;
    case 15:
        Act(EKeys::SpaceBar);
        if(!Tips->Running())return Fail(TEXT("Play"));
        break;
    case 16:
        Act(EKeys::Left);
        if(Tips->Running())Act(EKeys::SpaceBar);
        if(Tips->Running())return Fail(TEXT("Pause"));
        for(int I=0;I<16;++I)Act(EKeys::Right);
        if(Tips->Step()!=16)return Fail(TEXT("Second endpoint"));
        Snap(TEXT("SecondEnd"));break;
    case 17:Act(EKeys::B);break;
    case 18:
        if(!Tips->Birth()||Tips->Birth()->Child.Id!=308)return Fail(TEXT("Family return"));
        Act(EKeys::Tab);
        if(Tips->Birth()->Child.Id!=154)return Fail(TEXT("Wrap"));
        break;
    case 19:Act(EKeys::C);break;
    case 20:Act(EKeys::End);break;
    case 21:
        if(Tips||TipStudy||!LensAtEntry.Equals(Lens->GetComponentTransform())||!Simulation.Library().IsEmpty())
            return Fail(TEXT("Return"));
        if(!FFileHelper::SaveStringToFile(TEXT("PASS TIPS"),*(Dir/TEXT("Verified.txt"))))return Fail(TEXT("Output"));
        FPlatformMisc::RequestExitWithStatus(false,0);break;
    default:break;
    }
}
