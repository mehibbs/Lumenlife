#include "Landfall.h"
#include "Audio.h"
#include "AudioDevice.h"
#include "AudioDeviceHandle.h"
#include "ISubmixBufferListener.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Sound/SoundWave.h"
#include "UnrealClient.h"
#include <atomic>

namespace
{
    // Load only after the real audition. A preflight must not hide a broken
    // runtime load path or prime any wave before its first use.
    FString CheckSeaWaves(const FString& Dir)
    {
        FString Manifest=TEXT("name,channels,loop,seconds\n");
        const auto CheckWave=[&](const FString& Name,int32 Channels,bool Loop){
            const FString Path=FString::Printf(TEXT("/Game/Lumen/S_%s.S_%s"),*Name,*Name);
            const auto* Wave=LoadObject<USoundWave>(nullptr,*Path);
            if(!Wave||Wave->NumChannels!=Channels||bool(Wave->bLooping)!=Loop||!(Wave->Duration>0.f))return false;
            Manifest+=FString::Printf(TEXT("S_%s,%d,%d,%.6f\n"),*Name,Channels,int32(Loop),Wave->Duration);
            return true;
        };
        for(const TCHAR* Name:{TEXT("Sea"),TEXT("Water"),TEXT("Drift"),TEXT("Foam"),TEXT("Drizzle")})
            if(!CheckWave(Name,2,true))return Name;
        for(const TCHAR* Name:{TEXT("FirstTide"),TEXT("Crossing"),TEXT("Weave"),TEXT("Rain"),
                               TEXT("Deep"),TEXT("Dawn"),TEXT("Distance"),TEXT("Rise")})
            if(!CheckWave(Name,2,false))return Name;
        for(const TCHAR* Kind:{TEXT("Feed"),TEXT("Share"),TEXT("Give"),TEXT("Take"),
                               TEXT("Bud"),TEXT("Loss"),TEXT("Scavenge"),TEXT("Pursuit")}){
            for(int32 V=1;V<=2;++V){
                const FString Name=FString(Kind)+FString::FromInt(V);
                if(!CheckWave(Name,1,false))return Name;
            }
        }
        if(!FFileHelper::SaveStringToFile(Manifest,*(Dir/TEXT("Assets.csv"))))return TEXT("save asset report");
        return FString();
    }

    // One producer, one reader. A published prefix is immutable, even if a
    // final callback arrives while the game thread is writing the WAV.
    class FSeaMixListener final : public ISubmixBufferListener
    {
    public:
        TArray<int16> PCM;
        int32 Channels=0,Hz=0;
        std::atomic<int32> Samples{0};

        FSeaMixListener(){PCM.SetNumUninitialized(32*1024*1024);}
        bool IsRenderingAudio() const override{return true;}
        const FString& GetListenerName() const override
        {
            static const FString Name(TEXT("LumenlifeAudioProof"));
            return Name;
        }
        void OnNewSubmixBuffer(const USoundSubmix*,float* Data,int32 Count,int32 Width,int32 RateHz,double) override
        {
            const int32 At=Samples.load(std::memory_order_relaxed);
            if(At<0||Count==0)return;
            if(!At){Channels=Width;Hz=RateHz;}
            if(!Data||Width!=Channels||Hz!=RateHz||Width<1||Width>8||Hz<8000||Hz>192000||
               Count<0||Count%Width||Count>PCM.Num()-At){
                Samples.store(-1);
                return;
            }
            for(int32 I=0;I<Count;++I){
                if(!FMath::IsFinite(Data[I])||FMath::Abs(Data[I])>=1.f){
                    Samples.store(-2);
                    return;
                }
                PCM[At+I]=int16(FMath::RoundToInt(Data[I]*32767.f));
            }
            Samples.store(At+Count,std::memory_order_release);
        }
    };
}

