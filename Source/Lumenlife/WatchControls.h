#pragma once

#include "WatchView.h"

namespace LumeWatch
{
// Inputs arrive once per displayed frame. Mouse deltas and wheel detents
// already cover that frame. Only held keys use elapsed wall seconds.
struct FControls
{
    double Forward = 0.;
    double Right = 0.;
    double Turn = 0.;
    double Raise = 0.;
    double ZoomOut = 0.;
    double Wheel = 0.;
    double DragX = 0.;
    double DragY = 0.;
    bool Pan = false;
    double ViewportWidth = 0.;

    FMotion Motion(const FView& View, double Seconds) const
    {
        const double Speed = std::clamp(.8 * View.Distance, 600., 6000.);
        const double Travel = Speed * Seconds / std::max(1., std::hypot(Forward, Right));
        double Ahead = Forward * Travel;
        double Across = Right * Travel;
        if (Pan && ViewportWidth > 0.)
        {
            // Pull the scenery with the pointer. Mouse Y is positive up.
            constexpr double HalfDegrees = 3.14159265358979323846 / 360.;
            const double Span = 2. * View.Distance * std::tan(View.Fov * HalfDegrees);
            Ahead -= DragY * Span / ViewportWidth;
            Across -= DragX * Span / ViewportWidth;
        }
        FMotion Result = FMotion::Pan(View.Heading, Ahead, Across);
        Result.Spin = Turn * 70. * Seconds + (Pan ? 0. : DragX * .27);
        Result.Tilt = Raise * 42. * Seconds - (Pan ? 0. : DragY * .21);
        Result.Scale = ZoomOut * 1.4 * Seconds + Wheel * .17;
        return Result;
    }
};

// Resolve a preset just once. In particular, a changing tide cannot pull
// a horizon shot back towards the current inspection or change its height.
inline FView Horizon(const FView& Close, double Ocean)
{
    return {Close.Aim, Close.Radius * 20. * (1. + 1.28 * Ocean), 0., 10. + 43. * Ocean,
        77., 5. * (1. - Ocean), Close.Radius, EShot::Horizon};
}

inline FView Shore(FPoint Landing, double Radius)
{
    return {Landing, 4850., 16., 49., 66., 3., Radius, EShot::Shore};
}
}
