#include "PatientCamera.h"
#include "LumeFrame.h"

namespace LumeWatch
{
namespace
{
constexpr double Radians = 3.14159265358979323846 / 180.;
constexpr double Cm = 10.;
constexpr double ReviewSeconds = .25;
constexpr double MinimumHold = 4.;
constexpr double ActionHold = 6.;
constexpr double EstablishingHold = 12.;
constexpr double ReleaseHold = 2.;

bool Current(const FPatientInput& Input, const FPatientTarget& Target)
{
    const auto& Picture = Input.Now;
    const auto& Terrain = Input.Frame;
    // Frond allocations can outlive a reseeding, unlike an observation
    // about one life or a dated place in that era.
    return Input.Run != FRun{} && Target.Run == Input.Run && Picture.epoch > 0 &&
        (Target.Kind == EPatientSubject::Frond || Target.Era == Picture.epoch) &&
        Picture.tick >= 0 && Picture.tick <= Input.Through && Picture.tick == Terrain.Tick &&
        Picture.seed == Terrain.Seed && Picture.epoch == Terrain.Epoch && Picture.level == Terrain.Level &&
        Terrain.Height.Num() == 181 * 118 && Terrain.Rules != LL_RULE_UNKNOWN &&
        Picture.count >= 0 && Picture.count <= int(std::size(Picture.actors)) &&
        Picture.materials.count >= 0 && Picture.materials.count <= MAT_MAX &&
        Picture.numBeats >= 0 && Picture.numBeats <= LL_BEATS &&
        Input.Aspect > 0. && Input.Aspect <= 8. && Input.Speed > 0. && Input.Speed <= 10. &&
        Input.SafeWidth > 0. && Input.SafeWidth <= 1. && Input.SafeHeight > 0. && Input.SafeHeight <= 1.;
}

const LLActor* FindActor(const LLPicture& Picture, int Id)
{
    for (int Index = 0; Index < Picture.count; ++Index)
    {
        const auto& Body = Picture.actors[Index];
        if (Body.id == Id && Body.birthTick <= Picture.tick)
            return &Body;
    }
    return nullptr;
}

const LLFrond* FindPiece(const LLPicture& Picture, int Slot)
{
    if (Slot <= 0 || Slot > Picture.materials.count) return nullptr;
    const auto& Piece = Picture.materials.pieces[Slot - 1];
    return Piece.born >= 0 && Piece.born <= Picture.tick ? &Piece : nullptr;
}

FPoint At(const FLumeFrame& Terrain, double X, double Y, double Height)
{
    return {X, Y, Terrain.Surface(X, Y) + Height};
}

FPoint Centre(const FLumeFrame& Terrain, const LLActor& Body)
{
    const FSubject Sample{{}, At(Terrain, Cm * Body.x, Cm * Body.y, 0.), Cm * Body.radius, Body.ground};
    return Sample.Aim();
}

FPoint Along(FPoint From, double Angle, double Distance)
{
    return {From.X + Distance * std::cos(Angle), From.Y + Distance * std::sin(Angle), From.Z};
}

FPoint Between(FPoint A, FPoint B, double Weight)
{
    return {A.X + (B.X - A.X) * Weight, A.Y + (B.Y - A.Y) * Weight, A.Z + (B.Z - A.Z) * Weight};
}

double LengthSquared(FPoint A, FPoint B)
{
    const double X = A.X - B.X;
    const double Y = A.Y - B.Y;
    const double Z = A.Z - B.Z;
    return X*X + Y*Y + Z*Z;
}

bool ValidBody(const LLActor& Body)
{
    return Body.id > 0 && Body.x >= 0 && Body.x * Cm <= Width && Body.y >= 0 && Body.y * Cm <= Depth &&
        Body.radius > 0 && Body.radius <= 100 && Body.ground >= 0 && Body.ground <= 1 && std::isfinite(Body.angle);
}

// Pointers below are for this sample only. A change of carrier or revision
// does not change the identity of the material the player chose.
struct FFocus
{
    const LLActor* Body = nullptr;
    const LLFrond* Piece = nullptr;
    FPoint Aim;
    double Radius = 0.;

