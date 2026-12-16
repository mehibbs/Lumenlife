#include "Landfall.h"
#include "ExplorerHost.h"
#include "LumeNames.h"
#include "JournalWords.h"
#include "HabitControls.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "HAL/IConsoleManager.h"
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
    P.bOverride_BloomIntensity=true;P.BloomIntensity=.322f;
    P.bOverride_BloomThreshold=true;P.BloomThreshold=1.15f;
    P.bOverride_VignetteIntensity=true;P.VignetteIntensity=.16f;
    P.bOverride_LensFlareIntensity=true;P.LensFlareIntensity=0.f;
    P.bOverride_ColorSaturation=true;P.ColorSaturation=FVector4(1.025,1.012,1.,1.074);
    P.bOverride_FilmShoulder=true;P.FilmShoulder=.295f;
    P.bOverride_ColorContrast=true;P.ColorContrast=FVector4(1.,1.,1.,1.057);
    P.bOverride_DepthOfFieldFocalDistance=true;
    P.bOverride_DepthOfFieldFstop=true;P.DepthOfFieldFstop=3.2f;
    P.bOverride_DepthOfFieldSensorWidth=true;P.DepthOfFieldSensorWidth=36.f;
    Surf=CreateDefaultSubobject<UAudioComponent>(TEXT("TidalSound"));
    Weave=CreateDefaultSubobject<UAudioComponent>(TEXT("FirstShelter"));
    Crossing=CreateDefaultSubobject<UAudioComponent>(TEXT("FirstStep"));
    Shower=CreateDefaultSubobject<UAudioComponent>(TEXT("FirstSquall"));
    Prelude=CreateDefaultSubobject<UAudioComponent>(TEXT("TheFirstTide"));
    Undercurrent=CreateDefaultSubobject<UAudioComponent>(TEXT("Undercurrent"));
    Score=CreateDefaultSubobject<UAudioComponent>(TEXT("WildScore"));
    Drift=CreateDefaultSubobject<UAudioComponent>(TEXT("Drift"));
    Foam=CreateDefaultSubobject<UAudioComponent>(TEXT("Foam"));
    Drizzle=CreateDefaultSubobject<UAudioComponent>(TEXT("Drizzle"));
    for(UAudioComponent* Comp:{Surf.Get(),Weave.Get(),Crossing.Get(),Shower.Get(),Prelude.Get(),Undercurrent.Get(),
        Score.Get(),Drift.Get(),Foam.Get(),Drizzle.Get()})
    {
        Comp->SetupAttachment(RootComponent);Comp->SetAutoActivate(false);
        Comp->bIsUISound=true;Comp->bAllowSpatialization=false;
    }
    for(int32 I=0;I<3;++I){
        auto* Voice=CreateDefaultSubobject<UAudioComponent>(*FString::Printf(TEXT("Touch%d"),I));
        Voice->SetupAttachment(Lens);
        Voice->SetAutoActivate(false);
        Voice->bOverrideAttenuation=true;
        Voice->AttenuationOverrides.bSpatialize=true;
        Voice->AttenuationOverrides.bAttenuate=false;
        Voice->AttenuationOverrides.bEnableReverbSend=false;
        Contacts.Add(Voice);
    }
}
uint32 ALumeStage::LaunchShore(bool WildStart,bool Social) const
{
    const TCHAR* Args=FCommandLine::Get();
    if(!WildStart||Social||bAudioProof||FParse::Param(Args,TEXT("LumeReference")))return 0;
    if(FParse::Param(Args,TEXT("LumeWorkingShore")))return LL_RULE_WORKING_SHORE_V1;
    if(FParse::Param(Args,TEXT("LumeLoad")))return LL_RULE_WORKING_SHORE_V2;
    if(FParse::Param(Args,TEXT("LumeEndlessForms")))return LL_RULE_BLUEPRINT;
    if(FParse::Param(Args,TEXT("LumeTaste")))return LL_RULE_TASTE;
    return 0;
}

