#include "Landfall.h"
#include "LumeNames.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Sound/SoundWave.h"
#include "UnrealClient.h"

namespace Landfall
{
    constexpr double Duration=21.6;
    static double Ease(double T,double A,double B)
    {
        const double V=FMath::Clamp((T-A)/(B-A),0.,1.);
        return V*V*(3.-2.*V);
    }
    static double TimeAt(int32 Tick,double Sec)
    {
        if(Sec<5.8)return Tick-96.+48.*Sec/5.8;
        const double U=FMath::Clamp((Sec-5.8)/(Duration-5.8),0.,1.);
        return Tick-48.+48.*U*(1.62-.62*U);
    }
    static const TCHAR* Clan(int32 I)
    {
        static const TCHAR* Families[]={TEXT("Tide"),TEXT("Veil"),TEXT("Bloom"),TEXT("Ember"),TEXT("Reef")};
        return Families[FMath::Clamp(I,0,4)];
    }
}
ALandfallMode::ALandfallMode()
{
    DefaultPawnClass=nullptr;
    HUDClass=ALandfallHUD::StaticClass();
    PlayerControllerClass=ALandfallController::StaticClass();
}
ALandfallController::ALandfallController(){ bAutoManageActiveCameraTarget=false; }
void ALandfallController::BeginPlay()
{
    Super::BeginPlay();
    if(!IsLocalPlayerController())return;
    FActorSpawnParameters P;
    P.Owner=this;
    P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    Stage=GetWorld()->SpawnActor<ALumeStage>(FVector::ZeroVector,FRotator::ZeroRotator,P);
    if(!Stage)return;
    Stage->Enter(this);
    SetViewTarget(Stage);
    FInputModeGameAndUI Mode;
    Mode.SetLockMouseToViewportBehavior(EMouseLockMode::LockOnCapture);
    Mode.SetHideCursorDuringCapture(false);
    SetInputMode(Mode);bShowMouseCursor=true;
}

