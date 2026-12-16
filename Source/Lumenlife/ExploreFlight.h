#pragma once

#include "WatchView.h"

namespace LumeWatch
{
// Centimetres per second, before the temporary Shift boost.
inline constexpr double MinFlightSpeed = 100.;
inline constexpr double MaxFlightSpeed = 3200.;
inline constexpr double StartFlightSpeed = (MinFlightSpeed + MaxFlightSpeed) / 2.;

inline double AdjustFlightSpeed(double Speed, int Wheel)
{
    if (!Wheel) return Speed;
    return std::clamp(Speed * (Wheel > 0 ? 1.5 : 1. / 1.5), MinFlightSpeed, MaxFlightSpeed);
}

struct FFlightInput
{
    double Forward = 0.;
    double Right = 0.;
    double Up = 0.;
    double MouseX = 0.;
    double MouseY = 0.;
    bool Fast = false;
};

struct FFlightPose
{
    FPoint Eye;
    double Yaw;
    double Pitch;

    // Distances are centimetres. Mouse deltas already span the frame.
    template<class SurfaceHeight>
    void Fly(const FFlightInput& Input, double Seconds, double Speed, SurfaceHeight Surface)
    {
        constexpr double Sensitivity = .33;
        constexpr double Radians = 3.14159265358979323846 / 180.;
        Yaw = std::remainder(Yaw + Sensitivity * Input.MouseX, 360.);
        Pitch = std::clamp(Pitch + Sensitivity * Input.MouseY, -89., 89.);
        if (!Input.Forward && !Input.Right && !Input.Up)
            return;

        // W follows the gaze. Strafing stays level and vertical travel is
        // world-relative. Limit the combined vector even when looking up.
        const double Ahead = Input.Forward * std::cos(Pitch * Radians);
        const double Rise = Input.Up + Input.Forward * std::sin(Pitch * Radians);
        const double Length = std::hypot(Ahead, Input.Right, Rise);
        const double Travel = Seconds * Speed * (Input.Fast ? 4. : 1.) / std::max(1., Length);
        const FMotion Step = FMotion::Pan(Yaw, Ahead * Travel, Input.Right * Travel);
        // Allow a view back towards the shore. Starting outside these bounds
        // in an existing shot must never teleport the lens to the boundary.
        constexpr double Margin = 2000.;
        constexpr double Ceiling = 24000.;
        constexpr double Clearance = 24.;
        Eye.X = std::clamp(Eye.X + Step.PanX, std::min(-Margin, Eye.X), std::max(Width + Margin, Eye.X));
        Eye.Y = std::clamp(Eye.Y + Step.PanY, std::min(-Margin, Eye.Y), std::max(Depth + Margin, Eye.Y));
        const double Floor = Surface(Eye.X, Eye.Y) + Clearance;
        Eye.Z = std::clamp(Eye.Z + Rise * Travel, Floor, std::max(Ceiling, Eye.Z));
    }
};
}
