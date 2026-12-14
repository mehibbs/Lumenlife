#pragma once

#include "WatchView.h"
#include "LumenCore.h"

struct FLumeFrame;

namespace LumeWatch
{
enum class EPatientSubject { Animal, Place, Frond };
enum class EPatientState { Idle, Watching, Lost, OutOfView, Stale, Interrupted };
enum class EFraming { Establishing, Action, Wide };
enum class EDirection { Hold, Track, Cut };

struct FPatientTarget
{
    EPatientSubject Kind = EPatientSubject::Animal;
    FRun Run{};
    int Era = 0;
    int Id = 0;
    int Born = 0;
    FPoint Point;
    double Radius = 0.;

    static FPatientTarget Animal(FLife Life)
    {
        return {EPatientSubject::Animal, Life.Run, Life.Era, Life.Id, Life.Birth, {}, 0.};
    }

    static FPatientTarget Place(FPlace Location, double Extent)
    {
        return {EPatientSubject::Place, Location.Run, Location.Era, 0, 0, Location.Centre, Extent};
    }

    static FPatientTarget Frond(FMaterial Key)
    {
        return {EPatientSubject::Frond, Key.Run, 0, Key.Id, Key.Born, {}, 0.};
    }
};

// Borrow Clock.Sample() for one call. Frame supplies terrain and source
// metadata only. Rendered positions can already contain the following tick.
struct FPatientInput
{
    const LLPicture& Now;
    const FLumeFrame& Frame;
    FRun Run;
    int Through; // last authorised completed tick in this run
    double Speed = 1.;
    double Aspect = 16. / 9.;
    double SafeWidth = .90, SafeHeight = .86; // centred unobstructed fractions
    bool Paused = false;
    bool ReducedMotion = false;
};

struct FDirection
{
    EDirection Change = EDirection::Hold;
    FView View;
    EFraming Framing = EFraming::Establishing;
    int Companion = 0;
    bool Visible = false;
};

class FPatientCamera
{
public:
    // Explicit Watch for me only. The caller keeps Player.Capture() for
    // Back to my view. Do not restore a simulation cursor on live return.
    template<class Transform>
    bool Begin(TCamera<Transform>& Player, const FPatientInput& Input, FPatientTarget Target)
    {
        Stop();
        const auto& State = Player.State();
        if (!State.HasLens || Player.NeedsPlacement() || State.Run != Input.Run ||
            State.Mode == EMode::Still || !State.View.Valid() || Input.ReducedMotion)
            return false;
        if (Target.Kind == EPatientSubject::Animal &&
            !State.Selected.Same({Target.Run, Target.Era, Target.Id, Target.Born}))
            return false;
        if (Target.Kind == EPatientSubject::Frond &&
            !State.Material.Same({Target.Run, Target.Id, Target.Born}))
            return false;
        if (!Start(Input, Target))
            return false;
        Selected = State.Selected;
        Material = State.Material;
        Player.Release();
        return true;
    }

    // Process manual controls first. Only apply a non-Hold result this
    // frame, via Player.Frame and normal lens placement. No queued request.
    template<class Transform>
    FDirection Update(const TCamera<Transform>& Player, const FPatientInput& Input,
                      double WallSeconds, bool Interrupted = false)
    {
        const auto& State = Player.State();
        if (Active() && (Interrupted || Input.ReducedMotion || Player.NeedsPlacement() ||
            State.Mode != EMode::FreeRoam || !State.Selected.Same(Selected) ||
            !State.Material.Same(Material) || State.Run != Input.Run))
            Stop();
        if (!Active())
            return {EDirection::Hold, State.View};
        return Direct(Input, State.View, WallSeconds);
    }

    void Stop()
    {
        if (Active()) Status = EPatientState::Interrupted;
    }

    bool Active() const { return Status == EPatientState::Watching; }
    EPatientState State() const { return Status; }

    // Stateless composition for one already verified frame. A retrospective
    // editor supplies its own ordered moments and never starts a live watch.
    static FDirection Compose(const FPatientInput& Input, const FPatientTarget& Target,
                              const FView& Presented, EMode Mode);

private:
    EPatientState Status = EPatientState::Idle;
    FPatientTarget Subject;
    FLife Selected;
    FMaterial Material;
    unsigned Rules = 0, Seed = 0;
    int LastTick = 0, HeldSlot = 0, Holder = 0;
    double Dwell = 0., UntilReview = 0., Rest = 0., Activity = 0.;
    bool First = true;
    FDirection Shot;

    bool Start(const FPatientInput& Input, const FPatientTarget& Target);
    FDirection Direct(const FPatientInput& Input, const FView& Presented, double WallSeconds);
};
}
