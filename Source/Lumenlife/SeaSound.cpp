#include "Landfall.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Sound/SoundWave.h"

namespace
{
    constexpr TCHAR MixSection[]=TEXT("Lumenlife.Sound");
    USoundWave* LoadWave(const TCHAR* Name,bool Loop=false)
    {
        const FString Path=FString::Printf(TEXT("/Game/Lumen/S_%s.S_%s"),Name,Name);
        USoundWave* Wave=LoadObject<USoundWave>(nullptr,*Path);
        if(Wave&&bool(Wave->bLooping)!=Loop){
            UE_LOG(LogTemp,Warning,TEXT("Wrong looping mode for %s"),Name);
            return nullptr;
        }
        if(Wave){
            Wave->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
        }else UE_LOG(LogTemp,Warning,TEXT("Missing sound %s"),Name);
        return Wave;
    }
    void StartBed(UAudioComponent* Voice,const TCHAR* Name)
    {
        if(USoundWave* Wave=LoadWave(Name,true)){
            Voice->SetSound(Wave);
            Voice->SetVolumeMultiplier(0.f);
            Voice->Play();
        }
    }
    void Gain(UAudioComponent* Voice,float Value)
    {
        if(!FMath::IsNearlyEqual(Voice->VolumeMultiplier,Value,.0001f)||(Value==0.f&&Voice->VolumeMultiplier>0.f))
            Voice->SetVolumeMultiplier(Value);
    }

    // Seconds on the audio clock, independent of the simulation rate.
    struct FContactEnvelope
    {
        float Attack=0.f;
        float Level=1.f;
        float ReleaseAt=0.f;
        float RepeatAfter=0.f;
    };

    FContactEnvelope ContactEnvelope(int32 Kind)
    {
        // Leave the second release of Share and the opening of Bud intact.
        switch(Kind){
        case LL_FEED:  return {.110f,.90f,.170f,.55f};
        case LL_SHARE: return {.085f,.84f,.295f,.65f};
        case LL_BUD:   return {.095f,.94f};
        default:       return {};
        }
    }

    bool IsContactTake(const TArray<TObjectPtr<USoundWave>>& Bank,USoundBase* Wave,int32 Kind)
    {
        const int32 First=2*(Kind-1);
        return Wave&&Bank.IsValidIndex(First+1)&&(Wave==Bank[First].Get()||Wave==Bank[First+1].Get());
    }

    // Reuse each voice's last start time even after its tail finishes.
    // An intervening sound may reuse that voice and end the run of repeats.
    bool RecentMeal(const TArray<TObjectPtr<UAudioComponent>>& Voices,
        const TArray<TObjectPtr<USoundWave>>& Bank,int32 Kind,float Now)
    {
        const float Gap=ContactEnvelope(Kind).RepeatAfter;
        if(Gap<=0.f)return false;
        for(const auto& Voice:Voices){
            if(IsContactTake(Bank,Voice->GetSound(),Kind)&&Now-Voice->TimeAudioComponentPlayed<Gap)return true;
        }
        return false;
    }

    void ReleaseMeal(UAudioComponent* Voice,const TArray<TObjectPtr<USoundWave>>& Bank,float Now)
    {
        if(!Voice->IsPlaying()||Voice->GetPlayState()!=EAudioComponentPlayState::Playing)return;
        for(const int32 Kind:{LL_FEED,LL_SHARE}){
            if(!IsContactTake(Bank,Voice->GetSound(),Kind))continue;
            if(Now-Voice->TimeAudioComponentPlayed>=ContactEnvelope(Kind).ReleaseAt)
                Voice->FadeOut(.075f,0.f);
            return;
        }
    }
}

