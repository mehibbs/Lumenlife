#include "Landfall.h"
#include "SettingsMenu.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Started only by VerifyDisplay with a fresh, marked user directory.
void ALumeStage::DisplayTest()
{
    if(FScreenshotRequest::IsScreenshotRequested()||Draws<(Capture?6:30))return;
    Draws=0;
    FString Profile;
    const TCHAR* Args=FCommandLine::Get();
    const FString IniPath=FConfigCacheIni::GetDestIniFilename(TEXT("GameUserSettings"),nullptr,*FPaths::GeneratedConfigDir());
    if(!FParse::Value(Args,TEXT("UserDir="),Profile)||
       !FPaths::FileExists(FPaths::Combine(Profile,TEXT("DisplayTest.marker")))||
       !FPaths::IsUnderDirectory(IniPath,Profile)){
        UE_LOG(LogTemp,Error,TEXT("Display test requires an isolated profile"));
        FPlatformMisc::RequestExitWithStatus(false,8);return;
    }
    FIntPoint Actual;
    Observer->GetViewportSize(Actual.X,Actual.Y);
    const auto Fail=[&](const TCHAR* Why){
        const FString Message=FString::Printf(TEXT("Step %d at %d x %d failed / %s"),Capture,Actual.X,Actual.Y,Why);
        FFileHelper::SaveStringToFile(Message,*FPaths::Combine(Profile,TEXT("Failure.txt")));
        FPlatformMisc::RequestExitWithStatus(false,8);
    };
    const auto Done=[&](const TCHAR* Name){
        FFileHelper::SaveStringToFile(FString::Printf(TEXT("%d x %d"),Actual.X,Actual.Y),
            *FPaths::Combine(Profile,FString(Name)+TEXT(".txt")));
        FPlatformMisc::RequestExit(false);
    };
    const auto Click=[&](FKey Key){
        for(const auto& Hit:Hits)if(Hit.Key==Key){
            const auto Point=Hit.Area.GetCenter();
            if(PickAction(Point.X,Point.Y)!=Key)return false;
            Act(Key);return true;
        }
        return false;
    };
    const auto Snap=[&](const TCHAR* Name){
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(Profile,FString(Name)+TEXT(".png")),false,false);
    };
    const FIntPoint Initial(1280,720),Small(1024,576);
    if(FParse::Param(Args,TEXT("DisplayOverride"))){
        if(Actual!=Initial)return Fail(TEXT("launch override"));
        return Done(TEXT("Override"));
    }
    if(FParse::Param(Args,TEXT("DisplayReload"))){
        if(Actual!=Small||Simulation.Frame.Seed!=101)return Fail(TEXT("relaunch in a different sea"));
        return Done(TEXT("Reload"));
    }
    static uint32 World=0,Tide=0;
    if(Capture&&(World!=Simulation.StateHash()||Tide!=Simulation.TideHash()))return Fail(TEXT("sea changed"));
    if(Capture>0&&Capture<9&&!SettingsMenu)return Fail(TEXT("menu closed"));
    switch(Capture){
    case 0:{
        FLumeSettingsMenu::FResolution Options;
        Options.Reset(Initial,EWindowMode::Windowed,FIntPoint(1920,1080));
        if(Options.Choices.Last()!=FIntPoint(1920,1080)||Options.Choices.Contains(FIntPoint(2560,1440)))
            return Fail(TEXT("desktop limit"));
        Options.Reset(FIntPoint(3840,2160),EWindowMode::WindowedFullscreen,FIntPoint(3840,2160));
        if(Options.Mode()!=EWindowMode::WindowedFullscreen||!Options.Choices.Contains(FIntPoint(2560,1440)))
            return Fail(TEXT("desktop and 1440p choices"));
        if(Actual!=Initial)return Fail(TEXT("initial size"));
        World=Simulation.StateHash();Tide=Simulation.TideHash();
        Act(EKeys::F1);Act(EKeys::Escape);
        Act(EKeys::F12);Act(EKeys::Escape);
        Act(EKeys::F7);
        if(!Mapping())return Fail(TEXT("open Places"));
        Act(EKeys::Escape);
        if(bHelp||Learning()||Mapping()||SettingsMenu||bFreeze)return Fail(TEXT("overlay back"));
        Act(EKeys::Escape);
        if(!SettingsMenu||!bFreeze)return Fail(TEXT("open"));
        break;
    }
    case 1:
        Act(EKeys::Home);Act(EKeys::F12);Act(EKeys::F7);Act(EKeys::N);Act(EKeys::Four);
        if(bLibrary||Learning()||Mapping()||Rate!=1.||!bFreeze)return Fail(TEXT("input isolation"));
        Snap(TEXT("Menu"));break;
    case 2:
        if(!Click(EKeys::Left)||SettingsMenu->Resolution.Selected()!=Small||!Click(EKeys::Enter))
            return Fail(TEXT("pointer preview"));
        break;
    case 3:
        if(!SettingsMenu->Resolution.Ready||Actual!=Small)return Fail(TEXT("preview size"));
        Snap(TEXT("Preview"));break;
    case 4:
        if(!Click(EKeys::Escape)||SettingsMenu->Resolution.Previewing())return Fail(TEXT("revert"));
        break;
    case 5:
        if(Actual!=Initial)return Fail(TEXT("cancel size"));
        Act(EKeys::Left);Act(EKeys::Enter);
        SettingsMenu->Resolution.Deadline=FPlatformTime::Seconds()-1.;
        break;
    case 6:{
        int32 Width=0;
        if(Actual!=Initial||SettingsMenu->Resolution.Previewing()||
           GConfig->GetInt(TEXT("Lumenlife.Display"),TEXT("Width"),Width,GGameUserSettingsIni))
            return Fail(TEXT("timeout or premature save"));
        Act(EKeys::Right);Act(EKeys::Left);Act(EKeys::Left);Act(EKeys::Enter);
        break;
    }
    case 7:
        if(Actual!=Small||!Click(EKeys::Enter)||SettingsMenu->Resolution.Previewing())
            return Fail(TEXT("keep"));
        break;
    case 8:
        if(!Click(EKeys::Q)||ExitWindow<=0)return Fail(TEXT("quit confirmation"));
        Act(EKeys::Escape);Act(EKeys::Escape);
        if(SettingsMenu||bFreeze)return Fail(TEXT("return to live play"));
        break;
    case 9:
        Act(EKeys::SpaceBar);Act(EKeys::Escape);Act(EKeys::Escape);
        if(SettingsMenu||!bFreeze||Actual!=Small)return Fail(TEXT("return to pause"));
        return Done(TEXT("Keep"));
    }
    ++Capture;
}