void ALumeStage::Enter(ALandfallController* Controller)
{
    Observer=Controller;
    AddTickPrerequisiteActor(Controller);
    OnEndPlay.AddDynamic(this, &ALumeStage::EndFastTravel);
    bAudioProof=FParse::Param(FCommandLine::Get(),TEXT("LumeAudioProof"));
    bWatch=FParse::Param(FCommandLine::Get(),TEXT("LumeWatch"));
    bWatchViewProof = FParse::Param(FCommandLine::Get(), TEXT("LumeProof"))
        && FParse::Param(FCommandLine::Get(), TEXT("LumeWatchView"));
    bDawnProof=FParse::Param(FCommandLine::Get(),TEXT("LumeDawnProof"));
    bLearnProof=FParse::Param(FCommandLine::Get(),TEXT("LumeLearnProof"));
    bProof=bWatch||bDawnProof||bLearnProof||FParse::Param(FCommandLine::Get(),TEXT("LumeProof"));
    bFrondProof = bProof && FParse::Param(FCommandLine::Get(), TEXT("LumeFrondProof"));
    bObservationProof = bProof && FParse::Param(FCommandLine::Get(), TEXT("LumeObservationProof"));
    bRevisitProof = bProof && FParse::Param(FCommandLine::Get(), TEXT("LumeRevisitProof"));
    bDirectorProof = bProof && FParse::Param(FCommandLine::Get(), TEXT("LumeDirectorProof"));
    bPlaceProof=bProof&&FParse::Param(FCommandLine::Get(),TEXT("LumePlacesProof"));
    bReedProof=bProof&&FParse::Param(FCommandLine::Get(),TEXT("LumeReachProof"));
    bFlowProof=bProof&&FParse::Param(FCommandLine::Get(),TEXT("LumeFlowProof"));
    bCrossingProof=bProof&&FParse::Param(FCommandLine::Get(),TEXT("LumeFootingProof"));
    bRenewalProof=bProof&&FParse::Param(FCommandLine::Get(),TEXT("LumeRenewalProof"));
    bDistrictProof=bProof&&FParse::Param(FCommandLine::Get(),TEXT("LumeDistrictProof"));
    bBlueprintProof=bProof&&FParse::Param(FCommandLine::Get(),TEXT("LumeBlueprintProof"));
    bFormsProof=bProof&&FParse::Param(FCommandLine::Get(),TEXT("LumeFormsProof"));
    bTipProof=bProof&&FParse::Param(FCommandLine::Get(),TEXT("LumeTipsProof"));
    bMealProof=bProof&&FParse::Param(FCommandLine::Get(),TEXT("LumeMealsProof"));
    bHabitProof = bProof && FParse::Param(FCommandLine::Get(), TEXT("LumeHabitProof"));
    bTasteProof=bProof&&FParse::Param(FCommandLine::Get(),TEXT("LumeTasteProof"));
    bDisplayProof=bProof&&FParse::Param(FCommandLine::Get(),TEXT("LumeDisplayProof"));
    bWildProof=bProof&&FParse::Param(FCommandLine::Get(),TEXT("LumeWild"));
    bBench=FParse::Param(FCommandLine::Get(),TEXT("LumeBench"));
    bLiveTrial=bBench && FParse::Param(FCommandLine::Get(),TEXT("LumeLive"));
    bWalkthrough=FParse::Param(FCommandLine::Get(),TEXT("LumeTour"));
    bCivQA=FParse::Param(FCommandLine::Get(),TEXT("LumeCiv"));
    bLessonQA=FParse::Param(FCommandLine::Get(),TEXT("LumeLesson"));
    const bool WildTour=bWalkthrough&&FParse::Param(FCommandLine::Get(),TEXT("LumeWild"));
    bFirstQA=bWatch||WildTour||FParse::Param(FCommandLine::Get(),TEXT("LumeBegin"));
    bGallery=FParse::Param(FCommandLine::Get(),TEXT("LumeCapture"));
    bShowcase=bGallery||FParse::Param(FCommandLine::Get(),TEXT("LumeShowcase"));
    const TCHAR* Args = FCommandLine::Get();
    FString PipeName;
    const bool Attached = FParse::Value(Args, TEXT("LumeEngine="), PipeName);
    const bool Diagnostic = bProof || bBench || bWalkthrough || bAudioProof || bGallery ||
        FParse::Param(Args, TEXT("LumeGuideProof")) || FParse::Param(Args, TEXT("LumeFastForwardProof"));
    // Ordinary launches always need the desktop's live session. Never start
    // a private world on a missing ticket, bad connection or mixed test flags.
    const bool EngineLaunch = Attached || FParse::Param(Args, TEXT("LumeIntro")) ||
        FParse::Param(Args, TEXT("LumeEngineCheck")) || FParse::Param(Args, TEXT("LumeEngine")) ||
        FCString::Strifind(Args, TEXT("LumeSession="));
    if (Diagnostic ? EngineLaunch : !Attached)
    {
        UE_LOG(LogTemp, Error, TEXT("Open Explore from Simulate with a live engine session."));
        SetActorTickEnabled(false);
        FPlatformMisc::RequestExitWithStatus(false, 14);
        return;
    }
    if(bGallery){
        bProof=true;
        bBench=bWalkthrough=bWatch=bWildProof=bFirstQA=bLessonQA=bCivQA=false;
        GalleryDir=FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),
            TEXT("Gallery"),FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"))+TEXT("-")+FGuid::NewGuid().ToString().Left(6)));
        IFileManager::Get().MakeDirectory(*GalleryDir,true);
        GalleryData=TEXT("frame,seed,tick,cursor,focus,world,tide,x,y,z,pitch,yaw,fov,width,height,scale\n");
    }
    if(bShowcase){
        // More light samples on the shelf, smoother penumbrae on the toes.
        const auto Set=[](const TCHAR* Name,int Value){
            if(IConsoleVariable* C=IConsoleManager::Get().FindConsoleVariable(Name))C->Set(Value,ECVF_SetByCode);
        };
        Set(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"),16);
        Set(TEXT("r.Lumen.ScreenProbeGather.RadianceCache.ProbeResolution"),32);
        Set(TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"),bGallery?10:6);
        if(bGallery)Set(TEXT("r.Lumen.Reflections.DownsampleFactor"),1);
    }
    bNative=FParse::Param(FCommandLine::Get(),TEXT("LumeNative"));
    bCalm=FParse::Param(FCommandLine::Get(),TEXT("LumeCalm"));
    Habitat.Init(this);Shoal.Init(this);Works.Init(this);BuildOpening();
    BuildAudio();
    if(bProof||bWalkthrough)
        IFileManager::Get().MakeDirectory(*FPaths::Combine(FPaths::ProjectSavedDir(),bProof?TEXT("Study"):TEXT("Reel")),true);
    if(bFirstQA&&(bProof||bWalkthrough))
        IFileManager::Get().MakeDirectory(*FPaths::Combine(FPaths::ProjectSavedDir(),bProof?TEXT("Genesis"):TEXT("Overture")),true);
    uint32 Seed=FGuid::NewGuid().A;
    const bool ExplicitSeed=FParse::Value(FCommandLine::Get(),TEXT("LumeSeed="),Seed);
    const bool OpenMix=!Attached&&!bBench&&!bProof&&!bWalkthrough&&FParse::Param(FCommandLine::Get(),TEXT("LumeMix"));
    if(!ExplicitSeed&&(bDawnProof||WildTour||bWatchViewProof))Seed=709u;
    bExplorerProof=bProof&&FParse::Param(FCommandLine::Get(),TEXT("LumeExplorer"));
    bOpenFamily=!Attached&&!bProof&&!bBench&&!bWalkthrough&&FParse::Param(FCommandLine::Get(),TEXT("LumeFamily"));
    const bool Social=FParse::Param(FCommandLine::Get(),TEXT("LumeSocial"));
    const uint32 Working=LaunchShore(true,Social);
    bSocialProof=bProof&&!bDawnProof&&!bLearnProof&&Social;
    bOpenMemory=!Attached&&!bProof&&!bBench&&!bWalkthrough&&FParse::Param(FCommandLine::Get(),TEXT("LumeOtis"));
    if (Attached)
    {
        if (!EnterDesk(PipeName))
        {
            UE_LOG(LogTemp, Error, TEXT("LUMEN_ENGINE_FAILED opening paused world"));
            SetActorTickEnabled(false);
            FPlatformMisc::RequestExitWithStatus(false, 14);
            return;
        }
    }
    else if (FParse::Param(FCommandLine::Get(), TEXT("LumeGuideProof")))
    {
        BeginGuideProof(Seed);
        if (!GuideProof)
            return;
    }
    else if (FParse::Param(FCommandLine::Get(), TEXT("LumeFastForwardProof")))
    {
        BeginFastForwardProof(Seed);
        if (!TravelProof)
            return;
    }
    else if (bObservationProof)
    {
        Visit(71003,13894,false,true);
        Shot = 0;
        bFreeze = true;
    }
    else if (bRevisitProof || bDirectorProof)
    {
        Visit(71003, 12584, false, true);
        Shot = 0;
        bFreeze = true;
    }
    else if (bFrondProof)
    {
        Visit(71003, 12584, false, true);
        Shot = 0;
        bFreeze = true;
    }
    else if (bHabitProof)
    {
        Visit(709, 416, false, true);
        if (FParse::Param(FCommandLine::Get(), TEXT("LumeHabitLarge")))
            ExplorerZoom = 2;
    }
    else if(bReedProof||bFlowProof||bCrossingProof||bRenewalProof||bDistrictProof||bBlueprintProof||
       bFormsProof||bTipProof||bMealProof||bTasteProof){
        BeginWild(709u);bFreeze=true;
    }else if(bPlaceProof){
        Visit(71028,9720,false,true,true);Shot=0;Rate=10.;
    }else if(bSocialProof||bOpenMemory){
        // Only the viewpoint is selected. The two animals meet on their own.
        Visit(709,1744,false,true,true);Choose(1);Shot=0;
    }else if(!bProof&&!bBench&&!bWalkthrough&&!bAudioProof&&!Social&&
             !FParse::Param(FCommandLine::Get(),TEXT("LumeReference"))&&FParse::Param(FCommandLine::Get(),TEXT("LumeBram"))){
        if(!VisitBram()){
            BeginWild(709u);Note(TEXT("Could not verify Bram’s grain. Opened the ordinary world."));
        }
    }else if(!bProof&&!bBench&&!bWalkthrough&&!bAudioProof&&!Social&&
             !FParse::Param(FCommandLine::Get(),TEXT("LumeReference"))&&FParse::Param(FCommandLine::Get(),TEXT("LumeYael"))){
        if(!VisitYael()){
            BeginWild(709u);Note(TEXT("Could not verify Yael’s grip. Opened the ordinary world."));
        }
    }else if(!bProof&&!bBench&&!bWalkthrough&&!bAudioProof&&!Social&&
             !FParse::Param(FCommandLine::Get(),TEXT("LumeReference"))&&
             (FParse::Param(FCommandLine::Get(),TEXT("LumePippa"))||FParse::Param(FCommandLine::Get(),TEXT("LumeGale")))){
        if(!VisitCarrier(FParse::Param(FCommandLine::Get(),TEXT("LumeGale")))){
            BeginWild(709u);Note(TEXT("This carry could not be verified. Opened the ordinary world."));
        }
    }else if(bExplorerProof||bOpenFamily){
        Visit(ExplicitSeed?Seed:709u,9600,false,true);
        if(Simulation.Frame.Get(83))Choose(83);
        Shot=0;
    }else if(bGallery){
        BeginWild(709u,false);
        // The authored Bell photograph contains one 16 ms orbit step.
        bAutoCamera = true;
        bHiddenUI=true;
    }else if(bWildProof){
        BeginWild(ExplicitSeed?Seed:709u,false);
    }else if(FParse::Param(FCommandLine::Get(),TEXT("LumeHunt"))){
        HuntStory();
    }else if(bLearnProof){
        BeginTide(true,709u);
    }else if(FParse::Param(FCommandLine::Get(),TEXT("LumeAtlas"))){
        Visit(ExplicitSeed?Seed:709u,9600,false,true);
        const FLumeBody* Pick=nullptr;
        for(const auto& Body:Simulation.Frame.Bodies)if(!Pick||Body.Pursuits>Pick->Pursuits||
            (Body.Pursuits==Pick->Pursuits&&Body.Generation>Pick->Generation))Pick=&Body;
        if(Pick)Choose(Pick->Id);
        Shot=0;Act(EKeys::A);
    }else if(bLessonQA){
        // Select the encounter from observed history. Both outcomes are
        // reconstructed below the observer with no changes to this world.
        Visit(306,7030,false);Choose(61);Shot=0;bPanel=true;Act(EKeys::Z);bPanel=false;
    }else if(bCivQA){
        if(bProof||bWalkthrough)IFileManager::Get().MakeDirectory(*FPaths::Combine(FPaths::ProjectSavedDir(),bProof?TEXT("Rise"):TEXT("CivReel")),true);
        Visit(306,8941,false);StartWeave(false);
    }else if(bLiveTrial){
        const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("LumeClassic"));
        Visit(ExplicitSeed?Seed:Classic?306u:709u,9600,false,!Classic,Social,Classic?0u:Working);
        Shot=0;Rate=10.;bPanel=true;bAutoCamera=true;
        if(FParse::Param(FCommandLine::Get(),TEXT("LumePace3")))Rate=3.;
        if(FParse::Param(FCommandLine::Get(),TEXT("LumePace1")))Rate=1.;
        if(FParse::Param(FCommandLine::Get(),TEXT("LumeQuarter")))Rate=.25;
    }else if((bFirstQA&&!WildTour)||FParse::Param(FCommandLine::Get(),TEXT("LumeClassic"))){
        BeginTide();
    }else if(bDawnProof||bWatchViewProof||WildTour||(!bProof&&!bBench&&!bWalkthrough&&!FParse::Param(FCommandLine::Get(),TEXT("LumeCrossing")))){
        // The mixer opens in live water. A normal launch, including an
        // explicit wild seed, descends into that very same simulation.
        if(OpenMix||bAudioProof||FParse::Param(FCommandLine::Get(),TEXT("LumeSkipIntro")))BeginWild(Seed,Social&&!bAudioProof,Working);
        else BeginTide(true,Seed);
    }else{
        Visit(306,3500,true);
        if(!bBench&&!bWalkthrough)PrimeLeft=56;
    }
    bMixOpen=OpenMix;
    ApplyQuality();Camera(.016f);
    Shoal.Draw(Simulation.Frame,Lens->GetComponentLocation(),Lens->GetForwardVector(),QualityTier);
    Habitat.Draw(Simulation.Frame,Lens->GetComponentLocation(),Lens->GetForwardVector(),Film,bCalm,Shoal.WetPads());
    Works.Draw(Simulation.Frame,Lens->GetComponentLocation(),QualityTier,Featured);
    // A resize can synchronously draw the HUD. It needs the first complete frame.
    if(bDisplayProof||(!bProof&&!bBench&&!bWalkthrough&&!bAudioProof))LoadDisplay();
    UE_LOG(LogTemp,Display,TEXT("LUMEN_STAGE_READY seed=%u landing=%d hero=%d"),Simulation.Frame.Seed,Landing,Hero);
}
void ALumeStage::HuntStory()
{
    // Replay an observed world from genesis, choosing a subject only after
    // the two events have already occurred. No scripted steering or roles.
    Visit(71044,40789,false,true);
    if(Simulation.Frame.Get(539))Choose(539);
    Shot=0;Act(EKeys::F4);Act(EKeys::Tab);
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
    // Explicit navigation (family, carrier, named shots). Callers may set
    // shot parameters after choosing. Consume the choice once at presentation.
    bFrameChoice = true;
    bOrbiting = false;
    bCoastCamera=false;
    bOpeningControls=false;
    DiscoveryLeft=0.f;ExitWindow=0.f;
    Simulation.Frame.Focus=Id;
    if(const FLumeBody* Body=Simulation.Frame.Get(Id)){
        OrbitPoint=Body->Position;PreviousAim=OrbitPoint;
        Yaw=FMath::RadiansToDegrees(Body->Angle)-142.;
        Zoom=Simulation.Frame.Time<170.f?15.5:10.6;Pitch=Simulation.Frame.Time<170.f?66.:19.;
    }
    bCut=true;
}
void ALumeStage::Visit(uint32 Seed,int32 AtTick,bool bIntro,bool bUseWild,bool Social,uint32 WorkingRules)
{
    if (DeskVisit) return;
    if (FastTravel.Active())
    {
        if (FastTravel.Running())
            Simulation.Render();
        RestoreTravelViewport();
        FastTravel.Reset();
    }
    if(Explorer)CloseExplorer();
    LastKeep=-1;
    AutoSave();
    AutoElapsed=0;SavedTick=0;Welcome=0.f;
    if(Film>=0)LeaveFilm(false);
    AgeFilm=-1.;Weave->Stop();Featured=0;PrimeLeft=WarmFrames=0;
    bWorks=bJournal=bFamily=false;ExitWindow=0.f;Hits.Reset();LiveFocus=0;Idle=0.f;StoryDelay=0.f;StoryTick=-1;
    DisplayGain=1.f;bOpeningControls=false;bClosingMusic=false;
    Genesis=-1.;OceanWarm=0;SeenEvents=0;DiscoveryLeft=0.f;Prelude->Stop();
    ResetAudio(Seed,AtTick);
    const bool Started=WorkingRules?Simulation.ResetRules(Seed,WorkingRules):Simulation.Reset(Seed,bUseWild,Social);
    if(!Started){
        Note(TEXT("This rule set is unavailable."));
        return;
    }
    Simulation.Seek(AtTick);Simulation.Render();
    MarkedPlace.Reset();
    Revisit.Reset();
    Patient.Reset();
    bReturnFromCrossing = false;
    PlayerView = {};
    WorldLabel=Seed==306?TEXT("Opal Deep"):Seed==101?TEXT("Sapphire"):FString::Printf(TEXT("World %u"),Seed);
    Landing=Simulation.Frame.FirstLanding;Hero=Simulation.Frame.Pioneer;
    FlashTime=0;Rate=1;bFreeze=false;bAutoCamera=false;bHelp=false;bPanel=false;
    if(!bUseWild&&Seed==306&&AtTick==3500){
        const uint32 Digest=Simulation.StateHash();
        UE_LOG(LogTemp,Display,TEXT("LUMEN_ORIGIN_CHECK %u"),Digest);
        ensureAlwaysMsgf(Digest==2260479629u,TEXT("5.0 opening diverged"));
    }
    if(bIntro&&Landing){Replay();return;}
    const FLumeBody* Pick=nullptr;
    for(const FLumeBody& B:Simulation.Frame.Bodies)
        if(!Pick || (B.bOnLand&&!Pick->bOnLand) || (B.bOnLand==Pick->bOnLand&&B.Energy>Pick->Energy))Pick=&B;
    Choose(Pick?Pick->Id:0);
    if(!Pick)OrbitPoint=FVector(9000.,5850.,0.);
    Shot=1;Hints=10.;
    bFrameChoice = false;
}
bool ALumeStage::VisitYael()
{
    Visit(71038u,3857,false,true,false,LL_RULE_BLUEPRINT);
    const auto* Body=Simulation.Frame.Get(47);
    uint32 Digest=0;
    if(!Body||!Body->bHasShoreGrip||Body->Holding!=157||Simulation.StateHash()!=980691589u||
       Simulation.TideHash()!=2441513576u||!Simulation.BlueprintHash(Digest)||Digest!=3923767216u)return false;
    Choose(47);Shot=0;Pitch=30.;Zoom=9.;Rate=.25;bFreeze=true;bAutoCamera=false;
    Yaw=FMath::RadiansToDegrees(Body->Angle)-105.;
    Sound();
    Note(TEXT("Yael   /   F5 then B and U to compare grips   /   Space to continue"));
    return true;
}