void ALumeStage::BuildAudio()
{
    bAudio=!FParse::Param(FCommandLine::Get(),TEXT("nosound"));
    if(!bAudio)return;
    if(!bAudioProof&&!bProof&&!bBench&&!bWalkthrough){
        auto Read=[](const TCHAR* Key,int32& Value){
            GConfig->GetInt(MixSection,Key,Value,GGameUserSettingsIni);
            Value=FMath::Clamp(Value,0,100);
        };
        Read(TEXT("Music"),MusicLevel);
        Read(TEXT("Creatures"),CreatureLevel);
        Read(TEXT("Sea"),SeaLevel);
        GConfig->GetBool(MixSection,TEXT("Mute"),bSilent,GGameUserSettingsIni);
    }
    StartBed(Undercurrent,TEXT("Sea"));
    StartBed(Surf,TEXT("Water"));
    StartBed(Drift,TEXT("Drift"));
    StartBed(Foam,TEXT("Foam"));
    StartBed(Drizzle,TEXT("Drizzle"));
    Weave->SetSound(LoadWave(TEXT("Weave")));
    Shower->SetSound(LoadWave(TEXT("Rain")));
    HalCue=LoadWave(TEXT("Crossing"));
    RiseCue=LoadWave(TEXT("Rise"));
    USoundWave* Opening=LoadWave(TEXT("FirstTide"));
    Prelude->SetSound(Opening);
    Pieces={LoadWave(TEXT("Deep")),LoadWave(TEXT("Dawn")),LoadWave(TEXT("Distance")),Opening,Opening};
    // Two performances of each contact, in LLBeat order.
    for(const TCHAR* Stem:{TEXT("Feed"),TEXT("Share"),TEXT("Give"),TEXT("Take"),
        TEXT("Bud"),TEXT("Loss"),TEXT("Scavenge"),TEXT("Pursuit")}){
        for(int32 I=1;I<=2;++I)Gestures.Add(LoadWave(*FString::Printf(TEXT("%s%d"),Stem,I)));
    }
    Sound();
}

void ALumeStage::ClearContacts(int32 Tick)
{
    HeardTick=Tick;
    ContactWait=DuckLeft=0;
    for(auto& Voice:Contacts){
        if(Voice->IsPlaying())Voice->Stop();
        // A seek, mute or new world also clears the last meal on each voice.
        if(Voice->GetSound())Voice->SetSound(nullptr);
    }
}

void ALumeStage::ResetAudio(uint32 Seed,int32 Tick)
{
    ClearContacts(Tick);
    Sequence.Reset(Seed);
    Score->Stop();Crossing->Stop();Shower->Stop();
    ScoreGain=1.f;
    // Do not carry a paused film into the next world.
    for(UAudioComponent* Voice:{Score.Get(),Crossing.Get(),Shower.Get(),Prelude.Get(),Weave.Get()})
        Voice->SetPaused(false);
}

void ALumeStage::Levels()
{
    const float Music=bSilent?0.f:MusicLevel*.01f;
    const float Water=bSilent?0.f:SeaLevel*.01f;
    Gain(Score,ScoreGain*Music);
    // These three classic performances have their original effects baked in.
    Gain(Prelude,Music);Gain(Crossing,Music);Gain(Weave,Music);
    Gain(Shower,bCalm?0.f:Water);
    Gain(Surf,SurfGain*Water);Gain(Undercurrent,DeepGain*Water);
    Gain(Drift,DriftGain*Water);Gain(Foam,FoamGain*Water);
    Gain(Drizzle,bCalm?0.f:RainGain*Water);
}

void ALumeStage::Sound()
{
    if(!bAudio)return;
    Levels();
    Score->SetPaused(bFreeze&&Film<0.&&AgeFilm<0.);
    Prelude->SetPaused(bFreeze);
    Crossing->SetPaused(bFreeze&&Film>=0.);
    Shower->SetPaused(bFreeze&&Film>=0.);
    Weave->SetPaused(bFreeze&&AgeFilm>=0.);
    if(bSilent||CreatureLevel==0||(bFreeze&&!Wild.Playback))ClearContacts(Simulation.Frame.Tick);
    else for(auto& Voice:Contacts)Gain(Voice,CreatureLevel*.01f);
}