    bool Resolve(const FPatientInput& Input, const FPatientTarget& Target)
    {
        const auto& Picture = Input.Now;
        if (Target.Kind == EPatientSubject::Place)
        {
            Aim = Target.Point;
            Radius = Target.Radius;
            return Aim.InSea() && Radius > 0. && Radius <= Width;
        }
        if (Target.Kind == EPatientSubject::Animal)
        {
            Body = FindActor(Picture, Target.Id);
            if (!Body || Body->birthTick != Target.Born || !ValidBody(*Body)) return false;
            if (Body->holding)
            {
                Piece = FindPiece(Picture, Body->holding);
                if (!Piece || Piece->owner != Body->id) return false;
            }
            Radius = Cm * Body->radius;
            Aim = Along(Centre(Input.Frame, *Body), Body->angle, .36 * Radius);
            Aim.X = std::clamp(Aim.X, 0., Width);
            Aim.Y = std::clamp(Aim.Y, 0., Depth);
        }
        else if (Target.Kind == EPatientSubject::Frond)
        {
            Piece = FindPiece(Picture, Target.Id);
            if (!Piece || Piece->born != Target.Born) return false;
            if (Piece->owner)
            {
                Body = FindActor(Picture, Piece->owner);
                if (!Body || !ValidBody(*Body) || Body->holding != Target.Id) return false;
            }
        }
        else return false;
        if (Piece)
        {
            if (!(Piece->half > 0 && Piece->half <= 27 && Piece->width > 0 && Piece->width <= 10 &&
                std::isfinite(Piece->angle) && Piece->x >= 0 && Piece->x * Cm <= Width &&
                Piece->y >= 0 && Piece->y * Cm <= Depth)) return false;
            if (Body && (Piece->grabTick < Piece->born || Piece->grabTick < Body->birthTick ||
                Piece->grabTick > Picture.tick || !(std::abs(Piece->grabOffset) <= Piece->half))) return false;
            if (Target.Kind == EPatientSubject::Frond)
            {
                Radius = Cm * Piece->half;
                Aim = At(Input.Frame, Cm * Piece->x, Cm * Piece->y, .25 * Radius);
            }
        }
        return Aim.InSea();
    }
};

struct FExtent
{
    FPoint Point;
    double Radius;
    bool CheckSight;
    int Body;
};

struct FScene
{
    const FFocus& Focus;
    // Two animals (trunk, face and fan) plus two tips and a grip.
    std::array<FExtent, 9> Bounds{};
    int Count = 0;
    int Peer = 0;
    bool Action = false, Contact = false;

    void Include(FPoint Position, double Radius, bool CheckSight = true, int Body = 0)
    {
        Bounds[Count++] = {Position, Radius, CheckSight, Body};
    }

    void Animal(const FLumeFrame& Terrain, const LLActor& Body)
    {
        const double R = Cm * Body.radius;
        const auto Pivot = Centre(Terrain, Body);
        Include(Pivot, 1.65 * R, true, Body.id);
        // Cover the leading feelers and trailing fan without treating a
        // decorative endpoint below the waterline as a hidden subject.
        Include(Along(Pivot, Body.angle, 1.55 * R), R, false);
        Include(Along(Pivot, Body.angle, -2.75 * R), 1.35 * R, false);
    }

    void Material(const FLumeFrame& Terrain, const LLFrond& Piece)
    {
        const FPoint Middle{Cm * Piece.x, Cm * Piece.y, 0.};
        const double Half = Cm * Piece.half;
        const double Breadth = Cm * Piece.width;
        for (double End : {-Half, Half})
        {
            const auto Tip = Along(Middle, Piece.angle, End);
            Include(At(Terrain, Tip.X, Tip.Y, 6.), Breadth);
        }
        if (Focus.Body)
        {
            const auto Grip = Along(Middle, Piece.angle, Cm * Piece.grabOffset);
            Include(At(Terrain, Grip.X, Grip.Y, .34 * Cm * Focus.Body->radius), Breadth);
        }
        else
        {
            const bool Joined = Piece.links[0] || Piece.links[1] || Piece.links[2];
            Include(At(Terrain, Middle.X, Middle.Y, Joined ? .5 * Half : 8.), Joined ? Half : Breadth);
        }
    }

