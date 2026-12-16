#include "SettingsMenu.h"
#include "Landfall.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Slate/SceneViewport.h"

namespace
{
    constexpr const TCHAR* DisplaySection=TEXT("Lumenlife.Display");

    void ResizeGame(FIntPoint Size,EWindowMode::Type Mode)
    {
        // A deliberate choice during play may replace the launch size.
        UGameUserSettings::RequestResolutionChange(Size.X,Size.Y,Mode,false,
            UGameUserSettings::GetGameUserSettings()->GetClosestMonitorIndex());
        IConsoleManager::Get().CallAllConsoleVariableSinks();
    }

    bool Fits(FIntPoint Size,FIntPoint Desktop)
    {
        return Size==Desktop||(Size.X>=960&&Size.Y>=540&&Size.X<=Desktop.X&&Size.Y<Desktop.Y);
    }
}

void ALumeStage::LoadDisplay()
{
    // UE also records incidental window resizes on shutdown. Only a confirmed
    // preference should survive a one-off launch size or an abandoned preview.
    const TCHAR* Args=FCommandLine::Get();
    FString Override;
    if(GetWorld()->IsPlayInEditor()||FParse::Param(Args,TEXT("ForceRes"))||
       FParse::Param(Args,TEXT("Windowed"))||FParse::Param(Args,TEXT("Fullscreen"))||
       FParse::Value(Args,TEXT("ResX="),Override)||FParse::Value(Args,TEXT("ResY="),Override)||
       FParse::Value(Args,TEXT("Res="),Override))return;
    FIntPoint Size;
    if(!GConfig->GetInt(DisplaySection,TEXT("Width"),Size.X,GGameUserSettingsIni)||
       !GConfig->GetInt(DisplaySection,TEXT("Height"),Size.Y,GGameUserSettingsIni))return;
    const FIntPoint Desktop=UGameUserSettings::GetGameUserSettings()->GetDesktopResolution();
    if(Desktop.X<=0||Desktop.Y<=0||!Fits(Size,Desktop))return;
    const auto Mode=Size==Desktop?EWindowMode::WindowedFullscreen:EWindowMode::Windowed;
    auto* Client=GetWorld()->GetGameViewport();
    if(Client&&Client->Viewport&&Client->Viewport->GetSizeXY()==Size&&Client->Viewport->GetWindowMode()==Mode)return;
    ResizeGame(Size,Mode);
}

void FLumeSettingsMenu::FResolution::Reset(FIntPoint Size,EWindowMode::Type WindowMode,FIntPoint Screen)
{
    Original=Size;OriginalMode=WindowMode;Desktop=Screen;
    Deadline=0.;Ready=false;
    Choices.Reset();
    const FIntPoint Presets[]={
        {960,540},{1024,576},{1280,720},{1280,800},{1366,768},{1440,810},{1440,900},
        {1600,900},{1680,1050},{1920,1080},{1920,1200},{2560,1080},{2560,1440},
        {2560,1600},{3440,1440},{3840,2160}
    };
    for(FIntPoint P:Presets)if(Fits(P,Desktop))Choices.Add(P);
    Choices.AddUnique(Desktop);
    Choices.AddUnique(Original);
    Choices.Sort([](FIntPoint A,FIntPoint B){return A.X==B.X?A.Y<B.Y:A.X<B.X;});
    Index=Choices.IndexOfByKey(Original);
}

void FLumeSettingsMenu::FResolution::Preview()
{
    Deadline=FPlatformTime::Seconds()+PreviewSeconds;
    Ready=false;
    ResizeGame(Selected(),Mode());
}

void FLumeSettingsMenu::FResolution::Keep()
{
    Original=Selected();OriginalMode=Mode();
    Deadline=0.;Ready=false;
    auto* User=UGameUserSettings::GetGameUserSettings();
    User->SetFullscreenMode(OriginalMode);
    User->SetScreenResolution(Original);
    User->ConfirmVideoMode();
    GConfig->SetInt(DisplaySection,TEXT("Width"),Original.X,GGameUserSettingsIni);
    GConfig->SetInt(DisplaySection,TEXT("Height"),Original.Y,GGameUserSettingsIni);
    User->SaveSettings();
    GConfig->Flush(false,GGameUserSettingsIni);
}