// Two naturally occurring carries, selected with Tests/Carry101.c. The
// player can rewind through pickup and continue beyond release normally.
bool ALumeStage::VisitCarrier(bool MiddlePair)
{
    const int32 Id=MiddlePair?51:52;
    Visit(709u,MiddlePair?4116:3992,false,true,false,LL_RULE_WORKING_SHORE_V2);
    const auto* Body=Simulation.Frame.Get(Id);
    if(!Body||!Body->bHasShoreBody||!Body->ShoreBody.poseValid||
       Body->ShoreBody.grip.activePair!=(MiddlePair?2:1)||Body->Holding!=(MiddlePair?18:104)||
       Simulation.StateHash()!=(MiddlePair?885333702u:2678796164u)||
       Simulation.TideHash()!=(MiddlePair?1716197801u:3051733085u))return false;
    Choose(Id);Shot=0;Pitch=26.;Zoom=8.5;Rate=.25;bFreeze=true;bAutoCamera=false;
    // Look toward the gripping side of each recorded shaft.
    Yaw=FMath::RadiansToDegrees(Body->Angle)+(MiddlePair?132.:-105.);
    if(MiddlePair){Pitch=18.;Zoom=9.5;}
    Sound();
    Note(Subject()+TEXT("    /    F5 then B for bodies    /    Space to watch the release"));
    return true;
}

void ALumeStage::Replay(bool bFromViewer)
{
    if(!Landing||Landing-96<Simulation.Oldest()){Note(TEXT("Crossing unavailable   /   O  Watch Opal Deep"));return;}
    bReturnFromCrossing = bFromViewer;
    if(bFromViewer&&!Simulation.InPast()&&Film<0.)LiveFocus=Simulation.Frame.Focus;
    if(!bFromViewer)LiveFocus=0;
    if(Prelude->IsPlaying()){Prelude->FadeOut(.8f,0.f);bClosingMusic=true;}
    First=Landing-96;Simulation.Seek(First);Simulation.Render();
    bWorks=bJournal=false;
    Film=0;Shot=0;Rate=1.;Hints=0.;bAutoCamera=false;bFreeze=false;bPanel=false;bHelp=false;
    Choose(Hero);
    WarmFrames=5;
    Crossing->Stop();Shower->Stop();
    Crossing->SetSound(Simulation.Frame.bWild?RiseCue.Get():Simulation.Frame.Seed==306?HalCue.Get():nullptr);
    ClearContacts(Simulation.Frame.Tick);
    Sound();
}
void ALumeStage::LeaveFilm(bool bFinish)
{
    if(bFinish){Simulation.Seek(Landing);Simulation.Render();}
    const bool Natural=Film>=Landfall::Duration;
    Film=-1.;WarmFrames=0;PrimeLeft=0;
    Shot=0;Yaw=23.;Pitch=17.;Zoom=11.5;Hints=9.;
    bCoastCamera = false;
    bFrameChoice = false;
    if (bReturnFromCrossing && PlayerView.State().HasLens)
    {
        Shot = int32(PlayerView.State().View.Shot);
        const int32 Selected = PlayerView.State().Selected.Id;
        Simulation.Frame.Focus = Simulation.Frame.Get(Selected) ? Selected : 0;
    }
    else
        BeginWatch();
    bReturnFromCrossing = false;
    StoryTick=Simulation.Frame.Tick;
    if(bFinish&&Simulation.Record().marks[LL_LANDFALL].tick&&!LiveFocus){
        const FString Place=LumeBook::Reach(Simulation.Record(),Simulation.Frame.Seed);
        ShowDiscovery(Place,TEXT("The first landing names this place. Press Y to visit."));
        StoryDelay=12.f;
    }
    if(!Natural){Crossing->FadeOut(.45f,0.f);Shower->FadeOut(.32f,0.f);}
    ClearContacts(Simulation.Frame.Tick);
    Sound();
}
void ALumeStage::Advance(float DeltaSeconds)
{
    if (JustNow || FrondPicker || Revisit || Habit || FastTravel.Active() || GuideOpen())
        return;
    if(Simulation.Review)return;
    if(Wild.Open){WildAdvance(DeltaSeconds);return;}
    if(bFreeze)return;
    if(AgeFilm>=0.){
        if(WarmFrames>0){
            if(--WarmFrames==0&&Weave->GetSound()){
                Score->Stop();
                Weave->Play();
            }
            return;
        }
        if(AgeFilm+DeltaSeconds>=24.)FinishWeave();
        else SampleWeave(AgeFilm+DeltaSeconds);
        return;
    }
    const bool WasReplaying=Simulation.InPast();
    const bool HadSite=Simulation.Site.Tick>0;
    const int32 Prior=Simulation.Frame.Focus;
    if(Genesis>=0.){
        if(OceanWarm>0){--OceanWarm;return;}
        const double Next=Genesis+DeltaSeconds;
        if(Genesis<OrbitLead&&Next>=OrbitLead&&Prelude->GetSound())
            Prelude->Play(float(Next-OrbitLead));
        // A slow frame must never advance the live sea past the handoff
        // and turn the last sample into a rewind.
        if(Next>=OpeningLength)EndTide(false);
        else SampleTide(Next);
        return;
    }
    if (DeskVisit) return;
    if(Film>=0.)
    {
        if(WarmFrames>0){
            if(--WarmFrames==0&&!bBench&&!bProof){
                Score->Stop();
                if(Crossing->GetSound())Crossing->Play();
                if(Shower->GetSound())Shower->Play();
            }
            return;
        }
        Film+=DeltaSeconds;
        if(Film>=Landfall::Duration){LeaveFilm(true);return;}
        Simulation.Seek(Landfall::TimeAt(Landing,Film));
    }
    else
    {
        const double Target = Simulation.Cursor()+DeltaSeconds*Rate*16.;
        Simulation.Seek(Target);
    }
    Simulation.Render();
    if (Film >= 0.)
        return;

    // Register the real landmarks without starting a film or seeking the clock.
    if (!HadSite && Simulation.Site.Tick > 0)
        Note(TEXT("The first shared shelter is ready to replay with U"));
    if (!Landing && Simulation.Frame.FirstLanding)
    {
        Landing = Simulation.Frame.FirstLanding;
        Hero = Simulation.Frame.Pioneer;
        Note(TEXT("First landing recorded. Replay with R or visit the shore with Y."));
    }
    if (WasReplaying && !Simulation.InPast())
    {
        if (LiveFocus && LiveFocus != Simulation.Frame.Focus)
            InspectLife(LiveFocus);
        LiveFocus = 0;
    }
    CheckLiveFocus(Prior);
}

void ALumeStage::CheckLiveFocus(int32 Prior)
{
    auto& Frame = Simulation.Frame;
    if (Frame.Focus && !Frame.Get(Frame.Focus))
    {
        // Retain the last safe lens, even through an empty era. No successor
        // owns the lens or inspection just because the old selection died.
        if (!Simulation.InPast() && Prior == Frame.Focus)
            Note(LumeName(Prior, Frame.Seed) + TEXT(" has died. Select another Lume or stay here."));
        Frame.Focus = 0;
        bPanel = false;
        bOrbiting = false;
        bFrameChoice = false;
        PlayerView.Track({});
    }
}

