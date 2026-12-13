#include "Landfall.h"
#include "LumeMaterials.h"
#include "LumeNames.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundWave.h"
#include "UnrealClient.h"

namespace FirstTide
{
    static double WorldTick(double T)
    {
        // The early sea runs behind the orbit. The second half slows
        // to reveal two naturally occurring meals in Opal Deep. The last
        // ramp meets the normal sixteen ticks per second without a jump.
        if(T<8.6)return T*(186./8.6);
        if(T<18.93)return 186.+(T-8.6)*(51./10.33);
        if(T<20.68)return 237.+(T-18.93)*4.;
        if(T<24.){const double U=T-20.68;return 244.+U*(4.+6.*U/3.32);}
        return 277.2+(T-24.)*16.;
    }
    static float Ramp(float T,float A,float B){return FMath::SmoothStep(A,B,T);}
}

void ALumeStage::BuildOpening()
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("nosound"))){
        if(USoundWave* Wave=LoadObject<USoundWave>(nullptr,TEXT("/Game/Lumen/S_FirstTide.S_FirstTide"))){Wave->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;Prelude->SetSound(Wave);}
        if(USoundWave* Depth=LoadObject<USoundWave>(nullptr,TEXT("/Game/Lumen/S_Sea.S_Sea"))){
            Depth->bLooping=true;Depth->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
            Undercurrent->SetSound(Depth);Undercurrent->SetVolumeMultiplier(0.f);Undercurrent->Play();
        }
    }
    Orbit=NewObject<UProceduralMeshComponent>(this,TEXT("OrbitalWindow"));
    AddInstanceComponent(Orbit);
    Orbit->SetMobility(EComponentMobility::Movable);
    Orbit->SetupAttachment(Lens);
    Orbit->SetRelativeLocation(FVector(14.,0.,0.));
    Orbit->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Orbit->SetGenerateOverlapEvents(false);
    Orbit->SetCanEverAffectNavigation(false);
    Orbit->SetCastShadow(false);
    Orbit->SetTranslucentSortPriority(240);
    Orbit->RegisterComponent();
    Orbit->SetMaterial(0,ULumeMaterials::Get(TEXT("Orbit")));
    OrbitalLight=Orbit->CreateDynamicMaterialInstance(0);
    TArray<FVector> Vertices,Normals;
    TArray<FVector2D> UV;
    TArray<FLinearColor> Colours;
    TArray<FProcMeshTangent> Tangents;
    for(int32 Y=-1;Y<=1;Y+=2)
    for(int32 X=-1;X<=1;X+=2){
        Vertices.Emplace(0.,double(X),-double(Y));Normals.Emplace(-1.,0.,0.);
        UV.Emplace(.5+X,.5+Y);Colours.Add(FLinearColor::White);
        Tangents.Emplace(FVector::RightVector,false);
    }
    const TArray<int32> Index={0,1,2,2,1,3};
    const TArray<FVector2D> Spare;
    Orbit->CreateMeshSection_LinearColor(0,Vertices,Index,Normals,UV,Spare,Spare,Spare,Colours,Tangents,false,false);
    Orbit->SetVisibility(false);
}

void ALumeStage::UpdateOpeningView(float Fov)
{
    if(!Orbit)return;
    const bool Show=Genesis>=0.&&Genesis<10.;
    if(Orbit->IsVisible()!=Show)Orbit->SetVisibility(Show);
    if(!Show)return;
    const double Width=28.*FMath::Tan(FMath::DegreesToRadians(double(Fov)*.5));
    Orbit->SetRelativeScale3D(FVector(1.,Width,Width));
    if(OrbitalLight)OrbitalLight->SetScalarParameterValue(TEXT("LumeTime"),float(Genesis));
}

void ALumeStage::BeginTide()
{
    Visit(306,0,false);
    Shot=0;bHiddenUI=false;Hints=0.;Genesis=0.;PrimeLeft=0;
    Choose(6);
    // The founder, including its hidden activations, belongs to the same
    // simulation that the player can inspect when the lens stops moving.
    SampleTide(0.);
    OceanWarm=bProof||bWalkthrough||bBench?0:18;
    Sound();bCut=true;
}

