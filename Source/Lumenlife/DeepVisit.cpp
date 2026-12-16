#include "Landfall.h"
#include "Async/Async.h"
#include "FlightProof.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ExplorePipe.h"

using LumeExplore::ECommand;

struct FDeepVisit
{
    LumeExplore::FChannel Channel;
    TFuture<TUniquePtr<LumeExplore::FReply>> Pending;
    int32 Speed = 0;
    double NextRead = 0.;
    double NextStatus = 0.;
    FString Warning;
    double Received = 0.;
    bool Blending = false;
    bool NeedPausedFrame = false;
    bool Leaving = false;
    FDelegateHandle Activation;
    bool Test = false;
    TUniquePtr<FLumeFlightProof> FlightProof;
    bool CheckOpening = false;
    bool CheckLiveStart = false;
    int32 ProofFrames = 0;
    int32 Start = 0;
    int32 LastFocus = 0;
    uint32 FirstHash = 0;

    bool Accept(FLumeClock& Clock, TUniquePtr<LumeExplore::FReply> Reply)
    {
        if (!Reply || !Reply->Observation) return false;
        if (Reply->Observation->NeedsFullLedger(Clock))
        {
            Reply = Channel.Call(ECommand::Observe);
            if (!Reply || !Reply->Observation) return false;
        }
        Speed = Reply->Speed;
        Warning = Reply->Warning;
        if (Speed != 0 && Speed != 1 && Speed != -2) return false;
        const int32 Before = Clock.Frame.Tick;
        if (!Reply->Observation->Apply(Clock, Speed != 0)) return false;
        if (Clock.Frame.Tick != Before)
        {
            Received = FPlatformTime::Seconds();
            Blending = Speed && Clock.Frame.Tick - Before == 1;
        }
        return true;
    }

    void FinishRead()
    {
        // A picture requested before a control change can carry the old pace.
        if (Pending.IsValid())
        {
            Pending.Wait();
            Pending = {};
        }
    }

    bool Pace(int32 Requested)
    {
        FinishRead();
        auto Reply = Channel.Call(ECommand::Pace, Requested);
        if (!Reply) return false;
        if (Reply->Error[0])
        {
            // A world at a safe stopping point can still be inspected.
            // Confirm that it is paused before accepting a refused start.
            if (!Requested) return false;
            const auto Status = Channel.Call(ECommand::ViewStatus);
            if (!Status || Status->Error[0] || Status->Speed != 0) return false;
            Speed = 0;
            Warning = UTF8_TO_TCHAR(Reply->Error);
            NeedPausedFrame = true;
            return true;
        }
        if (Reply->Speed != Requested) return false;
        Speed = Reply->Speed;
        NextRead = 0.;
        NeedPausedFrame = Speed == 0;
        return true;
    }

    bool Refresh(FLumeClock& Clock)
    {
        return Accept(Clock, Channel.Call(ECommand::Observe, Clock.Ledger.Num()));
    }

    bool Poll(FLumeClock& Clock)
    {
        if (Pending.IsReady() && !Accept(Clock, Pending.Consume())) return false;
        const double Now = FPlatformTime::Seconds();
        if (Speed && !Pending.IsValid() && Now >= NextRead)
        {
            // At most one outstanding observation. The worker owns its copy
            // of the channel and never touches the stage or native queries.
            Pending = Async(EAsyncExecution::ThreadPool, [Pipe = Channel, From = Clock.Ledger.Num()]()
            {
                return Pipe.Call(ECommand::Observe, From);
            });
            NextRead = Now + (Speed == -2 ? 1. / 12. : 1. / 32.);
        }
        if (Blending)
        {
            const double TicksPerSecond = Speed == -2 ? 4. : 16.;
            const float Previous = FMath::Clamp(float(1. - (Now - Received) * TicksPerSecond), 0.f, 1.f);
            FEngineObservation::Blend(Clock, Previous);
            Blending = Previous > 0.f;
        }
        return true;
    }