void FLumeSettingsMenu::FResolution::Revert()
{
    Deadline=0.;Ready=false;
    Index=Choices.IndexOfByKey(Original);
    ResizeGame(Original,OriginalMode);
}

void ALumeStage::OpenSettings()
{
    auto* User=UGameUserSettings::GetGameUserSettings();
    auto* Client=GetWorld()->GetGameViewport();
    if(!User||!Client||!Client->Viewport)return;
    const FIntPoint Size=Client->Viewport->GetSizeXY();
    FIntPoint Desktop=User->GetDesktopResolution();
    if(Desktop.X<=0||Desktop.Y<=0)Desktop=Size;
    SettingsMenu=MakeShared<FLumeSettingsMenu>();
    SettingsMenu->Resolution.Reset(Size,Client->Viewport->GetWindowMode(),Desktop);
    SettingsMenu->WasPaused=bFreeze;
    bFreeze=true;ExitWindow=0;DisplayGain=1;Hits.Reset();
    Sound();
}

void ALumeStage::UpdateSettings()
{
    auto& R=SettingsMenu->Resolution;
    if(!R.Previewing())return;
    // OnViewportResized automatically confirms window sizes, even during
    // preview. Keep the old value for Unreal's shutdown save until Keep.
    auto* User=UGameUserSettings::GetGameUserSettings();
    if(User->GetScreenResolution()!=R.Original||User->GetFullscreenMode()!=R.OriginalMode){
        User->SetScreenResolution(R.Original);
        User->SetFullscreenMode(R.OriginalMode);
        User->ConfirmVideoMode();
    }
    // The simulation clock is stopped. Use wall time even after a long hitch.
    if(FPlatformTime::Seconds()>=R.Deadline){
        R.Revert();
        SettingsMenu->Notice=TEXT("Time ran out. Previous resolution restored.");
        Hits.Reset();
        return;
    }
    auto* Client=GetWorld()->GetGameViewport();
    auto* View=Client?Client->Viewport:nullptr;
    R.Ready=View&&View->GetSizeXY()==R.Selected()&&View->GetWindowMode()==R.Mode();
}

void ALumeStage::SettingsInput(FKey Button)
{
    const auto Key=[&](FKey K){return Button.IsValid()?K==Button:Observer->WasInputKeyJustPressed(K);};
    auto& Menu=*SettingsMenu;
    auto& R=Menu.Resolution;
    if(R.Previewing()){
        if(Key(EKeys::Escape)){
            R.Revert();Menu.Notice=TEXT("Previous resolution restored.");Hits.Reset();
        }else if(Key(EKeys::Enter)&&R.Ready){
            R.Keep();
            Menu.Notice = DeskVisit ? TEXT("Kept for this visit. Set the starting size in Simulate.")
                                    : TEXT("Saved for all worlds on this device.");
            Hits.Reset();
        }
        return;
    }
    if(ExitWindow>0.f){
        if(Key(EKeys::Escape)){ExitWindow=0;Hits.Reset();}
        else if(Key(EKeys::Q)&&!GetWorld()->IsPlayInEditor()&&!bProof){
            AutoSave();FPlatformMisc::RequestExit(false);
        }
        return;
    }
    const bool Save = Key(EKeys::S) && (!DeskVisit || Button.IsValid() || bSaveChord);
    if(Key(EKeys::Escape)||Save){
        bFreeze=Menu.WasPaused;
        SettingsMenu.Reset();Hits.Reset();Sound();
        if(Save)Act(EKeys::S);
    }else if(Key(EKeys::Q)){
        ExitWindow=1.f;Hits.Reset();
    }else if(Key(EKeys::Left)||Key(EKeys::Right)){
        R.Index=(R.Index+R.Choices.Num()+(Key(EKeys::Left)?-1:1))%R.Choices.Num();
        Menu.Notice.Reset();
    }else if(Key(EKeys::Enter)){
        if(GetWorld()->IsPlayInEditor()||!Fits(R.Selected(),R.Desktop)){
            Menu.Notice=TEXT("Choose a size that fits your display in the standalone game.");
            return;
        }
        Hits.Reset();R.Preview();
    }
}