ALumeStage::ALumeStage()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickGroup=TG_PrePhysics;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Habitat"));
    RootComponent->SetMobility(EComponentMobility::Movable);
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Observatory"));
    Lens->SetupAttachment(RootComponent);
    Lens->bConstrainAspectRatio=false;
    Lens->SetFieldOfView(65.f);
    Lens->PostProcessBlendWeight=1.f;
    auto& P=Lens->PostProcessSettings;
    P.bOverride_AutoExposureMethod=true;P.AutoExposureMethod=AEM_Manual;
    P.bOverride_AutoExposureApplyPhysicalCameraExposure=true;P.AutoExposureApplyPhysicalCameraExposure=false;
    P.bOverride_AutoExposureBias=true;P.AutoExposureBias=-.8f;
    P.bOverride_BloomIntensity=true;P.BloomIntensity=.315f;
    P.bOverride_BloomThreshold=true;P.BloomThreshold=1.06f;
    P.bOverride_VignetteIntensity=true;P.VignetteIntensity=.20f;
    P.bOverride_LensFlareIntensity=true;P.LensFlareIntensity=0.f;
    P.bOverride_ColorSaturation=true;P.ColorSaturation=FVector4(1.015,1.02,1.025,1.03);
    P.bOverride_DepthOfFieldFocalDistance=true;
    P.bOverride_DepthOfFieldFstop=true;P.DepthOfFieldFstop=3.2f;
    P.bOverride_DepthOfFieldSensorWidth=true;P.DepthOfFieldSensorWidth=36.f;
    Surf=CreateDefaultSubobject<UAudioComponent>(TEXT("TidalSound"));
    Crossing=CreateDefaultSubobject<UAudioComponent>(TEXT("FirstStep"));
    Prelude=CreateDefaultSubobject<UAudioComponent>(TEXT("TheFirstTide"));
    Undercurrent=CreateDefaultSubobject<UAudioComponent>(TEXT("Undercurrent"));
    for(UAudioComponent* Comp:{Surf.Get(),Crossing.Get(),Prelude.Get(),Undercurrent.Get()})
    {
        Comp->SetupAttachment(RootComponent);Comp->SetAutoActivate(false);
        Comp->bIsUISound=true;Comp->bAllowSpatialization=false;
    }
}
void ALumeStage::Enter(ALandfallController* Controller)
{
    Observer=Controller;
    AddTickPrerequisiteActor(Controller);
    bProof=FParse::Param(FCommandLine::Get(),TEXT("LumeProof"));
    bBench=FParse::Param(FCommandLine::Get(),TEXT("LumeBench"));
    bLiveTrial=bBench && FParse::Param(FCommandLine::Get(),TEXT("LumeLive"));
    bWalkthrough=FParse::Param(FCommandLine::Get(),TEXT("LumeTour"));
    bFirstQA=FParse::Param(FCommandLine::Get(),TEXT("LumeBegin"));
    Habitat.Init(this);Shoal.Init(this);BuildOpening();
    if(!FParse::Param(FCommandLine::Get(),TEXT("nosound"))){
        if(USoundWave* Bed=LoadObject<USoundWave>(nullptr,TEXT("/Game/Lumen/S_Water.S_Water"))){
            Bed->bLooping=true;Bed->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;Surf->SetSound(Bed);Surf->SetVolumeMultiplier(0.f);Surf->Play();
        }
        if(USoundWave* Cue=LoadObject<USoundWave>(nullptr,TEXT("/Game/Lumen/S_Crossing.S_Crossing"))){Cue->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;Crossing->SetSound(Cue);}
    }
    if(bProof||bWalkthrough)
        IFileManager::Get().MakeDirectory(*FPaths::Combine(FPaths::ProjectSavedDir(),bProof?TEXT("Study"):TEXT("Reel")),true);
    if(bFirstQA&&(bProof||bWalkthrough))
        IFileManager::Get().MakeDirectory(*FPaths::Combine(FPaths::ProjectSavedDir(),bProof?TEXT("Genesis"):TEXT("Overture")),true);
    if(bLiveTrial){
        Visit(306,9600,false);Shot=0;Rate=10.;bPanel=true;bAutoCamera=true;
    }else if(bFirstQA||(!bProof&&!bBench&&!bWalkthrough&&!FParse::Param(FCommandLine::Get(),TEXT("LumeCrossing")))){
        BeginTide();
    }else{
        Visit(306,3500,true);
        if(!bBench&&!bWalkthrough)PrimeLeft=56;
    }
    Camera(.016f);
    Habitat.Draw(Simulation.Frame,Lens->GetComponentLocation());
    Shoal.Draw(Simulation.Frame,Lens->GetComponentLocation());
    UE_LOG(LogTemp,Display,TEXT("LUMEN_STAGE_READY seed=%u landing=%d hero=%d"),Simulation.Frame.Seed,Landing,Hero);
}
void ALumeStage::Note(const FString& Value){Flash=Value;FlashTime=4.;}
FString ALumeStage::Subject() const
{
    const FLumeFrame& F=Simulation.Frame;
    const FLumeBody* A=F.Get(F.Focus);
    if(!A)return TEXT("Open water");
    return LumeName(A->Id,F.Seed)+TEXT(" ")+Landfall::Clan(A->Family);
}
FString ALumeStage::RateText() const
{
    return bFreeze?FString(TEXT("PAUSED")):Rate<1.?FString(TEXT("0.25x")):FString::Printf(TEXT("%.0fx"),Rate);
}
void ALumeStage::Choose(int32 Id)
{
    bOpeningControls=false;
    Simulation.Frame.Focus=Id;
    if(const FLumeBody* Body=Simulation.Frame.Get(Id)){
        OrbitPoint=Body->Position;PreviousAim=OrbitPoint;
        Yaw=FMath::RadiansToDegrees(Body->Angle)-142.;
        Zoom=Simulation.Frame.Time<170.f?15.5:10.6;Pitch=Simulation.Frame.Time<170.f?66.:19.;
    }
    bCut=true;
}
void ALumeStage::Visit(uint32 Seed,int32 AtTick,bool bIntro)
{
    if(Film>=0)LeaveFilm(false);
    DisplayGain=1.f;bOpeningControls=false;bClosingMusic=false;
    Genesis=-1.;OceanWarm=0;SeenEvents=0;DiscoveryLeft=0.f;Prelude->Stop();
    Simulation.Reset(Seed);Simulation.Seek(AtTick);Simulation.Render();
    WorldLabel=Seed==306?TEXT("Opal Deep"):Seed==101?TEXT("Sapphire"):FString::Printf(TEXT("Sea %u"),Seed);
    Landing=Simulation.Frame.FirstLanding;Hero=Simulation.Frame.Pioneer;
    FlashTime=0;Rate=1;bFreeze=false;bAutoCamera=false;bHelp=false;bPanel=false;
    if(Seed==306&&AtTick==3500){
        const uint32 Digest=Simulation.StateHash();
        UE_LOG(LogTemp,Display,TEXT("LUMEN_ORIGIN_CHECK %u"),Digest);
        ensureAlwaysMsgf(Digest==883618809u,TEXT("3.0 reference diverged"));
    }
    if(bIntro&&Landing){Replay();return;}
    const FLumeBody* Pick=nullptr;
    for(const FLumeBody& B:Simulation.Frame.Bodies)
        if(!Pick || (B.bOnLand&&!Pick->bOnLand) || (B.bOnLand==Pick->bOnLand&&B.Energy>Pick->Energy))Pick=&B;
    Choose(Pick?Pick->Id:0);
    if(!Pick)OrbitPoint=FVector(9000.,5850.,0.);
    Shot=1;Hints=10.;
}
void ALumeStage::Replay()
{
    if(!Landing||Landing-96<Simulation.Oldest()){Note(TEXT("Crossing unavailable   /   O  Watch Opal Deep"));return;}
    if(Prelude->IsPlaying()){Prelude->FadeOut(.8f,0.f);bClosingMusic=true;}
    First=Landing-96;Simulation.Seek(First);Simulation.Render();
    Film=0;Shot=0;Rate=1.;Hints=0.;bAutoCamera=false;bFreeze=false;bPanel=false;bHelp=false;
    Choose(Hero);
    WarmFrames=5;
    Crossing->Stop();Sound();
}
void ALumeStage::LeaveFilm(bool bFinish)
{
    if(bFinish){Simulation.Seek(Landing);Simulation.Render();}
    const bool Natural=Film>=Landfall::Duration;
    Film=-1.;WarmFrames=0;PrimeLeft=0;
    Shot=0;Yaw=23.;Pitch=17.;Zoom=11.5;Hints=9.;
    if(!Natural)Crossing->FadeOut(.45f,0.f);
    Sound();
}
void ALumeStage::Sound()
{
    if(Prelude){Prelude->SetVolumeMultiplier(bSilent?0.f:1.f);Prelude->SetPaused(bFreeze);}
    if(Surf)Surf->SetVolumeMultiplier(bSilent?0.f:SurfGain);
    if(Crossing){
        Crossing->SetVolumeMultiplier(bSilent?0.f:1.f);
        Crossing->SetPaused(bFreeze);
    }
}
void ALumeStage::Advance(float DeltaSeconds)
{
    if(bFreeze)return;
    if(Genesis>=0.){
        if(OceanWarm>0){
            if(--OceanWarm==0 && Prelude->GetSound())Prelude->Play();
            return;
        }
        SampleTide(Genesis+DeltaSeconds);
        if(Genesis>=24.)EndTide(false);
        return;
    }
    if(Film>=0.)
    {
        if(WarmFrames>0){
            if(--WarmFrames==0&&Crossing->GetSound()&&!bBench&&!bProof&&Simulation.Frame.Seed==306)Crossing->Play();
            return;
        }
        Film+=DeltaSeconds;
        if(Film>=Landfall::Duration){LeaveFilm(true);return;}
        Simulation.Seek(Landfall::TimeAt(Landing,Film));
    }
    else
    {
        Simulation.Seek(Simulation.Cursor()+DeltaSeconds*Rate*16.);
    }
    Simulation.Render();
    if(!Landing&&Simulation.Frame.FirstLanding){
        Landing=Simulation.Frame.FirstLanding;Hero=Simulation.Frame.Pioneer;
        Replay();
    }
    if(Film<0&&!Simulation.Frame.Get(Simulation.Frame.Focus)&&Simulation.Frame.Bodies.Num()>0){
        const FLumeBody& Next=Simulation.Frame.Bodies[0];
        Choose(Next.Id);Note(TEXT("Now following  ")+Subject());
    }
}

