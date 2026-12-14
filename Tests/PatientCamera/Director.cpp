#include "PatientCamera.h"
#include "LumeFrame.h"
#include "LumeBlueprint.h"

namespace
{
using namespace LumeWatch;
using FCamera = TCamera<int>;
using World = std::vector<uint8>;
constexpr FRun Run{1, 2, 3, 4};
constexpr FLife Life{Run, 1, 1, -31};
const FPatientTarget Animal = FPatientTarget::Animal(Life);

bool Same(const FView& A, const FView& B)
{
    return A.Aim.X == B.Aim.X && A.Aim.Y == B.Aim.Y && A.Aim.Z == B.Aim.Z &&
        A.Heading == B.Heading && A.Altitude == B.Altitude && A.Distance == B.Distance &&
        A.Shift == B.Shift && A.Fov == B.Fov && A.Radius == B.Radius && A.Shot == B.Shot;
}

void Present(FCamera& Camera)
{
    const auto View = Camera.Requested();
    assert(View.Valid() && Camera.NeedsPlacement());
    const int Transform = Camera.State().Lens.World + 1;
    assert(Camera.Placed({Transform, float(View.Fov), 1350.f, 4.f, -.72f}, View.Distance, View.Altitude));
}

struct FTake
{
    std::unique_ptr<LLPicture> Picture = std::make_unique<LLPicture>();
    FLumeFrame Terrain;
    FCamera Camera;
    FPatientCamera Director;

    FTake()
    {
        Picture->seed = 709;
        Picture->epoch = 1;
        Picture->level = 256;
        Picture->count = 1;
        auto& Body = Picture->actors[0];
        Body.id = Life.Id;
        Body.birthTick = Life.Birth;
        Body.x = 700;
        Body.y = 500;
        Body.radius = 10;
        Terrain.Height.resize(181*118);
        Terrain.Rules = LL_RULE_WILD;
        Camera.Begin(Run, {}, Life);
        Present(Camera);
    }

    FPatientInput Input()
    {
        Terrain.Seed = Picture->seed;
        Terrain.Epoch = Picture->epoch;
        Terrain.Level = Picture->level;
        Terrain.Tick = Picture->tick;
        return {*Picture, Terrain, Run, Picture->tick};
    }