void ALumeStage::SeekForViewer(double Target,bool Live)
{
    if (DeskVisit) return;
    StopDirector();
    const int32 Old = Simulation.Frame.Focus;
    const LLPerson* Person = Simulation.Person(Old);
    const int32 Parent = Person ? Person->parent : 0;
    if (!Simulation.InPast())
        LiveFocus = Old;
    Simulation.Seek(FMath::Min(Target, double(Simulation.Present())));
    Simulation.Render();
    bCut = true;
    DiscoveryLeft = 0.f;
    FlashTime = 0.;
    Idle = 0.f;
    ClearContacts(Simulation.Frame.Tick);
    if (Shot == int32(LumeWatch::EShot::Shore) && !Simulation.Record().marks[LL_LANDFALL].tick)
        WatchPreset(false);
    // A deliberate rewind before a child's birth can inspect the parent.
    // It must never start following the parent or an unrelated replacement.
    int32 Wanted = Simulation.InPast() ? Old : LiveFocus;
    if (!Simulation.Frame.Get(Wanted))
        Wanted = Simulation.InPast() && Simulation.Frame.Get(Parent) ? Parent : 0;
    if (Wanted != Old)
        InspectLife(Wanted);
    if (!Simulation.InPast())
        LiveFocus = 0;
    StoryTick=Simulation.Frame.Tick;
    if(Live){bFreeze=false;Sound();}
}
FKey ALumeStage::PickAction(float X,float Y) const
{
    if(!bHiddenUI||bMixOpen)
        for(int32 I=Hits.Num()-1;I>=0;--I)
            if(Hits[I].Area.IsInside(FVector2D(X,Y)))return Hits[I].Key;
    return EKeys::Invalid;
}
void ALumeStage::Act(FKey Button)
{
    VirtualButton=Button;
    Inputs(0.f);
    VirtualButton=EKeys::Invalid;
}
void ALumeStage::Photograph()
{
    StopDirector();
    if (FScreenshotRequest::IsScreenshotRequested())
        return;
    const FString Folder = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Gallery/Photos")));
    if (!IFileManager::Get().MakeDirectory(*Folder, true))
    {
        Note(TEXT("Could not open the photo folder"));
        return;
    }
    bPhoto = true;
    const FString Name = FString::Printf(TEXT("LivingLight-%u-%d-"), Simulation.Frame.Seed, Simulation.Frame.Tick);
    FScreenshotRequest::RequestScreenshot(FPaths::Combine(Folder, Name), false, true);
}
void ALumeStage::Inputs(float DeltaSeconds)
{
    if(Exploring())return;
    ALandfallController* PC=Observer;
    FKey Button=VirtualButton;
    if (DeskVisit && !Button.IsValid() && FlightInput()) return;
    float SeenX=0,SeenY=0;
    if(PC->GetMousePosition(SeenX,SeenY)&&
        (FMath::Abs(SeenX-LastX)>2.f||FMath::Abs(SeenY-LastY)>2.f)){
        LastX=SeenX;LastY=SeenY;Idle=0.f;
    }
    if(Button.IsValid()||PC->WasInputKeyJustPressed(EKeys::AnyKey)||PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))Idle=0.f;
    if(!bMouseLook&&!Button.IsValid()&&PC->WasInputKeyJustPressed(EKeys::LeftMouseButton)){
        float X,Y;
        if(PC->GetMousePosition(X,Y))Button=PickAction(X,Y);
    }
    // Resolve the actual HUD target before deciding whether it is the
    // return button. Give every other action its original input.
    if (Directing() && InterruptDirector(Button)) return;
    if (Button == EKeys::AnyKey) return;
    const auto Key = [this, PC, Button](FKey Code)
    {
        const bool Pressed = Button.IsValid() ? Button == Code : PC->WasInputKeyJustPressed(Code);
        // Individual keyboard queries also work on devices which do not
        // signal AnyKey. Never swallow the action that took control.
        if (Pressed && Directing() && Code != EKeys::Comma) StopDirector();
        return Pressed;
    };
    const bool Fullscreen = !Button.IsValid() && Key(EKeys::Enter)
        && (PC->IsInputKeyDown(EKeys::LeftAlt) || PC->IsInputKeyDown(EKeys::RightAlt));
    if (DeskVisit && Key(EKeys::F11))
    {
        ReturnToDesk();
        return;
    }
    if (bTideChoice)
    {
        if (!Fullscreen && (Key(EKeys::Enter) || Key(EKeys::Escape)))
        {
            bTideChoice = false;
            bStartFlight = true;
            Hits.Reset();
            Idle = 0.f;
            Note(TEXT("WASD   Fly    /    Mouse   Look    /    Right-click   Cursor    /    Space   Pause"));
        }
        return;
    }
    if (GuideOpen())
    {
        if (!Fullscreen)
            GuideInput(Button);
        return;
    }
    if (Revisit)
    {
        if (Key(EKeys::F8))
            Photograph();
        else if (!Fullscreen)
            RevisitInput(Button);
        return;
    }
    // Worlds remains mounted underneath the recording. Consume even
    // unbound keys here, before its field guide shortcut can run.
    if (Habit)
    {
        if (!Fullscreen && LumeHabit::HandleInput(*Habit, Key))
        {
            Habit.Reset();
            Hits.Reset();
        }
        return;
    }
    if (Key(EKeys::Zero) && !Fullscreen && CanOpenGuide())
    {
        OpenGuide();
        return;
    }
    if (JustNow)
    {
        if (Key(EKeys::F8))
            Photograph();
        else if (!Fullscreen && Investigation)
            ObservationInput(Button);
        else if (!Fullscreen)
            JustNowInput(Button);
        return;
    }
    if (FastTravel.Active())
    {
        if (!Fullscreen && !TravelLostFocus())
            HandleFastTravel(FastTravel.Input(Simulation, Key, TravelNowUs()));
        return;
    }
    if (FrondPicker)
    {
        if (!Fullscreen)
            FrondInput(Button);
        return;
    }
    if(Meals){MealInput(Button);return;}
    if(Tips){TipInput(Button);return;}
    if(Blueprint){BlueprintInput(Button);return;}
    if(Renewal){RenewalInput(Button);return;}
    if(District){DistrictInput(Button);return;}
    if(Passage){CrossingInput(Button);return;}
    if(Flow){FlowInput(Button);return;}
    if(Reach){ReedInput(Button);return;}
    if(SettingsMenu){SettingsInput(Button);return;}
    if(Mapping()){PlaceInput(Button);return;}
    if(Learning()||Key(EKeys::F12)){LearnInput(Button);return;}
    if (Investigation && ObservationSideInput(Button)) return;
    if((bMixOpen||Key(EKeys::F9))&&MixInput(Button))return;
    if(Key(EKeys::M)){
        bSilent=!bSilent;Sound();SaveMix();Note(bSilent?TEXT("Sound off"):TEXT("Sound on"));return;
    }
    if (Key(EKeys::F8))
    {
        Photograph();
        return;
    }
    if (DeskVisit)
    {
        if (Key(EKeys::S) && (Button.IsValid() || bSaveChord))
        {
            SaveAtDesk();
            return;
        }
        if (Key(EKeys::Home) || Key(EKeys::N) || Key(EKeys::O) || Key(EKeys::K) ||
            Key(EKeys::L) || Key(EKeys::T) || Key(EKeys::Eight) ||
            Key(EKeys::Three) || Key(EKeys::Four))
        {
            Note(TEXT("F11   Return to Simulate to change worlds or run faster"));
            return;
        }
        if (Key(EKeys::R) || Key(EKeys::U) || Key(EKeys::Z) ||
            Key(EKeys::F3) || Key(EKeys::F4) || Key(EKeys::F7))
        {
            Note(TEXT("This view shows the present    /    G   Journal    /    F5   Family"));
            return;
        }
    }
    if (Key(EKeys::Eight) && !Key(EKeys::Enter) && CanFastTravel())
    {
        StopDirector();
        OpenFastTravel();
        return;
    }
    if(Simulation.Review){LessonInput(Button);return;}
    if (bLibrary && !Wild.Open && !ReplaceAction.IsValid() && Key(EKeys::A))
    {
        Habit = MakeShared<LumeHabit::FView>();
        Hits.Reset();
        return;
    }
    if(bLibrary&&!Wild.Open&&!ReplaceAction.IsValid()&&Key(EKeys::F)){
        OpenMeals();return;
    }
    if(bLibrary&&!Wild.Open&&!ReplaceAction.IsValid()&&Key(EKeys::K)){
        OpenTips();return;
    }
    if(bLibrary&&!Wild.Open&&!ReplaceAction.IsValid()&&Key(EKeys::U)){
        OpenBlueprint();return;
    }
    if(bLibrary&&!Wild.Open&&!ReplaceAction.IsValid()&&Key(EKeys::H)){
        OpenCrossing();return;
    }
    if(bLibrary&&!Wild.Open&&!ReplaceAction.IsValid()&&Key(EKeys::G)){
        OpenFlow();return;
    }
    if(!Wild.Open&&Key(EKeys::V)&&!ReplaceAction.IsValid()&&
       (bLibrary||(bWorks&&Simulation.IsWorkingShore()&&!bHiddenUI&&!bHelp&&Genesis<0.&&Film<0.&&AgeFilm<0.))){
        OpenReed(bLibrary);
        return;
    }
    if(!DeskVisit&&!Wild.Open&&LibraryInput(Button))return;
    if(bExplorerClip&&(Key(EKeys::Escape)||Key(EKeys::A)||Key(EKeys::End))){
        RestoreExplorer();
        if(Key(EKeys::End)){CloseExplorer();if(Wild.Open)WildInput(EKeys::End);else SeekForViewer(Simulation.Present(),true);}
        return;
    }
    if(Key(EKeys::F7)&&!Wild.Open&&!Wild.Playback&&!bExplorerClip&&!bHiddenUI&&
        Genesis<0.&&Film<0.&&AgeFilm<0.&&!PrimeLeft&&Simulation.Frame.bWild){
        PlaceInput(Button);return;
    }
    if(Key(EKeys::F10)&&Genesis<0.&&Film<0.&&AgeFilm<0.&&!PrimeLeft&&!Wild.Open&&
       Simulation.HasSocialMemory()&&Simulation.Frame.Get(Simulation.Frame.Focus)){
        OpenExplorer(Simulation.Frame.Focus,false);
        if(Explorer){
            Explorer->Model->Send(ELifeAction::Social,Simulation.Frame.Focus);
            UpdateExplorer();
        }
        return;
    }
    if(Genesis<0.&&Film<0.&&AgeFilm<0.&&!PrimeLeft&&!Wild.Playback&&(!Wild.Open||!Wild.Findings)&&
        (Key(EKeys::F5)||Key(EKeys::F6)||(Wild.Open&&Key(EKeys::F7)))){
        int32 Id=Simulation.Frame.Focus;
        if(Wild.Open&&Wild.Choices.IsValidIndex(Wild.Index)&&!Key(EKeys::F6)){
            const auto& Event=Wild.Choices[Wild.Index];
            Id=Key(EKeys::F7)&&Event.B?Event.B:Event.A;
        }
        OpenExplorer(Id,Key(EKeys::F6));
        return;
    }
    if(WildInput(Button))return;
    if(Key(EKeys::Escape)){
        if(bHelp)bHelp=false;
        else if(AgeFilm>=0.)FinishWeave();
        else if(Genesis>=0.)EndTide(true);
        else if(Film>=0.)LeaveFilm(true);
        else if(bHiddenUI)bHiddenUI=false;
        else if(bPanel||bJournal||bWorks){bWorks=bPanel=bJournal=bFamily=false;}
        else if(WatchMode()!=LumeWatch::EMode::FreeRoam || bOrbiting)WatchAction(EKeys::Escape);
        else if (FrondSelected()) ReturnFromFrond();
        else if(Shot==3)WatchPreset(false);
        else OpenSettings();
        return;
    }
    if(!DeskVisit&&Key(EKeys::D)&&!bHelp){Visit(306,8941,false);bHiddenUI=false;StartWeave(false);return;}
    if(PrimeLeft>0){if(Key(EKeys::Enter))LeaveFilm(true);return;}
    if(Key(EKeys::P)){
        bNative=!bNative;ApplyQuality();
        Note(bNative?TEXT("Full detail at every speed"):TEXT("Automatic detail at 3x and 10x"));
    }
    if ((!DeskVisit || (bHelp && Button.IsValid())) && Key(EKeys::W))
    {
        bCalm = !bCalm;
        Sound();
        Note(bCalm ? TEXT("Clear weather") : TEXT("Landfall storm on"));
    }
    if(Key(EKeys::H)){bHiddenUI=!bHiddenUI;bHelp=false;}
    if(Key(EKeys::F1)||Key(EKeys::Slash)){bHelp=!bHelp;bHiddenUI=false;}
    if(Key(EKeys::SpaceBar)){bFreeze=!bFreeze;Sound();}
    if(bHelp)return;
    if(AgeFilm>=0.){
        if(Key(EKeys::Enter)||Key(EKeys::End))FinishWeave();
        return;
    }
    if(!Fullscreen&&Key(EKeys::Enter)&&Genesis>=0.){EndTide(true);return;}
    if(Key(EKeys::T)){BeginTide();return;}
    if(Genesis>=0.&&!Key(EKeys::L)&&!Key(EKeys::O)&&!Key(EKeys::N)&&!Key(EKeys::K))return;
    if(Key(EKeys::R)){Replay(true);return;}
    if(Key(EKeys::End)&&Film>=0.&&bReturnFromCrossing){
        LeaveFilm(false);SeekForViewer(Simulation.Present(),true);return;
    }
    if(Key(EKeys::Enter)&&Film>=0.){LeaveFilm(true);return;}
    if(!DeskVisit&&Key(EKeys::S)){
        ExitWindow=0.f;
        const FString File=Simulation.Export();
        if(!File.IsEmpty()&&Simulation.CanResume()&&!Simulation.InPast())LastKeep=Simulation.Frame.Tick;
        if(!File.IsEmpty()){Note(Simulation.CanResume()?FString(TEXT("World saved    /    L to return here")):
            FString(TEXT("Over seven simulated days    /    Snapshot export only")));UE_LOG(LogTemp,Display,TEXT("LUMEN_EXPORT %s"),*File);}
        else Note(TEXT("Could not write the save file"));
        if (!File.IsEmpty() && Simulation.CanResume() && !BindGuideSave(File))
            Note(TEXT("World saved. Field guide link unavailable."));
    }
    if(Key(EKeys::L)){
        const TArray<FSeaSave> Before=Simulation.Library();
        if(!Before.IsEmpty())AutoSave();
        for (const FSeaSave& Item : Before)
        {
            if (!Simulation.Restore(Item))
                continue;
            Restored();
            RestoreGuideSave(Item);
            return;
        }
        if(Film>=0)LeaveFilm(true);
        if(Genesis>=0.)EndTide(true);
        bHiddenUI=false;bHelp=false;
        Note(TEXT("No compatible save found    /    S  Save this world"));
        return;
    }
    if(Key(EKeys::O)){Visit(306,3500,true);return;}
    if(Key(EKeys::K)){Visit(101,8480,false);return;}
    if(Key(EKeys::N)){BeginWild(FGuid::NewGuid().A);return;}
    if(Film>=0.)return;
    if (Key(EKeys::Comma))
    {
        ToggleDirector();
        // A held movement key or drag in this same frame still wins.
        if (Button.IsValid()) return;
    }
    if (Key(EKeys::Period))
    {
        OpenRevisit();
        return;
    }
    if (Key(EKeys::Nine))
    {
        BrowseFronds();
        return;
    }
    if (FrondSelected() && Key(EKeys::BackSpace))
    {
        ReturnFromFrond();
        return;
    }
    if (Key(EKeys::Enter) && !Fullscreen)
    {
        StopDirector();
        OpenObservation();
        return;
    }
    if(Key(EKeys::Z)){
        const bool Local=Shot==3&&!bJournal;
        if(Simulation.StartReview(bPanel||(bJournal&&bFamily)?Simulation.Frame.Focus:0,Local)){
            bReviewPaused=bFreeze;bFreeze=true;bHiddenUI=false;DisplayGain=1.f;
            LessonNote.Reset();Sound();
        }else Note(Local?TEXT("No recent lesson here. Open G to check the whole world."):
            TEXT("No lesson to replay here yet. Let the world run a little longer."));
        return;
    }
    if(Key(EKeys::U)){StartWeave(true);return;}
    if(Key(EKeys::X)){FollowCarrier();return;}
    if(Key(EKeys::B)){bWorks=!bWorks;bPanel=bJournal=bFamily=false;bHiddenUI=false;}
    if(Key(EKeys::I)||Key(EKeys::F)||Key(EKeys::G))bWorks=false;
    if (Key(EKeys::I))
    {
        bPanel = !bPanel && Simulation.Frame.Get(Simulation.Frame.Focus);
        bJournal = false;
        bFamily = false;
        bHiddenUI = false;
        if (!Simulation.Frame.Focus)
            Note(TEXT("Select a Lume with a click or Tab"));
    }
    if(Key(EKeys::G)){bJournal=!bJournal;bFamily=false;bPanel=false;bHiddenUI=false;}
    if(Key(EKeys::F)){bJournal=true;bFamily=!bFamily;bPanel=false;bHiddenUI=false;}
    if (Key(EKeys::Y))
    {
        WatchPreset(true);
        return;
    }
    if(!DeskVisit&&bJournal&&!bFamily){
        for(int32 J=0;J<LL_PAGES;J++)if(Key(LumeBook::Key(J))){OpenMemory(J);return;}
    }
    if(Key(EKeys::One))Rate=.25;
    if(Key(EKeys::Two))Rate=1.;
    if(Key(EKeys::Three))Rate=3.;
    if(Key(EKeys::Four))Rate=10.;
    if(bFreeze&&(Key(EKeys::One)||Key(EKeys::Two)||Key(EKeys::Three)||Key(EKeys::Four))){
        bFreeze=false;Sound();
    }
    if(Key(EKeys::J)){
        if(const FLumeBody* Kin=Relative()){
            Choose(Kin->Id);Shot=0;bAutoCamera=false;DiscoveryLeft=0.f;
            Note(TEXT("Following  ")+Subject());
        }else Note(TEXT("No parent or offspring alive in this view"));
    }
    for (const FKey& Action : {EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::C})
    {
        if (Action == EKeys::Five && Key(Action) && FrondSelected() && WatchMode() != LumeWatch::EMode::Follow)
            FollowFrond();
        else if (Key(Action))
        {
            WatchAction(Action);
            if (DeskVisit && Action != EKeys::C && WatchMode() == LumeWatch::EMode::FreeRoam)
                bStartFlight = true;
            if (Action == EKeys::Six && WatchMode() == LumeWatch::EMode::StayHere)
                MarkPlace();
        }
    }
    if (Key(EKeys::V))
        WatchPreset(false);
    const bool Shift = !Button.IsValid() && (PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift));
    if(!DeskVisit&&((!Shift && (Key(EKeys::Left)||Key(EKeys::Right)))||Key(EKeys::End))){
        const double Seek=Key(EKeys::End)?double(Simulation.Present()):Simulation.Cursor()+(Key(EKeys::Left)?-160.:160.);
        SeekForViewer(Seek,Key(EKeys::End));
    }
    const FLumeFrame& F=Simulation.Frame;
    if(Key(EKeys::Tab)&&F.Bodies.Num()>0){
        const int32 Index=F.Bodies.IndexOfByPredicate([&](const FLumeBody& B){return B.Id==F.Focus;});
        InspectLife(F.Bodies[(Index+1)%F.Bodies.Num()].Id);
    }
    if (Key(EKeys::LeftMouseButton))
    {
        float X = 0.f;
        float Y = 0.f;
        if (PC->GetMousePosition(X, Y))
            PickSubject(X, Y);
        if (FrondPicker)
            return;
    }
    if (Button.IsValid())
        return;
    if (DeskVisit)
    {
        FlyCamera(DeltaSeconds);
        return;
    }
    const auto Axis = [PC](FKey Positive, FKey Negative)
    {
        return int32(PC->IsInputKeyDown(Positive)) - int32(PC->IsInputKeyDown(Negative));
    };
    LumeWatch::FControls Controls;
    Controls.Turn = Axis(EKeys::E, EKeys::Q);
    if (Shift)
    {
        Controls.Forward = Axis(EKeys::Up, EKeys::Down);
        Controls.Right = Axis(EKeys::Right, EKeys::Left);
    }
    else
        Controls.Raise = Axis(EKeys::Up, EKeys::Down);
    Controls.ZoomOut = Axis(EKeys::Hyphen, EKeys::Equals);
    Controls.Wheel = int32(Key(EKeys::MouseScrollDown)) - int32(Key(EKeys::MouseScrollUp));
    Controls.Pan = PC->IsInputKeyDown(EKeys::MiddleMouseButton);
    if (Controls.Pan || PC->IsInputKeyDown(EKeys::RightMouseButton))
    {
        float DX = 0.f;
        float DY = 0.f;
        PC->GetInputMouseDelta(DX, DY);
        Controls.DragX = DX;
        Controls.DragY = DY;
        int32 Width = 0;
        int32 Height = 0;
        PC->GetViewportSize(Width, Height);
        Controls.ViewportWidth = Width;
    }
    MoveWatch(Controls, DeltaSeconds);
    if (PlayerView.NeedsPlacement()) StopDirector();
}
void ALumeStage::Camera(float DeltaSeconds)
{
    using namespace Landfall;
    FLumeFrame& F=Simulation.Frame;
    const double Ocean = 1. - Ease(F.Time, 160., 179.);
    // Recordings, the authored gallery and the benchmark orbit each supply
    // their own shot. Pausing or opening an ordinary panel borrows no camera.
    const bool Playback = Wild.Playback || (Simulation.Review && Simulation.Review->Showing >= 0);
    if (Genesis < 0. && Film < 0. && AgeFilm < 0. && !Playback && !bGallery && !bAutoCamera)
    {
        if (FrondSelected() && WatchMode() == LumeWatch::EMode::Follow && DeltaSeconds > 0.f
            && !bFrameChoice && !bLibrary && !Wild.Open && !Simulation.Review)
            UpdateFrond();
        if (Directing()) UpdateDirector(DeltaSeconds);
        PlayerCamera(DeltaSeconds, Ocean);
        return;
    }
    const FLumeBody* A=F.Get(F.Focus);
    const double R=A?A->Radius:170.;
    const double Ground=A?A->Ground:0.;
    if(A)OrbitPoint=A->Position;
    FVector Aim=OrbitPoint+FVector(0.,0.,R*(.42+.61*Ground));
    double Distance=Zoom*R,Heading=Yaw,Altitude=Pitch,Fov=57.,Shift=0.;
    if(AgeFilm>=0.)WeaveCamera(Aim,Distance,Heading,Altitude,Fov,Shift);
    else if(Film>=0.)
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
        const double Reveal=(Ease(Film,8.51,10.56)-Ease(Film,10.56,13.75));
        Shift=4.95*Wide+3.75*Reveal;
        Altitude-=6.42*Reveal;
        Aim.Z-=R*(.07*Near-.07*Return);
    }
    else if(Genesis>=0.){
        const double T=TideTime();
        const double Approach=Ease(T,8.85,12.87);
        const double Glide=Ease(T,12.,18.86);
        const double ShoalWide=Ease(T,18.93,24.);
        const double Settle=Ease(T,16.55,18.65);
        Heading=-9.-23.*Approach-12.*Glide+10.*ShoalWide+52.*Ease(T,16.45,24.);
        Altitude=81.-18.*Approach-11.*Glide+16.*ShoalWide;
        Distance=R*(2.65+6.55*Approach+1.7*Glide+(F.bWild?1.1:13.1)*ShoalWide);
        Fov=60.-7.*Glide+4.*ShoalWide;
        // Leave room below the swimmer for the live neural activity.
        Shift=-5.52*(Approach-Settle)-1.43*(Settle-ShoalWide);
    }
    else if(Shot==1){
        Heading=0.;Fov=77.;Altitude=10.;Distance=R*20.;Shift=5.;
    }
    else if(Shot==3&&Simulation.Record().marks[LL_LANDFALL].tick){
        const auto& Beach=Simulation.Record().marks[LL_LANDFALL];
        const double X=Beach.x*10.,Y=Beach.y*10.;
        Aim=FVector(X,Y,F.Surface(X,Y));
        Heading=16.;Altitude=49.;Distance=4850.;Fov=66.;Shift=3.;
    }
    else if(Shot==2){
        Heading=90.;Fov=70.;Altitude=81.;Distance=16400.;
        Aim=FVector(9000.,5850.,0.);
    }
    else if(bAutoCamera&&!bFreeze){Yaw+=DeltaSeconds*8.;Heading=Yaw;}
    // Keep both bodies in the last shot of the classic descent.
    if(!F.bWild&&Genesis>=0. && A && F.Time>15.20f && F.Time<23.f){
        if(const FLumeBody* Kin=Relative(); Kin && Kin->Parent==A->Id){
            const double Blend=Ease(F.Time,15.25,15.74)*(1.-Ease(F.Time,18.72,23.));
            Aim+=(Kin->Position-A->Position)*(.46*Blend);
        }
    }
    // Stay with a pair during an exchange. The strongest envelope wins,
    // so coincident beats never add their zooms or reverse the camera.
    // A manual orbit, zoom or tilt releases the automatic lens.
    double PairBlend=0.;
    if(F.bWild&&A&&bAutoCamera&&!Shot&&Film<0.&&AgeFilm<0.&&!Simulation.Review&&!Wild.Open&&Rate<=1.){
        const FLumeBody* Partner=nullptr;
        double BestWeight=0.;
        for(int32 I=F.Beats.Num()-1;I>=0;--I){
            const FLumeBeat& E=F.Beats[I];
            const double Age=(Simulation.Cursor()-E.Tick)/16.;
            if(Age>2.4)break;
            if(Age<0.||(E.B!=A->Id&&E.A!=A->Id))continue;
            const bool Birth=E.Kind==LL_BUD;
            if(!Birth&&E.Kind!=LL_TAKE&&E.Kind!=LL_PURSUIT&&E.Kind!=LL_SHARE&&E.Kind!=LL_GIVE)continue;
            const double Blend=Ease(Age,0.,.32)*(1.-Ease(Age,Birth?1.3:.65,Birth?2.4:1.55));
            const double Weight=Blend*(Birth?2.:1.);
            if(Weight<=BestWeight)continue;
            if(const FLumeBody* Other=F.Get(E.A==A->Id?E.B:E.A)){
                BestWeight=Weight;
            PairBlend=Blend*Ease(DisplayGain,0.,1.);
                Partner=Other;
            }
        }
        if(Partner){
            const double Scale=FMath::Max(R,double(Partner->Radius));
            const FVector Target=Partner->Position+FVector::UpVector*(Partner->Radius*(.36+.56*Partner->Ground));
            const FVector Span=Target-Aim;
            const double Length=Span.Size();
            const double Side=FMath::Abs(Span|FRotator(0.,Heading+90.,0.).Vector());
            const double Along=1.-Side/FMath::Max(1.,Length);
            const double FrameBoth=(6.8+.65*Along)*Scale+(2.15+.4*Along)*Length;
            Aim+=Span*(.44*PairBlend);
            Altitude+=FMath::Max(0.,42.-Altitude)*Along*PairBlend;
            Distance=FMath::Lerp(Distance,FMath::Max(Distance,FrameBoth),PairBlend);
        }
    }
    if(Ocean>0. && Genesis<0. && Film<0.){
        if(Shot==1){Altitude=FMath::Lerp(Altitude,53.,Ocean);Distance*=1.+1.28*Ocean;Shift*=1.-Ocean;}
        Altitude=FMath::Max(Altitude,Ocean*38.);
    }
    if(Simulation.Review&&Simulation.Review->Showing>=0){
        const FLessonClip& C=*Simulation.Review;
        const LL6Moment& Ax=C.Moment(0,C.AtTick());
        const LL6Moment& Bx=C.Moment(1,C.AtTick());
        const double U=5.*(Ax.x+Bx.x),V=5.*(Ax.y+Bx.y);
        Aim=FVector(U,V,F.Surface(U,V)+103.);
        Distance=FMath::Max(1550.,19.*FMath::Sqrt(FMath::Square(double(Ax.x-Bx.x))+FMath::Square(double(Ax.y-Bx.y))));
        Heading=28.;Altitude=51.;Fov=54.;Shift=0.;
    }else if(!bCut&&Film<0&&Genesis<0&&AgeFilm<0.){
        // Retain a little movement in the composition while bounding lag
        // in screen space on fast turns, at 10x and on slow display frames.
        const FVector CameraDrift=(PreviousAim-Aim)*FMath::Exp(-14.*DeltaSeconds);
        const double Limit=Distance*(Shot==3?.052:.093);
        Aim+=CameraDrift.GetClampedToMaxSize(Limit);
    }
    if(Wild.Playback)WildCamera(Aim,Distance,Heading,Altitude,Fov,Shift);
    PlaceCamera({{Aim.X, Aim.Y, Aim.Z}, Distance, Heading, Altitude, Fov, Shift, R,
        LumeWatch::EShot(Shot)}, Ocean, PairBlend, false);
    FinishCamera();
}

