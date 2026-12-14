#pragma once

#include "FastForward.h"
#include "InputCoreTypes.h"
#include "LumeClock.h"

// Owned by the stage. Only the running page advances the live clock. The
// caller holds normal playback, camera movement and other input until exit.
class FLumeFastForwardSession
{
public:
    static constexpr int32 Capacity = 48;
    enum class EAction { None, Started, Saved, Stopped, Cancelled, Closed, Family, Replaced };
    enum class EPage { Closed, Refusal, Setup, Running, Summary };
    enum class EReason { None, Past, Unavailable, Limit, Finished, Interrupted, AutoSaveFailed };
    enum class ESave { Offered, Failed, Saved };
    enum class EDuration { TenMinutes, Hour, SixHours, Continuous };

    struct FCounts
    {
        int32 Tick = 0;
        int32 Era = 0;
        int32 Alive = 0;
        int32 Births = 0;
        int32 Deaths = 0;
        int32 InLine = 0;
        int32 DeathTick = 0;
        int32 RewindTicks = 0;
    };

    struct FReport
    {
        EPage Page = EPage::Closed;
        EReason Reason = EReason::None;
        ESave Save = ESave::Offered;
        EDuration Duration = EDuration::TenMinutes;
        int32 Speed = 100;
        uint32 Seed = 0;
        FCounts Before;
        FCounts Current;
        double ActiveSeconds = 0.;

        int32 ElapsedTicks() const { return Current.Tick - Before.Tick; }
        int32 Remaining() const { return FLumeClock::MaxReplayTicks - Before.Tick; }
        int32 Span() const
        {
            constexpr int32 Minute = 60 * FLumeFastForward::TicksPerSecond;
            switch (Duration)
            {
                case EDuration::TenMinutes: return 10 * Minute;
                case EDuration::Hour: return 60 * Minute;
                case EDuration::SixHours: return 360 * Minute;
                default: return Remaining();
            }
        }
        bool Fits() const { return Span() > 0 && Span() <= Remaining(); }
        double ActualSpeed() const
        {
            return ActiveSeconds > 0. ? ElapsedTicks() / (FLumeFastForward::TicksPerSecond * ActiveSeconds) : 0.;
        }
    };

    bool Active() const { return View.Page != EPage::Closed; }
    bool Running() const { return View.Page == EPage::Running; }
    int32 SelectedId() const { return Selected.Id; }
    int64 StartedAtUs() const { return StartedUs; }
    int64 ThroughUs() const { return AccountedUs; }
    const FReport& Report() const { return View; }
    int32 SampleCount() const { return Count; }
    int32 Sample(int32 Index) const { return Population[(First + Index) % Capacity]; }

    void Reset() { *this = FLumeFastForwardSession{}; }

    void Open(const FLumeClock& Clock, int32 SubjectId)
    {
        if (Active())
            return;
        Reset();
        if (Clock.InPast())
            return Refuse(EReason::Past);
        if (Clock.Review || !Clock.Ledger.Complete())
            return Refuse(EReason::Unavailable);
        if (Clock.Present() >= FLumeClock::MaxReplayTicks)
            return Refuse(EReason::Limit);
        if (!Clock.CanResume())
            return Refuse(EReason::Unavailable);

        Run = Clock.Ledger.RunId();
        View.Seed = Clock.Frame.Seed;
        Clock.Ledger.ReadOne(SubjectId, Clock.Present(), Selected);
        if (!ReadCounts(Clock))
            return Refuse(EReason::Unavailable);
        View.Before = View.Current;
        View.Page = EPage::Setup;
    }

