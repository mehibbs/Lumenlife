#include "Landfall.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"

void ALumeStage::WeaveTest()
{
    if(FScreenshotRequest::IsScreenshotRequested())return;
    if(bWalkthrough){
        if(Draws<54)return;
        if(Capture>=720){FPlatformMisc::RequestExit(false);return;}
        SampleWeave(Capture/30.);
        if(!(Draws%2)){
            const FString Name=FString::Printf(TEXT("CivReel/frame-%04d.png"),Capture++);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),Name)),false,false);
        }
        return;
    }
    auto Proof=[&](bool Good,const TCHAR* What){
        if(!Good){
            UE_LOG(LogTemp,Error,TEXT("LUMEN_WEAVE_FAILED %s"),What);
            FPlatformMisc::RequestExitWithStatus(false,6);
        }
    };
    static constexpr double Times[]={.4,1.9,3.5,4.5,5.6,5.8,7.1,8.8,9.65,10.85,11.1,13.15,15.65,16.81,18.62,20.3,21.94,23.83};
    constexpr int32 N=UE_ARRAY_COUNT(Times);
    if(Draws==1){
        if(Capture<N){SampleWeave(Times[Capture]);bCut=true;}
        else if(Capture==N){
            EndWeave();
            Proof(Simulation.StateHash()==1333769794u&&Simulation.Frame.Tick==8941&&Simulation.Frame.Focus==73&&bSecondGeneration,TEXT("handoff"));
        }
        else if(Capture==N+1){Act(EKeys::B);Proof(bWorks,TEXT("field notes"));}
        else if(Capture==N+2){Act(EKeys::F1);Proof(bHelp,TEXT("guide"));}
        else if(Capture==N+3){
            Act(EKeys::F1);Act(EKeys::U);Proof(AgeFilm==0.,TEXT("replay"));
            Act(EKeys::SpaceBar);Advance(.25f);Proof(AgeFilm==0.&&bFreeze,TEXT("freeze"));
            Act(EKeys::Enter);Proof(Simulation.StateHash()==1333769794u&&bWorks&&!bFreeze,TEXT("skip"));
            Act(EKeys::B);
            Simulation.Seek(8736.);Simulation.Render();Act(EKeys::X);
            Proof(Simulation.Frame.Focus==65,TEXT("follow carrier"));
            Act(EKeys::B);
        }
        else if(Capture==N+4){
            Act(EKeys::B);Simulation.Seek(14240.);Simulation.Render();
            if(Simulation.Frame.Bodies.Num())Choose(Simulation.Frame.Bodies[0].Id);
            const uint32 Hash=Simulation.StateHash();
            const int32 Id=Simulation.Frame.Focus;
            Proof(!Simulation.Export().IsEmpty(),TEXT("save"));
            Act(EKeys::T);Act(EKeys::L);Act(EKeys::U);SampleWeave(9.45);
            Proof(Simulation.Frame.Tick==8751&&Simulation.Frame.Focus==65,TEXT("pinned memory after resume"));
            Act(EKeys::Enter);
            Proof(Simulation.StateHash()==Hash&&Simulation.Frame.Focus==Id&&bFreeze,TEXT("rejoin"));
            Act(EKeys::D);Proof(AgeFilm==0.,TEXT("shortcut"));Act(EKeys::End);
            Proof(Simulation.StateHash()==1333769794u,TEXT("new opal"));
            UE_LOG(LogTemp,Display,TEXT("LUMEN_WEAVE_DONE"));
            FFileHelper::SaveStringToFile(TEXT("PASS round trip, seek, field notes, follow, skip, launch, replay after expiry and resume"),
                *FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Rise/Verified.txt")));
            FPlatformMisc::RequestExit(false);return;
        }
    }
    DisplayGain=1.f;
    if(Draws>=(Capture==0?60:18)&&Capture<N+4){
        const FString Name=FString::Printf(TEXT("Rise/%02d-%05d.png"),Capture,Simulation.Frame.Tick);
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),Name)),false,false);
        ++Capture;Draws=0;
    }
}