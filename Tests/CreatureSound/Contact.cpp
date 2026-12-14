// A silent command recorder. Unreal decoding, spatialisation and the output
// mix remain the responsibility of the packaged audio proof.
#include "LumenCore.h"
#include "LumeScore.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>

using int32=int;
template<class T> struct TArray:std::vector<T>
{
    using std::vector<T>::operator=;
    int Num() const{return int(this->size());}
    bool IsValidIndex(int Index) const{return Index>=0&&Index<Num();}
};
template<class T> struct TObjectPtr
{
    T* Value;
    T* Get() const{return Value;}
    T* operator->() const{return Value;}
    operator T*() const{return Value;}
};
namespace FMath
{
    float Min(float A,float B){return std::min(A,B);}
    float Max(float A,float B){return std::max(A,B);}
    float Clamp(float Value,float Low,float High){return std::clamp(Value,Low,High);}
}
struct FVector
{
    double X,Y,Z;
    FVector(double x=0,double y=0,double z=0):X(x),Y(y),Z(z){}
    FVector operator-(FVector B) const{return {X-B.X,Y-B.Y,Z-B.Z};}
    static double DotProduct(FVector A,FVector B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}
    double Size() const{return std::sqrt(DotProduct(*this,*this));}
};

struct USoundBase {int Kind=0;};
using USoundWave=USoundBase;
enum class EAudioComponentPlayState {Playing,FadingOut,Stopped};
static float AudioTime;
struct UAudioComponent
{
    USoundBase* Wave=nullptr;
    EAudioComponentPlayState State=EAudioComponentPlayState::Stopped;
    float TimeAudioComponentPlayed=0,Attack=0,Level=0,Volume=0,Release=0,Pitch=0;
    int Starts=0;
    FVector Position;
    bool IsPlaying() const{return State!=EAudioComponentPlayState::Stopped;}
    auto GetPlayState() const{return State;}
    void Stop(){State=EAudioComponentPlayState::Stopped;}
    void SetRelativeLocation(FVector Point){Position=Point;}
    void SetSound(USoundBase* Sound){Wave=Sound;}
    USoundBase* GetSound(){return Wave;}
    void SetPitchMultiplier(float Value){Pitch=Value;}
    void SetVolumeMultiplier(float Value){Volume=Value;}
    void FadeIn(float Duration,float Target)
    {
        ++Starts;
        TimeAudioComponentPlayed=AudioTime;
        Attack=Duration;
        Level=Target;
        State=EAudioComponentPlayState::Playing;
    }
    void FadeOut(float Duration,float Target)
    {
        assert(Target==0.f&&State==EAudioComponentPlayState::Playing);
        Release=Duration;
        State=EAudioComponentPlayState::FadingOut;
    }
};
struct FLumeBeat
{
    int Tick,Kind,A,B;
    FVector Position{};
};
struct FBody
{
    FVector Position{800,0,0};
    float Radius=100;
};
struct FLumeFrame
{
    bool bWild=true;
    int Tick=0,Focus=32;
    unsigned Seed=71038;
    FBody Subject;
    TArray<FLumeBeat> Beats;
    const FBody* Get(int Id) const{return Id==Focus?&Subject:nullptr;}
};
struct FWildlife
{
    bool Playback=false,Open=false;
    int Index=0;
    TArray<FLumeBeat> Choices;
    static const FLumeBeat* ReturnDrain(const FLumeFrame&,const FLumeBeat&);
};
struct ALumeStage
{
    struct
    {
        FLumeFrame Frame;
        bool Review=false;
    } Simulation;
    FWildlife Wild;
    bool bAudio=true,bSilent=false,bFreeze=false,bLibrary=false;
    int CreatureLevel=100,HeardTick=0;
    float ContactWait=0,DuckLeft=0;
    double Rate=1,Genesis=-1,Film=-1,AgeFilm=-1;
    USoundWave Bank[2*LL_PURSUIT];
    UAudioComponent Voices[3];
    TArray<TObjectPtr<USoundWave>> Gestures;
    TArray<TObjectPtr<UAudioComponent>> Contacts;
    ALumeStage* Lens=this;
    FVector Eye;
    FVector GetComponentLocation() const{return Eye;}
    FVector GetRightVector() const{return {0,1,0};}
    bool Exploring() const{return false;}
    ALumeStage* GetWorld(){return this;}
    float GetAudioTimeSeconds() const{return AudioTime;}
    void HearContact(float);
    void ClearContacts(int);
    ALumeStage()
    {
        for(auto& Voice:Voices)Contacts.push_back({&Voice});
        for(auto& Wave:Bank){
            Wave.Kind=1+Gestures.Num()/2;
            Gestures.push_back({&Wave});
        }
    }
    void Advance(int Tick,float Elapsed)
    {
        AudioTime+=Elapsed;
        Simulation.Frame.Tick=Tick;
        HearContact(Elapsed);
        assert(HeardTick==Tick);
    }
    int Starts() const{return Voices[0].Starts+Voices[1].Starts+Voices[2].Starts;}
};

#include "Contact.inl"