void ALumeStage::PlaceCamera(const LumeWatch::FView& View, double Ocean, double PairBlend, bool Player)
{
    const FVector Aim(View.Aim.X, View.Aim.Y, View.Aim.Z);
    const double Distance = View.Distance;
    const double R = View.Radius;
    const auto& F = Simulation.Frame;
    const FVector Forward = FRotator(0., View.Heading, 0.).Vector();
    const double Angle = FMath::DegreesToRadians(View.Altitude);
    FVector Eye = Aim - Forward * (Distance * FMath::Cos(Angle));
    Eye.Z += Distance * FMath::Sin(Angle);
    // Keep the line of sight above the intervening ground. Account for the
    // correction in the next manual gesture without changing the subject.
    for (int32 K = 2; K <= 36; ++K)
    {
        const double U = K / 36.;
        const FVector P = FMath::Lerp(Aim, Eye, U);
        const double Height = F.Surface(P.X, P.Y) + FMath::Min(45., .115 * R + U * 19.);
        if (P.Z < Height)
            Eye.Z += (Height - P.Z) / U;
    }
    FRotator Direction = (Aim - Eye).Rotation();
    const double Altitude = -Direction.Pitch;
    Direction.Pitch += View.Shift;
    if (Eye.ContainsNaN() || Direction.ContainsNaN())
    {
        if (Player)
            PlayerView.Release();
        return;
    }
    PreviousAim = Aim;
    Lens->SetWorldLocationAndRotation(Eye, Direction);
    Lens->SetFieldOfView(float(View.Fov));
    auto& Post = Lens->PostProcessSettings;
    Post.AutoExposureBias = float(-.72 + .61 * (1. - F.Daylight) * (1. - Ocean));
    const double Range = FVector::Distance(Aim, Eye);
    const bool Portrait = AgeFilm < 0. && QualityTier == 0 && Distance < 13. * R && !Simulation.Review
        && !Wild.Playback && View.Shot == LumeWatch::EShot::Close;
    Post.DepthOfFieldFocalDistance = Portrait ? float(Range) : 0.f;
    const double Aperture = FMath::Clamp(Distance / R * .245, 1.5, 6.);
    Post.DepthOfFieldFstop = float(FMath::Lerp(Aperture, 8., PairBlend));
    if (Player)
    {
        OrbitPoint = Aim;
        PlayerView.Placed({Lens->GetComponentTransform(), Lens->FieldOfView,
            Post.DepthOfFieldFocalDistance, Post.DepthOfFieldFstop, Post.AutoExposureBias}, Range, Altitude);
    }
}

