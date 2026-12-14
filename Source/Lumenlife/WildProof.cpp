#include "Landfall.h"
#include "UnrealClient.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"

// Exercise the same selection, replay and loading paths as the game.
// No actors are spawned for these shots. Selected encounters come from history.
void ALumeStage::WildTest()
{
    if(FScreenshotRequest::IsScreenshotRequested())return;
    auto& F=Simulation.Frame;
    const FString Dir=FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Wild")));
    auto Test=[&](bool Passed,const TCHAR* Reason){
        if(!Passed){
            UE_LOG(LogTemp,Error,TEXT("LUMEN_WILD_FAILED %d %s"),Capture,Reason);
            FPlatformMisc::RequestExitWithStatus(false,7);
        }
        return Passed;
    };
    const TCHAR* Names[]={TEXT("start"),TEXT("reef"),TEXT("night"),TEXT("coast"),TEXT("atlas"),
        TEXT("meal"),TEXT("pearl"),TEXT("gift"),TEXT("drain"),TEXT("bud"),TEXT("loss"),
        TEXT("remains"),TEXT("pursuit"),TEXT("approach"),TEXT("worlds"),TEXT("restored"),TEXT("help"),
        TEXT("reverse"),TEXT("study"),TEXT("roles"),TEXT("two-way"),TEXT("tara"),TEXT("eos")};
    static uint32 Original=0,Ecology=0;
    static int32 FocusId=0;
    if(Draws==1){
        if(Capture==0){
            IFileManager::Get().MakeDirectory(*Dir,true);
            Welcome=4.f;
            if(!Test(F.bWild&&F.Bodies.Num()==30,TEXT("wild start")))return;
        }else if(Capture<=3){
            Welcome=0;
            Simulation.Seek(Capture==1?1600:Capture==2?7200:9600);Simulation.Render();
            const FLumeBody* Best=nullptr;
            for(const auto& Body:F.Bodies)if(!Best||Body.Pursuits>Best->Pursuits||
                (Body.Pursuits==Best->Pursuits&&Body.Generation>Best->Generation))Best=&Body;
            if(!Test(Best!=nullptr,TEXT("living subjects")))return;
            Choose(Best->Id);Shot=0;Zoom=8.5;Pitch=Capture==1?60.:28.;
            Landing=F.FirstLanding;Hero=F.Pioneer;
        }else if(Capture==4){
            FocusId=F.Focus;Original=Simulation.StateHash();Ecology=Simulation.TideHash();
            Act(EKeys::A);
            if(!Test(Wild.Open&&Wild.Choices.Num()>10&&!Wild.Ancestors.IsEmpty(),TEXT("open atlas and compare ancestors")))return;
        }else if(Capture<=12){
            if(Wild.Playback)Act(EKeys::Escape);
            const int32 Kind=Capture-4;
            Wild.Index=Wild.Choices.IndexOfByPredicate([Kind](const FLumeBeat& E){return E.Kind==Kind;});
            if(!Test(Wild.Index>=0,TEXT("event type")))return;
            const int32 At=Wild.Choices[Wild.Index].Tick;
            Act(EKeys::Enter);
            if(!Test(Wild.Playback&&F.Tick==Wild.Start&&F.Tick<=At,TEXT("start clip")))return;
            Act(EKeys::One);
            if(!Test(F.Tick==At&&!Wild.Playing,TEXT("event tick")))return;
            for(int32 J=0;J<5;J++)Act(EKeys::Right);
            if(!Test(F.Tick==FMath::Min(At+5,Wild.Stop),TEXT("frame stepping")))return;
        }else if(Capture==13){
            Act(EKeys::R);Advance(.5f);
            if(!Test(Wild.Playing&&F.Tick==Wild.Start+2,TEXT("slow review")))return;
        }else if(Capture==14){
            Act(EKeys::Escape);Act(EKeys::Escape);
            if(!Test(!Wild.Open&&F.Tick==9600&&F.Focus==FocusId&&Original==Simulation.StateHash()&&Ecology==Simulation.TideHash(),TEXT("return intact")))return;
            Act(EKeys::F3);
            if(!Test(Wild.Playback&&Wild.Highlights.Num()>=3,TEXT("highlights")))return;
            for(int32 I=0;I<12&&Wild.Playback;I++)WildAdvance(20.f);
            if(!Test(!Wild.Playback&&Wild.Open&&F.Focus==FocusId&&Simulation.TideHash()==Ecology,TEXT("highlight return")))return;
            Act(EKeys::Escape);
            Act(EKeys::Left);Act(EKeys::A);
            for(const auto& E:Wild.Choices)if(!Test(E.Tick<=F.Tick,TEXT("no future encounters")))return;
            Act(EKeys::End);
            if(!Test(Simulation.StateHash()==Original&&Simulation.TideHash()==Ecology,TEXT("live return")))return;
            for(int32 I=0;I<5;++I)if(!Test(!Simulation.Export(true).IsEmpty(),TEXT("autosave")))return;
            Act(EKeys::S);Act(EKeys::Home);
            int32 Autos=0;
            for(const auto& Item:Seas)Autos+=Item.bAuto;
            if(!Test(bLibrary&&Autos==4&&Seas.Num()>=5,TEXT("save rotation")))return;
        }else if(Capture==15){
            // Hit-test the painted menu before exercising the keyboard restore.
            // Only a target with an unobstructed centre counts.
            const auto HasMenuAction = [&](FKey Key){
                for(const FObserverHit& Hit : Hits){
                    if(Hit.Key != Key) continue;
                    const FVector2D Centre = Hit.Area.GetCenter();
                    if(PickAction(Centre.X, Centre.Y) == Key) return true;
                }
                return false;
            };
            const FKey WorldActions[] = {
                EKeys::Home, EKeys::N, EKeys::R, EKeys::B, EKeys::W, EKeys::P,
                EKeys::E, EKeys::J, EKeys::V, EKeys::G, EKeys::H, EKeys::U,
                EKeys::K, EKeys::F, EKeys::T, EKeys::D, EKeys::Up, EKeys::Down, EKeys::Enter
            };
            for(const FKey& Key : WorldActions){
                if(!Test(HasMenuAction(Key), *FString::Printf(TEXT("worlds action %s"), *Key.ToString()))) return;
            }
            for(int32 Row = 0; Row < SeaRows; ++Row){
                if(!Test(HasMenuAction(FWildlife::RowKey(Row)), TEXT("saved world hit area"))) return;
            }
            Act(EKeys::Enter);
            if(!Test(!bLibrary&&bFreeze&&F.bWild&&F.Focus==FocusId&&Simulation.StateHash()==Original&&
                Simulation.TideHash()==Ecology&&!Simulation.Forebears(FocusId).IsEmpty(),TEXT("verified restore")))return;
        }else if(Capture==16){
            Act(EKeys::F1);
        }else if(Capture==17){
            Act(EKeys::F1);Act(EKeys::Home);Act(EKeys::R);
            Simulation.Seek(9600);Simulation.Render();
            if(!Test(Simulation.StateHash()==Original&&Simulation.TideHash()==Ecology,TEXT("same seed restart")))return;
            HuntStory();
            if(!Test(Wild.Hunts&&Wild.Personal&&Wild.Choices.Num()>=2&&Wild.Choices[0].A==556&&
                Wild.Choices[0].Tick==40749&&Wild.Reversal(0)==1&&Wild.Choices[1].Tick==40641&&
                Wild.Choices[1].A==539&&FWildlife::ReturnDrain(F,Wild.Choices[0])&&
                FWildlife::ReturnDrain(F,Wild.Choices[1]),TEXT("Tara and Eos")))return;
        }else if(Capture>=18&&Capture<=20){
            Act(EKeys::E);
            if(!Test(Wild.Findings==Capture-17,TEXT("research tab")))return;
        }else if(Capture==21||Capture==22){
            if(Capture==21){
                Act(EKeys::E);
                if(!Test(Wild.Findings==0,TEXT("research cycle")))return;
            }
            Act(EKeys::F3);Act(EKeys::One);
            if(!Test(Wild.Playback&&Wild.Highlights.Num()==2&&F.Tick==(Capture==21?40641:40749),TEXT("chronological reversal")))return;
            for(int32 J=0;J<4;J++)Act(EKeys::Right);
        }else{
            Act(EKeys::Escape);Act(EKeys::F4);
            if(!Test(!Wild.Hunts&&Wild.Open&&F.Focus==539&&F.Tick==40789,TEXT("return from pursuit log")))return;
            Act(EKeys::End);Act(EKeys::Left);Act(EKeys::F4);
            for(const auto& Beat:Wild.Choices)if(!Test(Beat.Tick<=F.Tick&&Beat.Kind==LL_PURSUIT&&Beat.Value>0,TEXT("historical pursuit list")))return;
            Act(EKeys::End);
            Visit(709,9600,false,true);
            if(!Test(Simulation.StateHash()==Original&&Simulation.TideHash()==Ecology,TEXT("study leaves simulation unchanged")))return;
            const FString Report=FString::Printf(TEXT("LUMEN_WILD_DONE seed=%u world=%u tide=%u frames=%d"),F.Seed,Original,Ecology,Capture);
            FFileHelper::SaveStringToFile(Report,*FPaths::Combine(Dir,TEXT("Verified.txt")));
            UE_LOG(LogTemp,Display,TEXT("%s"),*Report);
            FPlatformMisc::RequestExit(false);
            return;
        }
        bCut=true;
    }
    if(Draws>=(Capture==0?72:21)&&Capture<UE_ARRAY_COUNT(Names)){
        const FString File=FString::Printf(TEXT("%02d-%s.png"),Capture,Names[Capture]);
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(Dir,File),false,false);
        ++Capture;Draws=0;
    }
}