void ALumeStage::UpdateSeaSound(float Dt)
{
    if(!bAudio)return;
    const auto& F=Simulation.Frame;
    const bool Cutscene=Film>=0.||AgeFilm>=0.||Genesis>=0.;
    const bool Browsing=Exploring()||bLibrary||Simulation.Review||(Wild.Open&&!Wild.Playback);
    const bool Hold=bFreeze||Browsing||Wild.Open;
    const float Above=FMath::SmoothStep(157.f,180.f,F.Time);
    const float Below=(1.f-Above)*(Genesis>=0.?FMath::SmoothStep(7.9f,10.7f,float(TideTime())):1.f);
    // The existing low sea bed carries the opening words. Leave the
    // recorded atmospheric and water arrivals on the descent's clock.
    const float OrbitBed=Genesis>=0.?FMath::SmoothStep(0.f,2.f,float(Genesis))*
        (1.f-FMath::SmoothStep(-1.f,1.f,float(TideTime()))):0.f;
    const bool Scored=Film>=0.&&Crossing->GetSound()&&MusicLevel>0;
    const float Shelter=AgeFilm>=0.&&Weave->GetSound()&&MusicLevel>0?
        .25f+.75f*FMath::SmoothStep(22.f,24.f,float(AgeFilm)):1.f;
    const float Perspective=Browsing?.36f:Wild.Playback?.68f:1.f;
    const float Target=Above*Perspective*(Scored?.25f:Shelter);
    SurfGain=FMath::FInterpConstantTo(SurfGain,Target,Dt,Target<SurfGain?3.f:.75f/1.9f);
    DeepGain=(Below*.78f+OrbitBed*.64f)*Perspective;
    if(F.Time>=180.f&&!bClosingMusic&&Prelude->IsPlaying()){
        Prelude->FadeOut(1.25f,0.f);
        bClosingMusic=true;
    }

    // Listen at the subject. The sound of the wash recedes over dry rock,
    // while water detail comes forward in close views and in the dark.
    const FLumeBody* Animal=F.Get(F.Focus);
    const float Range=Animal?float(FVector::Dist(Lens->GetComponentLocation(),Animal->Position))/FMath::Max(1.f,Animal->Radius):46.f;
    const float Wide=FMath::SmoothStep(12.f,48.f,Range);
    const float Bank=Animal?FMath::SmoothStep(10.f,280.f,F.Bed(Animal->Position.X,Animal->Position.Y)):0.f;
    const float Near=F.bWild&&!Cutscene?Perspective*(1.f-.32f*Wide):0.f;
    DriftGain=FMath::FInterpTo(DriftGain,Near*Below*(1.25f-.35f*F.Daylight),Dt,1.7f);
    FoamGain=FMath::FInterpTo(FoamGain,Near*Above*(1.f-.78f*Bank),Dt,1.7f);
    const float Rain=Cutscene||bCalm?0.f:Perspective*F.ApproachingRain();
    RainGain=FMath::FInterpTo(RainGain,Rain,Dt,6.f);

    if(F.bWild&&!bProof&&!bWalkthrough){
        const auto Action=Sequence.Step(Dt,Cutscene,Hold,Above<.5f,F.Daylight,
            !F.FirstLanding&&F.Time>=180.f&&F.Time<=270.f);
        if(Action==LumeScore::EAction::Release){
            Score->SetPaused(false);
            Score->FadeOut(Cutscene?.4f:LumeScore::Tail[Sequence.Last],0.f);
        }
        DuckLeft=FMath::Max(0.f,DuckLeft-Dt);
        float Open=.82f+.18f*Wide;
        if(Sequence.Active&&Sequence.Last>=LumeScore::Satie){
            // On the shared recording ramp the component multiplier instead
            // of FadeIn. UE 5.8's internal fader finishes a delayed stop
            // when its initial fade completes, ending the excerpt early.
            const int32 I=Sequence.Last;
            const float Elapsed=LumeScore::PlayFor[I]-LumeScore::Tail[I]-float(Sequence.Remaining);
            Open*=FMath::SmoothStep(0.f,2.f,Elapsed);
            if(Action==LumeScore::EAction::Start)ScoreGain=0.f;
        }
        // A cue may already be fading when the film interrupts it. Lower
        // even that tail during warm-up, then free the voice on the cut.
        ScoreGain=Cutscene?ScoreGain*.33f:FMath::FInterpTo(ScoreGain,Open*(DuckLeft>0.f?.68f:1.f),Dt,DuckLeft>0.f?23.f:2.8f);
        if(Action==LumeScore::EAction::Start&&Pieces[Sequence.Last]){
            Score->SetSound(Pieces[Sequence.Last]);
            Score->SetPaused(false);
            Gain(Score,bSilent?0.f:ScoreGain*MusicLevel*.01f);
            // A long render stall must not expose the next movement of the
            // shared recording while the stage clock is catching up.
            if(Sequence.Last>=LumeScore::Satie){
                Score->Play(LumeScore::Offset[Sequence.Last]);
                Score->StopDelayed(LumeScore::PlayFor[Sequence.Last]+.1f);
            }else Score->FadeIn(.65f);
        }
    }
    Levels();
}

