// Exercise the real HUD hit rectangles, input dispatch, and both clocks.
// Only the proof driver advances the wild world. Lesson playback uses Tick.
#include "Landfall.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

void ALumeStage::LearnTest()
{
    if(FScreenshotRequest::IsScreenshotRequested()){Draws=0;return;}
    const FString Folder=FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Learn")));
    const auto Fail=[&](const TCHAR* Reason){
        UE_LOG(LogTemp,Error,TEXT("LUMEN_LEARN_FAILED step=%d %s"),Capture,Reason);
        FPlatformMisc::RequestExitWithStatus(false,8);
    };
    if(Draws<(Capture==0?60:6))return;
    if(Simulation.Review&&!Simulation.Review->Ready()){
        if(Simulation.Review->Failed||Draws>400)return Fail(TEXT("lesson verification"));
        return;
    }
    Draws=0;
    const auto Hit=[&](FKey Key){
        for(int32 I=Hits.Num()-1;I>=0;--I)if(Hits[I].Key==Key){
            const FVector2D P=Hits[I].Area.GetCenter();
            return PickAction(P.X,P.Y)==Key;
        }
        return false;
    };
    const auto Click=[&](FKey Key){
        if(!Hit(Key))return false;
        Act(Key);
        return true;
    };
    const auto ShotOf=[&](const TCHAR* Name){
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(Folder,FString(Name)+TEXT(".png")),false,false);
    };
    const auto Page=[&](ELearnTopic Topic,bool Tried=false){
        return LearnTopic==Topic&&bLearnTry==Tried&&bFreeze;
    };
    const FLumeFrame& F=Simulation.Frame;
    static uint32 World=0,Tide=0,Memory=0;
    static int32 Focus=0;
    static double Cursor=0.,Position=0.;
    const auto Remember=[&](){
        World=Simulation.StateHash();Tide=Simulation.TideHash();
        Memory=Simulation.SocialHash();
        Cursor=Simulation.Cursor();Focus=F.Focus;
    };
    const auto Unchanged=[&](){
        return Simulation.Cursor()==Cursor&&F.Focus==Focus&&Simulation.StateHash()==World&&Simulation.TideHash()==Tide&&
            Simulation.SocialHash()==Memory;
    };
    if(Learning()){
        const int32 Tabs=LightSample==INDEX_NONE?6:3;
        if(Hits.Num()!=Tabs+5||!Hit(EKeys::Seven)||!Hit(EKeys::SpaceBar)||!Hit(EKeys::Escape)||!Hit(EKeys::Left)||!Hit(EKeys::Right))
            return Fail(TEXT("missing or leaked controls"));
        for(int32 I=0;I<Tabs;I++)if(!Hit(LearnKey(I)))return Fail(TEXT("tab hit test"));
        Act(EKeys::N);Act(EKeys::F5);Act(EKeys::F10);Act(EKeys::F9);Act(EKeys::S);Act(EKeys::H);
        Act(EKeys::F7);Act(EKeys::V);Act(EKeys::R);
        if(!Unchanged()||!bFreeze||Exploring()||bMixOpen||bHiddenUI)return Fail(TEXT("input reached the sea"));
    }
