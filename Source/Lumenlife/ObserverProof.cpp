// A fixed display clock for unattended observation. This exercises the same
// Advance, camera, story and live HUD code as play. No time jumps to landmarks.
#include "Landfall.h"
#include "Camera/CameraComponent.h"
#include "JournalWords.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

void ALumeStage::WatchTest()
{
    const FString Folder=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Watch"));
    if(Draws==1)IFileManager::Get().MakeDirectory(*Folder,true);
    if(FScreenshotRequest::IsScreenshotRequested())return;
    auto ShotOf=[&](const TCHAR* Name){
        UE_LOG(LogTemp,Display,TEXT("LUMEN_WATCH %s tick=%d focus=%d score=%d peak=%d hash=%u"),Name,Simulation.Frame.Tick,Simulation.Frame.Focus,Simulation.Score(),Simulation.Record().bestScore,Simulation.StateHash());
        const FString Path=FPaths::Combine(Folder,FString(Name)+TEXT(".png"));
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(Path),false,false);
    };
    auto Check=[&](bool OK,const TCHAR* Detail){
        if(!OK){
            UE_LOG(LogTemp,Error,TEXT("LUMEN_WATCH_FAILED %s"),Detail);
            FPlatformMisc::RequestExitWithStatus(false,6);
        }
    };
    if(Draws<60)return;
    // Both keyboard and pointer actions are verified after the untouched run.
    if(Capture>=100){
        if(++NextCapture<14.)return;
        NextCapture=0.;
        auto Click=[&](FKey Key){
            for(const auto& Hit:Hits){
                if(Hit.Key!=Key)continue;
                const FVector2D Centre=Hit.Area.GetCenter();
                const FKey Found=PickAction(Centre.X,Centre.Y);
                Check(Found==Key,TEXT("occluded control"));
                Act(Found);return;
            }
            Check(false,TEXT("missing pointer target"));
        };
        switch(Capture++){
          case 100:Click(EKeys::I);Check(bPanel,TEXT("open inspector"));break;
          case 101:ShotOf(TEXT("20-inspect"));break;
          case 102:Click(EKeys::G);Capture=130;break;
          case 130:Capture=103;
          Check(bJournal&&!bPanel,TEXT("switch to journal"));ShotOf(TEXT("21-journal"));break;
          case 103:Click(EKeys::Left);Check(Simulation.InPast()&&Simulation.Frame.Tick==11360,TEXT("rewind"));break;
          case 104:ShotOf(TEXT("22-replay"));Capture=131;break;
          case 131:Click(EKeys::End);Capture=105;break;
          case 105:Check(!Simulation.InPast()&&Simulation.StateHash()==1634034152u,TEXT("rejoin"));Click(EKeys::F1);break;
          case 106:Check(bHelp,TEXT("help"));ShotOf(TEXT("23-guide"));Capture=160;break;
          case 160:Click(EKeys::F9);Check(bMixOpen,TEXT("open sound mix"));break;
          case 161:{
            Click(EKeys::NumPadOne);Act(EKeys::Down);Act(EKeys::Home);Click(EKeys::NumPadSeven);
            Check(MusicLevel==90&&CreatureLevel==0&&SeaLevel==90&&!bLibrary,TEXT("independent levels"));
            Act(EKeys::Right);Click(EKeys::M);
            Check(SeaLevel==100&&bSilent&&Simulation.Frame.Tick==11520,TEXT("mix input isolation"));
            Click(EKeys::R);Click(EKeys::F9);
            Check(!bMixOpen&&bHelp&&!bSilent&&MusicLevel==100&&CreatureLevel==100&&SeaLevel==100,TEXT("mix reset and return"));
            Capture=107;
            break;
          }
          case 107:Click(EKeys::W);Check(bCalm,TEXT("calm"));Click(EKeys::W);Click(EKeys::F1);break;
          case 108:Click(EKeys::G);Click(EKeys::H);Check(bHiddenUI,TEXT("hide"));break;
          case 109:Check(Hits.Num()==0,TEXT("hidden hit target"));ShotOf(TEXT("24-hidden"));Capture=132;break;
          case 132:Act(EKeys::H);Capture=110;break;
          case 110:Click(EKeys::SpaceBar);Check(bFreeze,TEXT("pause"));Click(EKeys::Four);Check(!bFreeze&&Rate==10.,TEXT("resume speed"));Click(EKeys::S);break;
          case 111:{
            const int32 Id=Simulation.Frame.Focus,Events=Simulation.Record().total;
            const int32 Best=Simulation.Record().bestTick;
            Act(EKeys::T);Act(EKeys::L);
            Check(bFreeze&&Simulation.Frame.Focus==Id&&Simulation.StateHash()==1634034152u&&Simulation.Record().total==Events&&Simulation.Record().bestTick==Best,TEXT("resume record"));
            break;
          }
          case 112:ShotOf(TEXT("25-resumed"));Capture=133;break;
          case 133:Act(EKeys::F);break;
          case 134:Check(bFamily&&bJournal,TEXT("family tab"));ShotOf(TEXT("26-family"));break;
          case 135:Click(EKeys::Y);break;
          case 136:Check(Shot==3,TEXT("reach view"));ShotOf(TEXT("27-home"));break;
          case 137:Act(EKeys::Y);Act(EKeys::G);break;
          case 138:Click(LumeBook::Key(LL_TENTH_GEN));break;
          case 139:Check(Simulation.InPast()&&!bJournal,TEXT("milestone replay"));ShotOf(TEXT("28-memory"));break;
          case 140:Act(EKeys::R);Act(EKeys::End);Check(Simulation.StateHash()==1634034152u&&Simulation.Frame.Focus==73,TEXT("milestone restores subject"));Act(EKeys::T);Act(EKeys::Enter);Act(EKeys::J);
            Check(Simulation.Frame.Focus==32,TEXT("family"));Act(EKeys::Left);Check(Simulation.Frame.Focus==6,TEXT("parent before birth"));
            Act(EKeys::End);Check(Simulation.Frame.Focus==32,TEXT("restore live child"));break;
          case 141:{
            Visit(306,3530,false);Act(EKeys::Y);
            Check(Shot==3,TEXT("visit first shore"));
            const int32 Id=Simulation.Frame.Focus;
            Act(EKeys::Left);
            Check(Shot==0&&!Simulation.Record().marks[LL_LANDFALL].tick,TEXT("shore before landing"));
            Act(EKeys::End);
            Check(Simulation.Frame.Focus==Id&&Simulation.Frame.Tick==3530,TEXT("return to shore"));
            break;
          }
          case 142:Act(EKeys::Four);break;
          case 143:Check(QualityTier==2&&RenderScale==75,TEXT("10x scale"));ShotOf(TEXT("29-fast"));break;
          case 144:Act(EKeys::SpaceBar);break;
          case 145:Check(bFreeze&&QualityTier==0&&RenderScale==100,TEXT("pause restores full scale"));ShotOf(TEXT("30-pause"));break;
          case 146:Act(EKeys::Three);break;
          case 147:Check(QualityTier==1&&RenderScale==87,TEXT("3x scale"));Act(EKeys::P);break;
          case 148:Check(QualityTier==0&&RenderScale==100,TEXT("locked full quality"));Act(EKeys::P);Act(EKeys::Two);break;
          case 149:
            Check(QualityTier==0&&RenderScale==100,TEXT("native at 1x"));
            Act(EKeys::F8);
            Check(bPhoto&&FScreenshotRequest::IsScreenshotRequested(),TEXT("photograph"));
            break;
          case 150:Check(!bPhoto&&!Hits.IsEmpty(),TEXT("controls after photograph"));break;
          default:UE_LOG(LogTemp,Display,TEXT("LUMEN_WATCH_DONE"));FPlatformMisc::RequestExit(false);break;
        }
        return;
    }
    // The world runs at 16 Hz. Cinematic sampling is finer than live play.
    const float Step=Genesis>=0.||Film>=0.||AgeFilm>=0.?.0625f:FMath::Min(.25f,float((11520.-Simulation.Cursor())/16.));
    const int32 Before=Simulation.Frame.Focus;
    Advance(Step);DisplayGain=FMath::Min(1.f,DisplayGain+Step*.81f);
    if(Genesis<0.&&Film<0.&&AgeFilm<0.)Idle+=Step;
    ObserveOcean(Step);
    const int32 Tick=Simulation.Frame.Tick;
    if(Before!=Simulation.Frame.Focus)
        UE_LOG(LogTemp,Display,TEXT("LUMEN_FOCUS tick=%d %d -> %d"),Tick,Before,Simulation.Frame.Focus);
    if (Genesis >= 0.)
        return;
    Check(Film < 0. && AgeFilm < 0. && WatchMode() == LumeWatch::EMode::FreeRoam,
        TEXT("automatic film or tracking during free roam"));
    if (PlayerView.State().HasLens)
    {
        static const auto Opening = PlayerView.Capture();
        Check(Lens->GetComponentTransform().Equals(Opening.Lens.World, 1.e-6)
            && Lens->FieldOfView == Opening.Lens.Fov, TEXT("idle camera moved during crossing, loss or first site"));
    }
    static constexpr int32 At[]={300,477,729,1260,1877,2400,3197,3340,3560,4340,4922,5890,6210,6280,7060,7490,8750,10100,11120,11400};
    if(Capture<UE_ARRAY_COUNT(At)&&Tick>=At[Capture]){
        const FString Label=FString::Printf(TEXT("%02d-at-%05d"),Capture,Tick);
        ShotOf(*Label);Capture++;
    }
    if(Tick>=11520){
        Check(Simulation.StateHash()==1634034152u && Simulation.Record().bestScore==90 && Simulation.Record().peakPopulation==39,TEXT("twelve minutes"));
        // The former site film selected its guest. Choose the same known
        // survivor explicitly for the remaining history checks.
        for (int32 I = 0; I < Simulation.Frame.Bodies.Num() && Simulation.Frame.Focus != 73; ++I)
            Act(EKeys::Tab);
        Check(Simulation.Frame.Focus == 73 && WatchMode() == LumeWatch::EMode::FreeRoam,
            TEXT("inspect the site guest without following"));
        Capture=100;NextCapture=0;Idle=0;
    }
}