void ALumeStage::Inputs(float DeltaSeconds)
{
    ALandfallController* PC=Observer;
    auto Key=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
    if(Key(EKeys::Escape)){
        if(bHelp)bHelp=false;
        else if(Genesis>=0.)EndTide(true);
        else if(Film>=0.)LeaveFilm(true);
        else if(bPanel)bPanel=false;
        else if(bHiddenUI)bHiddenUI=false;
        else if(!GetWorld()->IsPlayInEditor())FPlatformMisc::RequestExit(false);
        return;
    }
    if(PrimeLeft>0){if(Key(EKeys::Enter))LeaveFilm(true);return;}
    if(Key(EKeys::M)){bSilent=!bSilent;Sound();Note(bSilent?TEXT("Sound off"):TEXT("Sound on"));}
    if(Key(EKeys::H)){bHiddenUI=!bHiddenUI;bHelp=false;}
    if(Key(EKeys::F1)||Key(EKeys::Slash)){bHelp=!bHelp;bHiddenUI=false;}
    if(Key(EKeys::SpaceBar)){bFreeze=!bFreeze;Sound();}
    if(Key(EKeys::Enter)&&Genesis>=0.){EndTide(true);return;}
    if(Key(EKeys::T)){BeginTide();return;}
    if(Genesis>=0.&&!Key(EKeys::L)&&!Key(EKeys::O)&&!Key(EKeys::N)&&!Key(EKeys::K))return;
    if(Key(EKeys::R)){Replay();return;}
    if(Key(EKeys::Enter)&&Film>=0.){LeaveFilm(true);return;}
    if(Key(EKeys::S)){
        const FString File=Simulation.Export();
        if(!File.IsEmpty()){Note(Simulation.CanResume()?TEXT("World saved   /   ")+FPaths::GetCleanFilename(File):
            FString(TEXT("Over seven simulated days    /    Exported for 3.0 only")));UE_LOG(LogTemp,Display,TEXT("LUMEN_EXPORT %s"),*File);}
        else Note(TEXT("Could not write the save file"));
    }
    if(Key(EKeys::L)){
        if(Simulation.ResumeLatest()){
            if(Film>=0)LeaveFilm(false);
            Genesis=-1.;OceanWarm=0;DiscoveryLeft=0;Prelude->FadeOut(.5f,0.f);SeenEvents=127;
            const FLumeFrame& Saved=Simulation.Frame;
            Landing=Saved.FirstLanding;Hero=Saved.Pioneer;
            WorldLabel=Saved.Seed==306?TEXT("Opal Deep"):Saved.Seed==101?TEXT("Sapphire"):FString::Printf(TEXT("Sea %u"),Saved.Seed);
            Shot=0;bAutoCamera=false;bHelp=false;bHiddenUI=false;bFreeze=true;Rate=1;
            Choose(Saved.Focus);Sound();
            Note(TEXT("World restored    /    Space to continue"));
        }else{
            if(Film>=0)LeaveFilm(true);
            if(Genesis>=0.)EndTide(true);
            bHiddenUI=false;bHelp=false;
            Note(TEXT("No compatible save found    /    S  Save this world"));
        }
        return;
    }
    if(Key(EKeys::O)){Visit(306,3500,true);return;}
    if(Key(EKeys::K)){Visit(101,8480,false);return;}
    if(Key(EKeys::N)){Visit(FGuid::NewGuid().A,0,false);Shot=2;Rate=3.;Note(TEXT("New world   /   ")+WorldLabel);return;}
    if(Film>=0.)return;
    if(Key(EKeys::I)||Key(EKeys::B)){bPanel=!bPanel;bHiddenUI=false;}
    if(Key(EKeys::One))Rate=.25;
    if(Key(EKeys::Two))Rate=1.;
    if(Key(EKeys::Three))Rate=3.;
    if(Key(EKeys::Four))Rate=10.;
    if(Key(EKeys::J)){
        if(const FLumeBody* Kin=Relative()){
            Choose(Kin->Id);Shot=0;bAutoCamera=false;DiscoveryLeft=0.f;
            Note(TEXT("Following  ")+Subject());
        }else Note(TEXT("No parent or offspring alive in this view"));
    }
    if(Key(EKeys::C)){bOpeningControls=false;bAutoCamera=!bAutoCamera;Shot=0;}
    if(Key(EKeys::V)){bOpeningControls=false;Shot=(Shot+1)%3;bAutoCamera=false;bCut=true;}
    if(Key(EKeys::Left)||Key(EKeys::Right)||Key(EKeys::End)){
        const double Seek=Key(EKeys::End)?double(Simulation.Present()):Simulation.Cursor()+(Key(EKeys::Left)?-160.:160.);
        Simulation.Seek(FMath::Min(Seek,double(Simulation.Present())));
        Simulation.Render();bCut=true;
        if(Key(EKeys::End)){bFreeze=false;Sound();}
    }
    const FLumeFrame& F=Simulation.Frame;
    if(Key(EKeys::Tab)&&F.Bodies.Num()>0){
        const int32 Index=F.Bodies.IndexOfByPredicate([&](const FLumeBody& B){return B.Id==F.Focus;});
        Choose(F.Bodies[(Index+1)%F.Bodies.Num()].Id);Shot=0;
    }
    if(Key(EKeys::LeftMouseButton)){
        float X=0.f,Y=0.f;
        if(PC->GetMousePosition(X,Y)){
            double Nearest=1.e20;int32 Id=0;
            for(const FLumeBody& Body:F.Bodies){
                FVector2D Screen,Edge;
                const FVector Centre=Body.Position+FVector::UpVector*Body.Radius*(.37f+.63f*Body.Ground);
                if(PC->ProjectWorldLocationToScreen(Centre,Screen)&&PC->ProjectWorldLocationToScreen(Centre+Lens->GetRightVector()*Body.Radius,Edge)){
                    const double Dist=FVector2D::Distance(Screen,FVector2D(X,Y));
                    if(Dist<FMath::Max(18.,FVector2D::Distance(Screen,Edge)*1.45)&&Dist<Nearest){Nearest=Dist;Id=Body.Id;}
                }
            }
            if(Id){Choose(Id);Shot=0;bPanel=true;bHiddenUI=false;}
        }
    }
    const auto Axis=[PC](FKey Positive,FKey Negative){return int32(PC->IsInputKeyDown(Positive))-int32(PC->IsInputKeyDown(Negative));};
    float DX=0.f,DY=0.f;
    if(PC->IsInputKeyDown(EKeys::RightMouseButton))PC->GetInputMouseDelta(DX,DY);
    const double Spin=Axis(EKeys::E,EKeys::Q)*70.*DeltaSeconds+DX*.27;
    const double Tilt=Axis(EKeys::Up,EKeys::Down)*42.*DeltaSeconds-DY*.21;
    const int32 Wheel=int32(Key(EKeys::MouseScrollDown))-int32(Key(EKeys::MouseScrollUp));
    const double Scale=Axis(EKeys::Hyphen,EKeys::Equals)*1.4*DeltaSeconds+Wheel*.17;
    if(Spin||Tilt||Scale){
        bOpeningControls=false;bAutoCamera=false;
        if(Shot==2){Pitch=65.;Zoom=36.;}
        if(Shot==1){Pitch=10.;Zoom=19.;}
        Shot=0;Yaw+=Spin;Pitch=FMath::Clamp(Pitch+Tilt,3.,83.);
        Zoom=FMath::Clamp(Zoom*FMath::Exp(Scale),3.45,100.);
    }
}
void ALumeStage::Camera(float DeltaSeconds)
{
    using namespace Landfall;
    FLumeFrame& F=Simulation.Frame;
    const FLumeBody* A=F.Get(F.Focus);
    const double R=A?A->Radius:170.;
    const double Ground=A?A->Ground:0.;
    if(A)OrbitPoint=A->Position;
    FVector Aim=OrbitPoint+FVector(0.,0.,R*(.42+.61*Ground));
    double Distance=Zoom*R,Heading=Yaw,Altitude=Pitch,Fov=57.,Shift=0.;
    if(Film>=0.)
    {
        // The first part follows the subject's swimming approach. The second
        // part uses slower simulation time and opens the horizon at dawn.
        const double Dive=Ease(Film,0.,5.7),Near=Ease(Film,3.,7.8);
        const double Pull=Ease(Film,9.1,14.5),Return=Ease(Film,16.4,21.6);
        const double Wide=Pull-Return;
        Heading=-33.+79.*Dive-44.*Pull+21.*Return-10.*(Near-Pull);
        // Rise a little over the lip of the reef before dropping to eye level.
        const double Crest=Ease(Film,2.1,4.7)-Ease(Film,6.1,8.55);
        Altitude=58.-42.*Dive-.6*Near-6.*Pull+7.6*Return+8.75*Crest;
        Distance=R*(10.-3.35*Near+13.15*Pull-8.3*Return)+6600.*FMath::Pow(1.-Dive,2.);
        Fov=64.-6.*Near+19.*Pull-20.*Return;
        Shift=4.95*Wide;
        Aim.Z-=R*(.07*Near-.07*Return);
    }
    else if(Genesis>=0.){
        const double Approach=Ease(Genesis,8.85,12.87);
        const double Glide=Ease(Genesis,12.,18.86);
        const double ShoalWide=Ease(Genesis,18.93,24.);
        const double Settle=Ease(Genesis,16.55,18.65);
        Heading=-9.-23.*Approach-12.*Glide+10.*ShoalWide+52.*Ease(Genesis,16.45,24.);
        Altitude=81.-18.*Approach-11.*Glide+16.*ShoalWide;
        Distance=R*(2.65+6.55*Approach+1.7*Glide+13.1*ShoalWide);
        Fov=60.-7.*Glide+4.*ShoalWide;
        // Leave room below the founder for the title and its reflection.
        Shift=-5.52*(Approach-Settle)-1.43*(Settle-ShoalWide);
    }
    else if(Shot==1){
        Heading=0.;Fov=77.;Altitude=10.;Distance=R*20.;Shift=5.;
    }
    else if(Shot==2){
        Heading=90.;Fov=70.;Altitude=81.;Distance=16400.;
        Aim=FVector(9000.,5850.,0.);
    }
    else if(bAutoCamera&&!bFreeze){Yaw+=DeltaSeconds*8.;Heading=Yaw;}
    if(bOpeningControls && Genesis<0. && Film<0. && !Shot && !bAutoCamera && A){
        // Reveal the immediate neighbourhood, then settle into a long,
        // gentle orbit. Any manual camera gesture releases this camera.
        const double T=F.Time;
        const double Widen=Ease(T,17.325,22.75)-Ease(T,55.,82.);
        const double Lift=Ease(T,70.,115.)-Ease(T,128.,154.);
        const double SurfaceTurn=Ease(T,153.,188.);
        Zoom=24.+28.*Widen+20.*Lift-8.*SurfaceTurn;
        Yaw=18.-6.*Ease(T,17.325,71.)-28.*Ease(T,94.,150.)+41.*SurfaceTurn;
        Pitch=68.+7.*Widen-14.*Ease(T,76.,131.)-33.*SurfaceTurn;
        Distance=Zoom*R;Heading=Yaw;Altitude=Pitch;
    }
    // At the first birth keep the two real bodies in frame. Roll gently
    // back towards the parent as the camera begins its wider survey.
    if((bOpeningControls||Genesis>=0.) && A && F.Time>15.20f && F.Time<23.f){
        if(const FLumeBody* Kin=Relative(); Kin && Kin->Parent==A->Id){
            const double Blend=Ease(F.Time,15.25,15.74)*(1.-Ease(F.Time,18.72,23.));
            Aim+=(Kin->Position-A->Position)*(.46*Blend);
        }
    }
    const double Ocean=1.-Ease(F.Time,160.,179.);
    if(Ocean>0. && Genesis<0. && Film<0.){
        if(Shot==1){Altitude=FMath::Lerp(Altitude,53.,Ocean);Distance*=1.+1.28*Ocean;Shift*=1.-Ocean;}
        Altitude=FMath::Max(Altitude,Ocean*38.);
    }
    if(!bCut&&Film<0&&Genesis<0)Aim=FMath::Lerp(PreviousAim,Aim,1.-FMath::Exp(-14.*DeltaSeconds));
    PreviousAim=Aim;
    const FVector Forward=FRotator(0.,Heading,0.).Vector();
    const double Reach=Distance*FMath::Cos(FMath::DegreesToRadians(Altitude));
    FVector Eye=Aim-Forward*Reach;
    Eye.Z+=Distance*FMath::Sin(FMath::DegreesToRadians(Altitude));
    // Keep the line of sight above the intervening ground, including when
    // the player orbits a steep ridge. No height correction affects a Lume.
    for(int32 K=2;K<=36;K++){
        const double U=K/36.;
        const FVector P=FMath::Lerp(Aim,Eye,U);
        const double Height=F.Surface(P.X,P.Y)+FMath::Min(45.,.115*R+U*19.);
        if(P.Z<Height)Eye.Z+=(Height-P.Z)/U;
    }
    FRotator Direction=(Aim-Eye).Rotation();Direction.Pitch+=Shift;
    Lens->SetWorldLocationAndRotation(Eye,Direction);
    Lens->SetFieldOfView(float(Fov));
    auto& Post=Lens->PostProcessSettings;
    Post.AutoExposureBias=float(-.72+.61*(1.f-F.Daylight)*(1.-Ocean));
    Post.DepthOfFieldFocalDistance=Distance<13.*R?float(FVector::Distance(Aim,Eye)):0.f;
    Post.DepthOfFieldFstop=float(FMath::Clamp(Distance/R*.245,1.5,6.));
    UpdateOpeningView(float(Fov));
    if(bCut&&Observer->PlayerCameraManager)Observer->PlayerCameraManager->SetGameCameraCutThisFrame();
    bCut=false;
}
void ALumeStage::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(!Observer)return;
    const float Dt=FMath::Clamp(DeltaSeconds,.0001f,.25f);
    Fps=FMath::Lerp(Fps,1.f/Dt,FMath::Min(1.f,4.f*Dt));
    FlashTime-=Dt;Hints-=Dt;
    if(!bProof&&!bBench&&!bWalkthrough)Inputs(Dt);
    else if(!PrimeLeft)TestFrame(Dt);
    if(PrimeLeft>0){
        if(bProof&&PrimeLeft==27)
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Study/title.png"))),false,false);
        Prime(56-PrimeLeft);
        --PrimeLeft;
    }else if(!bProof&&!bWalkthrough&&!bBench)Advance(Dt);
    Camera(Dt);
    const FVector Eye=Lens->GetComponentLocation();
    UpdateSeaSound(Dt);
    if(!bProof&&!bWalkthrough&&!bBench){
        DisplayGain=FMath::Min(1.f,DisplayGain+Dt*.81f);
        ObserveOcean(Dt);
    }
    Habitat.Draw(Simulation.Frame,Eye);
    Shoal.Draw(Simulation.Frame,Eye);
}

