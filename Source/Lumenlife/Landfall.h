#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "LumeClock.h"
#include "FastClock.h"
#include "FastForwardSession.h"
#include "LumeHabitat.h"
#include "LumeShoal.h"
#include "LumeWorks.h"
#include "InputCoreTypes.h"
#include "Wildlife.h"
#include "LumeScore.h"
#include "WatchControls.h"
#include "ExploreFlight.h"
#include "Landfall.generated.h"

// Built from the same rectangles that actually drew this viewport.
struct FObserverHit
{
    FBox2D Area;
    FKey Key;
};

class UCameraComponent;
class UGameViewportClient;
struct FFrondPicker;
struct FFrondReturn;
struct FRevisitSite;
struct FRevisitSession;
struct FRevisitMark;
struct FPatientSession;
struct FLumeFastForwardProof;
struct FGuideHost;
struct FGuideProof;
class UTexture2D;
namespace LumeGuide { struct FSubject; }
class UAudioComponent;
class USoundWave;
struct FLumeAudioProof;
class ALumeStage;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
struct FLifeSession;
struct FReedSession;
namespace LumeReach { struct FPanel; }
struct FShoreStudySession;
namespace LumeFlow { class FPanel; struct FShot; }
namespace LumeCrossing { class FPanel; }
struct FCrossingSession;
namespace LumeRenewal { class FPanel; }
struct FRenewalSession;
namespace LumeDistrict { class FPanel; }
struct FDistrictSession;
namespace LumeBlueprint { class FPanel; class FLineReplay; }
struct FBlueprintSession;
namespace LumeTips { class FPanel; }
namespace LumeMeals { class FPanel; }
namespace LumeHabit { class FView; }
struct FTipSession;

enum class ELearnTopic : uint8 { Network, Memory, Reward, Credit, Imitation, Experiment, None };

UCLASS()
class ALandfallMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ALandfallMode();
};

UCLASS()
class ALandfallController : public APlayerController
{
    GENERATED_BODY()
public:
    ALandfallController();
    virtual void BeginPlay() override;
    UPROPERTY(Transient) TObjectPtr<ALumeStage> Stage;
};

UCLASS()
class ALandfallHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};