void ALumeStage::FinishCamera()
{
    UpdateOpeningView(Lens->FieldOfView);
    if (bCut && Observer->PlayerCameraManager)
        Observer->PlayerCameraManager->SetGameCameraCutThisFrame();
    bCut = false;
}
namespace
{
constexpr int32 FastViewTier = 2;
}

void ALumeStage::ApplyQuality()
{
    // Time changes the rendering cost, never the physics, training frequency
    // or number of visible agents. Slow play and all films are native.
    const int32 Wanted=(bNative||bFreeze||Genesis>=0.||Film>=0.||AgeFilm>=0.||Rate<=1.)?0:Rate<=3.?1:FastViewTier;
    if(QualityTier==Wanted)return;
    QualityTier=Wanted;
    // Keep the 10x reflection pass local to this lens. Pausing, full
    // detail and normal play all restore the project lighting settings.
    auto& Post = Lens->PostProcessSettings;
    Post.bOverride_ReflectionMethod = Wanted == FastViewTier;
    if (Post.bOverride_ReflectionMethod)
        Post.ReflectionMethod = EReflectionMethod::ScreenSpace;
    const int32 Scale=Wanted==0?100:Wanted==1?87:75;
    if(IConsoleVariable* Screen=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"))){
        if(Screen->GetInt()!=Scale)Screen->Set(Scale,ECVF_SetByCode);
        RenderScale=Screen->GetInt();
    }
    UE_LOG(LogTemp,Display,TEXT("LUMEN_QUALITY tier=%d percentage=%d profile=%s"),QualityTier,RenderScale,
        bGallery?TEXT("Capture"):bShowcase?TEXT("Showcase"):TEXT("Auto"));
}
void ALumeStage::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Observer)
    {
        if (FastTravel.Active())
        {
            RestoreTravelViewport();
            FastTravel.Reset();
        }
        return;
    }
    if (DeskVisit && Observer->WasInputKeyJustPressed(EKeys::F11))
    {
        ReturnToDesk();
        return;
    }
    bPhoto=false;
    const double FrameStart=FPlatformTime::Seconds();
    const bool WasFast=Rate==10.&&!bFreeze&&!Simulation.InPast();
    const auto RunAtEntry=Simulation.Ledger.RunId();
    float SeaStep=0.f;
    const float Dt=FMath::Clamp(DeltaSeconds,.0001f,.25f);
    Fps=FMath::Lerp(Fps,1.f/Dt,FMath::Min(1.f,4.f*Dt));
    const auto Studying=[this](){return Reach||Flow||Passage||Renewal||District||Blueprint||Tips||Meals;};
    const bool ShoreFrame=Studying();
    const bool Reading=Learning()||Mapping()||SettingsMenu.IsValid()||ShoreFrame||Habit.IsValid();
    if(SettingsMenu)UpdateSettings();
    const bool WasGuide = GuideOpen();
    if(!Reading && !JustNow && !FrondPicker && !Revisit && !WasGuide){
        FlashTime-=Dt;Hints-=Dt;ExitWindow-=Dt;Welcome=FMath::Max(0.f,Welcome-Dt);
    }
    const bool MenuFrame=Exploring();
    const bool WasTravelling = FastTravel.Active();
    const bool OpeningFrame=Genesis>=0.;
    const bool BorrowedView = Wild.Open || Simulation.Review || AgeFilm >= 0. || Film >= 0.;
    if(MenuFrame)UpdateExplorer();
    if(bOpenFamily){bOpenFamily=false;OpenExplorer(Simulation.Frame.Focus,false);}
    if(bOpenMemory){bOpenMemory=false;Act(EKeys::F10);}
    if(!bProof&&!bBench&&!bWalkthrough){
        if(bAudioProof)AudioTest(Dt);
        else if(!MenuFrame&&!Exploring())Inputs(Dt);
    }
    else if(!PrimeLeft)TestFrame(Dt);
    if (DeskVisit && !UpdateDesk()) return;
    // A pending shelf return must wait for its parent menu as well.
    if (Guide && !Habit)
        UpdateGuide();
    const bool GuideFrame = WasGuide || GuideOpen();
    const bool TravelFrame = WasTravelling || FastTravel.Active();
    if (Directing() && (GuideFrame || TravelFrame || !CanDirect())) StopDirector();
    if (TravelFrame)
    {
        UpdateFastTravel();
        if (FastTravel.Running())
        {
            // With the world hidden the HUD can otherwise repaint thousands of
            // times per second. Yield only unused time. The next advance still
            // charges actual elapsed time, without changing normal play or VSync.
            constexpr double OverviewPeriod = 1.0 / 120.0;
            const double Spare = OverviewPeriod - (FPlatformTime::Seconds() - FrameStart);
            if (Spare > 0.001)
                FPlatformProcess::SleepNoStats(float(Spare));
            return;
        }
    }
    if (bOrbiting && (Reading || Learning() || Mapping() || SettingsMenu || Studying() || Exploring()
        || Wild.Open || Simulation.Review || bLibrary || bMixOpen || bHelp || AgeFilm >= 0. || Film >= 0.))
        bOrbiting = false;
    if (!GuideFrame)
    {
        if (Investigation && !JustNow)
            ResumeObservation();
        if (JustNow)
            AdvanceObservation(Dt);
    }
    const bool ContinuousFast=WasFast&&Rate==10.&&!bFreeze&&!bBench&&!bProof&&!bWalkthrough&&
        !GuideFrame&&!TravelFrame&&!BorrowedView&&!Reading&&!Learning()&&!Mapping()&&!SettingsMenu&&!Studying()&&!MenuFrame&&!Exploring()&&
        !bRefreshSea&&!PrimeLeft&&!bLibrary&&!Wild.Open&&!Simulation.Review&&!Simulation.InPast()&&
        Genesis<0.&&Film<0.&&AgeFilm<0.&&RunAtEntry==Simulation.Ledger.RunId();
    SeaStep=DeskVisit?Dt:FastClock.Step(FrameStart,Dt,ContinuousFast);
    if(ShoreFrame||Studying()){
        if(Meals)UpdateMeals(Dt);
        if(Tips)UpdateTips(Dt);
        if(Blueprint)UpdateBlueprint(Dt);
        if(District)UpdateDistrict(Dt);
        if(Renewal)UpdateRenewal(Dt);
        if(Passage)UpdateCrossing(Dt);
        if(Flow)UpdateFlow(Dt);
        if(Reach)UpdateReed(Dt);
        UpdateSeaSound(Dt);
        return;
    }
    // The replay clock runs independently of bFreeze. Hold it, the camera
    // and live time through the dismissal frame, including in fast forward.
    if(Reading||Learning()||Mapping()||SettingsMenu||Habit){
        if(Mapping())DevelopPlaces();
        if(Mapping() && Investigation)MatchObservationPlace();
        UpdateSeaSound(Dt);
        return;
    }
    if(Exploring()&&!bRefreshSea){
        UpdateSeaSound(Dt);
        ApplyQuality();
        return;
    }
    const bool ReturnedView = BorrowedView && !Wild.Open && !Simulation.Review && AgeFilm < 0. && Film < 0.;
    const bool QuietReturn = GuideFrame || TravelFrame || MenuFrame || bRefreshSea || ReturnedView
        || JustNow.IsValid() || FrondPicker.IsValid() || Revisit.IsValid() || (Investigation && !BorrowedView);
    bRefreshSea=false;
    Simulation.DevelopReview(Dt);
    if(PrimeLeft>0){
        if(bProof&&PrimeLeft==27)
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Study/title.png"))),false,false);
        Prime(56-PrimeLeft);
        --PrimeLeft;
    }else if(!bProof&&!bWalkthrough&&!bBench&&!QuietReturn&&(!OpeningFrame||Genesis>=0.))Advance(SeaStep);
    if (!GuideOpen())
        ApplyQuality();
    if (!GuideFrame)
        ObservePlace();
    if (!Exploring() && !JustNow && !FrondPicker && !Revisit && !GuideOpen())
        Camera(QuietReturn || bDawnProof ? 0.f : Dt);
    if (BeforeFrond && !FrondSelected())
        BeforeFrond.Reset();
    const FVector Eye=Lens->GetComponentLocation();
    if(!bProof&&!bWalkthrough&&(!bBench||bLiveTrial)&&!QuietReturn)HearContact(Dt);
    if (!JustNow && !Revisit && !GuideFrame)
        UpdateSeaSound(Dt);
    if(!bProof&&!bWalkthrough&&!bBench&&!QuietReturn){
        if(Genesis<0.&&Film<0.&&AgeFilm<0.)Idle+=Dt;
        DisplayGain=FMath::Min(1.f,DisplayGain+Dt*.81f);
        if(!Wild.Open&&!bLibrary&&!Simulation.Review){
            ObserveOcean(Dt);
            if(!DeskVisit&&!bFreeze&&!Simulation.InPast()&&Simulation.Frame.bWild&&Genesis<0.&&Film<0.&&AgeFilm<0.){
                AutoElapsed+=Dt;
                if(AutoElapsed>=120.f){AutoSave();AutoElapsed=0.f;}
            }
        }
    }
    const bool LiveCrowd = Rate == 1. && !bFreeze && !bPhoto && !bNative && !bShowcase &&
        Genesis < 0. && Film < 0. && AgeFilm < 0. && !Wild.Playback && !Simulation.Review &&
        !JustNow && !Revisit && !GuideOpen();
    Shoal.SetLiveCrowdDetail(LiveCrowd);
    Shoal.Draw(Simulation.Frame,Eye,Lens->GetForwardVector(),QualityTier);
    Habitat.Draw(Simulation.Frame,Eye,Lens->GetForwardVector(),Film,bCalm,Shoal.WetPads(),
                 QualityTier == FastViewTier);
    const auto* Piece = FrondSelected() && !Revisit && !Wild.Playback && !Simulation.Review && Film < 0. && AgeFilm < 0.
        ? SelectedFrond() : nullptr;
    if (Piece)
        Works.Draw(Simulation.Frame, Eye, QualityTier, Piece->Id);
    else
    {
        Works.Draw(Simulation.Frame,Eye,QualityTier,Featured,Wild.Playback?&Wild.Choices[Wild.Index]:nullptr);
    }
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
// A silent contact sheet made by the same stage, lens and replay controls
// as play. Do not read a player's saves or post-process the screenshots.
void ALumeStage::GalleryFrame()
{
    if(FScreenshotRequest::IsScreenshotRequested())return;
    static const TCHAR* Names[]={TEXT("Bell"),TEXT("Reef"),TEXT("Uplands"),TEXT("Birth"),
        TEXT("Pursuit"),TEXT("Contact"),TEXT("Rain"),TEXT("Arch"),TEXT("Shore")};
    auto Fail=[&](){
        UE_LOG(LogTemp,Error,TEXT("LUMEN_GALLERY_FAILED %d"),Capture);
        FPlatformMisc::RequestExitWithStatus(false,8);
    };
    if(Capture==UE_ARRAY_COUNT(Names)){
        if(!FFileHelper::SaveStringToFile(GalleryData,*FPaths::Combine(GalleryDir,TEXT("Gallery.csv")),
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)){Fail();return;}
        UE_LOG(LogTemp,Display,TEXT("LUMEN_GALLERY_DONE %d"),Capture);
        FPlatformMisc::RequestExit(false);
        return;
    }
    FLumeFrame& F=Simulation.Frame;
    if(Draws==1){
        if(Capture==1||Capture==2){
            Simulation.Seek(Capture==1?1600:9600);Simulation.Render();
            const FLumeBody* Best=nullptr;
            for(const auto& B:F.Bodies)if(!Best||B.Pursuits>Best->Pursuits||
                (B.Pursuits==Best->Pursuits&&B.Generation>Best->Generation))Best=&B;
            if(!Best){Fail();return;}
            Choose(Best->Id);Pitch=Capture==1?60.:28.;Zoom=8.5;
            Landing=F.FirstLanding;Hero=F.Pioneer;
        }else if(Capture==3||Capture==4){
            if(Wild.Playback)Act(EKeys::Escape);
            if(!Wild.Open)Act(EKeys::A);
            const int32 Kind=Capture==3?LL_BUD:LL_PURSUIT;
            const int32 Index=Wild.Choices.IndexOfByPredicate([Kind](const FLumeBeat& B){return B.Kind==Kind;});
            if(Index==INDEX_NONE){Fail();return;}
            StartClip(Index);
            Act(EKeys::One);
            for(int32 Step=0;Step<5;++Step)Act(EKeys::Right);
        }else if(Capture>=5){
            if(Capture==5){
                Act(EKeys::Escape);Act(EKeys::Escape);
                if(Simulation.StateHash()!=3312381551u||Simulation.TideHash()!=3506400662u){Fail();return;}
                Visit(306,3500,true);
            }
            static constexpr double Times[]={6.9,10.56,13.75,18.8};
            Film=Times[Capture-5];
            Simulation.Seek(Landfall::TimeAt(Landing,Film));Simulation.Render();
            F.Focus=Hero;
        }
        bCut=true;bAutoCamera=false;bHiddenUI=true;
    }
    if(Draws<(Capture==0?84:36))return;
    const auto Eye=Lens->GetComponentLocation();
    const auto Angles=Lens->GetComponentRotation();
    int32 W=0,H=0;Observer->GetViewportSize(W,H);
    GalleryData+=FString::Printf(TEXT("%s,%u,%d,%.5f,%d,%u,%u,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%d,%d,%d\n"),
        Names[Capture],F.Seed,F.Tick,Simulation.Cursor(),F.Focus,Simulation.StateHash(),Simulation.TideHash(),
        Eye.X,Eye.Y,Eye.Z,Angles.Pitch,Angles.Yaw,Lens->FieldOfView,W,H,RenderScale);
    const FString Leaf=FString::Printf(TEXT("%02d-%s.png"),Capture,Names[Capture]);
    FScreenshotRequest::RequestScreenshot(FPaths::Combine(GalleryDir,Leaf),false,false);
    ++Capture;Draws=0;
}