    bool Check(FLumeClock& Clock)
    {
        constexpr int32 Steps = 159;
        const int32 PausedFrames = FlightProof ? 49 : 20;
        constexpr int32 ChangedFrames = 8;
        ++ProofFrames;
        if (ProofFrames == PausedFrames)
        {
            if (Speed || Clock.Frame.Tick != Start || Clock.Present() != Start ||
                Clock.StateHash() != FirstHash)
                return false;
            auto Reply = Channel.Call(ECommand::Step, Steps);
            if (!Reply || Reply->Error[0] || Reply->Speed || !Refresh(Clock)) return false;
        }
        if (ProofFrames < PausedFrames + ChangedFrames) return true;
        const uint32 Hash = Clock.StateHash();
        if (Speed || Clock.Frame.Tick - Start != Steps || Clock.Present() != Clock.Frame.Tick ||
            Clock.Record().tick != Clock.Frame.Tick || FirstHash == Hash)
            return false;
        UE_LOG(LogTemp, Display, TEXT("LUMEN_ENGINE_CHECK seed=%u start=%d tick=%d before=%u state=%u focus=%d alive=%d lives=%d deaths=%d"),
            Clock.Frame.Seed, Start, Clock.Frame.Tick, FirstHash, Hash, Clock.Frame.Focus,
            Clock.Frame.Bodies.Num(), Clock.Ledger.Num(), Clock.Record().deaths);
        Leaving = true;
        return true;
    }
};

bool ALumeStage::EnterDesk(const FString& PipeName)
{
    const TCHAR* Args = FCommandLine::Get();
    FString Session;
    FGuid Id;
    if (PipeName.IsEmpty() || PipeName.Len() > 240 || PipeName.Contains(TEXT("\\")) ||
        PipeName.Contains(TEXT("/")) || !FParse::Value(Args, TEXT("LumeSession="), Session) ||
        Session.Len() != 32 || !FGuid::ParseExact(Session, EGuidFormats::Digits, Id))
        return false;

    auto VisitState = MakeShared<FDeepVisit>();
    auto& Pipe = VisitState->Channel;
    Pipe.Path = std::wstring(L"\\\\.\\pipe\\") + *PipeName;
    Pipe.ContextSize = ll_size();
    for (int32 Index = 0; Index < 32; ++Index) Pipe.Session.Session[Index] = char(Session[Index]);
    if (!VisitState->Refresh(Simulation) || VisitState->Speed) return false;

    DeskVisit = MoveTemp(VisitState);
    DeskVisit->Activation = FSlateApplication::Get().OnApplicationActivationStateChanged().AddUObject(
        this, &ALumeStage::ExploreActivationChanged);
    auto& Frame = Simulation.Frame;
    int32 Focus = 0;
    FParse::Value(Args, TEXT("LumeFocus="), Focus);
    Frame.Focus = Frame.Get(Focus) ? Focus : Frame.Bodies.IsEmpty() ? 0 : Frame.Bodies[0].Id;
    Restored();
    WorldLabel = FString::Printf(TEXT("World %u"), Frame.Seed);
    FString Name;
    if (FParse::Value(Args, TEXT("LumeWorld="), Name) && !Name.IsEmpty() && Name.Len() <= 64)
        WorldLabel = Name;
    if (Focus && Frame.Focus == Focus) WatchAction(EKeys::Five);
    DeskVisit->Test = FParse::Param(Args, TEXT("LumeEngineCheck")) &&
        FParse::Param(Args, TEXT("RenderOffscreen"));
    if (DeskVisit->Test && Focus && Frame.Focus != Focus) return false;
    if (DeskVisit->Test && FParse::Param(Args, TEXT("LumeFlightCheck")))
        DeskVisit->FlightProof = MakeUnique<FLumeFlightProof>();
    DeskVisit->CheckOpening = FParse::Param(Args, TEXT("LumeOpeningCheck")) &&
        FParse::Param(Args, TEXT("LumeIntro")) && FParse::Param(Args, TEXT("RenderOffscreen"));
    DeskVisit->CheckLiveStart = FParse::Param(Args, TEXT("LumeLiveStartCheck")) &&
        FParse::Param(Args, TEXT("RenderOffscreen"));
    DeskVisit->Start = Frame.Tick;
    if (DeskVisit->Test) DeskVisit->FirstHash = Simulation.StateHash();
    UE_LOG(LogTemp, Display, TEXT("LUMEN_ENGINE_READY seed=%u tick=%d focus=%d alive=%d"),
        Frame.Seed, Frame.Tick, Frame.Focus, Frame.Bodies.Num());
    if (!DeskVisit->Test && FParse::Param(Args, TEXT("LumeIntro")))
    {
        FlashTime = 0.;
        bFreeze = false;
        BeginTide(true, Frame.Seed);
    }
    else
    {
        // The desktop holds a saved frame during loading. UpdateDesk asks
        // the same engine for 1× on the first live update after Ready.
        // The exact-step diagnostic needs its starting frame frozen.
        bFreeze = Frame.Bodies.IsEmpty() || DeskVisit->Test;
        Rate = 1.;
        Sound();
        Note(Frame.Bodies.IsEmpty() ? TEXT("Life has ended in this world    /    F11   Simulate")
            : TEXT("WASD   Fly    /    Hold right mouse to look    /    Space   Play or pause"));
    }
    const auto Ready = DeskVisit->Channel.Call(ECommand::Ready);
    return Ready && !Ready->Error[0];
}

