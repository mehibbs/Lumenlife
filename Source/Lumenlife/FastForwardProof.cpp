#include "Landfall.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// One isolated launch per ordinary sea and requested speed. The driver
// issues player actions against the previous HUD. Only the stage advances
// time. Keep screenshot readback outside the measured hour.
struct FLumeFastForwardProof
{
    enum class EStep
    {
        Open, Choose, StartHour, Hour, Inspect, Reopen, Continuous, CaptureRun,
        Stop, CheckStop, ReopenForLoss, StartForLoss, LoseFocus, CheckLoss, Done
    };
    EStep Step = EStep::Open;
    FString Folder;
    FString Samples = TEXT("point,tick,world,tide,history,lives,alive,births,deaths,era,site\n");
    LumeWatch::TCamera<FTransform>::FSnapshot View;
    int32 Speed = 0;
    int32 StopTick = 0;
    int32 LossTick = 0;
    int64 StartUs = 0;
    int64 EndUs = 0;
    int64 StopUs = 0;
    int64 StopAckUs = 0;
    int64 ReturnUs = 0;
    int64 LossUs = 0;
    int64 LossAckUs = 0;
    int64 LossReturnUs = 0;
    int32 RunningFrames = 0;
    double Actual = 0.;

    void Record(const TCHAR* Point, const FLumeClock& Clock)
    {
        const LLHistory& History = Clock.Record();
        const auto* Bytes = reinterpret_cast<const uint8*>(&History);
        uint32 Hash = 2166136261u;
        for (SIZE_T Index = 0; Index < sizeof(History); ++Index)
            Hash = (Hash ^ Bytes[Index]) * 16777619u;
        Samples += FString::Printf(TEXT("%s,%d,%u,%u,%u,%d,%d,%d,%d,%d,%d\n"),
            Point, Clock.Present(), Clock.StateHash(), Clock.TideHash(), Hash, Clock.Ledger.Num(),
            History.count, History.births, History.deaths, History.epoch, Clock.Site.Tick);
    }

    void Screenshot(const TCHAR* Name) const
    {
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(Folder, Name), false, false);
    }
};

void ALumeStage::BeginFastForwardProof(uint32 Seed)
{
    const TCHAR* Args = FCommandLine::Get();
    FString Profile;
    int32 Speed = 0;
    const FString Saved = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir());
    const FString Folder = FPaths::Combine(Saved, TEXT("FastForwardProof"));
    if (!FParse::Param(Args, TEXT("LumeProof")) || !FParse::Param(Args, TEXT("RenderOffscreen"))
        || !FParse::Value(Args, TEXT("UserDir="), Profile) || Profile.IsEmpty()
        || !FPaths::IsUnderDirectory(Saved, FPaths::ConvertRelativePathToFull(Profile))
        || !FParse::Value(Args, TEXT("LumeFastSpeed="), Speed) || (Speed != 100 && Speed != 300)
        || (Seed != 91932u && Seed != 91638u) || bBench || bGallery || bWalkthrough
        || IFileManager::Get().DirectoryExists(*Folder) || !IFileManager::Get().MakeDirectory(*Folder, true))
    {
        UE_LOG(LogTemp, Error, TEXT("LUMEN_FAST_FAILED expected isolated offscreen proof, known sea and speed"));
        SetActorTickEnabled(false);
        FPlatformMisc::RequestExitWithStatus(false, 9);
        return;
    }
    TravelProof = MakeShared<FLumeFastForwardProof>();
    TravelProof->Speed = Speed;
    TravelProof->Folder = Folder;
    BeginWild(Seed);
    bFreeze = true;
    Sound();
}