// Meals from Sea 71038, subject 32. A finished voice still remembers its
// last onset. The second sequence is a synthetic 10x burst of shared meals.
static void Meals()
{
    ALumeStage Stage;
    auto& Frame=Stage.Simulation.Frame;
    Frame.Beats={{1188,LL_FEED,32,0},{1193,LL_FEED,32,0},{1201,LL_FEED,32,0}};
    Stage.ClearContacts(1187);
    Stage.Advance(1188,.0625f);
    Stage.Advance(1190,.125f);
    auto& Voice=Stage.Voices[0];
    assert(Voice.IsPlaying()&&Voice.Release==0);
    Stage.Advance(1191,.0625f);
    assert(Voice.Release>0);
    Voice.Stop();
    Stage.Advance(1193,.125f);
    assert(Stage.Starts()==1);
    Stage.Advance(1201,.5f);
    assert(Stage.Starts()==2);

    Stage.Rate=10;
    Stage.ClearContacts(1201);
    Frame.Beats={{1202,LL_SHARE,32,31},{1266,LL_SHARE,32,31},{1330,LL_SHARE,32,31}};
    for(int Tick=1202;Tick<=1330;Tick+=8){
        Stage.Advance(Tick,.05f);
        if(Tick==1258)Voice.Stop();
        if(Tick==1266)assert(Stage.Starts()==3);
    }
    assert(Stage.Starts()==4);
    Stage.ClearContacts(1201);
    Stage.Advance(1202,.01f);
    assert(Stage.Starts()==5);

    // A featured meal remains audible even inside the live repeat window.
    Stage.bFreeze=true;
    Stage.Wild.Playback=true;
    Stage.Wild.Choices.push_back({1203,LL_SHARE,32,31});
    Stage.Eye=FVector(-4000,0,0);
    Stage.Advance(1203,.4f);
    assert(Stage.Starts()==6&&Stage.Voices[1].Level==.84f);
}

static void Controls()
{
    ALumeStage Stage;
    auto& Frame=Stage.Simulation.Frame;
    for(int Tick=1;Tick<=8;++Tick)Frame.Beats.push_back({Tick,LL_FEED,32,0});
    Stage.bFreeze=true;
    Stage.Advance(1,1);
    Stage.bFreeze=false;
    Stage.bSilent=true;
    Stage.Advance(2,1);
    Stage.bSilent=false;
    Stage.CreatureLevel=0;
    Stage.Advance(3,1);
    Stage.CreatureLevel=50;
    Frame.Focus=0;
    Stage.Advance(4,1);
    assert(Stage.Starts()==0);
    Frame.Focus=32;
    for(int Tick=5;Tick<=7;++Tick){
        Stage.Eye=Tick==6?FVector(-4000,0,0):FVector();
        Stage.Advance(Tick,1);
        auto& Voice=Stage.Voices[0];
        assert(Voice.Volume==.5f);
        assert(std::abs(Voice.Level-(Tick==6?.225f:.9f))<.0001f);
        Voice.Stop();
    }
    Stage.Advance(51,1); // skipped over the last meal by more than 40 ticks
    assert(Stage.Starts()==3);
}

static void Featured()
{
    ALumeStage Stage;
    auto& Frame=Stage.Simulation.Frame;
    Frame.Seed=709;
    Frame.Focus=111;
    Frame.Beats={{9465,LL_FEED,111,0},{9465,LL_BUD,121,111}};
    Stage.ClearContacts(9464);
    Stage.ContactWait=.2f;
    Stage.Advance(9465,.01f);
    assert(Stage.Starts()==1&&Stage.Voices[0].Wave->Kind==LL_BUD);
    assert(Stage.DuckLeft==.44f&&Stage.ContactWait==.42f);
    Stage.ClearContacts(9464);
    Stage.bFreeze=true;
    Stage.Wild.Playback=true;
    Stage.Wild.Choices.push_back(Frame.Beats.back());
    Stage.Advance(9464,.1f);
    assert(Stage.Starts()==1);
    Stage.Advance(9465,.1f);
    assert(Stage.Starts()==2&&Stage.Voices[0].Wave->Kind==LL_BUD);

    Frame.Seed=71044;
    for(const auto& Event:{FLumeBeat{40641,LL_PURSUIT,539,556},FLumeBeat{40749,LL_PURSUIT,556,539}}){
        Stage.ClearContacts(Event.Tick-1);
        Frame.Beats={Event,{Event.Tick,LL_TAKE,Event.B,Event.A}};
        Stage.Wild.Choices[0]=Event;
        Stage.Advance(Event.Tick,.1f);
        const auto& Lead=Stage.Voices[0];
        const auto& Reply=Stage.Voices[1];
        assert(Lead.IsPlaying()&&Reply.IsPlaying());
        assert(Lead.Level==1.f&&Reply.Level==.82f);
        assert(Lead.Position.Y*Reply.Position.Y<0);
        assert(Lead.TimeAudioComponentPlayed==Reply.TimeAudioComponentPlayed);
    }
    assert(Stage.Starts()==6);
}

int main()
{
    Meals();
    Controls();
    Featured();
    std::puts("PASS live spacing, clears, silence, lens distance, bud priority, frozen replay and paired contacts");
    std::FILE* File=nullptr;
    if(fopen_s(&File,"Envelope.csv","w")!=0)return 1;
    for(int Kind=LL_FEED;Kind<=LL_PURSUIT;++Kind){
        ALumeStage Stage;
        Stage.Simulation.Frame.Beats.push_back({1,Kind,32,31});
        Stage.Advance(1,.01f);
        auto& Voice=Stage.Voices[0];
        assert(Voice.Wave&&Voice.Wave->Kind==Kind);
        const auto Envelope=ContactEnvelope(Kind);
        Stage.Advance(1,Envelope.ReleaseAt+.001f);
        std::fprintf(File,"%d,%.4f,%.4f,%.4f,%.4f\n",Kind,Voice.Attack,Voice.Level,Envelope.ReleaseAt,Voice.Release);
    }
    std::fclose(File);
}
