#include "Landfall.h"
#include "PlaceView.h"
#include "DistrictPanel.h"
#include "Camera/CameraComponent.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

void ALumeStage::DistrictTest()
{
    const FString Dir=FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("JourneyStudy")));
    const auto Fail=[&](const TCHAR* Why){
        const FString Error=FString::Printf(TEXT("Step %d, index %d, tick %d, %s"),Capture,
            District?District->Index():-1,District?District->Tick():-1,Why);
        FFileHelper::SaveStringToFile(Error,*FPaths::Combine(Dir,TEXT("Failure.txt")));
        UE_LOG(LogTemp,Error,TEXT("%s"),*Error);
        FPlatformMisc::RequestExitWithStatus(false,8);
    };
    if(FScreenshotRequest::IsScreenshotRequested()){Draws=0;return;}
    if(Draws<(Capture?6:60))return;
    if(Draws>1200)return Fail(TEXT("Readback timeout"));
    if(Mapping()&&!Places->Reader->Book.Ready){
        if(Places->Reader->Failed)return Fail(TEXT("Places unavailable"));
        return;
    }
    if(District&&!District->Active()&&Capture!=5)return;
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
    static FGuid Run;
    static FTransform LensPose;
    static int32 Focus,Tab,Row,VisitIndex,LiveId,LiveTick;
    static uint32 World,Tide;
    static double Speed;
    static bool Mute;
    if(Capture>0&&Capture<=20&&(!Mapping()||!bFreeze||World!=Simulation.StateHash()||Tide!=Simulation.TideHash()||
       Focus!=Simulation.Frame.Focus||Run!=Simulation.Ledger.RunId()||Simulation.Cursor()!=23203.25||
       Simulation.Present()!=23240||Rate!=Speed||bSilent!=Mute))return Fail(TEXT("Changed host"));
    if(((Capture>=3&&Capture<=5)||(Capture>=7&&Capture<=19)||Capture==22)&&!District)
        return Fail(TEXT("Study unavailable"));
    switch(Capture++){
    case 0:
        IFileManager::Get().MakeDirectory(*Dir,true);
        BeginWild(71014);Simulation.Seek(23240);Simulation.Seek(23203.25);Simulation.Render();
        bFreeze=true;Run=Simulation.Ledger.RunId();World=Simulation.StateHash();Tide=Simulation.TideHash();
        Focus=Simulation.Frame.Focus;Speed=Rate;Mute=bSilent;
        Act(EKeys::F7);break;
    case 1:
        Act(EKeys::W);
        Tab=Places->Selection.Tab;Row=Places->Selection.Index;VisitIndex=Places->Selection.Visit;
        LensPose=Lens->GetComponentTransform();
        Snap(TEXT("Places"));break;
    case 2:
        if(!Click(EKeys::J))return Fail(TEXT("No Journeys button"));
        break;
    case 3:
        if(District->Location().Archived||!District->HasTrip()||!District->HasFrame()||
           District->Location().Map.Through!=23203)return Fail(TEXT("Live trip"));
        LiveId=District->Id();LiveTick=District->Tick();
        Snap(TEXT("Local"));break;
    case 4:
        Act(EKeys::Left);Act(EKeys::V);Act(EKeys::Tab);break;
    case 5:
        if(District->Active())return Fail(TEXT("Loading state"));
        Act(EKeys::Escape);break;
    case 6:
        if(District||!LensPose.Equals(Lens->GetComponentTransform()))return Fail(TEXT("Cancel"));
        Act(EKeys::J);break;
    case 7:
        if(District->Id()!=LiveId||District->Tick()!=LiveTick||!District->HasFrame())return Fail(TEXT("Reopen"));
        Act(EKeys::V);Act(EKeys::Left);
        Snap(TEXT("Follow"));break;
    case 8:
        if(District->Overhead()||District->Frame().Tick!=LiveTick-1||District->Frame().ActorId!=LiveId||
           !Click(EKeys::Tab))return Fail(TEXT("Live step and switch"));
        break;
    case 9:
        if(!District->Location().Archived||District->Location().Map.TripCount!=8||
           District->Index()!=6||District->Id()!=312||!District->AtEnd())return Fail(TEXT("Recorded journey"));
        for(int I=0;I<4;I++)Act(EKeys::Up);
        if(District->Tick()!=22017)return Fail(TEXT("First guest credit"));
        Snap(TEXT("Origin"));break;
    case 10:
        if(District->Frame().ActorId!=312||District->Frame().Tick!=22017)return Fail(TEXT("Origin pose"));
        Act(EKeys::Down);
        if(District->Tick()!=22152)return Fail(TEXT("First exit"));
        Snap(TEXT("Departure"));break;
    case 11:
        Act(EKeys::V);
        for(int I=0;I<20;I++)Act(EKeys::Right);
        if(District->Overhead()||District->Tick()!=22172)return Fail(TEXT("Open passage"));
        Snap(TEXT("Passage"));break;
    case 12:
        if(!District->HasFrame()||District->Frame().Tick!=22172)return Fail(TEXT("Follow view"));
        Act(EKeys::V);Act(EKeys::Down);
        if(District->Tick()!=22198)return Fail(TEXT("Arrival"));
        Snap(TEXT("Arrival"));break;
    case 13:
        Act(EKeys::Down);
        if(District->Tick()!=22270||District->Trip().ToPiece!=176)return Fail(TEXT("Second guest credit"));
        Snap(TEXT("Shade"));break;
    case 14:
        Act(EKeys::SpaceBar);break;
    case 15:
        if(!District->AtEnd()){--Capture;return;}
        if(District->Running()||!Click(EKeys::PageDown))return Fail(TEXT("Play to end and next"));
        if(District->Id()!=324||District->Trip().FromUse!=22334||District->Trip().ToUse!=23187)
            return Fail(TEXT("Other direction"));
        Snap(TEXT("Reverse"));break;
    case 16:
        if(!District->HasFrame()||District->Frame().ActorId!=324)return Fail(TEXT("Stale actor"));
        Act(EKeys::PageUp);Act(EKeys::PageUp);
        if(District->Id()!=280||District->Trip().Carry!=91||!District->Trip().Returned)
            return Fail(TEXT("Return with reed"));
        Act(EKeys::Up);Act(EKeys::V);
        Snap(TEXT("Carry"));break;
    case 17:
        if(District->Frame().ActorId!=280||District->Tick()!=22080||District->Frame().Placement)
            return Fail(TEXT("Reed arrival"));
        for(int I=0;I<15;I++)Act(EKeys::Right);
        Act(EKeys::V);
        Snap(TEXT("Placed"));break;
    case 18:
        if(District->Frame().Placement!=22095)return Fail(TEXT("Placement after carry"));
        Act(EKeys::Tab);break;
    case 19:
        if(District->Location().Archived||District->Id()!=LiveId||District->Tick()!=LiveTick)
            return Fail(TEXT("Resume live map"));
        Act(EKeys::End);break;
    case 20:
        if(District||DistrictStudy||Places->Selection.Tab!=Tab||Places->Selection.Index!=Row||
           Places->Selection.Visit!=VisitIndex||!LensPose.Equals(Lens->GetComponentTransform())||
           !Simulation.Library().IsEmpty())return Fail(TEXT("Return to Places"));
        Act(EKeys::F7);
        if(Mapping()||!bFreeze)return Fail(TEXT("Return to host"));
        BeginWild(709);Simulation.Seek(0);Simulation.Render();bFreeze=true;Act(EKeys::F7);break;
    case 21:
        Act(EKeys::J);break;
    case 22:
        if(!District->HasFrame())return Fail(TEXT("Empty map has no frame"));
        if(District->HasTrip()||District->Frame().HasActor)return Fail(TEXT("Unexpected journey"));
        if(District->Location().Map.SiteCount)return Fail(TEXT("Unexpected site at start"));
        if(!District->Enabled(LumeDistrict::EKey::Tab))return Fail(TEXT("Missing example link"));
        Snap(TEXT("Empty"));break;
    case 23:
        Act(EKeys::Escape);break;
    case 24:
        if(!Mapping()||District)return Fail(TEXT("Leave empty map"));
        Act(EKeys::F7);
        if(Mapping()||!FFileHelper::SaveStringToFile(TEXT("PASS DISTRICT"),*FPaths::Combine(Dir,TEXT("Verified.txt"))))
            return Fail(TEXT("Close"));
        FPlatformMisc::RequestExitWithStatus(false,0);break;
    default:break;
    }
}