void ALumeStage::SampleTide(double ScreenTime)
{
    Genesis=ScreenTime;
    Simulation.Seek(FirstTide::WorldTick(ScreenTime));
    Simulation.Render();
    Simulation.Frame.Focus=6;
}
void ALumeStage::EndTide(bool bSkip)
{
    SampleTide(24.);
    Genesis=-1.;OceanWarm=0;
    Shot=0;Pitch=68.;Yaw=18.;Zoom=24.;Hints=9.;
    if(const FLumeBody* Body=Simulation.Frame.Get(6)){
        PreviousAim=Body->Position+FVector::UpVector*(Body->Radius*.42f);
        if(const FLumeBody* Kin=Relative();Kin && Kin->Parent==Body->Id)PreviousAim+=(Kin->Position-Body->Position)*.46;
    }
    if(bSkip){
        bCut=true;bFreeze=false;
        if(Prelude->GetSound())Prelude->Play(24.f);
        Sound();
    }
    Idle=0.f;bOpeningControls=true;DisplayGain=bSkip?1.f:0.f;
    UE_LOG(LogTemp,Display,TEXT("LUMEN_TIDE_HANDOFF tick=%d focus=%d state=%u"),Simulation.Frame.Tick,Simulation.Frame.Focus,Simulation.StateHash());
}

void ALumeStage::UpdateSeaSound(float Dt)
{
    using namespace FirstTide;
    const float T=Simulation.Frame.Time;
    const float Above=Ramp(T,157.f,180.f);
    const bool HasCue=Film>=0. && !Simulation.Frame.bWild && Simulation.Frame.Seed==306 && Crossing->GetSound()!=nullptr;
    const float Target=Above*(AgeFilm>=0.&&Weave->GetSound()?(.25f+.75f*Ramp(float(AgeFilm),22.f,24.f)):(HasCue?.25f:1.f));
    // Restore the sea over the last 1.9s of the crossing cue. Unscored
    // crossings keep the normal ambience. Mute never changes a playhead.
    SurfGain=FMath::FInterpConstantTo(SurfGain,Target,Dt,Target<SurfGain?3.f:.75f/1.9f);
    if(Surf)Surf->SetVolumeMultiplier(bSilent?0.f:SurfGain);
    const float Below=(1.f-Above)*(Genesis>=0.?Ramp(float(Genesis),7.9f,10.7f):1.f);
    if(Undercurrent)Undercurrent->SetVolumeMultiplier(bSilent?0.f:Below*.78f);
    if(T>=180.f && !bClosingMusic && Prelude->IsPlaying()){Prelude->FadeOut(1.25f,0.f);bClosingMusic=true;}
}

const FLumeBody* ALumeStage::Relative() const
{
    const FLumeFrame& F=Simulation.Frame;
    const FLumeBody* Lume=F.Get(F.Focus);
    if(!Lume)return nullptr;
    if(const FLumeBody* Parent=F.Get(Lume->Parent))return Parent;
    for(int32 I=F.Bodies.Num()-1;I>=0;--I){
        const FLumeBody& B=F.Bodies[I];
        if(B.Parent==Lume->Id)return &B;
    }
    return nullptr;
}

