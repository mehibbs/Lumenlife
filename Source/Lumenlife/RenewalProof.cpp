#include "Landfall.h"
#include "PlaceView.h"
#include "RenewalPanel.h"
#include "LumeRenewal.h"
#include "Camera/CameraComponent.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

void ALumeStage::RenewalTest()
{
    using namespace LumeRenewal;
    const FString Dir=FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("ShelterStudy")));
    const auto Fail=[&](const TCHAR* Why){
        const FString Error=FString::Printf(TEXT("Step %d, tick %d, %s"),Capture,Renewal?Renewal->Tick():-1,Why);
        FFileHelper::SaveStringToFile(Error,*FPaths::Combine(Dir,TEXT("Failure.txt")));
        UE_LOG(LogTemp,Error,TEXT("%s"),*Error);
        FPlatformMisc::RequestExitWithStatus(false,8);
    };
    if(FScreenshotRequest::IsScreenshotRequested()){Draws=0;return;}
    if(Draws<(Capture?6:60))return;
    if(Draws>900)return Fail(TEXT("Readback timeout"));
    if(Mapping()&&!Places->Reader->Book.Ready){
        if(Places->Reader->Failed)return Fail(TEXT("Places unavailable"));
        return;
    }
    if(Renewal&&!Renewal->Active()&&Capture!=3)return;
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
    static int32 Focus,Row,Page,Entry;
    static uint32 World,Tide;
    static double Speed;
    static bool Mute;
    if(Capture>0&&(!Mapping()||!bFreeze||World!=Simulation.StateHash()||Tide!=Simulation.TideHash()||
       Focus!=Simulation.Frame.Focus||Run!=Simulation.Ledger.RunId()||Simulation.Cursor()!=13894.25||
       Simulation.Present()!=13900||Rate!=Speed||bSilent!=Mute))return Fail(TEXT("Changed host"));
    if(Capture>=6&&Capture<=19&&(!Renewal||!Renewal->HasFrame()))return Fail(TEXT("Missing event"));
    switch(Capture++){
    case 0:
        IFileManager::Get().MakeDirectory(*Dir,true);
        BeginWild(71003);Simulation.Seek(13900);Simulation.Seek(13894.25);Simulation.Render();
        bFreeze=true;Run=Simulation.Ledger.RunId();World=Simulation.StateHash();Tide=Simulation.TideHash();
        Focus=Simulation.Frame.Focus;Speed=Rate;Mute=bSilent;
        Act(EKeys::F7);break;
    case 1:{
        const auto& Book=Places->Reader->Book;
        bool Found=false;Row=0;
        for(int I:Book.Pages[0]){
            const auto& S=Book.Sites[I];
            for(int J=0;J<int(S.Uses.size());J++)if(S.Uses[J].Id==105&&S.Uses[J].Tick==10132){
                Found=true;Entry=J;
            }
            if(Found)break;
            ++Row;
        }
        if(!Found)return Fail(TEXT("Finn visit"));
        Places->Selection.Select(Book,0,Row,Entry);
        Act(EKeys::R);
        auto& H=Places->History;
        if(!H.Open||!H.Complete)return Fail(TEXT("History"));
        int Release=-1;
        bool Paid=false;
        for(int I=0;I<int(H.Entries.size());I++){
            const auto& R=H.Entries[I];
            if(R.Tick==12585&&R.Id==105&&R.Piece==118&&R.bCauseKnown&&(R.Causes&LL_RELEASE_AGE))
                Release=I;
            if(R.Tick==13894&&R.Id==148&&R.Released==12585&&R.MoverDied==12585)Paid=true;
        }
        if(Release<0||!Paid)return Fail(TEXT("Release attribution"));
        for(int I=0;I<H.Pages()&&(Release<H.Offset()||Release>=H.End());I++)Act(EKeys::Right);
        Page=H.Page;
        Snap(TEXT("History"));break;
    }
    case 2:
        LensPose=Lens->GetComponentTransform();
        if(!Click(EKeys::L))return Fail(TEXT("Study entry"));
        break;
    case 3:
        if(!Renewal||Renewal->Active())return Fail(TEXT("Loading state"));
        Act(EKeys::Escape);break;
    case 4:
        if(Renewal||!Click(EKeys::L))return Fail(TEXT("Cancel and reopen"));
        break;
    case 5:
        if(!Renewal||Renewal->Tick()!=12585||!Renewal->Event().AtDeath()||
           Renewal->Event().Causes!=(LL_RELEASE_AGE|LL_RELEASE_REJOIN)||Renewal->Frame().HasActor)
            return Fail(TEXT("Release at death"));
        Snap(TEXT("Release"));break;
    case 6:
        if(!Click(EKeys::Left)||Renewal->Visible())return Fail(TEXT("Early disclosure"));
        Snap(TEXT("Earlier"));break;
    case 7:
        if(!Renewal->Frame().HasActor||Renewal->Frame().ActorId!=105||Renewal->Frame().Holders[0]!=105)
            return Fail(TEXT("Actual grip"));
        if(!Click(EKeys::PageDown))return Fail(TEXT("Next event"));
        Snap(TEXT("Guest"));break;
    case 8:
        if(Renewal->Tick()!=13894||Renewal->Event().Actor.Id!=148||
           !FMath::IsNearlyEqual(Renewal->Event().Saving,.058937f,.00001f))return Fail(TEXT("Guest credit"));
        if(!Click(EKeys::V)||!Renewal->Overhead())return Fail(TEXT("Overhead"));
        Snap(TEXT("Overhead"));break;
    case 9:
        Act(EKeys::PageUp);Act(EKeys::SpaceBar);break;
    case 10:
        if(!Renewal->AtEnd()){--Capture;return;}
        if(Renewal->Running()||Renewal->Tick()!=12601||!Click(EKeys::Tab))return Fail(TEXT("Skipped interval"));
        break;
    case 11:
        if(Renewal->Event().Kind!=EKind::Break||Renewal->Tick()!=11995)return Fail(TEXT("Broken connection"));
        Snap(TEXT("Broken"));break;
    case 12:
        Act(EKeys::PageDown);
        if(Renewal->Event().Actor.Id!=109||Renewal->Event().Relation!=ERelation::Child)
            return Fail(TEXT("Later worker"));
        Snap(TEXT("Child"));break;
    case 13:
        Act(EKeys::PageDown);Act(EKeys::PageDown);
        if(Renewal->Tick()!=12687||Renewal->Event().Causes!=(LL_RELEASE_MOTOR|LL_RELEASE_REJOIN)||
           Renewal->Event().AtDeath())return Fail(TEXT("Living rejoin"));
        Snap(TEXT("Rejoin"));break;
    case 14:
        Act(EKeys::PageDown);
        if(Renewal->Tick()!=13216||Renewal->Event().Saving<.0699f)return Fail(TEXT("Later shade"));
        Snap(TEXT("Shade"));break;
    case 15:
        Act(EKeys::Tab);break;
    case 16:
        if(Renewal->Tick()!=19644||Renewal->Location().Sea.Rules!=LL_RULE_SOCIAL)
            return Fail(TEXT("Social departure"));
        Snap(TEXT("Departure"));break;
    case 17:
        Act(EKeys::PageDown);
        if(Renewal->Tick()!=21712||Renewal->Event().Interval!=EInterval::Empty)
            return Fail(TEXT("Vacancy"));
        Snap(TEXT("Vacancy"));break;
    case 18:
        Act(EKeys::PageDown);
        if(Renewal->Tick()!=21946||Renewal->Event().Piece!=65)return Fail(TEXT("Surviving shelter"));
        Snap(TEXT("Survivor"));break;
    case 19:
        Act(EKeys::End);break;
    case 20:
        if(Renewal||RenewalStudy||!Places->History.Open||Places->Selection.Index!=Row||Places->Selection.Visit!=Entry||
           Places->History.Page!=Page||!LensPose.Equals(Lens->GetComponentTransform())||!Simulation.Library().IsEmpty())
            return Fail(TEXT("Return to selected history"));
        Act(EKeys::F7);
        if(Mapping()||!bFreeze||!FFileHelper::SaveStringToFile(TEXT("PASS RENEWAL"),
            *FPaths::Combine(Dir,TEXT("Verified.txt"))))return Fail(TEXT("Close"));
        FPlatformMisc::RequestExitWithStatus(false,0);break;
    default:break;
    }
}
