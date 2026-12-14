#pragma once

#include <cstdint>

// Game thread only. The host owns the live session and must Cancel before
// a menu, pause, loss of focus or world replacement (even at the same tick).
// Sample absolute monotonic microseconds once per frame. Poll for Stop before
// each AdvanceSlice, including the first. Only Seek advances simulation time.
class FLumeFastForward
{
public:
    enum class EState { Idle, Running, Cancelled, Complete, LimitReached, TooLong, Invalid };

    static constexpr int TicksPerSecond = 16;
    static constexpr int SliceTicks = 16;
    static constexpr int Continuous = 0;

    EState State() const { return Status; }
    int Target() const { return EndTick; }

    // Durations count whole ticks from the completed present, independent
    // of interpolation. Refuse an overlong request so the caller can warn.
    template<class TClock>
    EState Start(const TClock& Clock, int Speed, int DurationTicks, std::int64_t NowUs)
    {
        *this = FLumeFastForward{};
        if (!IsLive(Clock) || (Speed != 100 && Speed != 300) || DurationTicks < 0 || NowUs < 0)
            return Stop(EState::Invalid);

        Completed = Clock.Present();
        if (Completed < 0)
            return Stop(EState::Invalid);
        if (Completed >= Clock.MaxReplayTicks)
            return Stop(EState::LimitReached);
        if (DurationTicks > Clock.MaxReplayTicks - Completed)
            return Stop(EState::TooLong);

        EndTick = DurationTicks == Continuous ? Clock.MaxReplayTicks : Completed + DurationTicks;
        Rate = Speed * TicksPerSecond;
        LastUs = NowUs;
        Status = EState::Running;
        return Status;
    }

    void Cancel()
    {
        if (Status == EState::Running)
            Stop(EState::Cancelled);
    }

    void BeginFrame(std::int64_t NowUs)
    {
        if (Status != EState::Running)
            return;
        if (NowUs < LastUs)
        {
            Cancel();
            return;
        }

        // Do not repeat unfinished slices. During uninterrupted active play,
        // recover a short hitch gradually once input is being serviced again.
        // Focus loss cancels separately, even if it spans less than one frame.
        constexpr int FrameCapUs = 40000;
        constexpr int StallUs = 100000;
        constexpr int UsPerSecond = 1000000;
        constexpr int SuspensionUs = 2 * UsPerSecond;
        const auto ElapsedUs = NowUs - LastUs;
        LastUs = NowUs;
        if (Pending > 0 || ElapsedUs >= SuspensionUs)
        {
            RecoveryUs = 0;
            WaitForInput = false;
        }
        Pending = 0;
        if (ElapsedUs >= SuspensionUs)
        {
            Fraction = 0;
            return;
        }
        int ChargedUs = int(ElapsedUs);
        if (ElapsedUs > FrameCapUs)
        {
            ChargedUs = ElapsedUs >= StallUs ? 0 : FrameCapUs;
            if (!ChargedUs)
                Fraction = 0;
            RecoveryUs += int(ElapsedUs) - ChargedUs;
            if (RecoveryUs > SuspensionUs)
                RecoveryUs = SuspensionUs;
            WaitForInput = true;
        }
        else if (WaitForInput)
        {
            WaitForInput = false;
        }
        else if (RecoveryUs > 0)
        {
            // Allow up to half a normal interval extra. The frame cap and
            // independent 16-tick stop opportunities still apply.
            int ExtraUs = ChargedUs / 2;
            if (ExtraUs > FrameCapUs - ChargedUs)
                ExtraUs = FrameCapUs - ChargedUs;
            if (ExtraUs > RecoveryUs)
                ExtraUs = RecoveryUs;
            ChargedUs += ExtraUs;
            RecoveryUs -= ExtraUs;
        }
        const int Credit = Fraction + ChargedUs * Rate;
        Fraction = Credit % UsPerSecond;
        Pending = Credit / UsPerSecond;
        if (Pending > EndTick - Completed)
            Pending = EndTick - Completed;
    }

    // True means a slice completed, including the last one. Return to the
    // input loop before calling again. Never seek on behalf of another cursor.
    template<class TClock>
    bool AdvanceSlice(TClock& Clock)
    {
        if (!Pending)
            return false;
        if (!IsLive(Clock) || Clock.Present() != Completed)
        {
            Cancel();
            return false;
        }

        const int Count = Pending < SliceTicks ? Pending : SliceTicks;
        const int Wanted = Completed + Count;
        Clock.Seek(Wanted);
        if (Clock.Present() != Wanted || !Clock.Ledger.Complete())
        {
            Stop(EState::Invalid);
            return false;
        }
        Completed = Wanted;
        Pending -= Count;
        if (Completed == EndTick)
            Stop(Completed == Clock.MaxReplayTicks ? EState::LimitReached : EState::Complete);
        return true;
    }

private:
    template<class TClock>
    static bool IsLive(const TClock& Clock)
    {
        return Clock.CanResume() && !Clock.InPast() && !Clock.Review && Clock.Ledger.Complete();
    }

    EState Stop(EState Result)
    {
        Pending = 0;
        Fraction = 0;
        RecoveryUs = 0;
        WaitForInput = false;
        Status = Result;
        return Status;
    }

    EState Status = EState::Idle;
    std::int64_t LastUs = 0;
    int Rate = 0;
    int Fraction = 0;
    int RecoveryUs = 0;
    bool WaitForInput = false;
    int Pending = 0;
    int Completed = 0;
    int EndTick = 0;
};
