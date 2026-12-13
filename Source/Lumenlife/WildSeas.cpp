#include "Landfall.h"
#include "LumeNames.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

void ALumeStage::BeginWild(uint32 Seed)
{
    Visit(Seed,0,false,true);
    bHiddenUI=false;Shot=0;Yaw=29.;Pitch=63.;Zoom=9.;Rate=1.;
    bAutoCamera=true;
    Welcome=5.6f;
    Sound();
}

void ALumeStage::Restored()
{
    if(Film>=0)LeaveFilm(false);
    Genesis=-1.;OceanWarm=0;DiscoveryLeft=0;Prelude->Stop();SeenEvents=127;
    Touch->Stop();SoundLeft=0;Welcome=0;AutoElapsed=0;
    const FLumeFrame& Saved=Simulation.Frame;
    LastKeep=Saved.Tick;
    SavedTick=HeardTick=Saved.Tick;
    Landing=Saved.FirstLanding;Hero=Saved.Pioneer;LiveFocus=0;Idle=0.f;StoryTick=Saved.Tick;StoryDelay=0.f;
    WorldLabel=Saved.Seed==306?TEXT("Opal Deep"):Saved.Seed==101?TEXT("Sapphire"):FString::Printf(TEXT("Sea %u"),Saved.Seed);
    Shot=0;bAutoCamera=false;bLibrary=bHelp=bWorks=bJournal=bPanel=bFamily=bHiddenUI=false;bFreeze=true;Rate=1;
    Choose(Saved.Focus);Sound();
    Note(TEXT("World restored    /    Space to continue"));
}

void ALumeStage::AutoSave()
{
    if(!Simulation.Frame.bWild||Wild.Open||bBench||bProof||bWalkthrough||Simulation.InPast()
        ||Simulation.Review||!Simulation.CanResume()||Simulation.Frame.Tick-SavedTick<16*10)return;
    if(Simulation.Export(true).IsEmpty())Note(TEXT("Autosave failed    /    S to retry manually"));
    else SavedTick=Simulation.Frame.Tick;
}

bool ALumeStage::LibraryInput(FKey Button)
{
    auto Key=[&](FKey K){return Button.IsValid()?K==Button:Observer->WasInputKeyJustPressed(K);};
    if(!bLibrary){
        if(!Key(EKeys::Home)||Genesis>=0.||Film>=0.||AgeFilm>=0.||bHelp)return false;
        AutoSave();
        Seas=Simulation.Library();SeaIndex=0;SaveError.Reset();ReplaceAction=EKeys::Invalid;
        bLibrary=true;bSavedPause=bFreeze;bFreeze=true;bHiddenUI=false;ExitWindow=0;
        DisplayGain=1;Welcome=0;Sound();
        return true;
    }
    FKey Next;
    if(ReplaceAction.IsValid()){
        if(Key(EKeys::Escape)||Key(EKeys::Home)){
            ReplaceAction=EKeys::Invalid;SaveError.Reset();
            return true;
        }
        if(!Key(EKeys::S)&&!Key(EKeys::Enter))return true;
        if(Key(EKeys::S)){
            if(Simulation.Export().IsEmpty()){
                SaveError=TEXT("Save failed. Your current sea is still open.");
                return true;
            }
            if(Simulation.CanResume()&&!Simulation.InPast())LastKeep=Simulation.Frame.Tick;
        }
        Next=ReplaceAction;ReplaceAction=EKeys::Invalid;
    }else if(Key(EKeys::Home)||Key(EKeys::Escape)){
        bLibrary=false;bFreeze=bSavedPause;Sound();
        return true;
    }else{
        if(Key(EKeys::N))Next=EKeys::N;
        if(Key(EKeys::T))Next=EKeys::T;
        if(Key(EKeys::R))Next=EKeys::R;
        if(Key(EKeys::D))Next=EKeys::D;
        if(!Seas.IsEmpty()){
            const bool Up=Key(EKeys::Up)||Key(EKeys::MouseScrollUp);
            const bool Down=Key(EKeys::Down)||Key(EKeys::MouseScrollDown);
            if(Up||Down)SeaIndex=(SeaIndex+Seas.Num()+(Up?-1:1))%Seas.Num();
            for(int32 Row=0;Row<SeaRows;Row++){
                const int32 Index=SeaIndex/SeaRows*SeaRows+Row;
                if(Key(FWildlife::RowKey(Row))&&Seas.IsValidIndex(Index))SeaIndex=Index;
            }
            if(Key(EKeys::Enter))Next=EKeys::Enter;
        }
        if(!Next.IsValid())return true;
        if(Simulation.Present()>0&&LastKeep!=Simulation.Present()){
            ReplaceAction=Next;SaveError.Reset();
            return true;
        }
    }
    if(Next==EKeys::Enter){
        if(Seas.IsValidIndex(SeaIndex)&&Simulation.Restore(Seas[SeaIndex]))Restored();
        else SaveError=TEXT("This save failed verification. The current world is safe.");
    }else{
        bLibrary=false;bFreeze=false;
        if(Next==EKeys::T)BeginTide();
        else if(Next==EKeys::D){Visit(306,8941,false);StartWeave(false);}
        else BeginWild(Next==EKeys::R?Simulation.Frame.Seed:FGuid::NewGuid().A);
    }
    return true;
}