void ALumeStage::HearContact(float Dt)
{
    if(!bAudio)return;
    const float Now=float(GetWorld()->GetAudioTimeSeconds());
    for(auto& Voice:Contacts)ReleaseMeal(Voice,Gestures,Now);
    const auto& F=Simulation.Frame;
    ContactWait=FMath::Max(0.f,ContactWait-Dt);
    const int32 From=HeardTick;
    HeardTick=F.Tick;
    if(!F.bWild||bSilent||CreatureLevel==0||F.Tick<=From||F.Tick-From>40||
        Simulation.Review||Genesis>=0.||Film>=0.||AgeFilm>=0.||Exploring()||bLibrary)return;
    const FLumeBeat* Selected=nullptr;
    if(Wild.Playback&&Wild.Choices.IsValidIndex(Wild.Index)){
        // A moving clip owns its sound even while the parent world is frozen.
        // Only its featured event and the other half of an exchange qualify.
        const FLumeBeat& E=Wild.Choices[Wild.Index];
        if(E.Tick>From&&E.Tick<=F.Tick)Selected=&E;
    }else if(!bFreeze&&!Wild.Open&&F.Focus){
        constexpr int Rank[]={0,1,3,2,4,8,6,5,7};
        int Best=0;
        for(int32 I=F.Beats.Num()-1;I>=0&&F.Beats[I].Tick>From;--I){
            const auto& E=F.Beats[I];
            if(E.Tick>F.Tick||(E.A!=F.Focus&&E.B!=F.Focus)||E.Kind<=0||E.Kind>LL_PURSUIT)continue;
            if(Rank[E.Kind]>Best){Selected=&E;Best=Rank[E.Kind];}
        }
    }
    if(!Selected||(ContactWait>0.f&&Selected->Kind!=LL_BUD))return;
    const FLumeBeat* Reply=FWildlife::ReturnDrain(F,*Selected);
    auto Speak=[&](const FLumeBeat& E,bool Returning){
        const unsigned Id=LumeScore::Mix(F.Seed^(unsigned(E.Tick)*7919u)^(unsigned(E.A)*193u)^unsigned(E.B));
        const int32 Index=2*(E.Kind-1)+int32(Id&1);
        if(!Gestures.IsValidIndex(Index)||!Gestures[Index])return;
        // Keep the shared timer and ducking schedule even for a skipped repeat.
        if(!Wild.Playback&&RecentMeal(Contacts,Gestures,E.Kind,Now))return;
        UAudioComponent* Channel=nullptr;
        for(auto& Voice:Contacts)if(!Voice->IsPlaying()){Channel=Voice;break;}
        if(!Channel)return;
        // Use a small arc in front of the listener. This keeps mono contacts
        // legible on a wide shot while respecting the subjects' screen sides.
        const auto* SubjectBody=F.Get(E.A);
        const FVector Origin=SubjectBody?SubjectBody->Position:E.Position;
        const FVector RelativePos=Origin-Lens->GetComponentLocation();
        const float Across=float(FVector::DotProduct(RelativePos,Lens->GetRightVector()));
        const float Distance=FMath::Max(1.f,float(RelativePos.Size()));
        float Pan=FMath::Clamp(3.f*Across/Distance,-.72f,.72f);
        if(Reply){
            const auto* Other=F.Get(E.B);
            const double Separation=Other?FVector::DotProduct(Origin-Other->Position,Lens->GetRightVector()):0.;
            Pan=(Separation==0.?E.A<E.B:Separation<0.)?-.56f:.56f;
        }
        Channel->SetRelativeLocation(FVector(120.,Pan*100.,0.));
        Channel->SetSound(Gestures[Index]);
        Channel->SetPitchMultiplier(.975f+.05f*float((Id>>9)&255u)/255.f);
        // Keep the close view at full level. Live contacts across the bay
        // recede with distance even though the pan arc travels with the lens.
        constexpr float DefaultRadius=170.f; // same fallback as the camera, in cm
        constexpr float CloseRadii=12.f; // start of the wide view in UpdateSeaSound
        const float Radius=SubjectBody?SubjectBody->Radius:DefaultRadius;
        const float Proximity=Wild.Playback?1.f:FMath::Min(1.f,CloseRadii*Radius/Distance);
        const FContactEnvelope Envelope=ContactEnvelope(E.Kind);
        Channel->SetVolumeMultiplier(CreatureLevel*.01f);
        Channel->FadeIn(Envelope.Attack,Envelope.Level*Proximity*(Returning?.82f:1.f));
    };
    Speak(*Selected,false);
    if(Reply)Speak(*Reply,true);
    const bool Feature=Selected->Kind==LL_BUD||Selected->Kind==LL_PURSUIT||Reply;
    ContactWait=Feature?.42f:Rate>=3.?.34f:.20f;
    if(Feature)DuckLeft=.44f;
}

