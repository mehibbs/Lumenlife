#include "Landfall.h"
#include "MealView.h"
#include "Camera/CameraComponent.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

void ALumeStage::MealTest()
{
    using LumeMeals::EPage;
    const FString Dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("MealStudy"));
    const auto Fail=[&](const TCHAR* Why){
        const FString Error=FString::Printf(TEXT("Step %d, %s"),Capture,Why);
        FFileHelper::SaveStringToFile(Error,*(Dir/TEXT("Failure.txt")));
        UE_LOG(LogTemp,Error,TEXT("%s"),*Error);
        FPlatformMisc::RequestExitWithStatus(false,8);
    };
    if(FScreenshotRequest::IsScreenshotRequested()){Draws=0;return;}
    if(Draws<(Capture?7:60))return;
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
    static FGuid Run;
    static uint32 World,Tide,Instruction;
    static int32 Focus;
    static bool Silent;
    uint32 Current=0;
    if(Capture>0&&(!bLibrary||!bFreeze||Rate!=3.||Simulation.Ledger.RunId()!=Run||
       Simulation.Present()!=4699||Simulation.Cursor()!=3857.5||Focus!=Simulation.Frame.Focus||
       Simulation.StateHash()!=World||Simulation.TideHash()!=Tide||bSilent!=Silent||
       !Simulation.BlueprintHash(Current)||Current!=Instruction))return Fail(TEXT("Player sea changed"));
    if(Capture>=3&&Capture<=20&&(!Meals||!Meals->Active()||Meals->Count()!=6))
        return Fail(TEXT("Missing meals"));
    switch(Capture++){
    case 0:
        IFileManager::Get().MakeDirectory(*Dir,true);
        if(!VisitYael())return Fail(TEXT("Player setup"));
        Simulation.Seek(4699);Simulation.Seek(3857.5);Simulation.Render();Choose(47);
        Run=Simulation.Ledger.RunId();Rate=3.;World=Simulation.StateHash();Tide=Simulation.TideHash();
        Focus=Simulation.Frame.Focus;Silent=bSilent;
        if(!Simulation.BlueprintHash(Instruction)||!Instruction)return Fail(TEXT("Player hand"));
        Act(EKeys::Home);break;
    case 1:LensAtEntry=Lens->GetComponentTransform();Snap(TEXT("Home"));break;
    case 2:if(!Click(EKeys::F))return Fail(TEXT("Entry"));break;
    case 3:
        Act(EKeys::C);
        if(Meals->Page()!=EPage::Route||Meals->Meal()||Meals->Tick()!=872)return Fail(TEXT("Arrival"));
        Snap(TEXT("Arrival"));break;
    case 4:
        if(!Click(EKeys::L)||Meals->Page()!=EPage::Lights)return Fail(TEXT("Arrival list"));
        Snap(TEXT("Lights"));break;
    case 5:
        if(!Click(EKeys::One)||Meals->Index()!=0)return Fail(TEXT("Pick light"));
        break;
    case 6:
        Act(EKeys::M);
        if(!Meals->Meal()||Meals->Tick()!=1002||Meals->Meal()->Eater.Id!=32)return Fail(TEXT("Grain"));
        Snap(TEXT("Grain"));break;
    case 7:
        if(!Click(EKeys::C)||Meals->Page()!=EPage::Copies||
           Meals->Meal()->Inherited.Absorbed<=Meals->Meal()->Ordinary.Absorbed)return Fail(TEXT("Gain"));
        Snap(TEXT("Gain"));break;
    case 8:
        Act(EKeys::D);
        if(Meals->Page()!=EPage::Diet)return Fail(TEXT("Diet"));
        Snap(TEXT("Diet"));break;
    case 9:
        Act(EKeys::F);
        if(Meals->Page()!=EPage::Family||Meals->Relative()!=2)return Fail(TEXT("Parent link"));
        Snap(TEXT("Family"));break;
    case 10:
        Act(EKeys::F);Act(EKeys::M);
        if(!Meals->Meal()||Meals->Tick()!=979||Meals->Meal()->Eater.Id!=29)return Fail(TEXT("Parent"));
        Snap(TEXT("Parent"));break;
    case 11:
        Act(EKeys::L);Act(EKeys::Two);Act(EKeys::M);Act(EKeys::C);
        if(Meals->Page()!=EPage::Copies||!Meals->Meal()||Meals->Tick()!=1193||
           Meals->Meal()->Inherited.Absorbed>=Meals->Meal()->Ordinary.Absorbed)return Fail(TEXT("Loss"));
        Snap(TEXT("Loss"));break;
    case 12:
        Act(EKeys::L);Act(EKeys::Four);Act(EKeys::Right);
        if(Meals->Meal()||Meals->Pushes()!=1||!Meals->Push(0))return Fail(TEXT("First push"));
        Snap(TEXT("Push"));break;
    case 13:
        Act(EKeys::SpaceBar);
        if(!Meals->Running())return Fail(TEXT("Play"));
        break;
    case 14:
        Act(EKeys::M);Act(EKeys::Left);
        if(Meals->Running()||Meals->Meal()||Meals->Pushes()!=30)return Fail(TEXT("Last push"));
        Snap(TEXT("LastPush"));break;
    case 15:
        Act(EKeys::Right);Act(EKeys::C);
        if(!Meals->Meal()||Meals->Tick()!=4894||Meals->Meal()->Inherited.Lost()<=0||
           Meals->Meal()->Ordinary.Absorbed!=Meals->Meal()->Inherited.Absorbed)return Fail(TEXT("Saturation"));
        Snap(TEXT("Cap"));break;
    case 16:
        Act(EKeys::R);Act(EKeys::Tab);Act(EKeys::M);Act(EKeys::C);
        if(!Meals->Meal()||Meals->Tick()!=6412||Meals->Meal()->Before!=122||
           Meals->Meal()->Ordinary.Absorbed!=0)return Fail(TEXT("Full"));
        Snap(TEXT("Full"));break;
    case 17:
        Act(EKeys::R);Act(EKeys::A);
        if(Meals->Meal()||Meals->Tick()!=5313)return Fail(TEXT("Hide later contact"));
        break;
    case 18:
        Act(EKeys::Tab);
        if(!Meals->Light()||Meals->Tick()!=6577||Meals->Light()->Era!=1||Meals->Meal())
            return Fail(TEXT("Earlier era"));
        Snap(TEXT("Earlier"));break;
    case 19:
        Act(EKeys::M);
        if(!Meals->Meal()||Meals->Meal()->Sea.Era!=2||Meals->Meal()->Eater.Entered!=7864||
           Meals->Meal()->Parent.Id||Meals->Relative()>=0)return Fail(TEXT("Replacement founder"));
        Snap(TEXT("Founder"));break;
    case 20:Act(EKeys::Escape);break;
    case 21:
        if(Meals||!LensAtEntry.Equals(Lens->GetComponentTransform())||!Simulation.Library().IsEmpty())
            return Fail(TEXT("Return"));
        if(!FFileHelper::SaveStringToFile(TEXT("PASS MEALS"),*(Dir/TEXT("Verified.txt"))))return Fail(TEXT("Output"));
        FPlatformMisc::RequestExitWithStatus(false,0);break;
    default:break;
    }
}