    void Gather(const FPatientInput& Input)
    {
        if (!Focus.Body && !Focus.Piece)
        {
            Include(Focus.Aim, Focus.Radius);
            return;
        }
        if (Focus.Piece)
        {
            Material(Input.Frame, *Focus.Piece);
            Contact = Focus.Body && Input.Now.tick - Focus.Piece->grabTick <= 1;
        }
        if (!Focus.Body) return;
        const auto& Body = *Focus.Body;
        Animal(Input.Frame, Body);
        // A real closing effort and a hold have the same priority. Never
        // search for a future winner or infer success from proximity.
        Action = Focus.Piece || (Input.Now.materials.count && Body.grip > .15f);
        int Latest = -1;
        const LLActor* Other = nullptr;
        for (int Index = 0; Index < Input.Now.numBeats; ++Index)
        {
            const auto& Beat = Input.Now.beats[Index];
            if (Beat.tick > Input.Now.tick || Beat.tick < Input.Now.tick - 16 || Beat.tick < Body.birthTick ||
                Beat.kind < LL_FEED || Beat.kind > LL_PURSUIT || Beat.kind == LL_LOSS) continue;
            const bool Pair = Beat.kind != LL_FEED && Beat.kind != LL_SCAVENGE;
            if (Beat.a != Body.id && !(Pair && Beat.b == Body.id)) continue;
            Action = true;
            if (Input.Now.tick - Beat.tick <= 1) Contact = true;
            if (!Pair) continue;
            const int Id = Beat.a == Body.id ? Beat.b : Beat.a;
            if (Id <= 0 || Id == Body.id || Beat.tick < Latest || (Beat.tick == Latest && Id >= Peer)) continue;
            const auto* Candidate = FindActor(Input.Now, Id);
            if (!Candidate || !ValidBody(*Candidate) || Candidate->birthTick > Beat.tick) continue;
            Latest = Beat.tick;
            Other = Candidate;
            Peer = Id;
        }
        if (Other) Animal(Input.Frame, *Other);
    }
};

// Orbit convention from PlaceCamera. Directed shots use no pitch shift
// and no roll. Fit both extremes at the nearest depth of each sphere.
struct FOrbit
{
    double Cos, Sin, Rise, Flat, Wide, Tall;

    FOrbit(const FView& View, const FPatientInput& Input)
    {
        Cos = std::cos(View.Heading * Radians);
        Sin = std::sin(View.Heading * Radians);
        Rise = std::sin(View.Altitude * Radians);
        Flat = std::cos(View.Altitude * Radians);
        const double Half = std::tan(.5 * View.Fov * Radians);
        Wide = Half * std::min(.90, Input.SafeWidth);
        Tall = Half * std::min(.90, Input.SafeHeight) / Input.Aspect;
    }

    FPoint Eye(const FView& View) const
    {
        return {View.Aim.X - Cos * Flat * View.Distance, View.Aim.Y - Sin * Flat * View.Distance,
            View.Aim.Z + Rise * View.Distance};
    }

