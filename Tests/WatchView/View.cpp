#include "WatchControls.h"

#include <cstdio>
#include <cstdlib>
#include <limits>

namespace
{
using namespace LumeWatch;

// Stand in for the stage's opaque world transform. Fractional values must
// survive an inspection without a round trip through orbit angles.
using FTransform = std::array<double, 7>;
using FCamera = TCamera<FTransform>;
constexpr FRun Run{7, 0, 9, 1};
constexpr FRun Reload{7, 0, 9, 2};
constexpr FSubject Swimmer{{Run, 1, 7, -36}, {2200., 3700., 0.}, 100., 0.};
constexpr FSubject Neighbour{{Run, 1, 8, 0}, {2210., 3705., 0.}, 70., 0.};
constexpr FCamera::FLens Lens{{3113.897, 2714.716, 868.814, .1, -.2, .3, .9273618495495703},
    57.f, 1200.f, 2.94f, -.72f};

void Check(bool Condition, const char* Message)
{
    if (!Condition)
    {
        std::fprintf(stderr, "FAILED %s\n", Message);
        std::exit(EXIT_FAILURE);
    }
}

bool Same(const FView& A, const FView& B)
{
    return A.Aim.X == B.Aim.X && A.Aim.Y == B.Aim.Y && A.Aim.Z == B.Aim.Z
        && A.Distance == B.Distance && A.Heading == B.Heading && A.Altitude == B.Altitude
        && A.Fov == B.Fov && A.Shift == B.Shift && A.Radius == B.Radius && A.Shot == B.Shot;
}

bool Same(const FCamera::FLens& A, const FCamera::FLens& B)
{
    return A.World == B.World && A.Fov == B.Fov && A.FocalDistance == B.FocalDistance
        && A.Aperture == B.Aperture && A.ExposureBias == B.ExposureBias;
}

double Water(double, double)
{
    return 0.;
}

void Present(FCamera& Camera)
{
    Check(Camera.NeedsPlacement(), "expected a framing request");
    const FView View = Camera.Requested();
    FCamera::FLens Presented = Lens;
    Presented.Fov = float(View.Fov);
    Check(Camera.Placed(Presented, View.Distance, View.Altitude), "placement rejected");
}

FCamera Launched()
{
    FCamera Camera;
    // EndTide, wild handoff at 277.2 ticks. Body positions are fixtures.
    Camera.Begin(Run, {Swimmer.Aim(), 12. * Swimmer.Radius, 18., 68., 57., 0., Swimmer.Radius,
        EShot::Close}, Swimmer.Life);
    Present(Camera);
    return Camera;
}

void HandoffAndInspection()
{
    FCamera Camera = Launched();
    const auto Entry = Camera.Capture();
    Check(Entry.Mode == EMode::FreeRoam && Entry.Selected.Same(Swimmer.Life), "free with inspection focus");
    Check(Camera.Inspect(Neighbour.Life), "inspect neighbour");
    Camera.Track(Neighbour);
    Check(!Camera.NeedsPlacement() && Same(Camera.State().View, Entry.View), "inspection moved the lens");
    Check(!Camera.Follow(Swimmer), "follow accepted an unselected body");
    Check(Camera.Follow(Neighbour), "explicit follow");
    Present(Camera);
    auto Walking = Neighbour;
    Walking.Position = {6000., 4000., 300.};
    Walking.Ground = 1.;
    Camera.Track(Walking);
    Present(Camera);
    const auto Bank = Camera.Capture();
    Check(Bank.View.Aim.X == 6000. && Bank.View.Aim.Y == 4000. && Bank.View.Aim.Z == 372.1,
        "foot anchor and standing height in centimetres");
    Check(Camera.Inspect(Walking.Life) && Camera.State().Mode == EMode::Follow, "same inspection");
    Camera.Track(Neighbour);
    Camera.Inspect(Swimmer.Life);
    Camera.Track(Swimmer);
    Check(!Camera.NeedsPlacement() && Camera.State().Mode == EMode::FreeRoam
        && Same(Camera.State().View, Bank.View), "a selection changed the shot before presentation");

    Camera.Still();
    Camera.Begin(Reload, Entry.View, {Reload, 1, 7, -36});
    Present(Camera);
    Check(Camera.State().Mode == EMode::FreeRoam && Same(Camera.State().View, Entry.View), "skip handoff");
    Check(!Camera.Restore(Entry) && !Camera.Inspect(Neighbour.Life), "stale same-seed run");
    Camera.Begin(Run, {Swimmer.Aim(), 900., 29., 63., 57., 0., 100., EShot::Close});
    Present(Camera);
    Camera.Track(Swimmer);
    Check(!Camera.NeedsPlacement() && Camera.State().View.Heading == 29., "direct tick-zero orbit");
    std::puts("PASS opening, skip, direct start, reload, selection and explicit follow");
}

void EmptySea()
{
    FCamera Camera;
    Camera.Begin(Run, {});
    Check(!Camera.Restore(Camera.Capture()), "unpresented return");
    Present(Camera);
    Check(!Camera.Follow({}), "empty follow");
    auto Shore = [](double X, double Y)
    {
        Check(X >= 0. && X <= 18000. && Y >= 0. && Y <= 11700., "sample outside the bay");
        return std::max(0., X - 17000.) * .5;
    };
    for (int Step = 0; Step < 4; ++Step)
    {
        Check(Camera.Move({3000., 2100.}, Shore), "world pan");
        Present(Camera);
    }
    const FPoint Edge = Camera.State().View.Aim;
    Check(Edge.X == 18000. && Edge.Y == 11700. && Edge.Z == 500., "far shore and height");
    Camera.StayHere();
    Check(Camera.Move({1., 1.}, Shore) && Camera.State().Mode == EMode::FreeRoam, "takeover at boundary");
    Present(Camera);
    Camera.Move({-20000., -20000.}, Shore);
    Present(Camera);
    const FPoint Origin = Camera.State().View.Aim;
    Check(Origin.X == 0. && Origin.Y == 0. && Origin.Z == 0., "water at near shore");
    const auto Pan = FMotion::Pan(90., 120., -40.);
    Check(std::abs(Pan.PanX - 40.) < 1.e-10 && std::abs(Pan.PanY - 120.) < 1.e-10, "heading basis");
    Check(Camera.Move(Pan, Water), "camera-relative travel");
    Present(Camera);
    Camera.Move({0., 0., 0., 100., 30.}, Water);
    Present(Camera);
    Check(Camera.State().View.Distance == 17000. && Camera.State().View.Altitude == 83., "upper limits");
    Camera.Move({0., 0., 0., -100., -30.}, Water);
    Present(Camera);
    Check(Camera.State().View.Distance == 586.5 && Camera.State().View.Altitude == 3., "lower limits");
    std::puts("PASS empty sea, both boundaries, ground height, camera-relative pan and orbit limits");
}

void Controls()
{
    FView Close = Launched().State().View;
    Close.Heading = 0.;
    FControls Keys;
    Keys.Forward = 1.;
    Keys.Right = 1.;
    Keys.Turn = -1.;
    Keys.Raise = 1.;
    Keys.ZoomOut = 1.;
    const auto Keyboard = Keys.Motion(Close, .25);
    Check(std::abs(std::hypot(Keyboard.PanX, Keyboard.PanY) - 240.) < 1.e-9,
        "keyboard diagonal changed speed");
    Check(Keyboard.Spin == -17.5 && Keyboard.Tilt == 10.5 && Keyboard.Scale == .35, "wall-time axes");

    FControls Mouse;
    Mouse.DragX = 120.;
    Mouse.DragY = -50.;
    Mouse.Wheel = -1.;
    Mouse.ViewportWidth = 1200.;
    const auto Rotate = Mouse.Motion(Close, 0.);
    Check(Rotate.PanX == 0. && Rotate.PanY == 0. && Rotate.Spin == 120. * .27
        && Rotate.Tilt == 10.5 && Rotate.Scale == -.17, "right drag and wheel");
    Mouse.Pan = true;
    Close.Fov = 90.;
    const auto Drag = Mouse.Motion(Close, .25);
    Check(std::abs(Drag.PanX - 100.) < 1.e-9 && std::abs(Drag.PanY + 240.) < 1.e-9
        && Drag.Spin == 0. && Drag.Tilt == 0., "middle drag sign or distance");
    Mouse.ViewportWidth *= 2.;
    const auto Wide = Mouse.Motion(Close, 0.);
    Check(Wide.PanX == Drag.PanX * .5 && Wide.PanY == Drag.PanY * .5, "viewport scaling");
    const auto Early = Horizon(Close, 1.);
    Check(Early.Altitude == 53. && Early.Shift == 0. && std::abs(Early.Distance - 4560.) < 1.e-9,
        "early horizon");
    Check(Same(Horizon(Close, 0.), {Close.Aim, 2000., 0., 10., 77., 5., 100., EShot::Horizon}),
        "coastal horizon");
    const FPoint Landing{7200., 6400., 50.};
    Check(Same(Shore(Landing, 100.), {Landing, 4850., 16., 49., 66., 3., 100., EShot::Shore}),
        "first shore");
    std::puts("PASS keyboard and pointer deltas, viewport scaling, horizon and shore presets");
}

void TakeOver(const FView& Preset, EMode Mode, const FMotion& Input)
{
    FCamera Camera = Launched();
    Camera.Frame(Preset);
    Present(Camera);
    if (Mode == EMode::Follow)
    {
        Camera.Follow(Swimmer);
        Present(Camera);
        auto Next = Swimmer;
        Next.Position.X += 300.;
        Camera.Track(Next);
    }
    if (Mode == EMode::StayHere)
        Camera.StayHere();
    if (Mode == EMode::Still)
        Camera.Still();
    Check(!Camera.Move({}, Water) && Camera.State().Mode == Mode, "idle cancelled the shot");
    FView Expected = Camera.State().View;
    Expected.Aim.X += Input.PanX;
    Expected.Aim.Y += Input.PanY;
    Expected.Heading += Input.Spin;
    Expected.Altitude += Input.Tilt;
    Expected.Distance *= std::exp(Input.Scale);
    Expected.Shot = EShot::Close;
    Check(Camera.Move(Input, Water), "movement not consumed");
    Camera.Track(Swimmer);
    Check(Camera.State().Mode == EMode::FreeRoam && Same(Camera.Requested(), Expected),
        "manual input did not start at last displayed view");
    Present(Camera);
    Camera.Track(Swimmer);
    Check(!Camera.NeedsPlacement() && Same(Camera.State().View, Expected), "delayed retarget");
}

void Interruptions()
{
    const FMotion Gestures[] = {{23., -7.}, {0., 0., 2.}, {0., 0., 0., -1.}, {0., 0., 0., 0., -.01}};
    const FView Presets[] = {
        Launched().State().View,
        {Swimmer.Aim(), 2000., 0., 10., 77., 5., 100., EShot::Horizon},
        {{9000., 5850., 0.}, 16400., 90., 81., 70., 0., 100., EShot::Aerial},
        {{7200., 6400., 50.}, 4850., 16., 49., 66., 3., 100., EShot::Shore}
    };
    for (const FView& Preset : Presets)
    {
        for (const EMode Mode : {EMode::Follow, EMode::StayHere, EMode::Still})
        {
            for (const FMotion& Input : Gestures)
                TakeOver(Preset, Mode, Input);
        }
    }
    std::puts("PASS 48 takeovers across four shots, three modes and four manual gestures");
}

void LossAndReturn()
{
    FCamera Camera = Launched();
    Camera.Follow(Swimmer);
    Camera.Placed(Lens, 1368.5, 85.); // raised above a ridge
    const auto Saved = Camera.Capture();
    auto Reused = Swimmer;
    ++Reused.Life.Birth;
    auto OtherEra = Swimmer;
    ++OtherEra.Life.Era;
    auto OtherRun = Swimmer;
    OtherRun.Life.Run = Reload;
    auto Invalid = Swimmer;
    Invalid.Position.X = std::numeric_limits<double>::quiet_NaN();
    for (const FSubject& Sample : {FSubject{}, Neighbour, Reused, OtherEra, OtherRun, Invalid})
    {
        Camera.Track(Swimmer);
        Camera.Track(Sample);
        Camera.Track(Swimmer);
        Check(Camera.State().Lost && Camera.State().Mode == EMode::FreeRoam && !Camera.NeedsPlacement()
            && Same(Camera.State().View, Saved.View) && Same(Camera.State().Lens, Lens), "loss or implicit rescue");
        Check(Camera.Restore(Saved), "return to followed life");
    }
    Camera.Track(Swimmer);
    Check(Camera.Requested().Altitude == 68. && Camera.Requested().Distance == 1200., "clearance accumulated");
    Camera.Move({0., 0., 0., -.1}, Water);
    Check(Camera.Requested().Altitude == 84.9 && Camera.Requested().Distance == 1368.5, "clearance lost on takeover");
    Present(Camera);
    Camera.StayHere();
    Camera.Inspect(Neighbour.Life);
    Camera.Track(Neighbour);
    Camera.Expose(-.25f);
    Check(Camera.State().Mode == EMode::StayHere && !Camera.NeedsPlacement()
        && Camera.State().Lens.ExposureBias == -.25f, "stay moved or froze exposure");
    Camera.Still();
    const auto Still = Camera.Capture();
    Camera.Expose(.6f);
    Check(!Camera.Placed({}, 5000., 40.), "late presentation broke still lock");
    Camera.Track({});
    Check(Same(Camera.State().Lens, Still.Lens), "still lens changed");
    Camera.Frame({});
    Camera.Placed({}, 16400., 81.);
    Camera.Inspect({});
    Check(Camera.Restore(Still) && Camera.State().Mode == EMode::Still && Same(Camera.State().Lens, Still.Lens)
        && Camera.State().Selected.Same(Neighbour.Life), "inner return");
    Check(Camera.Restore(Saved) && Camera.State().Selected.Same(Swimmer.Life)
        && !Camera.NeedsPlacement() && Same(Camera.State().View, Saved.View)
        && Same(Camera.State().Lens, Lens) && Camera.State().Mode == EMode::Follow, "outer return");
    Camera.Track(Swimmer);
    Check(!Camera.Placed({}, -1., 0.) && Same(Camera.State().Lens, Lens)
        && !Camera.NeedsPlacement(), "bad clearance result overwrote last safe lens");
    std::puts("PASS loss, wrong era, reused ID, stale run, invalid body, clearance, locks and nested return");
}
}

int main()
{
    HandoffAndInspection();
    EmptySea();
    Controls();
    Interruptions();
    LossAndReturn();
}
