#include "Landfall.h"

FKey ALumeStage::LearnKey(int32 Index)
{
    static const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
    static_assert(UE_ARRAY_COUNT(Keys)==int32(ELearnTopic::None));
    return Keys[Index];
}

void ALumeStage::LearnInput(FKey Button)
{
    if(!Learning()){
        if(bHiddenUI||bMixOpen||bLibrary||PrimeLeft||Wild.Playback)return;
        if(Simulation.Review){
            if(!Simulation.Review->Ready())return;
            LearnTopic=ELearnTopic::Imitation;
        }else if(Wild.Open){
            LearnTopic=Wild.Hunts?ELearnTopic::Experiment:ELearnTopic::Reward;
        }else if(bHelp){
            LearnTopic=ELearnTopic::Network;
        }else if(Genesis>=0.){
            if(!bFreeze||TideTime()<11.5||TideTime()>=20.8)return;
            LearnTopic=TideTime()<16.1?ELearnTopic::Network:ELearnTopic::Reward;
        }else{
            if(Film>=0.||AgeFilm>=0.)return;
            LearnTopic=bPanel?ELearnTopic::Memory:ELearnTopic::Network;
        }
        bLearnPaused=bFreeze;
        bFreeze=true;bLearnTry=false;ExitWindow=0.f;
        Hits.Reset();
        Sound();
        return;
    }
    const auto Key=[&](FKey K){return Button.IsValid()?K==Button:Observer->WasInputKeyJustPressed(K);};
    if(Key(EKeys::Escape)||Key(EKeys::F12)){
        LearnTopic=ELearnTopic::None;
        bFreeze=bLearnPaused;bLearnTry=false;
        Hits.Reset();
        Sound();
        return;
    }
    if(Key(EKeys::SpaceBar)||Key(EKeys::Enter)){
        bLearnTry=!bLearnTry;
        return;
    }
    constexpr int32 Count=int32(ELearnTopic::None);
    int32 Index=int32(LearnTopic);
    if(Key(EKeys::Left))Index=(Index+Count-1)%Count;
    else if(Key(EKeys::Right)||Key(EKeys::Tab))Index=(Index+1)%Count;
    else for(int32 I=0;I<Count;++I)if(Key(LearnKey(I)))Index=I;
    if(Index!=int32(LearnTopic)){
        LearnTopic=ELearnTopic(Index);
        bLearnTry=false;
    }
}