void ALumeStage::TestFrame(float DeltaSeconds)
{
    ++Draws;
    if (GuideProof)
    {
        GuideTest();
        return;
    }
    if (bObservationProof)
    {
        ObservationTest();
        return;
    }
    if (bDirectorProof)
    {
        DirectorTest();
        return;
    }
    if (bRevisitProof)
    {
        RevisitTest();
        return;
    }
    if (bFrondProof)
    {
        FrondTest();
        return;
    }
    if (TravelProof)
    {
        FastForwardTest();
        return;
    }
    if (bWatchViewProof)
    {
        WatchViewTest();
        return;
    }
    if(bDisplayProof){DisplayTest();return;}
    if(bPlaceProof){PlaceTest();return;}
    if(bLearnProof){LearnTest();return;}
    if(bDawnProof){DawnTest();return;}
    if(bReedProof){ReedTest();return;}
    if(bFlowProof){FlowTest();return;}
    if(bCrossingProof){CrossingTest();return;}
    if(bRenewalProof){RenewalTest();return;}
    if(bDistrictProof){DistrictTest();return;}
    if(bBlueprintProof){BlueprintTest();return;}
    if(bFormsProof){FormsTest();return;}
    if(bTipProof){TipTest();return;}
    if(bMealProof){MealTest();return;}
    if (bHabitProof)
    {
        HabitTest();
        return;
    }
    if(bTasteProof){TasteTest();return;}
    if(bSocialProof){SocialTest();return;}
    if(bExplorerProof){ExplorerTest();return;}
    if(bGallery){GalleryFrame();return;}
    if(bWildProof){WildTest();return;}
    if(bLessonQA&&bProof){LessonTest();return;}
    if(bCivQA&&!bBench){WeaveTest();return;}
    if(bWatch){WatchTest();return;}
    if(bFirstQA&&!bBench){OpeningTest();return;}
    if(bBench){
        const double Now=FPlatformTime::Seconds();
        if(Draws>90)Timings.Add((Now-Mark)*1000.);
        // Sample every phase of the exact same camera pass at any frame rate.
        if(bCivQA){SampleWeave(FMath::Clamp((Draws-90)/30.,0.,23.999));}
        else if(bFirstQA){SampleTide(FMath::Clamp((Draws-90)/30.,0.,OpeningLength-.001));}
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
                bCivQA?TEXT("civilisation"):bFirstQA?TEXT("first tide"):bLiveTrial?(Rate==10.?TEXT("live 10x"):Rate==3.?TEXT("live 3x"):Rate<1.?TEXT("live 0.25x"):TEXT("live 1x")):TEXT("crossing"),Fewest,Most,Simulation.Frame.Tick,Simulation.StateHash());
            Result+=FString::Printf(TEXT(" | quality %d%% tier %d"),RenderScale,QualityTier);
            Result+=FString::Printf(TEXT(" | tide %u profile %s"),Simulation.TideHash(),bShowcase?TEXT("showcase"):TEXT("auto"));
            if(Simulation.HasSocialMemory())Result+=FString::Printf(TEXT(" | memory %u"),Simulation.SocialHash());
            if(Simulation.IsWorkingShore()||Simulation.IsBlueprint()){
                LLShoreHashes Shore{};
                if(Simulation.ShoreHashes(Shore))Result+=FString::Printf(
                    TEXT(" | shore %u rules %u body %u lights %u"),Simulation.Frame.Rules,Shore.rules,Shore.body,Shore.lights);
                uint32 InstructionHash=0;
                if(Simulation.IsBlueprint()&&Simulation.BlueprintHash(InstructionHash))
                    Result+=FString::Printf(TEXT(" | blueprint %u"),InstructionHash);
                uint32 FoodHash=0;
                if(Simulation.Frame.Rules==LL_RULE_TASTE&&Simulation.TasteHash(FoodHash))
                    Result+=FString::Printf(TEXT(" | taste %u"),FoodHash);
            }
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
            BeginWatch();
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
    if(Capture>=10 && Capture<=13){
        static constexpr double Moments[]={9.73,10.56,11.52,12.72};
        if(Draws==1){Film=Moments[Capture-10];Simulation.Seek(Landfall::TimeAt(Landing,Film));Simulation.Render();Simulation.Frame.Focus=Hero;bCut=true;}
        if(Draws>=26&&!FScreenshotRequest::IsScreenshotRequested()){
            const FString Path=FString::Printf(TEXT("Study/squall-%02d.png"),Capture);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),Path)),false,false);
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
        if (Capture >= 5)
            BeginWatch();
    }
    if(Draws>=(Capture==0?90:30)&&!FScreenshotRequest::IsScreenshotRequested()){
        int32 W=0,H=0;Observer->GetViewportSize(W,H);
        UE_LOG(LogTemp,Display,TEXT("LUMEN_FRAME %s %dx%d tick=%d state=%u"),Names[Capture],W,H,Simulation.Frame.Tick,Simulation.StateHash());
        const FString Name=FString::Printf(TEXT("Study/%02d-%s.png"),Capture,Names[Capture]);
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),Name)),false,false);
        ++Capture;Draws=0;
    }
}