UCLASS()
class ALumeStage : public AActor
{
    GENERATED_BODY()
public:
    ALumeStage();
    void Enter(ALandfallController* Controller);
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool Exploring() const{return Explorer.IsValid()&&!bExplorerClip&&!Blueprint.IsValid();}
    bool IsLifeClip() const{return bExplorerClip;}
    FLumeClock Simulation;
    TSharedPtr<struct FDeepVisit> DeskVisit;
    FString EngineWarning;
    bool EnterDesk(const FString& PipeName);
    void ReturnToDesk(bool Failed = false);
    void DisconnectDesk();
    bool UpdateDesk();
    void SaveAtDesk();
    bool Flying() const { return bMouseLook; }
    void ExploreActivationChanged(bool Active);
    void CheckLiveFocus(int32 Prior);
    bool bTideChoice = false;
    FLumeFastClock FastClock;
    FLumeFastForwardSession FastTravel;
    bool CanFastTravel() const;
    TSharedPtr<FGuideHost> Guide;
    bool GuideOpen() const;
    bool CanOpenGuide() const;
    void OpenGuide();
    void OpenGuideFor(const LumeGuide::FSubject& Subject);
    void GuidePresented(int32 Width, int32 Height);
    UPROPERTY(Transient) TObjectPtr<UTexture2D> GuidePhoto;
    FWildlife Wild;
    bool WildInput(FKey Button);
    void StartClip(int32 Index);
    void WildAdvance(float Dt);
    void WildCamera(FVector& Aim,double& Distance,double& Heading,double& Altitude,double& Fov,double& Shift);
    bool bLibrary=false,bSavedPause=false;
    TSharedPtr<LumeHabit::FView> Habit;
    bool bHabitProof = false;
    void HabitTest();
    TSharedPtr<LumeReach::FPanel> Reach;
    TSharedPtr<FReedSession> ReedSession;
    void OpenReed(bool Archived,int32 Example=0,int32 Attempt=INDEX_NONE);
    void ReedInput(FKey Button);
    void UpdateReed(float Dt);
    void CloseReed();
    bool bReedProof=false;
    void ReedTest();
    TSharedPtr<LumeFlow::FPanel> Flow;
    TSharedPtr<FShoreStudySession> ShoreStudy;
    bool bFlowProof=false;
    void OpenFlow(int32 Example=0);
    void FlowInput(FKey Button);
    void UpdateFlow(float Dt);
    void CloseFlow();
    void FlowTest();
    TSharedPtr<LumeCrossing::FPanel> Passage;
    TSharedPtr<FCrossingSession> CrossingStudy;
    bool bCrossingProof=false;
    void OpenCrossing(int32 Example=0);
    void CrossingInput(FKey Button);
    void UpdateCrossing(float Dt);
    void CloseCrossing();
    void CrossingTest();
    TSharedPtr<LumeRenewal::FPanel> Renewal;
    TSharedPtr<FRenewalSession> RenewalStudy;
    bool bRenewalProof=false;
    void OpenRenewal(int32 Example=0);
    void RenewalInput(FKey Button);
    void UpdateRenewal(float Dt);
    void CloseRenewal();
    void RenewalTest();
    TSharedPtr<LumeDistrict::FPanel> District;
    TSharedPtr<FDistrictSession> DistrictStudy;
    bool bDistrictProof=false;
    void OpenDistrict(bool Recorded);
    void DistrictInput(FKey Button);
    void UpdateDistrict(float Dt);
    void CloseDistrict();
    void DistrictTest();
    TSharedPtr<LumeBlueprint::FPanel> Blueprint;
    TSharedPtr<FBlueprintSession> BlueprintStudy;
    TSharedPtr<LumeBlueprint::FLineReplay> BlueprintLine;
    int32 BlueprintEvent=0;
    bool bBlueprintProof=false;
    void OpenBlueprint(int32 SubjectId=0,int32 Through=0);
    void BlueprintInput(FKey Button);
    void UpdateBlueprint(float Dt);
    void CloseBlueprint();
    void ReturnToBodies();
    void BlueprintTest();
    bool bFormsProof=false;
    void FormsTest();
    bool VisitYael();
    bool VisitBram();
    float StudyTextScale() const {return 1.f+.5f*ExplorerZoom;}
    bool bTasteProof=false;
    void TasteTest();
    TSharedPtr<LumeTips::FPanel> Tips;
    TSharedPtr<FTipSession> TipStudy;
    bool bTipProof=false;
    void OpenTips();
    void TipInput(FKey Button);
    void UpdateTips(float Dt);
    void TipTest();
    TSharedPtr<LumeMeals::FPanel> Meals;
    bool bMealProof=false;
    void OpenMeals();
    void MealInput(FKey Button);
    void UpdateMeals(float Dt);
    void MealTest();
    TArray<FSeaSave> Seas;
    int32 SeaIndex=0;
    FString SaveError;
    FKey ReplaceAction;
    int32 LastKeep=-1;
    static constexpr int32 SeaRows=5;
    float Welcome=0.f;
    TArray<FObserverHit> Hits;
    TSharedPtr<struct FLumeSettingsMenu> SettingsMenu;
    ELearnTopic LearnTopic=ELearnTopic::None;
    bool bLearnTry=false;
    bool Learning() const{return LearnTopic!=ELearnTopic::None;}
    TSharedPtr<struct FPlaceView> Places;
    bool Mapping() const{return Places.IsValid();}
    static FKey LearnKey(int32 Index);
    int32 LightSample=INDEX_NONE;
    bool bCompareLight=false;
    bool bJournal=false,bFamily=false,bWorks=false;
    double AgeFilm=-1.;
    bool bCivQA=false;
    int32 WeaveHand=0,WeaveGen=0,VisitGen=0,MovingStem=0;
    bool bSecondGeneration=false;
    void StartWeave(bool bReplay);
    void SampleWeave(double Seconds);
    void EndWeave();
    void FollowCarrier();
    void WeaveCamera(FVector& Aim,double& Distance,double& Heading,double& Altitude,double& Fov,double& Shift);
    void WeaveTest();
    void OpenMemory(int32 Page);
    void VisitReach();
    bool ObserveStories(float Dt);
    int32 StoryTick=-1;
    float StoryDelay=0.f;
    float ExitWindow=0.f,Idle=0.f;
    float LastX=-1.f,LastY=-1.f;
    int32 LiveFocus=0;
    bool bWatch=false;
    void WatchTest();
    TSharedPtr<struct FJustNowSession> JustNow;
    TSharedPtr<struct FObservationSession> Investigation;
    TSharedPtr<struct FObservationBook> SessionNotes;
    TSharedPtr<FRevisitSession> Revisit;
    bool CanRevisit() const;
    bool Directing() const { return Patient.IsValid(); }
    bool CanDirect() const;
    bool ReadMarkedPlace(FRevisitMark& Out) const;
    LumeWatch::EMode WatchMode() const { return PlayerView.State().Mode; }
    bool Orbiting() const { return bOrbiting; }
    TSharedPtr<FFrondPicker> FrondPicker;
    bool FrondSelected() const { return PlayerView.State().Material.Id > 0; }
    const FLumeFrond* SelectedFrond() const;
    FString FrondStatus(const FLumeFrond& Piece) const;
    void LessonTest();
    void LessonInput(FKey Button);
    bool bLessonQA=false;
    bool bReviewPaused=false;
    FString LessonNote;
    void SeekForViewer(double Target,bool Live);
    void Act(FKey Key);
    FKey VirtualButton;
    FKey PickAction(float X,float Y) const;
    // Genesis is the complete film clock. The descent keeps its original
    // picture and sound clock, starting as the last question fades.
    static constexpr double OrbitLead=15.;
    static constexpr double OpeningLength=OrbitLead+24.;
    double Genesis=-1.;
    double TideTime() const{return Genesis-OrbitLead;}
    double Film=-1., Rate=1., FlashTime=0., Hints=0.;
    float Fps=0.f;
    int32 QualityTier=-1,RenderScale=100;
    bool bNative=false;
    bool bShowcase=false,bGallery=false;
    bool bPhoto=false;
    void GalleryFrame();
    FString GalleryDir;
    FString GalleryData;
    void ApplyQuality();
    bool bCalm=false,bFreeze=false,bPanel=false,bHiddenUI=false,bSilent=false,bAutoCamera=false,bHelp=false;
    bool bMixOpen=false;
    int32 MixRow=0,MusicLevel=100,CreatureLevel=100,SeaLevel=100;
    FString NowPlaying() const;
    bool CanChangePiece() const;
    int32 Shot=0;
    FString Flash,WorldLabel;
    FString Discovery,Observation;
    float DiscoveryLeft=0.f,DisplayGain=1.f;
    const FLumeBody* Relative() const;
    FString Subject() const;
    FString RateText() const;
    float IntroCover() const{return FMath::Clamp((PrimeLeft-2)/14.f,0.f,1.f);}

private:
    TSharedPtr<FGuideProof> GuideProof;
    void BeginGuideProof(uint32 Seed);
    void GuideTest();
    void EnsureGuide();
    void GuideInput(FKey Button);
    void GuideAction(FKey Key);
    void UpdateGuide();
    void CloseGuide();
    void ShowGuidePage();
    void CheckGuideQuestion();
    void RevisitGuide(bool Enter);
    void FindGuideSave();
    void LoadGuideSave();
    bool BindGuideSave(const FString& File);
    void RestoreGuideSave(const FSeaSave& Item);
    void BeginGuideCapture();
    void ReceiveGuideCapture(int32 Width, int32 Height, const TArray<FColor>& Colors);
    void CancelGuideCapture();
    void StartGuideEdit();
    void EndGuideEdit();
    UFUNCTION()
    void EndGuide(AActor* Actor, EEndPlayReason::Type Reason);
    FTransform PriorStudyLens;
    float PriorStudyFov=0,PriorStudyAperture=0,PriorStudyBias=0,PriorStudyGain=1;
    bool bPriorStudyPause=false;
    void EnterStudy();
    void LeaveStudy();
    void DrawStudy(const FLumeFrame& Frame,const LumeFlow::FShot& View,int32 Piece,bool Cut);
    void OpenSettings();
    void SettingsInput(FKey Button);
    void UpdateSettings();
    void LoadDisplay();
    bool bDisplayProof=false;
    void DisplayTest();
    bool bPlaceProof=false;
    void PlaceInput(FKey Button);
    void DevelopPlaces();
    void PlaceTest();
    bool bLearnPaused=false,bLearnProof=false;
    void LearnInput(FKey Button);
    void LearnTest();
    TSharedPtr<FLifeSession> Explorer;
    TSharedPtr<struct FExplorerSample> LifeTiming;
    FGuid TrackedRun;
    TSet<int32> TrackedLives;
    int32 ExplorerZoom=0;
    bool bReducedMotion=false,bExplorerClip=false,bExplorerProof=false;
    bool bOpenFamily=false,bRefreshSea=false,bOpenMemory=false,bSocialProof=false;
    void OpenExplorer(int32 SubjectId,bool Population);
    void UpdateExplorer();
    void RestoreExplorer();
    void CloseExplorer(bool Teardown=false);
    void ExplorerTest();
    void SocialTest();
    UPROPERTY(Transient) TObjectPtr<UCameraComponent> Lens;
    UPROPERTY(Transient) TObjectPtr<ALandfallController> Observer;
    int32 WeaveShot=-1,BeforeWeave=0;
    double ReturnTime=0.,BeforeRate=1.;
    bool bBeforePause=false,bBeforeWorks=false,bReplayWeave=false;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Weave;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Crossing;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Shower;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Surf;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Prelude;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Undercurrent;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Orbit;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> OrbitalLight;
    bool bFirstQA=false,bDawnProof=false,bOpeningControls=false,bCoastCamera=false;
    int32 OceanWarm=0,SeenEvents=0;
    bool bClosingMusic=false;
    void BuildOpening();
    void UpdateOpeningView(float Fov);
    void BeginTide(bool bUseWild=false,uint32 Seed=306u);
    void SampleTide(double ScreenTime);
    void EndTide(bool bSkip);
    void OpeningTest();
    void DawnTest();
    void UpdateSeaSound(float Dt);
    void ObserveOcean(float Dt);
    void ShowDiscovery(const FString& Title,const FString& Detail);
    FLumeHabitat Habitat;
    FLumeShoal Shoal;
    FLumeWorks Works;
    int32 Featured=0;
    int32 Hero=0,First=0,Landing=0;
    double Yaw=0.,Pitch=19.,Zoom=8.25;
    FVector OrbitPoint=FVector::ZeroVector;
    FVector PreviousAim=FVector::ZeroVector;
    bool bCut=true;
    LumeWatch::TCamera<FTransform> PlayerView;
    TSharedPtr<FFrondReturn> BeforeFrond;
    LumeWatch::FRun FrondRun() const;
    void PickSubject(float X, float Y);
    void BrowseFronds();
    void ShowFrondPicker(const TSharedPtr<FFrondPicker>& Picker);
    void FrondInput(FKey Button);
    void SelectFrond(LumeWatch::FMaterial Key);
    void FollowFrond();
    void ReturnFromFrond();
    void UpdateFrond();
    bool bFrondProof = false;
    void FrondTest();
    TSharedPtr<FRevisitSite> MarkedPlace;
    void MarkPlace();
    void ObservePlace();
    void OpenRevisit();
    void RevisitInput(FKey Button);
    void RevisitDate(bool Earlier);
    void CloseRevisit(bool Stay);
    bool bRevisitProof = false;
    void RevisitTest();
    TSharedPtr<FPatientSession> Patient;
    bool bDirectorProof = false;
    void ToggleDirector();
    bool InterruptDirector(FKey Button);
    void StopDirector(bool ReturnView = false);
    void UpdateDirector(double Seconds);
    void DirectorTest();
    LumeWatch::TCamera<FTransform>::FSnapshot TravelView;
    TWeakObjectPtr<UGameViewportClient> TravelViewport;
    FDelegateHandle TravelActivation;
    FDelegateHandle TravelBackground;
    TSharedPtr<FLumeFastForwardProof> TravelProof;
    double TravelRate = 1.;
    int64 TravelInterruptedUs = 0;
    int64 TravelStoppedUs = 0;
    bool bTravelPaused = false;
    bool bTravelHidden = false;
    bool bTravelWorldDisabled = false;
    static int64 TravelNowUs();
    void OpenFastTravel();
    void HandleFastTravel(FLumeFastForwardSession::EAction Action);
    void UpdateFastTravel();
    void RestoreTravelViewport();
    void InterruptFastTravel();
    bool TravelLostFocus() const;
    UFUNCTION()
    void EndFastTravel(AActor* Actor, EEndPlayReason::Type Reason);
    void BeginFastForwardProof(uint32 Seed);
    void FastForwardTest();
    LumeWatch::FView CloseView;
    bool bFrameChoice=false;
    bool bOrbiting=false;
    bool bReturnFromCrossing=false;
    bool bWatchViewProof=false;
    void WatchViewTest();
    void OpenJustNow();
    void OpenObservation();
    bool ReturnObservation();
    void ObservationInput(FKey Button);
    void ObservationPicker(FKey Button);
    void BrowseSubjects();
    void ObservationChild(FKey Action);
    bool ObservationSideInput(FKey Button);
    void ResumeObservation();
    void AdvanceObservation(float Seconds);
    void MatchObservationPlace();
    bool bObservationProof = false;
    void ObservationTest();
    void JustNowInput(FKey Button);
    void UpdateJustNow(float DeltaSeconds);
    bool LeaveJustNow();
    LumeWatch::FSubject WatchSubject(int32 Id) const;
    void BeginWatch(bool Opening = false);
    void InspectLife(int32 Id);
    void WatchAction(FKey Key);
    void WatchPreset(bool Shore);
    void MoveWatch(const LumeWatch::FControls& Controls, double Seconds);
    void PlayerCamera(float DeltaSeconds, double Ocean);
    void PlaceCamera(const LumeWatch::FView& View, double Ocean, double PairBlend, bool Player);
    void FinishCamera();
    void FinishWeave();
    void Note(const FString& Value);
    uint32 LaunchShore(bool WildStart,bool Social) const;
    bool VisitCarrier(bool MiddlePair);
    void Visit(uint32 Seed,int32 AtTick,bool bIntro,bool bUseWild=false,bool Social=false,uint32 WorkingRules=0);
    void BeginWild(uint32 Seed,bool Social=false,uint32 WorkingRules=0);
    void HuntStory();
    void Restored();
    bool LibraryInput(FKey Button);
    float AutoElapsed=0.f;
    int32 SavedTick=0;
    void AutoSave();
    bool bWildProof=false;
    void WildTest();
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Score;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Drift;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Foam;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Drizzle;
    UPROPERTY(Transient) TArray<TObjectPtr<UAudioComponent>> Contacts;
    UPROPERTY(Transient) TArray<TObjectPtr<USoundWave>> Gestures;
    UPROPERTY(Transient) TArray<TObjectPtr<USoundWave>> Pieces;
    UPROPERTY(Transient) TObjectPtr<USoundWave> HalCue;
    UPROPERTY(Transient) TObjectPtr<USoundWave> RiseCue;
    LumeScore::FSequence Sequence;
    float SurfGain=0,DeepGain=0,DriftGain=0,FoamGain=0,RainGain=0;
    float ScoreGain=1,DuckLeft=0,ContactWait=0;
    bool bAudio=false,bAudioProof=false;
    TSharedPtr<FLumeAudioProof> AudioProof;
    void AudioTest(float Dt);
    void BuildAudio();
    void ResetAudio(uint32 Seed,int32 Tick);
    void ClearContacts(int32 Tick);
    void Levels();
    void SaveMix() const;
    bool MixInput(FKey Button);
    int32 HeardTick=0;
    void HearContact(float Dt);
    void Replay(bool bFromViewer=false);
    void LeaveFilm(bool bFinish);
    void Inputs(float DeltaSeconds);
    bool bMouseLook = false;
    bool bFlightAllowed = false;
    bool bSaveChord = false;
    double FlightSpeed = LumeWatch::StartFlightSpeed;
    bool bFlightSpeedHint = true;
    void MouseLook(bool Enable);
    bool FlightInput();
    void FlyCamera(double Seconds);
    void Photograph();
    void Camera(float DeltaSeconds);
    void Sound();
    void Choose(int32 Id);
    void Advance(float DeltaSeconds);
    void TestFrame(float DeltaSeconds);
    int32 Capture=0,Draws=0;
    double Mark=0.,NextCapture=-1.;
    bool bBench=false,bProof=false,bWalkthrough=false,bLiveTrial=false;
    int32 Fewest=MAX_int32,Most=0;
    int32 WarmFrames=0,PrimeLeft=0;
    void Prime(int32 Index);
    TArray<double> Timings;
};