// Brief filtered water, shell and membrane noises. The camera listens only
// to the followed animal. Skip jumps and never feed sound back into life.
void ALumeStage::HearContact(float Dt)
{
    const FLumeFrame& F=Simulation.Frame;
    SoundLeft-=Dt;
    if(SoundLeft<=0.f&&Touch->IsPlaying())Touch->Stop();
    const int32 From=HeardTick;
    HeardTick=F.Tick;
    if(!F.bWild||F.Tick<=From||F.Tick-From>12||bFreeze||bSilent||Simulation.Review||Film>=0.||AgeFilm>=0.
        ||FParse::Param(FCommandLine::Get(),TEXT("nosound")))return;
    int32 Kind=0;
    for(int32 I=F.Beats.Num()-1;I>=0&&F.Beats[I].Tick>From;--I){
        const auto& E=F.Beats[I];
        if(E.A!=F.Focus&&E.B!=F.Focus)continue;
        Kind=E.Kind;
        if(Kind==LL_BUD)break;
    }
    if(!Kind||(SoundLeft>.09f&&Kind!=LL_BUD))return;
    const bool Snap=Kind==LL_TAKE||Kind==LL_PURSUIT;
    const bool Bud=Kind==LL_BUD;
    const bool Soft=Kind==LL_GIVE||Kind==LL_SHARE;
    const float Length=Bud?.52f:Snap?.17f:Soft?.36f:.26f;
    const float Cut=Snap?.53f:Bud?.083f:Soft?.17f:Kind==LL_SCAVENGE?.31f:.11f;
    FRandomStream Rng(F.Focus*7919u+F.Tick);
    TArray<int16> Buffer;
    Buffer.SetNumUninitialized(int32(24000*Length));
    float Low=0,Slow=0;
    for(int32 I=0;I<Buffer.Num();I++){
        const float U=float(I)/Buffer.Num();
        const float Amplitude=Bud?(.24f+.76f*FMath::Square(FMath::Sin(U*5.6f))):1.f;
        Low+=(Rng.FRandRange(-1.f,1.f)-Low)*Cut*(1.f-.7f*U);
        Slow+=(Low-Slow)*.032f;
        const float Shape=FMath::Min(U*(Snap?45.f:12.f),1.f)*FMath::Square(1.f-U)*Amplitude;
        Buffer[I]=int16((Low-Slow)*Shape*(Snap?5400.f:12500.f));
    }
    auto* Wave=NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(24000);Wave->NumChannels=1;
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Buffer.GetData()),Buffer.Num()*sizeof(int16));
    Touch->Stop();Touch->SetSound(Wave);Touch->Play();SoundLeft=Length+.08f;
}