#include "LightHistoryProof.inl"

    // Each page must be reachable by pointer, with a reversible experiment.
    static const TCHAR* Names[]={TEXT("Network"),TEXT("Memory"),TEXT("Reward"),TEXT("Credit"),TEXT("Imitation"),TEXT("Evidence")};
    if(Capture>=2&&Capture<26){
        const int32 Index=(Capture-2)/4;
        const ELearnTopic Topic=ELearnTopic(Index);
        switch((Capture-2)%4){
          case 0:
            if(!Page(Topic))return Fail(TEXT("wrong topic or stale experiment"));
            ShotOf(Names[Index]);
            break;
          case 1:
            if(!Click(EKeys::SpaceBar)||!Page(Topic,true))return Fail(TEXT("experiment"));
            break;
          case 2:
            ShotOf(*(FString(Names[Index])+TEXT("-try")));
            break;
          case 3:
            Act(EKeys::Enter);
            if(!Page(Topic)||!Click(LearnKey((Index+1)%6)))return Fail(TEXT("reset or tab"));
            break;
        }
        ++Capture;
        return;
    }
    switch(Capture++){
      case 0:
        if(!IFileManager::Get().MakeDirectory(*Folder,true))return Fail(TEXT("capture folder"));
        SampleTide(29.8);Act(EKeys::SpaceBar);Remember();
        if(!bFreeze||Focus!=7)return Fail(TEXT("pause on Brin"));
        break;
      case 1:
        if(NextCapture<0.){ShotOf(TEXT("Decision"));--Capture;NextCapture=1.;}
        else if(!Click(EKeys::F12))return Fail(TEXT("decision link"));
        break;
      case 26:
        Act(EKeys::Left);
        if(!Page(ELearnTopic::Experiment))return Fail(TEXT("previous wraps"));
        Act(EKeys::Right);
        if(!Page(ELearnTopic::Network)||!Click(EKeys::Escape)||!bFreeze||Genesis!=29.8||!Unchanged())
            return Fail(TEXT("return to paused opening"));
        SampleTide(33.5);Remember();Act(EKeys::F12);
        if(!Page(ELearnTopic::Reward))return Fail(TEXT("feedback link"));
        break;
      case 27:
        Act(EKeys::F12);Act(EKeys::Enter);Act(EKeys::Four);
        if(Learning()||Genesis>=0.||bFreeze||Rate!=10.||Simulation.InPast())return Fail(TEXT("live handoff"));
        DisplayGain=1.f;Remember();
        break;
      case 28:ShotOf(TEXT("Live"));break;
      case 29:
        if(!Click(EKeys::F12)||!Page(ELearnTopic::Network))return Fail(TEXT("live link"));
        Act(EKeys::Four);
        if(!Page(ELearnTopic::Credit))return Fail(TEXT("keyboard tab"));
        Capture=50;
        break;
      case 30:
        Act(EKeys::Escape);
        if(bFreeze||Rate!=10.||!Unchanged())return Fail(TEXT("restore live speed"));
        Advance(.125f);
        if(Simulation.Cursor()<=Cursor)return Fail(TEXT("live continuation"));
        Act(EKeys::Left);Act(EKeys::I);
        if(!Simulation.InPast()||!bPanel)return Fail(TEXT("inspect history"));
        Remember();
        break;
      case 31:
        if(Simulation.HasSocialMemory()&&!Hit(EKeys::F10))return Fail(TEXT("missing social memory link"));
        ShotOf(TEXT("Inspect"));break;
      case 32:
        if(!Click(EKeys::F12)||!Page(ELearnTopic::Memory))return Fail(TEXT("inspector link"));
        break;
      case 33:
        Act(EKeys::Seven);Act(EKeys::SpaceBar);
        if(LightSample!=1||!bCompareLight)return Fail(TEXT("light archive in rewind"));
        Act(EKeys::Escape);
        if(LightSample!=INDEX_NONE||bCompareLight||!bPanel||!Simulation.InPast()||!Unchanged())return Fail(TEXT("rewind lost"));
        Act(EKeys::I);Act(EKeys::End);Act(EKeys::F1);Remember();
        break;
      case 34:ShotOf(TEXT("Help"));break;
      case 35:
        if(!Click(EKeys::F12)||!Page(ELearnTopic::Network))return Fail(TEXT("help link"));
        Act(EKeys::Escape);
        if(!bHelp||!Unchanged())return Fail(TEXT("help lost"));
        Act(EKeys::F1);Act(EKeys::A);
        break;
      case 36:ShotOf(TEXT("Atlas"));break;
      case 37:
        if(!Click(EKeys::F12)||!Page(ELearnTopic::Reward))return Fail(TEXT("atlas link"));
        Act(EKeys::Escape);Act(EKeys::F4);Act(EKeys::E);
        break;
      case 38:ShotOf(TEXT("Study"));break;
      case 39:
        if(!Click(EKeys::F12)||!Page(ELearnTopic::Experiment))return Fail(TEXT("study link"));
        break;
      case 40:
        Act(EKeys::Escape);
        if(!Wild.Open||!Wild.Hunts||Wild.Findings!=1||!Unchanged())return Fail(TEXT("study lost"));
        Act(EKeys::Escape);
        Visit(306,7030,false);Choose(61);Shot=0;
        Act(EKeys::I);Act(EKeys::Z);Remember();
        if(!Simulation.Review||Simulation.Review->Key().tick!=6070)return Fail(TEXT("Zora replay"));
        break;
      case 41:ShotOf(TEXT("Replay"));break;
      case 42:
        Act(EKeys::SpaceBar);
        Position=Simulation.Review->Position;
        if(!Simulation.Review->Playing||!Click(EKeys::F12)||!Page(ELearnTopic::Imitation))
            return Fail(TEXT("lesson link"));
        Act(EKeys::SpaceBar);
        break;
      case 43:ShotOf(TEXT("Zora"));break;
      case 44:
        Act(EKeys::Seven);Act(EKeys::Right);Act(EKeys::SpaceBar);
        if(LightSample!=2||!bCompareLight)return Fail(TEXT("light archive over replay"));
        Act(EKeys::Seven);
        if(!Page(ELearnTopic::Imitation,true)||LightSample!=INDEX_NONE)return Fail(TEXT("lost imitation experiment"));
        if(Simulation.Review->Position!=Position||!Simulation.Review->Playing)return Fail(TEXT("replay clock moved"));
        Act(EKeys::One);
        break;
      case 45:ShotOf(TEXT("Example"));break;
      case 46:
        Act(EKeys::Escape);
        if(!bFreeze||!Simulation.Review->Playing||Simulation.Review->Position!=Position||!Unchanged())
            return Fail(TEXT("return to replay"));
        break;
      case 47:
        if(Simulation.Review->Position<=Position)return Fail(TEXT("resume replay"));
        Act(EKeys::V);
        break;
      case 48:
        if(NextCapture==1.){ShotOf(TEXT("Cinema"));--Capture;NextCapture=2.;break;}
        if(Simulation.Review->Showing<0||!Click(EKeys::F12)||!Page(ELearnTopic::Imitation))
            return Fail(TEXT("3D replay link"));
        Position=Simulation.Review->Position;
        Remember();
        break;
      case 49:
        Act(EKeys::Escape);
        if(!Simulation.Review->Cinema||Simulation.Review->Position!=Position||!Unchanged())return Fail(TEXT("3D replay lost"));
        Act(EKeys::Escape);
        if(Learning()||Simulation.Review||!bPanel||bFreeze)return Fail(TEXT("inspector not restored"));
        UE_LOG(LogTemp,Display,TEXT("LUMEN_LEARN_DONE topics=6 frames=22 lightHistory=6"));
        FPlatformMisc::RequestExit(false);
        break;
    }
}