void ALumeStage::FastForwardTest()
{
    using EStep = FLumeFastForwardProof::EStep;
    using EPage = FLumeFastForwardSession::EPage;
    using EReason = FLumeFastForwardSession::EReason;
    if (Draws < 45 || FScreenshotRequest::IsScreenshotRequested())
        return;
    auto& Proof = *TravelProof;
    const auto& Report = FastTravel.Report();
    const auto& Frame = Simulation.Frame;
    const auto Fail = [&](const TCHAR* Why)
    {
        UE_LOG(LogTemp, Error, TEXT("LUMEN_FAST_FAILED step=%d %s"), int32(Proof.Step), Why);
        FFileHelper::SaveStringToFile(Why, *FPaths::Combine(Proof.Folder, TEXT("Failure.txt")));
        RestoreTravelViewport();
        FastTravel.Reset();
        SetActorTickEnabled(false);
        FPlatformMisc::RequestExitWithStatus(false, 9);
    };
    const auto* Viewport = GetWorld()->GetGameViewport();
    if (!Viewport)
        return Fail(TEXT("missing game viewport"));
    const auto HitKey = [&](FKey Key)
    {
        for (const FObserverHit& Hit : Hits)
        {
            if (Hit.Key == Key)
            {
                const auto Centre = Hit.Area.GetCenter();
                return PickAction(float(Centre.X), float(Centre.Y));
            }
        }
        return EKeys::Invalid;
    };
    const auto Click = [&](FKey Key)
    {
        if (HitKey(Key) != Key)
            return false;
        Act(Key);
        return true;
    };
    const auto Returned = [&](int32 Tick)
    {
        const auto& Held = Proof.View.Lens;
        const auto& Post = Lens->PostProcessSettings;
        return Report.Page == EPage::Summary && bFreeze && Rate == 1. && Frame.Tick == Tick
            && Simulation.Present() == Tick && Simulation.Cursor() == Tick && Simulation.Record().tick == Tick
            && Simulation.Ledger.Complete() && Simulation.Ledger.Num() == Simulation.Record().serial
            && !Viewport->bDisableWorldRendering && !TravelViewport.IsValid()
            && Held.World.Equals(Lens->GetComponentTransform(), 1.e-6) && Held.Fov == Lens->FieldOfView
            && Held.Aperture == Post.DepthOfFieldFstop && Held.FocalDistance == Post.DepthOfFieldFocalDistance
            && Held.ExposureBias == Post.AutoExposureBias && HitKey(EKeys::Enter) == EKeys::Enter;
    };
    const FKey SpeedKey = Proof.Speed == 100 ? EKeys::Left : EKeys::Right;
    switch (Proof.Step)
    {
    case EStep::Open:
        Proof.View = PlayerView.Capture();
        if (Frame.Rules != LL_RULE_WILD || Frame.Tick || !Proof.View.HasLens || !Click(EKeys::Eight))
            return Fail(TEXT("live launch or missing fast-forward button"));
        Proof.Record(TEXT("start"), Simulation);
        Proof.Step = EStep::Choose;
        break;
    case EStep::Choose:
        if (Report.Page != EPage::Setup || !Click(SpeedKey) || !Click(EKeys::H)
            || Report.Span() != 57600 || Report.Speed != Proof.Speed)
            return Fail(TEXT("speed or hour choice"));
        Proof.Screenshot(TEXT("Setup.png"));
        Proof.Step = EStep::StartHour;
        break;
    case EStep::StartHour:
        if (!Click(EKeys::Enter) || !FastTravel.Running() || Simulation.Present())
            return Fail(TEXT("Start did not enter live scheduling"));
        Proof.StartUs = FastTravel.StartedAtUs();
        Proof.Step = EStep::Hour;
        break;
    case EStep::Hour:
        if (FastTravel.Running())
        {
            if (HitKey(EKeys::SpaceBar) != EKeys::SpaceBar || !Viewport->bDisableWorldRendering
                || TravelNowUs() - Proof.StartUs > 180000000)
                return Fail(TEXT("missing Stop, active scene or timeout"));
            ++Proof.RunningFrames;
            return;
        }
        if (!Returned(57600) || Report.Reason != EReason::Finished || !Proof.RunningFrames
            || Report.Current.Alive != Simulation.Record().count || Report.Current.Tick != 57600)
            return Fail(TEXT("hour endpoint, view or ledger"));
        Proof.EndUs = FastTravel.ThroughUs();
        Proof.Actual = Report.ActualSpeed();
        Proof.Record(TEXT("hour"), Simulation);
        Proof.Screenshot(TEXT("Summary.png"));
        Proof.Step = EStep::Inspect;
        break;
    case EStep::Inspect:
        if (!Click(EKeys::Enter) || FastTravel.Active())
            return Fail(TEXT("inspect"));
        Proof.Screenshot(TEXT("Returned.png"));
        Proof.Step = EStep::Reopen;
        break;
    case EStep::Reopen:
        if (!bFreeze || Simulation.Present() != 57600)
            return Fail(TEXT("queued advance after completion"));
        Act(EKeys::Eight);
        Proof.Step = EStep::Continuous;
        break;
    case EStep::Continuous:
    case EStep::StartForLoss:
        if (!Click(SpeedKey) || !Click(EKeys::C) || !Click(EKeys::Enter) || !FastTravel.Running())
            return Fail(TEXT("continuous start"));
        Proof.Step = Proof.Step == EStep::Continuous ? EStep::CaptureRun : EStep::LoseFocus;
        break;
    case EStep::CaptureRun:
        if (!FastTravel.Running() || HitKey(EKeys::SpaceBar) != EKeys::SpaceBar)
            return Fail(TEXT("live overview"));
        if (Report.ElapsedTicks() < 480)
            return;
        Proof.Screenshot(TEXT("Running.png"));
        Proof.Step = EStep::Stop;
        break;
    case EStep::Stop:
        Proof.StopTick = Simulation.Present();
        Proof.StopUs = TravelNowUs();
        if (!Click(EKeys::SpaceBar) || FastTravel.Running() || Simulation.Present() != Proof.StopTick)
            return Fail(TEXT("Stop advanced the clock"));
        Proof.StopAckUs = TravelStoppedUs - Proof.StopUs;
        Proof.Step = EStep::CheckStop;
        break;
    case EStep::CheckStop:
        Proof.ReturnUs = TravelNowUs() - Proof.StopUs;
        if (!Returned(Proof.StopTick) || Report.Reason != EReason::Interrupted || !Click(EKeys::Enter))
            return Fail(TEXT("paused return from Stop"));
        Proof.Record(TEXT("stop"), Simulation);
        Proof.Step = EStep::ReopenForLoss;
        break;
    case EStep::ReopenForLoss:
        if (!bFreeze || Simulation.Present() != Proof.StopTick || !Click(EKeys::Eight))
            return Fail(TEXT("queued advance after Stop"));
        Proof.Step = EStep::StartForLoss;
        break;
    case EStep::LoseFocus:
        if (!FastTravel.Running())
            return Fail(TEXT("unexpected interruption"));
        if (Report.ElapsedTicks() < 160)
            return;
        Proof.LossTick = Simulation.Present();
        Proof.LossUs = TravelNowUs();
        InterruptFastTravel();
        Proof.Step = EStep::CheckLoss;
        break;
    case EStep::CheckLoss:
        Proof.LossAckUs = TravelStoppedUs - Proof.LossUs;
        Proof.LossReturnUs = TravelNowUs() - Proof.LossUs;
        if (!Returned(Proof.LossTick) || Report.Reason != EReason::Interrupted || !Click(EKeys::Enter))
            return Fail(TEXT("focus interruption advanced the clock"));
        Proof.Record(TEXT("interrupt"), Simulation);
        Proof.Step = EStep::Done;
        break;
    case EStep::Done:
    {
        if (FastTravel.Active() || !bFreeze || Simulation.Present() != Proof.LossTick)
            return Fail(TEXT("queued advance after interruption"));
        const FString Result = FString::Printf(
            TEXT("LUMEN_FAST_DONE seed=%u speed=%d startUs=%lld endUs=%lld actual=%.6f frames=%d stopUs=%lld returnUs=%lld lossUs=%lld lossReturnUs=%lld"),
            Frame.Seed, Proof.Speed, Proof.StartUs, Proof.EndUs, Proof.Actual, Proof.RunningFrames,
            Proof.StopAckUs, Proof.ReturnUs, Proof.LossAckUs, Proof.LossReturnUs);
        if (!FFileHelper::SaveStringToFile(Proof.Samples, *FPaths::Combine(Proof.Folder, TEXT("Clock.csv")))
            || !FFileHelper::SaveStringToFile(Result, *FPaths::Combine(Proof.Folder, TEXT("Verified.txt"))))
            return Fail(TEXT("writing results"));
        UE_LOG(LogTemp, Display, TEXT("%s"), *Result);
        SetActorTickEnabled(false);
        FPlatformMisc::RequestExit(false);
        break;
    }
    }
}