void ALumeStage::ReturnToDesk(bool Failed)
{
    if (!DeskVisit) return;
    MouseLook(false);
    auto& View = *DeskVisit;
    View.Leaving = true;
    View.FinishRead();
    if (!Failed && View.Speed) Failed = !View.Pace(0);
    if (!Failed)
    {
        const auto Selection = View.Channel.Call(ECommand::Focus, FMath::Max(0, Simulation.Frame.Focus));
        Failed = !Selection || Selection->Error[0];
    }
    SetActorTickEnabled(false);
    if (Failed)
    {
        UE_LOG(LogTemp, Error, TEXT("LUMEN_ENGINE_FAILED tick=%d"), Simulation.Frame.Tick);
        FPlatformMisc::RequestExitWithStatus(false, 14);
    }
    else FPlatformMisc::RequestExit(false);
}

void ALumeStage::DisconnectDesk()
{
    if (!DeskVisit) return;
    if (FSlateApplication::IsInitialized())
        FSlateApplication::Get().OnApplicationActivationStateChanged().Remove(DeskVisit->Activation);
    // Closing the OS window bypasses F11. Never send a second command on
    // an uncertain result, or replace the failure exit code in EndPlay.
    if (!DeskVisit->Leaving)
    {
        DeskVisit->FinishRead();
        if (!DeskVisit->Speed || DeskVisit->Pace(0))
            DeskVisit->Channel.Call(ECommand::Focus, FMath::Max(0, Simulation.Frame.Focus));
    }
    DeskVisit.Reset();
}

void ALumeStage::SaveAtDesk()
{
    DeskVisit->FinishRead();
    const auto Reply = DeskVisit->Channel.Call(ECommand::Save);
    if (!Reply)
    {
        ReturnToDesk(true);
        return;
    }
    if (Reply->Error[0]) Note(FString(TEXT("Save failed    /    ")) + UTF8_TO_TCHAR(Reply->Error));
    else Note(TEXT("World saved"));
}