    // Pressed is the same predicate for the keyboard and a resolved HUD
    // hit. The stage consumes the entire input frame, including EAction::None.
    template<class TPressed>
    EAction Input(FLumeClock& Clock, TPressed Pressed, int64 NowUs)
    {
        if (!Active())
            return EAction::None;
        const bool Back = Pressed(EKeys::Escape) || Pressed(EKeys::Eight) || Pressed(EKeys::Home);
        const bool Confirm = Pressed(EKeys::Enter);
        if (View.Page == EPage::Refusal)
            return Back || Confirm ? Close(EAction::Cancelled) : EAction::None;
        if (!SameSource(Clock))
            return Replaced();
        if (Running())
            return Back || Confirm || Pressed(EKeys::SpaceBar) ? Interrupt(Clock, NowUs) : EAction::None;
        if (View.Page == EPage::Summary)
        {
            if (Back || Confirm || Pressed(EKeys::SpaceBar))
                return Close(EAction::Closed);
            if (SelectedId() && Pressed(EKeys::F5))
                return Close(EAction::Family);
            return EAction::None;
        }
        if (Back)
            return Close(EAction::Cancelled);
        if (Pressed(EKeys::S))
            return Save(Clock);
        if (Pressed(EKeys::Left))
            View.Speed = 100;
        else if (Pressed(EKeys::Right))
            View.Speed = 300;
        else if (Pressed(EKeys::T))
            View.Duration = EDuration::TenMinutes;
        else if (Pressed(EKeys::H))
            View.Duration = EDuration::Hour;
        else if (Pressed(EKeys::D))
            View.Duration = EDuration::SixHours;
        else if (Pressed(EKeys::C))
            View.Duration = EDuration::Continuous;
        else if (Pressed(EKeys::Up) || Pressed(EKeys::Down))
        {
            constexpr int Choices = int(EDuration::Continuous) + 1;
            const int Direction = Pressed(EKeys::Up) ? -1 : 1;
            View.Duration = EDuration((int(View.Duration) + Choices + Direction) % Choices);
        }
        else if (Confirm && View.Fits())
            return Start(Clock, NowUs);
        return EAction::None;
    }

    EAction Interrupt(FLumeClock& Clock, int64 NowUs)
    {
        if (View.Page == EPage::Summary)
            return Close(EAction::Closed);
        if (!Running())
            return Active() ? Close(EAction::Cancelled) : EAction::None;
        if (!SameSource(Clock))
            return Replaced();
        return Finish(Clock, NowUs, EReason::Interrupted);
    }

    // Use absolute wall time for the achieved rate and the normal autosave
    // interval. Only the scheduler caps demand. Poll again after synchronous
    // saves and yield that frame, so no tick can run ahead of pending input.
    template<class TNow, class TStop, class TSave>
    EAction Update(FLumeClock& Clock, TNow NowUs, TStop StopRequested, float& AutoElapsed, TSave SaveDue)
    {
        if (!Running())
            return EAction::None;
        if (!SameSource(Clock))
            return Replaced();

        const int64 FrameUs = NowUs();
        if (StopRequested() || FrameUs < AccountedUs)
            return Interrupt(Clock, FrameUs);
        Advance.BeginFrame(FrameUs);
        bool Stop = false;
        while (Advance.AdvanceSlice(Clock))
        {
            if (StopRequested())
            {
                Stop = true;
                break;
            }
        }
        if (!ReadCounts(Clock) || Advance.State() == FLumeFastForward::EState::Invalid)
        {
            View.Current.Tick = Clock.Present();
            Selected = {};
            return Finish(Clock, NowUs(), EReason::Unavailable);
        }

        int64 ThroughUs = NowUs();
        Account(Clock, ThroughUs, AutoElapsed);
        if (!Stop && Clock.Frame.bWild && AutoElapsed >= 120.f)
        {
            // Export checks Frame, Sample, native tick and Record together.
            Clock.Render();
            AutoElapsed = 0.f;
            const bool Saved = SaveDue();
            ThroughUs = NowUs();
            if (!SameSource(Clock))
                return Replaced();
            Account(Clock, ThroughUs, AutoElapsed);
            if (!Saved)
                return Finish(Clock, ThroughUs, EReason::AutoSaveFailed);
            Stop = StopRequested();
        }

        using EState = FLumeFastForward::EState;
        if (Advance.State() == EState::LimitReached)
            return Finish(Clock, ThroughUs, EReason::Limit);
        if (Advance.State() == EState::Complete)
            return Finish(Clock, ThroughUs, EReason::Finished);
        if (Stop || Advance.State() != EState::Running)
            return Finish(Clock, ThroughUs, EReason::Interrupted);
        if (ThroughUs - LastSampleUs >= SamplePeriodUs)
            AddSample(ThroughUs);
        return EAction::None;
    }

private:
    static constexpr int64 SamplePeriodUs = 100000;
    static constexpr double SecondsPerUs = 0.000001;
    FLumeFastForward Advance;
    FReport View;
    FGuid Run{};
    FLifeRow Selected;
    int64 StartedUs = 0;
    int64 AccountedUs = 0;
    int64 LastSampleUs = 0;
    int32 Population[Capacity]{};
    int32 First = 0;
    int32 Count = 0;