    FDirection Step(double Seconds, double Speed = 1.)
    {
        auto Sample = Input();
        Sample.Speed = Speed;
        const auto Direction = Director.Update(Camera, Sample, Seconds);
        if (Direction.Change != EDirection::Hold)
        {
            assert(Direction.Visible && Direction.View.Shift == 0.);
            assert(Camera.Frame(Direction.View));
            Present(Camera);
        }
        return Direction;
    }
};

// The two native timelines agree to the last completed sample. Only the
// disposable copy receives an intervention after that interval.
void PairedPast()
{
    constexpr int First = 277;
    constexpr int Last = First + 192;
    World A(ll_size()), B(ll_size());
    ll_init_wild(A.data(), 709);
    ll_init_wild(B.data(), 709);
    FTake Left, Right;
    ll_map(A.data(), Left.Terrain.Height.data());
    ll_map(B.data(), Right.Terrain.Height.data());
    int Placements = 0;
    for (int Tick = First; Tick <= Last; ++Tick)
    {
        ll_step(A.data(), Tick - ll_tick(A.data()));
        ll_step(B.data(), Tick - ll_tick(B.data()));
        ll_view(A.data(), Left.Picture.get());
        ll_view(B.data(), Right.Picture.get());
        assert(A == B);
        if (Tick == First)
        {
            assert(Left.Director.Begin(Left.Camera, Left.Input(), Animal));
            assert(Right.Director.Begin(Right.Camera, Right.Input(), Animal));
        }
        if (Tick == Last)
        {
            ll_step(B.data(), 1);
            assert(ll_nudge(B.data(), 1, 326, 514));
            ll_step(B.data(), 96);
            auto Future = std::make_unique<LLPicture>();
            ll_view(B.data(), Future.get());
            // Poison both the renderer's lookahead and the event tail.
            // Neither can be read to direct the common past.
            Right.Terrain.Bodies.resize(1);
            Right.Terrain.Bodies.front().Id = Life.Id;
            Right.Terrain.Bodies.front().Position = FVector(10.*Future->actors[0].x, 10.*Future->actors[0].y, 0.);
            auto& Now = *Right.Picture;
            assert(Now.numBeats < LL_BEATS);
            Now.beats[Now.numBeats++] = {Tick+1, LL_GIVE, Life.Id, 2, 0, 0, 4};
        }
        const auto P = Left.Step(1./16);
        const auto Q = Right.Step(1./16);
        assert(P.Change == Q.Change && P.Framing == Q.Framing && Same(P.View, Q.View));
        assert(P.Companion == Q.Companion && P.Visible == Q.Visible);
        assert(Left.Director.Active() && Right.Director.Active());
        if (P.Change != EDirection::Hold) ++Placements;
    }
    assert(Placements > 1);
    ll_step(A.data(), 97);
    assert(ll_hash(A.data()) != ll_hash(B.data()));
    World Control(ll_size());
    ll_init_wild(Control.data(), 709);
    ll_step(Control.data(), Last + 97);
    assert(A == Control);
    std::printf("PASS wild 709 ticks %d..%d identical decisions, %d placements, future hashes %08x / %08x, native control identical\n",
        First, Last, Placements, ll_hash(A.data()), ll_hash(B.data()));
}

void Pace()
{
    FTake Take;
    assert(Take.Step(60.).Change == EDirection::Hold);
    assert(Take.Director.Begin(Take.Camera, Take.Input(), Animal));
    const auto First = Take.Step(0.);
    assert(First.Change == EDirection::Cut && First.Framing == EFraming::Establishing);
    auto Pause = Take.Input();
    Pause.Paused = true;
    Pause.Speed = 10.;
    assert(Take.Director.Update(Take.Camera, Pause, 300.).Change == EDirection::Hold);
    for (int Step = 1; Step <= 16; ++Step)
    {
        Take.Picture->tick += 40;
        const auto Next = Take.Step(.25, 10.);
        if (Step < 16) assert(Next.Change == EDirection::Hold);
        else assert(Next.Change == EDirection::Cut && Next.Framing == EFraming::Wide);
    }
    const auto Wide = Take.Camera.State().View;
    assert(Wide.Distance > First.View.Distance && Wide.Altitude > 65.);
    Take.Picture->actors[0].x += 40;
    const auto Pan = Take.Step(.05, 10.);
    assert(Pan.Change == EDirection::Track && Pan.View.Heading == Wide.Heading);
    assert(Pan.View.Aim.X > Wide.Aim.X && Pan.View.Aim.X < Wide.Aim.X + 400.);
    std::puts("PASS opt-in, pause, minimum four wall seconds at 10x, wide view and level tracking");
}

void Interruptions()
{
    for (int Step = 0; Step < 3; ++Step)
    {
        FTake Take;
        const auto Original = Take.Camera.Capture();
        assert(Take.Director.Begin(Take.Camera, Take.Input(), Animal));
        if (Step > 0) Take.Step(0.);
        if (Step == 2)
        {
            Take.Picture->actors[0].x += 30;
            assert(Take.Step(.1).Change == EDirection::Track);
        }
        const auto Held = Take.Camera.State().View;
        assert(Take.Camera.Move({10., 20., 3., 2., -.1}, [](double, double) { return 0.; }));
        const auto Manual = Take.Camera.Requested();
        assert(Manual.Aim.X == Held.Aim.X + 10. && Manual.Heading == Held.Heading + 3.);
        assert(Take.Step(12.).Change == EDirection::Hold && Same(Manual, Take.Camera.Requested()));
        Present(Take.Camera);
        assert(Take.Step(12.).Change == EDirection::Hold && !Take.Director.Active());
        assert(Take.Camera.Restore(Original) && Same(Take.Camera.State().View, Original.View));
        assert(Take.Director.Begin(Take.Camera, Take.Input(), Animal));
        Take.Camera.Still();
        assert(Take.Step(12.).Change == EDirection::Hold && Take.Camera.State().Mode == EMode::Still);
        assert(!Take.Director.Begin(Take.Camera, Take.Input(), Animal));
        Take.Camera.Release();
        assert(Take.Director.Begin(Take.Camera, Take.Input(), Animal));
        assert(Take.Camera.Inspect({Run, 1, 2, 0}));
        assert(Take.Step(12.).Change == EDirection::Hold && !Take.Director.Active());
    }
    FTake Escape;
    assert(Escape.Director.Begin(Escape.Camera, Escape.Input(), Animal));
    assert(Escape.Director.Update(Escape.Camera, Escape.Input(), 20., true).Change == EDirection::Hold);
    assert(!Escape.Director.Active());
    auto Reduced = Escape.Input();
    Reduced.ReducedMotion = true;
    assert(!Escape.Director.Begin(Escape.Camera, Reduced, Animal));
    std::puts("PASS manual input before first cut, after placement and mid-track, Still, selection, Escape and reduced motion");
}

void PlaceAndLoss()
{
    FTake Take;
    const auto Pool = FPatientTarget::Place({Run, 1, {8000., 6000., 0.}}, 430.);
    Take.Picture->count = 0;
    assert(Take.Director.Begin(Take.Camera, Take.Input(), Pool));
    const auto Establish = Take.Step(0.);
    assert(Establish.Visible && Establish.View.Aim.X == Pool.Point.X);
    Take.Picture->count = 256;
    Take.Picture->numBeats = LL_BEATS;
    for (int I = 0; I < Take.Picture->count; ++I)
    {
        auto& Body = Take.Picture->actors[I];
        Body.id = I+1;
        Body.radius = 10;
        Body.x = float(100+I);
        Body.y = 200;
    }
    for (auto& Event : Take.Picture->beats) Event = {0, LL_GIVE, 5, 6, 20, 20, 4};
    assert(Take.Step(20.).Change == EDirection::Hold);
    assert(Same(Take.Camera.State().View, Establish.View));
    ++Take.Picture->epoch;
    assert(Take.Step(.01).Change == EDirection::Hold && Take.Director.State() == EPatientState::Stale);

    FTake Lost;
    assert(Lost.Director.Begin(Lost.Camera, Lost.Input(), Animal));
    const auto Before = Lost.Step(0.);
    ++Lost.Picture->actors[0].birthTick;
    assert(Lost.Step(.01).Change == EDirection::Hold && Lost.Director.State() == EPatientState::Lost);
    assert(Same(Before.View, Lost.Camera.State().View));
    --Lost.Picture->actors[0].birthTick;
    assert(Lost.Step(10.).Change == EDirection::Hold);
    auto Stale = Lost.Input();
    Stale.Through = -1;
    assert(!Lost.Director.Begin(Lost.Camera, Stale, Animal));
    Stale.Run[3]++;
    Stale.Through = Lost.Picture->tick;
    assert(!Lost.Director.Begin(Lost.Camera, Stale, Animal));
    std::puts("PASS empty pool, busy sea, era, wrong birth, no reacquisition, cutoff and same-seed restart");
}

void Framing()
{
    FTake Take;
    Take.Picture->tick = 180;
    Take.Picture->count = 3;
    auto& Body = Take.Picture->actors[0];
    for (int I = 1; I < 3; ++I)
    {
        auto& Other = Take.Picture->actors[I];
        Other = Body;
        Other.id = 10 + I;
        Other.x += float(I * 26);
        Take.Picture->beats[I-1] = {180, LL_GIVE, Other.id, Body.id, Body.x, Body.y, 3};
    }
    Take.Picture->numBeats = 2;
    auto Input = Take.Input();
    const auto Current = Take.Camera.State().View;
    assert(!FPatientCamera::Compose(Input, Animal, Current, EMode::Still).Visible);
    const auto One = FPatientCamera::Compose(Input, Animal, Current, EMode::FreeRoam);
    assert(One.Visible && One.Companion == 11 && One.Framing == EFraming::Action);
    std::swap(Take.Picture->actors[1], Take.Picture->actors[2]);
    std::swap(Take.Picture->beats[0], Take.Picture->beats[1]);
    const auto Two = FPatientCamera::Compose(Input, Animal, Current, EMode::FreeRoam);
    assert(Two.Companion == One.Companion && Same(One.View, Two.View));
    assert(!Take.Director.Active() && !Take.Camera.NeedsPlacement());
    Input.SafeHeight = .35;
    const auto Room = FPatientCamera::Compose(Input, Animal, Current, EMode::FreeRoam);
    assert(Room.Visible && Room.View.Distance > One.View.Distance);
    Input.SafeHeight = .001;
    assert(!FPatientCamera::Compose(Input, Animal, Current, EMode::FreeRoam).Visible);
    Take.Picture->level = 0;
    std::fill(Take.Terrain.Height.begin(), Take.Terrain.Height.end(), uint8(255));
    const auto Buried = FPatientTarget::Place({Run, 1, {9100., 4200., 1.}}, 120.);
    assert(Take.Director.Begin(Take.Camera, Take.Input(), Buried));
    assert(Take.Step(0.).Change == EDirection::Hold && Take.Director.State() == EPatientState::OutOfView);
    std::puts("PASS peer tie, array compaction, safe area, blocked terrain and stateless composition");
}

void ShotChanges()
{
    FTake Take;
    assert(Take.Director.Begin(Take.Camera, Take.Input(), Animal));
    const auto Start = Take.Step(0.);
    Take.Picture->tick = 192;
    Take.Picture->numBeats = 1;
    Take.Picture->beats[0] = {192, LL_FEED, 1, 0, 700, 500, 3};
    assert(Take.Step(12.).Change == EDirection::Hold);
    Take.Picture->tick += 4;
    const auto Action = Take.Step(.25);
    assert(Action.Change == EDirection::Cut && Action.Framing == EFraming::Action);
    assert(Action.View.Distance < Start.View.Distance);
    Take.Picture->tick += 92;
    assert(Take.Step(5.75).Change == EDirection::Hold);
    Take.Picture->tick += 4;
    assert(Take.Step(.25).Framing == EFraming::Establishing);
    const auto Place = FPatientTarget::Place(Take.Camera.Place(1), 400.);
    assert(Take.Director.Begin(Take.Camera, Take.Input(), Place));
    assert(Take.Camera.InspectFrond({Run, 4, 0}));
    assert(Take.Step(.01).Change == EDirection::Hold && !Take.Director.Active());
    std::puts("PASS hold through contact, closer action, six-second dwell, return to quiet and material selection interrupt");
}

void Occlusion()
{
    FTake Take;
    // A ring of nearby bodies blocks the low angles. Only the high wide
    // shot clears them. A second body at the very same centre hides it.
    auto& Picture = *Take.Picture;
    Picture.level = 130;
    Picture.count = 13;
    constexpr double Turn = 6.283185307179586;
    for (int I = 1; I < Picture.count; ++I)
    {
        const double Angle = I * Turn / 12.;
        auto& Other = Picture.actors[I];
        Other = Picture.actors[0];
        Other.id = I + 1;
        Other.x += float(20. * std::cos(Angle));
        Other.y += float(20. * std::sin(Angle));
        Other.radius = 14;
        Other.ground = 1;
    }
    assert(Take.Director.Begin(Take.Camera, Take.Input(), Animal));
    const auto Wide = Take.Step(0.);
    assert(Wide.Visible && Wide.Framing == EFraming::Wide);
    Picture.actors[1] = Picture.actors[0];
    Picture.actors[1].id = 2;
    assert(Take.Step(.25).Change == EDirection::Hold);
    assert(Take.Director.State() == EPatientState::OutOfView && Same(Take.Camera.State().View, Wide.View));
    std::puts("PASS occlusion favours high wide shot, complete obstruction keeps the last safe composition");
}

FLife Select(FTake& Take, int Id)
{
    for (int I = 0; I < Take.Picture->count; ++I)
    {
        const auto& Actor = Take.Picture->actors[I];
        if (Actor.id != Id) continue;
        const FLife Key{Run, Take.Picture->epoch, Id, Actor.birthTick};
        assert(Take.Camera.Inspect(Key));
        return Key;
    }
    assert(false);
    return {};
}

void Miss()
{
    World Data(ll_size());
    assert(ll_init_rules(Data.data(), 71038, LL_RULE_WORKING_SHORE_V1));
    ll_step(Data.data(), 5503);
    FTake Take;
    Take.Terrain.Rules = ll_rules(Data.data());
    ll_map(Data.data(), Take.Terrain.Height.data());
    LLBlueprintPickup Attempt{};
    assert(ll_blueprint_step(Data.data(), 56, 55, nullptr, &Attempt, nullptr));
    assert(Attempt.scope.complete && Attempt.observed && !Attempt.picked && Attempt.grip > .15f);
    assert(Attempt.actual.gap > 0 && Attempt.actual.gap < .003f);
    ll_view(Data.data(), Take.Picture.get());
    const auto Target = FPatientTarget::Animal(Select(Take, 56));
    assert(Take.Director.Begin(Take.Camera, Take.Input(), Target));
    const auto Missed = Take.Step(0.);
    assert(Missed.Visible && Missed.Framing == EFraming::Action);
    assert(ll_blueprint_step(Data.data(), 56, 55, nullptr, &Attempt, nullptr));
    assert(Attempt.scope.complete && Attempt.picked == 55);
    ll_view(Data.data(), Take.Picture.get());
    const auto Held = Take.Step(.0625);
    assert(Held.Change != EDirection::Cut && Held.Framing == Missed.Framing);
    ll_step(Data.data(), 2);
    ll_view(Data.data(), Take.Picture.get());
    assert(!Take.Picture->materials.pieces[54].owner);
    assert(Take.Step(.125).Change == EDirection::Hold);
    assert(Take.Step(1.99).Change == EDirection::Hold);
    Take.Director.Stop();
    assert(Take.Step(10.).Change == EDirection::Hold);
    std::puts("PASS Working Shore 71038 #56 miss at 5504, #55 caught 5505, release 5507, stop during recovery");
}

void ReleaseAtDeath()
{
    World Data(ll_size());
    ll_init_wild(Data.data(), 71003);
    ll_step(Data.data(), 12584);
    assert(ll_hash(Data.data()) == 3372576946u && ll_tide_hash(Data.data()) == 3923410349u);
    const World Before = Data;
    FTake Finn, Leaf;
    ll_map(Data.data(), Finn.Terrain.Height.data());
    Leaf.Terrain.Height = Finn.Terrain.Height;
    ll_view(Data.data(), Finn.Picture.get());
    ll_view(Data.data(), Leaf.Picture.get());
    const auto Swimmer = FPatientTarget::Animal(Select(Finn, 105));
    constexpr FMaterial Key{Run, 118, 4058};
    const auto Target = FPatientTarget::Frond(Key);
    assert(!Leaf.Director.Begin(Leaf.Camera, Leaf.Input(), Target));
    assert(Leaf.Camera.InspectFrond(Key));
    assert(Leaf.Director.Begin(Leaf.Camera, Leaf.Input(), Target));
    assert(Finn.Director.Begin(Finn.Camera, Finn.Input(), Swimmer));
    const auto Held = Leaf.Step(0.);
    const auto Alive = Finn.Step(0.);
    assert(Held.Visible && Alive.Visible && Data == Before);
    assert(Leaf.Picture->materials.pieces[Key.Id-1].owner == 105);
    ll_step(Data.data(), 1);
    assert(ll_hash(Data.data()) == 884318756u && ll_tide_hash(Data.data()) == 1857522478u);
    const World After = Data;
    ll_view(Data.data(), Finn.Picture.get());
    ll_view(Data.data(), Leaf.Picture.get());
    const auto& Joined = Leaf.Picture->materials.pieces[Key.Id-1];
    assert(!Joined.owner && Joined.born == Key.Born && Joined.placed == 12585);
    assert(std::find(std::begin(Joined.links), std::end(Joined.links), 115) != std::end(Joined.links));
    assert(Finn.Step(.0625).Change == EDirection::Hold && Finn.Director.State() == EPatientState::Lost);
    assert(Same(Finn.Camera.State().View, Alive.View));
    assert(Leaf.Step(.0625).Change == EDirection::Hold && Leaf.Director.Active());
    assert(Leaf.Step(1.99).Change == EDirection::Hold && Same(Leaf.Camera.State().View, Held.View));
    Leaf.Step(.02);
    assert(Leaf.Director.Active() && Leaf.Camera.State().Material.Same(Key));
    assert(Data == After);
    ++Leaf.Picture->epoch;
    assert(Leaf.Step(.1).Change != EDirection::Cut && Leaf.Director.Active());
    ++Leaf.Picture->materials.pieces[Key.Id-1].born;
    assert(Leaf.Step(.1).Change == EDirection::Hold && Leaf.Director.State() == EPatientState::Lost);
    std::puts("PASS wild 71003 ticks 12584/12585, Finn lost, #118 retained through #115 join, rest, reseed and slot reuse");
}
}

int main()
{
    PairedPast();
    Pace();
    Interruptions();
    PlaceAndLoss();
    Framing();
    ShotChanges();
    Occlusion();
    Miss();
    ReleaseAtDeath();
}