bool ALumeStage::UpdateDesk()
{
    auto& View = *DeskVisit;
    if (View.Leaving) return false;
    const int32 Focus = FMath::Max(0, Simulation.Frame.Focus);
    if (Focus != View.LastFocus)
    {
        const auto Selection = View.Channel.Call(ECommand::Focus, Focus);
        if (!Selection || Selection->Error[0])
        {
            ReturnToDesk(true);
            return false;
        }
        View.LastFocus = Focus;
    }
    const int32 Before = Simulation.Frame.Tick;
    if (View.Test)
    {
        if (View.FlightProof && !View.FlightProof->Check(View.ProofFrames, *this, *Observer, *Lens))
        {
            FFileHelper::SaveStringToFile(FString::Printf(TEXT("Flight failed at frame %d"), View.ProofFrames),
                *FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("FlightFailure.txt")));
            ReturnToDesk(true);
            return false;
        }
        const bool Passed = View.Check(Simulation);
        if (!Passed || View.Leaving)
        {
            ReturnToDesk(!Passed);
            return false;
        }
    }
    else
    {
        if (Simulation.Frame.Bodies.IsEmpty() && !bFreeze)
        {
            bFreeze = true;
            Note(TEXT("Life has ended in this world    /    F11   Simulate"));
        }
        // Modal readers retain exactly the picture they opened on. Pause the
        // engine too, then collect its acknowledged endpoint on dismissal.
        const bool Reading = Exploring() || JustNow || Investigation || FrondPicker || Revisit ||
            Learning() || SettingsMenu;
        const int32 Wanted = Reading || bFreeze ? 0 : Rate < 1. ? -2 : 1;
        if (Wanted != View.Speed && !View.Pace(Wanted))
        {
            ReturnToDesk(true);
            return false;
        }
        // A paused view has no stream of frames. Check its session without
        // repeatedly copying the world, including while the player reads.
        if (!Wanted && FPlatformTime::Seconds() >= View.NextStatus)
        {
            const auto Status = View.Channel.Call(ECommand::ViewStatus);
            if (!Status || Status->Error[0] || Status->Speed)
            {
                ReturnToDesk(true);
                return false;
            }
            View.Warning = Status->Warning;
            if (Status->Tick != Simulation.Frame.Tick) View.NeedPausedFrame = true;
            View.NextStatus = FPlatformTime::Seconds() + 2.;
        }
        if (Reading) return true;
        if (Wanted)
        {
            if (!View.Poll(Simulation))
            {
                ReturnToDesk(true);
                return false;
            }
            if (!View.Speed)
            {
                bFreeze = true;
                Sound();
                Note(TEXT("The engine has paused this world    /    F11   Simulate"));
            }
        }
        else if (View.NeedPausedFrame)
        {
            if (!View.Refresh(Simulation) || View.Speed)
            {
                ReturnToDesk(true);
                return false;
            }
            FEngineObservation::Blend(Simulation, 0.f);
            View.Blending = false;
            View.NeedPausedFrame = false;
        }
    }
    EngineWarning = View.Warning;
    if (View.CheckLiveStart)
    {
        const bool Running = !bFreeze && View.Speed == 1;
        if (!Running || Simulation.Frame.Tick - View.Start >= 4)
        {
            ReturnToDesk(!Running || bMouseLook || !Observer->bShowMouseCursor);
            return false;
        }
    }
    if (Before != Simulation.Frame.Tick)
    {
        Landing = Simulation.Frame.FirstLanding;
        Hero = Simulation.Frame.Pioneer;
        if (Genesis < 0.) CheckLiveFocus(Simulation.Frame.Focus);
    }
    // Exercise the actual camera sequence and live updates, then allow the
    // choice to be displayed for several frames before returning.
    if (View.CheckOpening && bTideChoice && ++View.ProofFrames == 15)
    {
        const bool Advanced = View.Speed == 1 && Simulation.Frame.Tick > View.Start &&
            Simulation.Frame.Tick == Simulation.Present();
        ReturnToDesk(!Advanced);
        return false;
    }
    return true;
}