    void Refuse(EReason Reason)
    {
        View.Page = EPage::Refusal;
        View.Reason = Reason;
    }

    EAction Close(EAction Result)
    {
        View.Page = EPage::Closed;
        return Result;
    }

    EAction Replaced()
    {
        Reset();
        return EAction::Replaced;
    }

    bool SameSource(const FLumeClock& Clock) const
    {
        return Run == Clock.Ledger.RunId() && !Clock.InPast() && !Clock.Review
            && Clock.Present() == View.Current.Tick;
    }

    EAction Save(FLumeClock& Clock)
    {
        Clock.Render();
        if (!Clock.CanResume() || Clock.Export().IsEmpty())
        {
            View.Save = ESave::Failed;
            return EAction::None;
        }
        View.Save = ESave::Saved;
        return EAction::Saved;
    }

    EAction Start(FLumeClock& Clock, int64 NowUs)
    {
        const int32 Duration = View.Duration == EDuration::Continuous ? FLumeFastForward::Continuous : View.Span();
        if (Advance.Start(Clock, View.Speed, Duration, NowUs) != FLumeFastForward::EState::Running)
        {
            Refuse(EReason::Unavailable);
            return EAction::None;
        }
        // If stopped before the first slice, inspect a completed tick too.
        Clock.Seek(View.Before.Tick);
        View.Page = EPage::Running;
        StartedUs = NowUs;
        AccountedUs = NowUs;
        AddSample(NowUs);
        return EAction::Started;
    }

    // The live record updates every tick even when Frame is intentionally
    // parked. New founders increment serial but do not count as births.
    bool ReadCounts(const FLumeClock& Clock)
    {
        const LLHistory& Record = Clock.Record();
        if (!Clock.Ledger.Complete() || Clock.Ledger.Num() != Record.serial
            || Record.tick != Clock.Present() || Record.count != Record.serial - Record.deaths
            || Record.count < 0 || Record.count > LL_LIVES_SLOTS)
            return false;
        FCounts Next{Record.tick, Record.epoch, Record.count, Record.births, Record.deaths};
        Next.RewindTicks = Record.tick - Clock.Oldest();
        if (SelectedId())
        {
            FLifeRow Row;
            if (!Clock.Ledger.ReadOne(SelectedId(), Record.tick, Row) || Row.Root != Selected.Root
                || Row.Era != Selected.Era || Row.Birth != Selected.Birth)
                return false;
            Next.DeathTick = Row.Death;
            for (int32 Index = 0; Index < Record.count; ++Index)
                if (Record.people[Index].root == Row.Root)
                    ++Next.InLine;
        }
        View.Current = Next;
        return true;
    }

    void AddSample(int64 NowUs)
    {
        if (Count == Capacity)
        {
            First = (First + 1) % Capacity;
            --Count;
        }
        Population[(First + Count) % Capacity] = View.Current.Alive;
        ++Count;
        LastSampleUs = NowUs;
    }

    void Account(const FLumeClock& Clock, int64 NowUs, float& AutoElapsed)
    {
        if (NowUs < AccountedUs)
            return;
        if (Clock.Frame.bWild)
            AutoElapsed += float((NowUs - AccountedUs) * SecondsPerUs);
        AccountedUs = NowUs;
        View.ActiveSeconds = (NowUs - StartedUs) * SecondsPerUs;
    }

    EAction Finish(FLumeClock& Clock, int64 NowUs, EReason Reason)
    {
        Advance.Cancel();
        if (NowUs >= AccountedUs)
        {
            AccountedUs = NowUs;
            View.ActiveSeconds = (NowUs - StartedUs) * SecondsPerUs;
        }
        Clock.Render();
        View.Page = EPage::Summary;
        View.Reason = Reason;
        return EAction::Stopped;
    }
};