void ALumeStage::ShowDiscovery(const FString& Title,const FString& Detail)
{
    Discovery=Title;Observation=Detail;DiscoveryLeft=7.8f;
}
void ALumeStage::ObserveOcean(float Dt)
{
    if(Genesis>=0.||Film>=0.||AgeFilm>=0.||bFreeze||bHelp)return;
    if(DiscoveryLeft>0.f)DiscoveryLeft-=Dt;
    if(ObserveStories(Dt)||DiscoveryLeft>0.f)return;
    if(Simulation.InPast()||bHiddenUI||bPanel||bJournal||bWorks||Shot>=2||Simulation.Frame.Time>205.f)return;
    const FLumeFrame& World=Simulation.Frame;
    const LLPicture& Sample=Simulation.Sample();
    if(World.bWild&&!(SeenEvents&64)&&World.Time>6.f){
        SeenEvents|=64;
        ShowDiscovery(TEXT("Watch where the light goes"),TEXT("A replays real encounters. F2 toggles event captions."));
    }else if(!(SeenEvents&64)&&World.Time>18.f&&World.Time<25.f&&Relative()){
        SeenEvents|=64;
        const FLumeBody* Kin=Relative();
        const FString Name=LumeName(Kin->Id,World.Seed);
        const bool IsChild=Kin->Parent==World.Focus;
        ShowDiscovery(IsChild?Name+TEXT(" is born"):TEXT("A family connection"),
            IsChild?Name+TEXT(" inherited part of ")+LumeName(World.Focus,World.Seed)+TEXT("\u2019s neural network."):TEXT("J follows ")+Name+TEXT(", the living parent."));
    }else if(!(SeenEvents&1)&&World.Time>20.f){
        SeenEvents|=1;
        ShowDiscovery(TEXT("A mind of its own"),TEXT("Each Lume learns as it swims. Inspect its decisions with I."));
    }else if(!(SeenEvents&2)&&Relative()&&World.Time>34.f&&World.Time<65.f){
        SeenEvents|=2;
        const FLumeBody* Kin=Relative();
        const FString Link=Kin->Parent==World.Focus?TEXT("child"):TEXT("parent");
        ShowDiscovery(TEXT("One family"),FString::Printf(TEXT("J follows %s, the %s of %s."),*LumeName(Kin->Id,World.Seed),*Link,*LumeName(World.Focus,World.Seed)));
    }else if(!(SeenEvents&4)&&Sample.lessons>0&&World.Time>52.f){
        SeenEvents|=4;
        ShowDiscovery(TEXT("Learning by watching"),FString::Printf(TEXT("Young Lumes have copied a neighbour %d times so far."),Sample.lessons));
    }else if(!(SeenEvents&8)&&World.Time>88.f){
        SeenEvents|=8;
        ShowDiscovery(TEXT("The whole shoal"),TEXT("Press V for a wider view. Click any Lume to follow it."));
    }else if(!(SeenEvents&16)&&World.Time>128.f){
        SeenEvents|=16;
        ShowDiscovery(TEXT("Changing shape"),TEXT("Watch the fins. Each Lume matures at its own pace."));
    }else if(!(SeenEvents&32)&&World.Time>165.f){
        SeenEvents|=32;
        ShowDiscovery(TEXT("The tide is turning"),TEXT("As the sea falls, some Lumes may find a foothold."));
    }
}

void ALumeStage::OpeningTest()
{
    if(bWalkthrough){
        if(Draws<48||FScreenshotRequest::IsScreenshotRequested())return;
        if(Capture>=780){FPlatformMisc::RequestExit(false);return;}
        const double T=Capture/30.;
        if(T<24.)SampleTide(T);
        else{
            if(Genesis>=0.)EndTide(false);
            Simulation.Seek(FirstTide::WorldTick(T));Simulation.Render();
            DisplayGain=FMath::Clamp(float(T-24.)*.81f,0.f,1.f);
            Hints=8.;if((Draws%2)==0)ObserveOcean(1.f/30.f);
        }
        if(Draws%2==0){
            const FString Path=FString::Printf(TEXT("Overture/frame-%04d.png"),Capture++);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),Path)),false,false);
        }
        return;
    }
    static constexpr double At[]={0.,2.7,4.82,6.4,7.23,8.3,9.52,10.4,12.75,14.8,16.35,18.5,18.96,20.8,22.1,23.7,24.,25.5,32.,69.,126.,157.,172.,181.,215.,225.45};
    if(Capture>=UE_ARRAY_COUNT(At)){
        if(Draws>10&&!FScreenshotRequest::IsScreenshotRequested()){
            UE_LOG(LogTemp,Display,TEXT("LUMEN_FIRST_COMPLETE"));FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(Draws==1){
        const double When=At[Capture];
        if(When<24.)SampleTide(When);
        else{
            if(Genesis>=0.)EndTide(false);
            if(When>24.){
                Simulation.Seek(FirstTide::WorldTick(When));Simulation.Render();
                Advance(.001f);DisplayGain=1.f;Hints=0.;DiscoveryLeft=0.f;ObserveOcean(.05f);
                if(DiscoveryLeft>0.f)DiscoveryLeft=5.;
            }
            if(When>=225.45 && (Landing!=3500 || Hero!=48)){
                UE_LOG(LogTemp,Error,TEXT("Unexpected crossing after the First Tide"));
            }
        }
        bCut=true;
    }
    if(Draws>=(Capture==0?84:23)&&!FScreenshotRequest::IsScreenshotRequested()){
        const FString Path=FString::Printf(TEXT("Genesis/%02d-%05.2f.png"),Capture,At[Capture]);
        UE_LOG(LogTemp,Display,TEXT("LUMEN_FIRST t=%.2f world=%d hero=%d population=%d landing=%d state=%u"),
            At[Capture],Simulation.Frame.Tick,Simulation.Frame.Focus,Simulation.Frame.Bodies.Num(),Landing,Simulation.StateHash());
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),Path)),false,false);
        ++Capture;Draws=0;
    }
}