// Draw representative views behind the opening title. This lets the driver
// prepare first-use graphics pipelines before sound and the live shot start.
// Only historical snapshots are visited. No random state or live tick changes.
void ALumeStage::Prime(int32 Index)
{
    static constexpr double Shots[]={0.,.94,2.5,4.33,5.60,6.9,8.5,11.,13.75,18.,21.5,0.};
    const int32 Slot=FMath::Min(Index/3,int32(UE_ARRAY_COUNT(Shots))-1);
    const double Sample=Shots[Slot];
    if(Sample!=Film){
        Film=Sample;
        Simulation.Seek(Landfall::TimeAt(Landing,Film));
        Simulation.Render();
        bCut=true;
    }
}
void ALumeStage::TestFrame(float DeltaSeconds)
{
    ++Draws;
    if(bFirstQA&&!bBench){OpeningTest();return;}
    if(bBench){
        const double Now=FPlatformTime::Seconds();
        if(Draws>90)Timings.Add((Now-Mark)*1000.);
        // Sample every phase of the exact same camera pass at any frame rate.
        if(bFirstQA){SampleTide(FMath::Clamp((Draws-90)/30.,0.,23.999));}
        else if(!bLiveTrial&&Draws<=56){Prime(Draws-1);Mark=Now;return;}
        else if(bLiveTrial){
            // Two simulated minutes at 10x, sampled at a fixed 60 Hz.
            // Keep decision making, habitat, population, orbit and the HUD active.
            Advance(1.f/60.f);
        }else{
            Film=FMath::Clamp((Draws-90)*Landfall::Duration/720.,0.,Landfall::Duration);
            Simulation.Seek(Landfall::TimeAt(Landing,Film));Simulation.Render();
        }
        if(Draws>90){
            Fewest=FMath::Min(Fewest,Simulation.Frame.Bodies.Num());
            Most=FMath::Max(Most,Simulation.Frame.Bodies.Num());
        }
        Mark=Now;
        if(Timings.Num()==720){
            double Sum=0.;int32 Late=0;FString Csv=TEXT("frame,ms\n");
            for(int32 I=0;I<Timings.Num();I++){
                const double Dt=Timings[I];Sum+=Dt;if(Dt>33.333)++Late;
                Csv+=FString::Printf(TEXT("%d,%.4f\n"),I,Dt);
            }
            Timings.Sort();
            FString Result=FString::Printf(TEXT("LUMEN_TIMING %.2f fps avg, p50 %.2f p95 %.2f p99 %.2f ms, >33ms %d of %d"),Timings.Num()*1000./Sum,Timings[360],Timings[684],Timings[712],Late,Timings.Num());
            Result+=FString::Printf(TEXT(" | %s | population %d..%d | tick %d | state %u"),
                bFirstQA?TEXT("first tide"):bLiveTrial?TEXT("live 10x"):TEXT("crossing"),Fewest,Most,Simulation.Frame.Tick,Simulation.StateHash());
            UE_LOG(LogTemp,Display,TEXT("%s"),*Result);
            FFileHelper::SaveStringToFile(Csv,*FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Performance.csv")));
            FFileHelper::SaveStringToFile(Result,*FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Performance.txt")));
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(bWalkthrough){
        // Capture a contiguous run at an exact display cadence. Let temporal
        // buffers converge before the first recorded frame.
        if(Draws<46)return;
        if(FScreenshotRequest::IsScreenshotRequested())return;
        if(Capture>=648){FPlatformMisc::RequestExit(false);return;}
        Film=Capture/30.;
        Simulation.Seek(Landfall::TimeAt(Landing,Film));Simulation.Render();
        if(Draws%2==0){
            const FString Name=FString::Printf(TEXT("Reel/frame-%04d.png"),Capture++);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),Name)),false,false);
        }
        return;
    }
    if(!bProof)return;
    static constexpr double Times[]={2.5,6.9,8.5,13.75,18.8,21.6,24.,28.};
    static const TCHAR* Names[]={TEXT("approach"),TEXT("contact"),TEXT("portrait"),TEXT("wide"),TEXT("coast"),TEXT("study"),TEXT("night"),TEXT("overhead")};
    // Two extra observations after the film hands back to real time. Always
    // sample the same individual and preserve the eight reference frames.
    if(Capture==8||Capture==9){
        if(Draws==1){
            Film=-1.;bPanel=false;bCut=true;Shot=0;Zoom=11.5;Pitch=17.;Yaw=23.;
            Simulation.Seek(Landing+(Capture==8?6.:31.)*16.);
            Simulation.Render();Simulation.Frame.Focus=Hero;
        }
        if(Draws>=30&&!FScreenshotRequest::IsScreenshotRequested()){
            const FLumeBody* Animal=Simulation.Frame.Get(Hero);
            UE_LOG(LogTemp,Display,TEXT("LUMEN_LIVE tick=%d hero=%d walking=%d state=%u"),Simulation.Frame.Tick,Hero,int32(Animal&&Animal->bOnLand),Simulation.StateHash());
            const FString Name=Capture==8?TEXT("Study/walk-06.png"):TEXT("Study/walk-31.png");
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),Name)),false,false);
            ++Capture;Draws=0;
        }
        return;
    }
    if(Capture>=UE_ARRAY_COUNT(Times)){
        if(Draws>=12&&!FScreenshotRequest::IsScreenshotRequested()){
            UE_LOG(LogTemp,Display,TEXT("LUMEN_PROOF_COMPLETE"));FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(Draws==1)
    {
        const double T=Times[Capture];
        Film=T<21.6?T:-1.;
        Simulation.Seek(T>=24.?Landing+192.*16.:Landfall::TimeAt(Landing,T));Simulation.Render();
        bPanel=false;bCut=true;Hints=0;FlashTime=0.;
        if(Capture==5){
            Shot=0;Zoom=7.15;Pitch=14.;Yaw=26.;bPanel=true;
            const FString Path=Simulation.Export();
            UE_LOG(LogTemp,Display,TEXT("LUMEN_EXPORT %s"),*Path);
            FLumeClock Reloaded;
            Reloaded.Reset(Simulation.Frame.Seed);
            if(!Path.IsEmpty() && Reloaded.ResumeLatest() && Reloaded.StateHash()==Simulation.StateHash()
                && Reloaded.Frame.Focus==Simulation.Frame.Focus && Reloaded.Present()==Simulation.Frame.Tick){
                UE_LOG(LogTemp,Display,TEXT("LUMEN_RESUME_OK tick=%d"),Reloaded.Present());
            }else{
                UE_LOG(LogTemp,Error,TEXT("LUMEN_RESUME_FAILED"));
            }
        }
        if(Capture>=6){
            if(!Simulation.Frame.Get(Simulation.Frame.Focus)){
                const FLumeBody* B=Simulation.Frame.Bodies.FindByPredicate([](const FLumeBody& Body){return Body.bOnLand;});
                if(!B&&Simulation.Frame.Bodies.Num())B=&Simulation.Frame.Bodies[0];
                if(B)Choose(B->Id);
            }
            Shot=Capture==6?1:2;
        }
    }
    if(Draws>=(Capture==0?90:30)&&!FScreenshotRequest::IsScreenshotRequested()){
        int32 W=0,H=0;Observer->GetViewportSize(W,H);
        UE_LOG(LogTemp,Display,TEXT("LUMEN_FRAME %s %dx%d tick=%d state=%u"),Names[Capture],W,H,Simulation.Frame.Tick,Simulation.StateHash());
        const FString Name=FString::Printf(TEXT("Study/%02d-%s.png"),Capture,Names[Capture]);
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),Name)),false,false);
        ++Capture;Draws=0;
    }
}
