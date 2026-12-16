#include "ExploreFlight.h"
#include <cassert>
#include <cstdio>

using namespace LumeWatch;

int main()
{
    const auto Sea = [](double, double) { return 0.; };
    const FFlightPose Start{{9000., 5000., 1000.}, 0., 0.};
    auto Pose = Start;
    assert(StartFlightSpeed == 1650.);
    assert(AdjustFlightSpeed(StartFlightSpeed, 0) == StartFlightSpeed);
    assert(AdjustFlightSpeed(StartFlightSpeed, 1) == 2475.);
    assert(AdjustFlightSpeed(StartFlightSpeed, -1) == 1100.);
    assert(AdjustFlightSpeed(3000., 1) == 3200. && AdjustFlightSpeed(125., -1) == 100.);
    Pose.Fly({0., 0., 0., 90. / .33, 30. / .33}, .02, 800., Sea);
    assert(Pose.Eye.X == Start.Eye.X && Pose.Eye.Y == Start.Eye.Y && Pose.Eye.Z == Start.Eye.Z);
    auto Split = Pose;
    Pose.Fly({1.}, 1., 800., Sea);
    for (int Frame = 0; Frame < 60; ++Frame)
        Split.Fly({1.}, 1. / 60., 800., Sea);
    assert(std::abs(Pose.Eye.Y - Split.Eye.Y) < 1.e-8 && std::abs(Pose.Eye.Z - 1400.) < 1.e-8);
    assert(std::abs(Pose.Eye.Y - 5000. - 400. * std::sqrt(3.)) < 1.e-8);
    Pose.Fly({-1.}, 1., 800., Sea);
    Pose.Fly({0., 1.}, 1., 800., Sea);
    assert(std::abs(Pose.Eye.X - 8200.) < 1.e-8 && std::abs(Pose.Eye.Z - 1000.) < 1.e-8);
    Pose = Start;
    Pose.Fly({1., -1., 1., 0., 0., true}, .25, 800., Sea);
    assert(std::abs(std::hypot(Pose.Eye.X - 9000., Pose.Eye.Y - 5000., Pose.Eye.Z - 1000.) - 800.) < 1.e-8);
    Pose.Fly({0., 0., -1., 0., -5000.}, 3., 800., [](double, double) { return 123.; });
    assert(Pose.Pitch == -89. && Pose.Eye.Z == 147.);
    Pose.Fly({0., 0., 1., 0., 5000.}, 100., 800., Sea);
    assert(Pose.Pitch == 89. && Pose.Eye.Z == 24000.);
    Pose = Start;
    Pose.Fly({1.}, 100., 800., Sea);
    assert(Pose.Eye.X == Width + 2000.);
    std::puts("Flight passed: fixed eye, gaze, strafe, boost, frame rate, limits and terrain");
}
