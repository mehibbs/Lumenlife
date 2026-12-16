#include "Landfall.h"
#include "LumeNames.h"
#include "Components/AudioComponent.h"

void ALumeStage::BeginWild(uint32 Seed,bool Social,uint32 WorkingRules)
{
    Visit(Seed,0,false,true,Social,WorkingRules);
    bHiddenUI=false;Shot=0;Yaw=29.;Pitch=63.;Zoom=9.;Rate=1.;
    BeginWatch();
    Welcome=5.6f;
    Sound();
}

void ALumeStage::Restored()
{
    // A successful load has already replaced the live ledger and focus.
    bReturnFromCrossing = false;
    if(Film>=0)LeaveFilm(false);
    Genesis=-1.;OceanWarm=0;DiscoveryLeft=0;Prelude->Stop();SeenEvents=127;
    Weave->Stop();AgeFilm=-1.;Welcome=0;AutoElapsed=0;
    const FLumeFrame& Saved=Simulation.Frame;
    LastKeep=Saved.Tick;
    SavedTick=Saved.Tick;
    ResetAudio(Saved.Seed,Saved.Tick);
    Landing=Saved.FirstLanding;Hero=Saved.Pioneer;LiveFocus=0;Idle=0.f;StoryTick=Saved.Tick;StoryDelay=0.f;
    WorldLabel=Saved.Seed==306?TEXT("Opal Deep"):Saved.Seed==101?TEXT("Sapphire"):FString::Printf(TEXT("World %u"),Saved.Seed);
    Shot=0;bAutoCamera=false;bLibrary=bHelp=bWorks=bJournal=bPanel=bFamily=bHiddenUI=false;bFreeze=true;Rate=1;
    Choose(Saved.Focus);
    bFrameChoice = false;
    BeginWatch();
    Sound();
    Note(TEXT("World restored    /    Space to continue"));
}

void ALumeStage::AutoSave()
{
    if (DeskVisit) return;
    if(!Simulation.Frame.bWild||Wild.Open||bBench||bProof||bWalkthrough||bAudioProof||Simulation.InPast()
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
            const FString File = Simulation.Export();
            if(File.IsEmpty()){
                SaveError=TEXT("Save failed. Your current world is still open.");
                return true;
            }
            if(Simulation.CanResume()&&!Simulation.InPast())LastKeep=Simulation.Frame.Tick;
            if (Simulation.CanResume())
                BindGuideSave(File);
        }
        Next=ReplaceAction;ReplaceAction=EKeys::Invalid;
    }else if(Key(EKeys::Home)||Key(EKeys::Escape)){
        bLibrary=false;bFreeze=bSavedPause;Sound();
        return true;
    }else{
        if(Key(EKeys::N))Next=EKeys::N;
        if(Key(EKeys::B))Next=EKeys::B;
        if(Key(EKeys::W)||Key(EKeys::P)||Key(EKeys::E)||Key(EKeys::J)){
            if(Simulation.Frame.Rules==LL_RULE_REFERENCE){
                SaveError=TEXT("Shore experiments are unavailable in reference mode.");
                return true;
            }
            Next=Key(EKeys::P)?EKeys::P:Key(EKeys::W)?EKeys::W:Key(EKeys::J)?EKeys::J:EKeys::E;
        }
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
        if (Seas.IsValidIndex(SeaIndex) && Simulation.Restore(Seas[SeaIndex]))
        {
            Restored();
            RestoreGuideSave(Seas[SeaIndex]);
        }
        else SaveError=TEXT("This save failed verification. The current world is safe.");
    }else{
        bLibrary=false;bFreeze=false;
        if(Next==EKeys::T)BeginTide();
        else if(Next==EKeys::D){Visit(306,8941,false);StartWeave(false);}
        else if(Next==EKeys::R&&!Simulation.Frame.bWild)Visit(Simulation.Frame.Seed,0,false);
        else if(Next==EKeys::R)BeginWild(Simulation.Frame.Seed,Simulation.HasSocialMemory(),
            Simulation.IsWorkingShore()||Simulation.IsBlueprint()?Simulation.Frame.Rules:0u);
        else BeginWild(FGuid::NewGuid().A,Next==EKeys::B,Next==EKeys::P?uint32(LL_RULE_WORKING_SHORE_V2):
            Next==EKeys::W?uint32(LL_RULE_WORKING_SHORE_V1):Next==EKeys::E?uint32(LL_RULE_BLUEPRINT):
            Next==EKeys::J?uint32(LL_RULE_TASTE):0u);
    }
    return true;
}