    double Required(FPoint Aim, const FScene& Scene) const
    {
        double Range = 0.;
        for (int Index = 0; Index < Scene.Count; ++Index)
        {
            const auto& Bound = Scene.Bounds[Index];
            const double X = Bound.Point.X - Aim.X;
            const double Y = Bound.Point.Y - Aim.Y;
            const double Z = Bound.Point.Z - Aim.Z;
            const double Forward = X * Cos + Y * Sin;
            const double Side = Y * Cos - X * Sin;
            const double Height = Forward * Rise + Z * Flat;
            const double DepthOffset = Forward * Flat - Z * Rise;
            const double Need = std::max((std::abs(Side) + Bound.Radius) / Wide,
                                         (std::abs(Height) + Bound.Radius) / Tall);
            Range = std::max(Range, Need + Bound.Radius - DepthOffset);
        }
        return Range;
    }
};

bool ClearOrbit(const FLumeFrame& Terrain, const FView& View, FPoint Eye)
{
    // Reject a placement that would force the stage to tilt the horizon.
    for (int Index = 2; Index <= 36; ++Index)
    {
        const double U = Index / 36.;
        const auto Point = Between(View.Aim, Eye, U);
        const double Margin = std::min(45., .115 * View.Radius + U * 19.);
        if (Point.Z <= Terrain.Surface(Point.X, Point.Y) + Margin) return false;
    }
    return true;
}

bool Blocks(FPoint Eye, FPoint Point, FPoint Obstacle, double Radius)
{
    const double Length2 = LengthSquared(Point, Eye);
    if (Length2 < 1.) return true;
    const double T = ((Obstacle.X - Point.X) * (Eye.X - Point.X) +
        (Obstacle.Y - Point.Y) * (Eye.Y - Point.Y) + (Obstacle.Z - Point.Z) * (Eye.Z - Point.Z)) / Length2;
    return T >= 0. && T < 1. && LengthSquared(Obstacle, Between(Point, Eye, T)) < Radius * Radius;
}

bool ClearRibs(const FPatientInput& Input, const FScene& Scene, FPoint Eye, FPoint Point)
{
    const double Range = std::sqrt(LengthSquared(Eye, Point));
    for (int Slot = 1; Slot <= Input.Now.materials.count; ++Slot)
    {
        const auto* Piece = FindPiece(Input.Now, Slot);
        if (!Piece || Piece == Scene.Focus.Piece || !std::isfinite(Piece->angle)) continue;
        const FPoint Pivot{Cm * Piece->x, Cm * Piece->y, 0.};
        const double Reach = Range + Cm * (Piece->half + Piece->width);
        if (!Pivot.InSea() || LengthSquared(Pivot, Point) > Reach * Reach) continue;
        // Three conservative samples of the arch, as in the wildlife lens.
        const bool Joined = Piece->links[0] || Piece->links[1] || Piece->links[2];
        const double Height = Piece->owner ? 40. : (Joined ? .5 * Cm * Piece->half : 6.);
        for (double U : {-.65, 0., .65})
        {
            auto Rib = Along(Pivot, Piece->angle, Cm * Piece->half * U);
            Rib.Z = Input.Frame.Surface(Rib.X, Rib.Y) + Height * (1. - U*U);
            if (Blocks(Eye, Point, Rib, .46 * Cm * Piece->width)) return false;
        }
    }
    return true;
}

// Conservative sight lines, not a claim about individual rendered pixels.
bool ClearShot(const FPatientInput& Input, const FScene& Scene, const FView& View)
{
    const FOrbit Orbit(View, Input);
    if (Orbit.Required(View.Aim, Scene) > View.Distance) return false;
    const auto Eye = Orbit.Eye(View);
    if (!ClearOrbit(Input.Frame, View, Eye)) return false;
    for (int Index = 0; Index < Scene.Count; ++Index)
    {
        const auto& Bound = Scene.Bounds[Index];
        if (!Bound.CheckSight) continue;
        for (int Step = 1; Step < 32; ++Step)
        {
            const auto Point = Between(Bound.Point, Eye, Step / 32.);
            if (Point.Z <= Input.Frame.Surface(Point.X, Point.Y)) return false;
        }
        // A passing animal may cover a place. Never chase it or move the
        // fixed view to see through it.
        if (!Scene.Focus.Piece && !Scene.Focus.Body) continue;
        if (!ClearRibs(Input, Scene, Eye, Bound.Point)) return false;
        for (int I = 0; I < Input.Now.count; ++I)
        {
            const auto& Body = Input.Now.actors[I];
            if (Body.id == Bound.Body || Body.birthTick > Input.Now.tick || !ValidBody(Body)) continue;
            const auto Middle = Centre(Input.Frame, Body);
            if (LengthSquared(Middle, Eye) < Cm * Cm * Body.radius * Body.radius) return false;
            if (Blocks(Eye, Bound.Point, Middle, .72 * Cm * Body.radius)) return false;
        }
    }
    return true;
}

FDirection Choose(const FPatientInput& Input, const FScene& Scene, const FView& Last, EFraming Kind)
{
    const auto& Focus = Scene.Focus;
    const bool Place = !Focus.Piece && !Focus.Body;
    const double Radius = Focus.Radius;
    const double Bearing = Focus.Body ? Focus.Body->angle / Radians :
        (Focus.Piece ? Focus.Piece->angle / Radians : Last.Heading - 90.);
    const double Side = std::sin((Last.Heading - Bearing) * Radians) < 0. ? -1. : 1.;
    const double Profile = Bearing + 90. * Side;
    const double Bank = Input.Now.level == 256 ? 49. : 27.;
    const double Height = Place ? 52. : Bank;
    FDirection Best{EDirection::Hold, Last};
    double Lowest = 1.e9;
    const auto Try = [&](double Heading, double Altitude, EFraming Framing)
    {
        const bool Wide = Framing == EFraming::Wide;
        const bool Action = Framing == EFraming::Action;
        const double Arc = std::remainder(Heading - Last.Heading, 360.);
        const double Range = Place ? 4.5 : (Wide ? 29. : (Action ? 8. : 14.));
        FView View{Focus.Aim, Range * Radius, Last.Heading + Arc, Altitude, Wide ? 69. : 57.,
            0., Place ? .25 * Radius : Radius, Wide ? EShot::Aerial : EShot::Close};
        if (Wide && Input.Speed >= 3.) View.Distance = std::max(View.Distance, 4200.);
        const FOrbit Orbit(View, Input);
        View.Distance = std::max(View.Distance, 1.10 * Orbit.Required(View.Aim, Scene));
        if (View.Distance > 28000. || !View.Valid() || !ClearShot(Input, Scene, View)) return;
        const double Turn = std::abs(Arc) / 90.;
        const double Facing = (View.Heading - Bearing) * Radians;
        const double Cross = std::sin(Facing) * Side < 0. ? 1. : 0.;
        const double Travel = std::abs(std::log(View.Distance / Last.Distance));
        const double EndOn = Focus.Piece ?
            std::abs(std::cos(View.Heading * Radians - Focus.Piece->angle)) * Orbit.Flat : 0.;
        const double Cost = .42 * Turn + .18 * Travel + .012 * std::abs(Altitude - Last.Altitude) +
            (Place ? 0. : .95 * std::abs(std::cos(Facing)) + Cross) + 1.2 * EndOn;
        if (Cost + .08 >= Lowest) return;
        Lowest = Cost;
        Best = {EDirection::Cut, View, Framing, Scene.Peer, true};
    };
    if (Kind != EFraming::Wide)
    {
        Try(Last.Heading, Height, Kind);
        Try(Profile, Height, Kind);
        Try(Last.Heading + 36., Height + 12., Kind);
        Try(Last.Heading - 36., Height + 12., Kind);
    }
    if (!Best.Visible)
    {
        Try(Last.Heading, 71., EFraming::Wide);
        Try(Profile, 74., EFraming::Wide);
        Try(Profile + 180., 76., EFraming::Wide);
    }
    return Best;
}

EFraming Desired(const FPatientInput& Input, bool Active)
{
    if (Input.Speed >= 3.) return EFraming::Wide;
    return Active ? EFraming::Action : EFraming::Establishing;
}
}

FDirection FPatientCamera::Compose(const FPatientInput& Input, const FPatientTarget& Target,
                                    const FView& Presented, EMode Mode)
{
    FFocus Focus;
    if (Mode == EMode::Still || Input.ReducedMotion || !Presented.Valid() ||
        !Current(Input, Target) || !Focus.Resolve(Input, Target))
        return {EDirection::Hold, Presented};
    FScene Scene{Focus};
    Scene.Gather(Input);
    return Choose(Input, Scene, Presented, Desired(Input, Scene.Action));
}

bool FPatientCamera::Start(const FPatientInput& Input, const FPatientTarget& Target)
{
    FFocus Focus;
    if (!Current(Input, Target) || !Focus.Resolve(Input, Target)) return false;
    *this = {};
    Subject = Target;
    Status = EPatientState::Watching;
    Rules = Input.Frame.Rules;
    Seed = Input.Now.seed;
    LastTick = Input.Now.tick;
    HeldSlot = Focus.Body ? Focus.Body->holding : 0;
    Holder = Focus.Piece ? Focus.Piece->owner : 0;
    return true;
}

FDirection FPatientCamera::Direct(const FPatientInput& Input, const FView& Presented, double WallSeconds)
{
    FDirection Result{EDirection::Hold, Presented, Shot.Framing, Shot.Companion, Shot.Visible};
    if (!Current(Input, Subject) || Input.Frame.Rules != Rules || Input.Now.seed != Seed ||
        Input.Now.tick < LastTick || !Presented.Valid() || !(WallSeconds >= 0. && std::isfinite(WallSeconds)))
    {
        Status = EPatientState::Stale;
        Result.Visible = false;
        return Result;
    }
    LastTick = Input.Now.tick;
    FFocus Focus;
    if (!Focus.Resolve(Input, Subject))
    {
        Status = EPatientState::Lost;
        Result.Visible = false;
        return Result;
    }
    // A paused inspection cannot spend the dwell budget. Ownership and
    // identity checks still precede it, even between composition reviews.
    const double Elapsed = Input.Paused ? 0. : WallSeconds;
    Dwell += Elapsed;
    UntilReview -= Elapsed;
    Activity = std::max(0., Activity - Elapsed);
    Rest = std::max(0., Rest - Elapsed);
    const int CurrentSlot = Focus.Body ? Focus.Body->holding : 0;
    const int CurrentOwner = Focus.Piece ? Focus.Piece->owner : 0;
    if ((HeldSlot && HeldSlot != CurrentSlot) || (Holder && Holder != CurrentOwner))
    {
        Rest = ReleaseHold;
        UntilReview = 0.;
    }
    HeldSlot = CurrentSlot;
    Holder = CurrentOwner;
    if (Rest > 0. || (Input.Paused && !First)) return Result;

    // Pan only. Heading, altitude and optics live for the entire shot.
    // Use wall time, not playback speed, to limit the approach after a hitch.
    if (!First && Subject.Kind != EPatientSubject::Place)
    {
        const double Lag = LengthSquared(Presented.Aim, Focus.Aim);
        const double DeadZone = .008 * Presented.Distance;
        if (Lag > DeadZone * DeadZone && Elapsed > 0.)
        {
            const double Weight = 1. - std::exp(-6. * std::min(Elapsed, .12));
            Result.View.Aim = Between(Presented.Aim, Focus.Aim, Weight);
            Result.Change = EDirection::Track;
        }
    }
    if (UntilReview > 0.)
    {
        if (Result.Change == EDirection::Track &&
            !ClearOrbit(Input.Frame, Result.View, FOrbit(Result.View, Input).Eye(Result.View)))
            return {EDirection::Hold, Presented, Shot.Framing, Shot.Companion, false};
        return Result;
    }
    UntilReview = ReviewSeconds;
    FScene Scene{Focus};
    Scene.Gather(Input);
    if (Scene.Action) Activity = ActionHold;
    const EFraming Kind = Desired(Input, Activity > 0.);
    const bool Usable = !First && ClearShot(Input, Scene, Result.View);
    if (Usable)
    {
        Shot.Companion = Scene.Peer;
        Result.Companion = Scene.Peer;
        const double Hold = Shot.Framing == EFraming::Action ? ActionHold : EstablishingHold;
        // Never spend an expired dwell timer on the very tick of contact.
        if (Scene.Contact || Shot.Framing == Kind || Dwell < MinimumHold ||
            (Kind != EFraming::Wide && Dwell < Hold))
            return Result;
    }
    // If a shot becomes unusable, favour a wider angle over a sequence
    // of tight cuts. Otherwise a change needs a different reason to frame.
    const auto Next = Choose(Input, Scene, Presented, !First && !Usable ? EFraming::Wide : Kind);
    if (!Next.Visible)
    {
        Status = EPatientState::OutOfView;
        return Next;
    }
    if (Usable && Next.Framing == Shot.Framing) return Result;
    First = false;
    Dwell = 0.;
    Shot = Next;
    return Shot;
}
}