struct FLumeAudioProof
{
    enum EStep { Opening,Panel,Picture,Live,Solo,Pause,Mute,Resume,Listen,Zero,Seek,Play,Contact,Approach,Requested,Reveal,Return,Peak,Skip,Orbital,Hal,Shelter,
                 Dawn,Inspect,Continue,Handoff,Replay,Early,Done };
    EStep Step=Opening;
    double Started=FPlatformTime::Seconds(),Elapsed=0.;
    int32 PausedAt=0,FirstShore=0,Clip=0;
    int32 Played=1<<LumeScore::Deep;
    TSharedRef<FSeaMixListener,ESPMode::ThreadSafe> Tap=MakeShared<FSeaMixListener,ESPMode::ThreadSafe>();
    FAudioDeviceHandle Device;
    FString Dir=FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("AudioProof")));
    FString Events=TEXT("section,frame,seed,tick\n");
    FString Hashes;

    void Next(EStep Value){Step=Value;Elapsed=0.;}
    void Finish(const TCHAR* Error=nullptr)
    {
        if(Device){
            Device->UnregisterSubmixBufferListener(Tap,Device->GetMainSubmixObject());
            Device.Reset();
        }
        if(Error){
            const FString Message=FString::Printf(TEXT("Stage %d, %s"),int32(Step),Error);
            FFileHelper::SaveStringToFile(Message,*(Dir/TEXT("Failure.txt")));
            UE_LOG(LogTemp,Error,TEXT("LUMEN_AUDIO_FAILED %s"),*Message);
        }
        Next(Done);
        FPlatformMisc::RequestExitWithStatus(false,Error?9:0);
    }
};