void ALumeStage::SaveMix() const
{
    if(!bAudio||bProof||bAudioProof||bBench||bWalkthrough)return;
    GConfig->SetInt(MixSection,TEXT("Music"),MusicLevel,GGameUserSettingsIni);
    GConfig->SetInt(MixSection,TEXT("Creatures"),CreatureLevel,GGameUserSettingsIni);
    GConfig->SetInt(MixSection,TEXT("Sea"),SeaLevel,GGameUserSettingsIni);
    GConfig->SetBool(MixSection,TEXT("Mute"),bSilent,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
}

bool ALumeStage::MixInput(FKey Button)
{
    auto Key=[&](FKey K){return Button.IsValid()?K==Button:Observer->WasInputKeyJustPressed(K);};
    if(!bMixOpen){
        bMixOpen=true;Hits.Reset();ExitWindow=0;
        return true;
    }
    if(Key(EKeys::F9)||Key(EKeys::Escape)||Key(EKeys::F1)){
        bMixOpen=false;Hits.Reset();return true;
    }
    int32* Rows[]={&MusicLevel,&CreatureLevel,&SeaLevel};
    if(Key(EKeys::Enter)&&CanChangePiece()){
        if(Score->IsPlaying())Score->FadeOut(.72f,0.f);
        Sequence.Next();
        return true;
    }
    if(Key(EKeys::M))bSilent=!bSilent;
    else if(Key(EKeys::R)){
        bSilent=false;
        for(auto* Value:Rows)*Value=100;
    }else{
        if(Key(EKeys::Up))MixRow=(MixRow+2)%3;
        if(Key(EKeys::Down)||Key(EKeys::Tab))MixRow=(MixRow+1)%3;
        // Virtual buttons in the HUD stay distinct from the camera keys.
        const FKey Less[]={EKeys::NumPadOne,EKeys::NumPadFour,EKeys::NumPadSeven};
        const FKey More[]={EKeys::NumPadThree,EKeys::NumPadSix,EKeys::NumPadNine};
        const FKey Track[]={EKeys::NumPadTwo,EKeys::NumPadFive,EKeys::NumPadEight};
        int32 Change=Key(EKeys::Left)?-10:Key(EKeys::Right)?10:0;
        for(int32 I=0;I<3;++I){
            if(Button==Less[I]||Button==More[I]){
                MixRow=I;Change=Button==Less[I]?-10:10;
            }else if(Button==Track[I]){
                MixRow=I;
                float X=0,Y=0;
                if(Observer->GetMousePosition(X,Y))for(const FObserverHit& H:Hits){
                    if(H.Key==Button){
                        const double U=(X-H.Area.Min.X)/H.Area.GetSize().X;
                        Change=10*FMath::RoundToInt(U*10.)-*Rows[I];
                        break;
                    }
                }
            }
        }
        if(Key(EKeys::Home))Change=-100;
        if(Key(EKeys::End))Change=100;
        if(!Change)return true;
        *Rows[MixRow]=FMath::Clamp(*Rows[MixRow]+Change,0,100);
    }
    Sound();SaveMix();
    return true;
}

bool ALumeStage::CanChangePiece() const
{
    const auto& F=Simulation.Frame;
    return bAudio&&!bSilent&&MusicLevel>0&&F.bWild&&!bFreeze&&Genesis<0.&&Film<0.&&AgeFilm<0.
        &&(F.FirstLanding||F.Time<180.f||F.Time>270.f);
}

FString ALumeStage::NowPlaying() const
{
    if(!bAudio)return TEXT("Audio disabled at launch");
    if(bSilent)return TEXT("All sound muted");
    if(!MusicLevel)return TEXT("Music off");
    if(Genesis>=0.&&TideTime()<0.)return TEXT("First Light    /    In orbit");
    if(Crossing->IsPlaying())
        return Crossing->GetSound()==RiseCue.Get()?TEXT("Debussy    /    The Sunken Cathedral · Rise"):TEXT("Debussy    /    Clair de lune");
    if(Weave->IsPlaying())return TEXT("Beethoven    /    Moonlight Sonata");
    if(Prelude->IsPlaying())return Simulation.Frame.bWild?TEXT("First Light    /    Satie · Gymnopédie No. 1"):
        TEXT("The First Tide    /    Satie, Bach and Beethoven");
    static const TCHAR* Titles[]={
        TEXT("Debussy    /    The Sunken Cathedral"),
        TEXT("Grieg    /    Morning Mood"),
        TEXT("Dvořák    /    Largo from the New World"),
        TEXT("Satie    /    Gymnopédie No. 1"),
        TEXT("Bach    /    Prelude in C major")
    };
    if(Sequence.Active&&Score->IsPlaying())return Titles[Sequence.Last];
    return TEXT("Between pieces");
}
