#include "Landfall.h"
#include "LumeMaterials.h"
#include "LumeNames.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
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
}

void ALumeStage::BuildOpening()
{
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
    const double T=TideTime();
    const bool Show=Genesis>=0.&&T<10.;
    if(Orbit->IsVisible()!=Show)Orbit->SetVisibility(Show);
    if(!Show)return;
    const double Width=28.*FMath::Tan(FMath::DegreesToRadians(double(Fov)*.5));
    Orbit->SetRelativeScale3D(FVector(1.,Width,Width));
    // Approach at a quarter of the descent speed in high orbit. Accelerate
    // continuously back to real time before the sun breaks the horizon.
    const double LensTime=T<2.?T+.75*(3.-T):T<4.?T+.1875*(4.-T)*(4.-T):T;
    if(OrbitalLight)OrbitalLight->SetScalarParameterValue(TEXT("LumeTime"),float(LensTime));
}

void ALumeStage::BeginTide(bool bUseWild,uint32 Seed)
{
    if (!DeskVisit)
    {
        const bool Social=bUseWild&&!bAudioProof&&FParse::Param(FCommandLine::Get(),TEXT("LumeSocial"));
        Visit(Seed,0,false,bUseWild,Social,LaunchShore(bUseWild,Social));
    }
    Shot=0;bHiddenUI=false;Hints=0.;Genesis=0.;PrimeLeft=0;
    // The opening already has a selected founder. Only the classic Opal
    // Deep story needs Sorrel, the parent in the first observed birth.
    if(!bUseWild)Choose(6);
    SampleTide(0.);
    OceanWarm=bProof||bWalkthrough||bBench?0:18;
    Sound();bCut=true;
}

void ALumeStage::SampleTide(double ScreenTime)
{
    Genesis=ScreenTime;
    if(TideTime()<0.)return;
    // The film sets the camera's timing only. The attached world keeps
    // running at its own pace, including during the orbital sequence.
    if (!DeskVisit)
    {
        Simulation.Seek(FirstTide::WorldTick(TideTime()));
        Simulation.Render();
    }
    FLumeFrame& F=Simulation.Frame;
    if(!F.Get(F.Focus)){
        // Use the oldest surviving ID so a skip and a full descent agree
        // even if the original swimmer or a successor dies on the way.
        F.Focus=0;
        for(const FLumeBody& Body:F.Bodies)
            if(!F.Focus||Body.Id<F.Focus)F.Focus=Body.Id;
        bCut=true;
    }
}
void ALumeStage::EndTide(bool bSkip)
{
    SampleTide(OpeningLength);
    Genesis=-1.;OceanWarm=0;
    const FLumeFrame& F=Simulation.Frame;
    Shot=0;Pitch=68.;Yaw=18.;Zoom=F.bWild?12.:24.;Hints=9.;
    if(const FLumeBody* Body=F.Get(F.Focus)){
        PreviousAim=Body->Position+FVector::UpVector*(Body->Radius*.42f);
        if(const FLumeBody* Kin=Relative();!F.bWild&&Kin&&Kin->Parent==Body->Id)PreviousAim+=(Kin->Position-Body->Position)*.46;
    }
    if(bSkip){
        bCut=true;bFreeze=false;
        if(!F.bWild&&Prelude->GetSound())Prelude->Play(24.f);
        Sound();
    }
    if(F.bWild){
        // Release the film before the live selector starts. Do not play
        // old contacts when the viewer jumps directly to the swimmer.
        if(Prelude->IsPlaying())Prelude->FadeOut(.35f,0.f);
        Sequence.Reset(F.Seed);
        ClearContacts(F.Tick);
    }
    BeginWatch(true);
    Idle = 0.f;
    if (DeskVisit)
    {
        bTideChoice = true;
        bHiddenUI = false;
        Hits.Reset();
    }
    DisplayGain = bSkip ? 1.f : 0.f;
    UE_LOG(LogTemp,Display,TEXT("LUMEN_TIDE_HANDOFF tick=%d focus=%d state=%u"),Simulation.Frame.Tick,Simulation.Frame.Focus,Simulation.StateHash());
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
    if(Genesis>=0.||Film>=0.||AgeFilm>=0.||bFreeze||bHelp||bTideChoice)return;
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
        ShowDiscovery(TEXT("The whole shoal"),TEXT("Press V for a wider view. Select a Lume, then choose Follow."));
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
        if(Capture>=int32((OpeningLength+2.)*30.)){FPlatformMisc::RequestExit(false);return;}
        const double T=Capture/30.;
        if(T<OpeningLength)SampleTide(T);
        else{
            if(Genesis>=0.)EndTide(false);
            Simulation.Seek(FirstTide::WorldTick(T-OrbitLead));Simulation.Render();
            DisplayGain=FMath::Clamp(float(T-OpeningLength)*.81f,0.f,1.f);
            Hints=8.;if((Draws%2)==0)ObserveOcean(1.f/30.f);
        }
        if(Draws%2==0){
            const FString Path=FString::Printf(TEXT("Overture/frame-%04d.png"),Capture++);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),Path)),false,false);
        }
        return;
    }
    static constexpr double At[]={0.,2.7,4.82,6.65,9.6,12.75,16.1,18.95,19.82,21.4,22.23,23.3,24.52,25.4,
        27.75,29.8,31.35,33.5,33.96,35.8,37.1,38.7,39.,40.5,47.,84.,141.,172.,187.,196.,230.,240.45};
    if(Capture>=UE_ARRAY_COUNT(At)){
        if(Draws>10&&!FScreenshotRequest::IsScreenshotRequested()){
            UE_LOG(LogTemp,Display,TEXT("LUMEN_FIRST_COMPLETE"));FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(Draws==1){
        const double When=At[Capture];
        if(When<OpeningLength)SampleTide(When);
        else{
            if(Genesis>=0.)EndTide(false);
            if(When>OpeningLength){
                Simulation.Seek(FirstTide::WorldTick(When-OrbitLead));Simulation.Render();
                Advance(.001f);DisplayGain=1.f;Hints=0.;DiscoveryLeft=0.f;ObserveOcean(.05f);
                if(DiscoveryLeft>0.f)DiscoveryLeft=5.;
            }
            if(When-OrbitLead>=225.45 && (Landing!=3500 || Hero!=48)){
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