// Only -LumeAudioProof calls here. Keep normal advancement, warm-up and
// playback paths. Evaluate the rendered samples independently after exit.
void ALumeStage::AudioTest(float Dt)
{
    using P=FLumeAudioProof;
    const FLumeFrame& F=Simulation.Frame;
    if(!AudioProof){
        FString UserDir;
        if(!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),UserDir)||UserDir.IsEmpty()||
           GetWorld()->IsPlayInEditor()){
            UE_LOG(LogTemp,Error,TEXT("Run the audio proof in a standalone game with an isolated -UserDir"));
            FPlatformMisc::RequestExitWithStatus(false,9);
            return;
        }
        AudioProof=MakeShared<P>();
        P& Test=*AudioProof;
        if(!IFileManager::Get().MakeDirectory(*Test.Dir,true))return Test.Finish(TEXT("output folder"));
        Test.Device=GetWorld()->GetAudioDevice();
        if(!Test.Device)return Test.Finish(TEXT("no audio mixer"));
        // Output attenuation is downstream of the tap. -MuteAudio covers
        // editor games, where the primary hardware fade is a no-op.
        Test.Device->FadeOut();
        if(IConsoleVariable* Volume=IConsoleManager::Get().FindConsoleVariable(TEXT("au.DisableAppVolume")))
            Volume->Set(1,ECVF_SetByCode);
        Test.Device->RegisterSubmixBufferListener(Test.Tap,Test.Device->GetMainSubmixObject());
        if(!F.bWild||F.Seed!=709||bSilent)return Test.Finish(TEXT("expected fresh unmuted Sea 709"));
        Test.Events+=TEXT("Water,0,709,0\n");
        return;
    }
    P& Test=*AudioProof;
    if(Test.Step==P::Done)return;
    Test.Elapsed+=Dt;
    const int32 Samples=Test.Tap->Samples.load(std::memory_order_acquire);
    if(Samples<0)return Test.Finish(Samples==-2?TEXT("non-finite or clipped mix"):TEXT("capture format or capacity"));
    if(FPlatformTime::Seconds()-Test.Started>260.)return Test.Finish(TEXT("playback timeout"));
    if(!Samples){
        if(Test.Elapsed>3.)Test.Finish(TEXT("no main submix callbacks"));
        return;
    }
    auto MarkSection=[&](const TCHAR* Name){
        Test.Events+=FString::Printf(TEXT("%s,%d,%u,%d\n"),Name,Samples/Test.Tap->Channels,F.Seed,F.Tick);
    };
    auto Mix=[&](int32 Music,int32 Creatures,int32 Water){
        MusicLevel=Music;CreatureLevel=Creatures;SeaLevel=Water;Sound();
    };
    auto Cue=[](UAudioComponent* Player,const TCHAR* Name){
        return Player&&Player->IsPlaying()&&Player->GetSound()&&Player->GetSound()->GetName()==Name;
    };
    auto SameSea=[&](uint32 Seed,int32 Tick,uint32 World,uint32 Tide){
        const uint32 Actual=Simulation.StateHash(),Ecology=Simulation.TideHash();
        Test.Hashes+=FString::Printf(TEXT("seed=%u tick=%d world=%u tide=%u\n"),F.Seed,F.Tick,Actual,Ecology);
        return F.bWild&&F.Seed==Seed&&F.Tick==Tick&&Actual==World&&Ecology==Tide;
    };
    const int32 Ticks[]={9465,40641,40749};
    const TCHAR* Seeks[]={TEXT("MaraSeek"),TEXT("TaraSeek"),TEXT("EosSeek")};
    const TCHAR* ContactSections[]={TEXT("Mara"),TEXT("Tara"),TEXT("Eos")};
    auto Scrub=[&]{
        Act(EKeys::One); // Jump straight to the moment and hold it in silence.
        MarkSection(Seeks[Test.Clip]);
        Test.Next(P::Seek);
    };
    auto NextPiece=[&]{
        MarkSection(*FString::Printf(TEXT("Next%u"),Sequence.Visits));
        Act(EKeys::F9);Act(EKeys::Enter);Act(EKeys::F9);
        Test.Next(P::Listen);
    };

    switch(Test.Step){
    case P::Opening:
        if(Test.Elapsed<6.)return;
        Act(EKeys::F9);
        Test.Next(P::Panel);
        break;
    case P::Panel:
        if(Test.Elapsed<.35)return;
        if(!bMixOpen)return Test.Finish(TEXT("F9 did not open"));
        FScreenshotRequest::RequestScreenshot(Test.Dir/TEXT("Mix.png"),true,false);
        Test.Next(P::Picture);
        break;
    case P::Picture:
        if(FScreenshotRequest::IsScreenshotRequested())return;
        Act(EKeys::F9);
        if(bMixOpen)return Test.Finish(TEXT("F9 did not close"));
        Test.Next(P::Live);
        break;
    case P::Live:
        if(F.Tick<16*8)return;
        if(!Cue(Score,TEXT("S_Deep")))return Test.Finish(TEXT("live opening music"));
        MarkSection(TEXT("Music"));Mix(100,0,0);
        Test.Next(P::Solo);
        break;
    case P::Solo:
        if(Test.Elapsed<2.)return;
        MarkSection(TEXT("Pause"));Test.PausedAt=F.Tick;
        Act(EKeys::SpaceBar);
        Test.Next(P::Pause);
        break;
    case P::Pause:
        if(Test.Elapsed<1.)return;
        if(!bFreeze||F.Tick!=Test.PausedAt)return Test.Finish(TEXT("pause"));
        Act(EKeys::M);Mix(100,100,100);Act(EKeys::SpaceBar);
        MarkSection(TEXT("Mute"));Rate=3.;
        Test.Next(P::Mute);
        break;
    case P::Mute:
        if(Test.Elapsed<1.)return;
        if(!bSilent||F.Tick<=Test.PausedAt)return Test.Finish(TEXT("mute while paused"));
        Mix(100,0,0);Act(EKeys::M);
        MarkSection(TEXT("Resume"));Rate=10.;
        Test.Next(P::Resume);
        break;
    case P::Resume:
        if(Test.Elapsed<1.5)return;
        if(bSilent||!Cue(Score,TEXT("S_Deep")))return Test.Finish(TEXT("resume"));
        Rate=1.;
        NextPiece();
        break;
    case P::Listen:
        if(Test.Elapsed<5.)return;
        if(!Sequence.Active||Sequence.Last<0||(Test.Played&(1<<Sequence.Last))||
            Score->GetSound()!=Pieces[Sequence.Last].Get()||!Score->IsPlaying())
            return Test.Finish(*FString::Printf(TEXT("repertoire #%u piece=%d active=%d played=%d sound=%s playing=%d"),
                Sequence.Visits,Sequence.Last,int32(Sequence.Active),Test.Played,*GetNameSafe(Score->GetSound()),int32(Score->IsPlaying())));
        Test.Played|=1<<Sequence.Last;
        if(Test.Played!=(1<<LumeScore::Count)-1){NextPiece();break;}
        MarkSection(TEXT("Zero"));Mix(0,0,0);
        Test.Next(P::Zero);
        break;
    case P::Zero:{
        if(Test.Elapsed<1.)return;
        Mix(0,100,0);
        Visit(709,9600,false,true);
        Test.FirstShore=F.FirstLanding;
        Act(EKeys::A);
        const int32 Index=Wild.Choices.IndexOfByPredicate([](const FLumeBeat& Beat){
            return Beat.Kind==LL_BUD&&Beat.Tick==9465&&Beat.A==121&&Beat.B==111;
        });
        if(Index<0||Test.FirstShore<=32)return Test.Finish(TEXT("Mara or landing unavailable"));
        StartClip(Index);Scrub();
        break;
    }
    case P::Seek:
        if(Test.Elapsed<.8)return;
        if(!Wild.Playback||Wild.Playing||!bFreeze||F.Tick!=Ticks[Test.Clip])return Test.Finish(TEXT("paused seek"));
        for(int32 J=0;J<5;++J)Act(EKeys::Left);
        Act(EKeys::SpaceBar);
        Test.Next(P::Play);
        break;
    case P::Play:
        if(!Wild.Playing||!bFreeze)return Test.Finish(TEXT("stalled replay"));
        if(F.Tick<Ticks[Test.Clip])return;
        if(F.Tick!=Ticks[Test.Clip])return Test.Finish(TEXT("missed replay tick"));
        MarkSection(ContactSections[Test.Clip]);
        Test.Next(P::Contact);
        break;
    case P::Contact:
        if(Test.Elapsed<1.25)return;
        if(Test.Clip==0){
            Act(EKeys::A);
            if(!SameSea(709,9600,3312381551u,3506400662u))return Test.Finish(TEXT("birth return"));
            HuntStory();
            Act(EKeys::F3);
            if(Wild.Highlights.Num()!=2)return Test.Finish(TEXT("reciprocal pursuits"));
        }else if(Test.Clip==1){
            Act(EKeys::F3);
        }else{
            Act(EKeys::A);
            if(!SameSea(71044,40789,3294524006u,2207751145u))return Test.Finish(TEXT("pursuit return"));
            Mix(100,100,100);
            Visit(709,Test.FirstShore-32,false,true);
            MarkSection(TEXT("Shore"));
            Test.Next(P::Approach);
            break;
        }
        ++Test.Clip;Scrub();
        break;
    case P::Approach:
        // Free roam records the landing without moving the player into a film.
        if (Film >= 0.) return Test.Finish(TEXT("unexpected automatic crossing"));
        if (F.Tick < Test.FirstShore) return;
        if (Landing != Test.FirstShore) return Test.Finish(TEXT("missing first landing"));
        Act(EKeys::R);
        if (Film < 0.) return Test.Finish(TEXT("crossing replay unavailable"));
        Test.Next(P::Requested);
        break;
    case P::Requested:
        if (Film < 0.) return Test.Finish(TEXT("crossing closed before playback"));
        if (WarmFrames > 0) return;
        MarkSection(TEXT("Rise"));
        Test.Next(P::Reveal);
        break;
    case P::Reveal:
        if(Film>=0.)return;
        if(Test.Elapsed<21.)return Test.Finish(TEXT("short crossing"));
        Test.Next(P::Return);
        break;
    case P::Return:
        if(Test.Elapsed<2.45)return;
        if(Crossing->IsPlaying())return Test.Finish(TEXT("wild crossing tail"));
        Mix(100,0,0);
        Act(EKeys::R);
        MarkSection(TEXT("RiseSolo"));
        Test.Next(P::Peak);
        break;
    case P::Peak:
        if(Film<4.)return;
        if(!Cue(Crossing,TEXT("S_Rise"))||Score->IsPlaying())return Test.Finish(TEXT("wild crossing music"));
        Mix(100,100,100);
        Act(EKeys::Enter);
        MarkSection(TEXT("Skip"));
        Test.Next(P::Skip);
        break;
    case P::Skip:
        if(Test.Elapsed<1.5)return;
        if(Film>=0.||Crossing->IsPlaying()||Shower->IsPlaying())return Test.Finish(TEXT("crossing skip"));
        Mix(100,0,0);
        Act(EKeys::T);
        MarkSection(TEXT("Orbit"));
        Test.Next(P::Orbital);
        break;
    case P::Orbital:
        if(TideTime()<20.)return;
        if(!Cue(Prelude,TEXT("S_FirstTide")))return Test.Finish(TEXT("classic opening"));
        Act(EKeys::Enter);Act(EKeys::O);
        MarkSection(TEXT("Opal"));
        Test.Next(P::Hal);
        break;
    case P::Hal:
        if(Film<8.)return;
        if(!Cue(Crossing,TEXT("S_Crossing")))return Test.Finish(TEXT("classic crossing"));
        Act(EKeys::D);
        MarkSection(TEXT("Weave"));
        Test.Next(P::Shelter);
        break;
    case P::Shelter:
        if(AgeFilm<11.)return;
        if(!Cue(Weave,TEXT("S_Weave")))return Test.Finish(TEXT("shelter"));
        // Keep music isolated through both openings so the output test
        // can hear leaks from either player during the gaps.
        BeginTide(true,709u);
        MarkSection(TEXT("Dawn"));
        Test.Next(P::Dawn);
        break;
    case P::Dawn:
        if(TideTime()<0.&&Prelude->IsPlaying())return Test.Finish(TEXT("early descent cue"));
        if(TideTime()<14.8)return;
        if(!Cue(Prelude,TEXT("S_FirstTide"))||Score->IsPlaying()||CanChangePiece())
            return Test.Finish(TEXT("wild opening cue"));
        Test.PausedAt=F.Tick;
        Act(EKeys::SpaceBar);
        MarkSection(TEXT("Inspect"));
        Test.Next(P::Inspect);
        break;
    case P::Inspect:
        if(Test.Elapsed<1.5)return;
        if(!bFreeze||F.Tick!=Test.PausedAt)return Test.Finish(TEXT("decision pause"));
        Act(EKeys::SpaceBar);
        MarkSection(TEXT("Continue"));
        Test.Next(P::Continue);
        break;
    case P::Continue:
        if(Genesis>=0.)return;
        if(F.Tick!=277||F.Focus!=7||Score->IsPlaying())return Test.Finish(TEXT("wild handoff"));
        MarkSection(TEXT("Handoff"));
        Test.Next(P::Handoff);
        break;
    case P::Handoff:
        if(Test.Elapsed<7.5)return;
        if(Prelude->IsPlaying()||!Cue(Score,TEXT("S_Deep"))||!CanChangePiece())
            return Test.Finish(TEXT("live cue after film"));
        BeginTide(true,709u);
        Mix(100,0,100);
        MarkSection(TEXT("Replay"));
        Test.Next(P::Replay);
        break;
    case P::Replay:
        if(TideTime()<3.)return;
        if(!Cue(Prelude,TEXT("S_FirstTide")))return Test.Finish(TEXT("second dawn"));
        Mix(100,0,0);
        Act(EKeys::Enter);
        MarkSection(TEXT("Early"));
        Test.Next(P::Early);
        break;
    case P::Early:{
        if(Test.Elapsed<1.5)return;
        if(Genesis>=0.||Prelude->IsPlaying()||Score->IsPlaying())return Test.Finish(TEXT("wild skip"));
        MarkSection(TEXT("End"));
        const FString AssetError=CheckSeaWaves(Test.Dir);
        if(!AssetError.IsEmpty())return Test.Finish(*AssetError);
        TArray<uint8> Wave;
        SerializeWaveFile(Wave,reinterpret_cast<const uint8*>(Test.Tap->PCM.GetData()),
                          Samples*int32(sizeof(int16)),Test.Tap->Channels,Test.Tap->Hz);
        if(!FFileHelper::SaveArrayToFile(Wave,*(Test.Dir/TEXT("Mix.wav")))||
           !FFileHelper::SaveStringToFile(Test.Events,*(Test.Dir/TEXT("Sections.csv"))))return Test.Finish(TEXT("save capture"));
        const FString Report=FString(TEXT("LUMEN_AUDIO_DONE\n"))+Test.Hashes;
        if(!FFileHelper::SaveStringToFile(Report,*(Test.Dir/TEXT("Verified.txt"))))return Test.Finish(TEXT("save receipt"));
        UE_LOG(LogTemp,Display,TEXT("%s"),*Report);
        Test.Finish();
        break;
    }
    case P::Done: break;
    }
}
