#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace LumeWatch
{
// FLumeFrame coordinates are centimetres, ten per native unit. Only the
// pivot is bounded. A lens looking in from beyond the coast is valid.
inline constexpr double Width = 18000.;
inline constexpr double Depth = 11700.;
using FRun = std::array<std::uint32_t, 4>; // all four words of the ledger run ID

struct FPoint
{
    double X = Width / 2.;
    double Y = Depth / 2.;
    double Z = 0.;

    bool InSea() const
    {
        return X >= 0. && X <= Width && Y >= 0. && Y <= Depth && std::isfinite(Z);
    }
};

struct FLife
{
    FRun Run{};
    int Era = 0;
    int Id = 0;
    int Birth = 0; // A founder can be older than its admission.

    bool Same(const FLife& Other) const
    {
        return Run == Other.Run && Era == Other.Era && Id == Other.Id && Birth == Other.Birth;
    }
};

// A single allocation can outlive several carriers and placements, even
// across a reseeding. Only a new run or a new allocation changes its key.
struct FMaterial
{
    FRun Run{};
    int Id = 0;
    int Born = 0;

    bool Same(const FMaterial& Other) const
    {
        return Run == Other.Run && Id == Other.Id && Born == Other.Born;
    }
};

struct FFrond
{
    FMaterial Key;
    FPoint Centre;
    double Half = 0.;
};

struct FPlace
{
    FRun Run{};
    int Era = 0;
    FPoint Centre;
};

// Supply a fresh sample from the rendered body, or {} if absent.
struct FSubject
{
    FLife Life;
    FPoint Position;
    double Radius = 0.;
    double Ground = 0.;

    FPoint Aim() const
    {
        return {Position.X, Position.Y, Position.Z + Radius * (.42 + .61 * Ground)};
    }
};

enum class EMode { FreeRoam, Follow, StayHere, Still };
enum class EShot { Close = 0, Horizon = 1, Aerial = 2, Shore = 3 };

// Landfall orbit parameters after framing. Distance is absolute, never a
// multiplier of the inspected animal. Angles, including pitch shift, are degrees.
struct FView
{
    FPoint Aim;
    double Distance = 16400.;
    double Heading = 90.;
    double Altitude = 81.;
    double Fov = 70.;
    double Shift = 0.;
    double Radius = 170.;
    EShot Shot = EShot::Aerial;

    bool Valid() const
    {
        return Aim.InSea() && Distance > 0. && std::isfinite(Distance)
            && Radius > 0. && std::isfinite(Radius) && Fov > 0. && Fov < 180.
            && std::isfinite(Heading) && std::isfinite(Altitude) && std::isfinite(Shift);
    }
};

struct FMotion
{
    double PanX = 0.;
    double PanY = 0.;
    double Spin = 0.;
    double Tilt = 0.;
    double Scale = 0.; // logarithmic distance delta, positive zooms out

    // Camera-relative distances along the water plane, also in centimetres.
    static FMotion Pan(double Heading, double Forward, double Right)
    {
        constexpr double DegreesToRadians = 3.14159265358979323846 / 180.;
        const double Angle = Heading * DegreesToRadians;
        const double Cos = std::cos(Angle);
        const double Sin = std::sin(Angle);
        return {Forward * Cos - Right * Sin, Forward * Sin + Right * Cos};
    }
};

// Keep the renderer's exact transform by value, without converting a quaternion
// to angles and back on Still or Return. The stage owns time and overlay state.
template<class Transform>
class TCamera
{
public:
    struct FLens
    {
        Transform World{};
        float Fov = 70.f;
        float FocalDistance = 0.f;
        float Aperture = 8.f;
        float ExposureBias = 0.f;
    };

    struct FSnapshot
    {
        FRun Run{};
        FLife Selected;
        FMaterial Material;
        EMode Mode = EMode::FreeRoam;
        bool Lost = false;
        bool HasLens = false;
        FView View;
        FLens Lens;
        // Keep terrain clearance from permanently lifting the follow orbit.
        double FollowDistance = 0.;
        double FollowAltitude = 0.;
    };

    const FSnapshot& State() const { return Current; }
    FSnapshot Capture() const { return Current; }
    FPlace Place(int Era) const { return {Current.Run, Era, Current.View.Aim}; }
    bool NeedsPlacement() const { return Pending; }
    const FView& Requested() const { return Pending ? Request : Current.View; }

    // Both paths out of First Light use its final framing. Direct starts
    // and reloads supply their own opening view and a fresh run ID.
    void Begin(FRun NewRun, FView Opening, FLife Selection = {})
    {
        Current = {};
        Current.Run = NewRun;
        Current.View = Opening.Valid() ? Opening : FView{};
        Inspect(Selection);
        Frame(Current.View);
    }

    bool Inspect(FLife Selection)
    {
        if (Selection.Id < 0 || (Selection.Id && (Selection.Run != Current.Run || Selection.Era < 1)))
            return false;
        if (Current.Material.Id || !Current.Selected.Same(Selection))
        {
            if (Current.Mode == EMode::Follow)
                Release();
            Current.Selected = Selection;
            Current.Material = {};
            Current.Lost = false;
        }
        return true;
    }

    bool InspectFrond(FMaterial Key)
    {
        if (Key.Run == FRun{} || Key.Run != Current.Run || Key.Id <= 0 || Key.Born < 0)
            return false;
        if (!Current.Material.Same(Key))
        {
            if (Current.Mode == EMode::Follow)
                Release();
            Current.Selected = {};
            Current.Material = Key;
            Current.Lost = false;
        }
        return true;
    }

    bool FollowFrond(const FFrond& Piece, double Aspect)
    {
        if (!Matches(Piece) || !std::isfinite(Aspect) || Aspect <= 0.)
            return false;
        Current.Mode = EMode::Follow;
        Current.Lost = false;
        // Allow a full half-length in any direction on a wide viewport,
        // including the ends of a loose frond turning through the shot.
        Current.FollowDistance = Piece.Half * std::max(6., 2.8 * Aspect);
        Current.FollowAltitude = std::clamp(Current.View.Altitude, 35., 65.);
        TrackFrond(Piece);
        return true;
    }

    void TrackFrond(const FFrond& Piece)
    {
        if (Current.Mode != EMode::Follow || !Current.Material.Id)
            return;
        if (!Matches(Piece))
        {
            Release();
            Current.Lost = true;
            return;
        }
        // Anchor to the material centre, not the hand or a changing arch.
        FPoint Aim = Piece.Centre;
        Aim.Z += .3 * Piece.Half;
        Request = {Aim, Current.FollowDistance, Current.View.Heading, Current.FollowAltitude,
            57., 0., .5 * Piece.Half, EShot::Close};
        Pending = true;
    }

    // Follow is always explicit. A different inspection first ends the old
    // follow in place, so the selected key is immutable while tracking.
    bool Follow(const FSubject& Subject)
    {
        if (!Matches(Subject))
            return false;
        Current.Mode = EMode::Follow;
        Current.Lost = false;
        Current.FollowDistance = Current.View.Distance;
        Current.FollowAltitude = Current.View.Altitude;
        RequestFollow(Subject);
        return true;
    }

    void Track(const FSubject& Subject)
    {
        if (Current.Mode != EMode::Follow || Current.Material.Id)
            return;
        if (!Matches(Subject))
        {
            Release();
            Current.Lost = true;
            return;
        }
        RequestFollow(Subject);
    }

    void Release()
    {
        Current.Mode = EMode::FreeRoam;
        if (!Current.HasLens)
            Request = Current.View;
        Pending = !Current.HasLens;
    }

    void StayHere()
    {
        Release();
        Current.Mode = EMode::StayHere;
    }

    void Still()
    {
        Release();
        Current.Mode = EMode::Still;
    }

    // Explicit view changes (V or Y) supply the resolved preset, including
    // the horizon's ocean adjustment or the shore's fixed world point.
    bool Frame(const FView& View)
    {
        if (!View.Valid())
            return false;
        Release();
        Request = View;
        Pending = true;
        return true;
    }

    // Call before Track, even at a pan/zoom limit. Nothing here reads a
    // simulation clock, follows Frame.Focus or queues a later cut.
    template<class SurfaceHeight>
    bool Move(const FMotion& Input, SurfaceHeight Surface)
    {
        if (!Input.PanX && !Input.PanY && !Input.Spin && !Input.Tilt && !Input.Scale)
            return false;
        if (!std::isfinite(Input.PanX) || !std::isfinite(Input.PanY) || !std::isfinite(Input.Spin)
            || !std::isfinite(Input.Tilt) || !std::isfinite(Input.Scale))
            return false;
        FView Next = Current.View;
        if (Input.PanX || Input.PanY)
        {
            const FPoint& Old = Current.View.Aim;
            Next.Aim.X = std::clamp(Old.X + Input.PanX, 0., Width);
            Next.Aim.Y = std::clamp(Old.Y + Input.PanY, 0., Depth);
            Next.Aim.Z += Surface(Next.Aim.X, Next.Aim.Y) - Surface(Old.X, Old.Y);
        }
        Next.Heading += Input.Spin;
        // Terrain clearance and wide presets can already exceed the usual
        // orbit limits. Never snap back to a limit on the first small input.
        if (Input.Tilt)
            Next.Altitude = std::clamp(Next.Altitude + Input.Tilt,
                std::min(3., Next.Altitude), std::max(83., Next.Altitude));
        if (Input.Scale)
            Next.Distance = std::clamp(Next.Distance * std::exp(Input.Scale),
                std::min(3.45 * Next.Radius, Next.Distance), std::max(100. * Next.Radius, Next.Distance));
        Next.Shot = EShot::Close;
        return Frame(Next);
    }

    // After the stage clears terrain, commit the actual orbit and optics.
    // In idle frames reuse the lens. Stay permits fresh exposure, Still does not.
    bool Placed(const FLens& Presented, double Distance, double Altitude)
    {
        if (!Pending)
            return false;
        FView Resolved = Request;
        Resolved.Distance = Distance;
        Resolved.Altitude = Altitude;
        Resolved.Fov = Presented.Fov;
        if (!Resolved.Valid() || !std::isfinite(Presented.FocalDistance)
            || !std::isfinite(Presented.Aperture) || !std::isfinite(Presented.ExposureBias))
        {
            Release();
            return false;
        }
        Current.View = Resolved;
        Current.Lens = Presented;
        Current.HasLens = true;
        Pending = false;
        return true;
    }

    void Expose(float Bias)
    {
        if (Current.Mode != EMode::Still && std::isfinite(Bias))
            Current.Lens.ExposureBias = Bias;
    }

    // Save Capture() before entering an inspection, alongside the
    // exact cursor, pause, speed and UI. Reject even a same-seed restart.
    bool Restore(const FSnapshot& Saved)
    {
        if (!Saved.HasLens || Saved.Run == FRun{} || Saved.Run != Current.Run)
            return false;
        Current = Saved;
        Pending = false;
        return true;
    }

private:
    FSnapshot Current;
    FView Request;
    bool Pending = false;

    bool Matches(const FFrond& Piece) const
    {
        return Piece.Key.Id > 0 && Current.Material.Same(Piece.Key)
            && Piece.Centre.InSea() && std::isfinite(Piece.Half) && Piece.Half > 0.;
    }

    bool Matches(const FSubject& Subject) const
    {
        return Current.Run != FRun{} && Subject.Life.Id > 0 && Current.Selected.Same(Subject.Life)
            && Subject.Ground >= 0. && Subject.Ground <= 1.
            && Subject.Radius > 0. && std::isfinite(Subject.Radius) && Subject.Aim().InSea();
    }

    void RequestFollow(const FSubject& Subject)
    {
        Request = Current.View;
        Request.Distance = Current.FollowDistance;
        Request.Altitude = Current.FollowAltitude;
        Request.Radius = Subject.Radius;
        Request.Aim = Subject.Aim();
        if (Request.Shot == EShot::Shore)
            Request.Shot = EShot::Close;
        Pending = true;
    }
};
}
