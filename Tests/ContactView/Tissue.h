#pragma once

// Capture the centres of the actual exchange mesh primitives.
using FAnchors=TArray<FAnchor>;
static float Fraction(float Value)
{
    return Value-std::floor(Value);
}

static void Oval(FLayer& Layer, FVector Point, FAxes, FVector Radius,
                 FLinearColor Bottom, FLinearColor, int, int)
{
    assert(std::isfinite(Point.Size()) && Radius.Size()>0);
    Layer.Push(Point,{},{},Bottom,0,0,0);
}

#include "Travel.inl"

static void AtAge(FLumeFrame& Frame, float Age)
{
    Frame.Time=Frame.Beats.front().Tick/16.f+Age;
    Frame.Tick=FMath::FloorToInt(Frame.Time*16);
}

static bool Quiet(const FResponse& Response)
{
    return !Response.Digest && !Response.Swallow && !Response.Cradle && !Response.Recoil &&
        !Response.Arrival.Amount && !Response.Departure.Amount && !Response.Opening.Amount;
}

static void Surface(const FResponse& Response, int Sides, int Rows)
{
    FLayer Film;
    const FLinearColor Base(.02f,.04f,.06f,.23f);
    const int Start=3;
    const int Count=(Rows+1)*(Sides+1);
    Film.Colours.assign(Start+Count+1,Base);
    Response.Illuminate(Film,Start,Sides,Rows);
    const auto Delta=[&](int Index)
    {
        const auto Colour=Film.Colours[Index]-Base;
        return std::abs(Colour.R)+std::abs(Colour.G)+std::abs(Colour.B);
    };
    assert(!Delta(Start-1) && !Delta(Start+Count));
    int Changed=0;
    for(int Row=0; Row<=Rows; ++Row)
    {
        const int First=Start+Row*(Sides+1);
        for(int Column=0; Column<=Sides; ++Column)
        {
            assert(Delta(First+Column)==Delta(First+Sides-Column));
            if(Delta(First+Column)>.02f) ++Changed;
        }
    }
    assert(Changed>0 && Changed<Count/2);
}

static void CheckTissue()
{
    FLumeBody Parent,Child;
    Parent.Id=11;
    Child.Id=12;
    Child.Parent=11;
    Child.Birth=160;
    const FAnchor Source{11,{0,0,0},{100,0,0},100,0};
    const FAnchor Target{12,{400,0,0},{500,0,0},65,0};
    const FAnchors Anchors{{Source,Target}};
    FLumeFrame Frame;
    Frame.Beats.push_back({160,LL_GIVE,11,12,{},5});
    AtAge(Frame,-.015625f);
    assert(Quiet(FResponse(Frame,Parent)) && Quiet(FResponse(Frame,Child)));
    AtAge(Frame,.125f);
    const FResponse Giving(Frame,Parent);
    assert(Giving.Departure.Amount>0 && !Giving.Digest && Quiet(FResponse(Frame,Child)));
    FLayer Glass,Glow;
    Exchanges(Glass,Glow,Frame,Anchors);
    assert(Glow.Points.size()==3 && Glow.Points[1].X<100);
    AtAge(Frame,.90f);
    Glow={};
    Exchanges(Glass,Glow,Frame,Anchors);
    assert(Glow.Points[1].X==Target.Centre.X);
    AtAge(Frame,1.f);
    const FResponse Arrived(Frame,Child);
    assert(Arrived.Arrival.Amount>0 && !Arrived.Digest);
    AtAge(Frame,1.22f);
    const FResponse Filled(Frame,Child);
    assert(Filled.Arrival.V<Arrived.Arrival.V && Filled.Digest>0);
    Frame.Beats.push_back({160,LL_BUD,12,11,{},30});
    AtAge(Frame,.125f);
    const FResponse Both(Frame,Parent);
    assert(Both.Opening.Amount>0 && Both.Departure.Amount>0);
    assert(FResponse(Frame,Child).Opening.Amount>0);
    Surface(Both,10,6);
    Surface(Both,22,13);
    Surface(Both,62,36);
    Surface(Arrived,16,6);
    Surface(Arrived,34,14);
    Surface(Arrived,104,36);
    std::puts("PASS gift direction, delayed credit, simultaneous bud, local bilateral mantle colour on six grids");

    Frame.Beats.assign({{160,LL_TAKE,11,12,{},4},{160,LL_PURSUIT,12,11,{},3}});
    AtAge(Frame,.125f);
    assert(FResponse(Frame,Parent).Recoil>0 && FResponse(Frame,Child).Recoil>0);
    AtAge(Frame,.7f);
    const FResponse Return(Frame,Parent);
    assert(Return.Arrival.Amount>0 && Return.Recoil>0);
    assert(FResponse(Frame,Child).Arrival.Amount>0);
    Frame.Beats.assign({{160,LL_SHARE,11,12,{},8}});
    AtAge(Frame,.65f);
    assert(FResponse(Frame,Parent).Swallow>0 && FResponse(Frame,Child).Swallow>0);
    AtAge(Frame,1.f);
    assert(FResponse(Frame,Parent).Digest>0 && !FResponse(Frame,Child).Digest);
    Frame.Beats.assign({{160,LL_FEED,11,0,{},0}});
    assert(!FResponse(Frame,Parent).Digest && !FResponse(Frame,Parent).Arrival.Amount);
    Frame.Beats.front().Value=6;
    AtAge(Frame,.72f);
    const auto Throat=FResponse(Frame,Parent).Arrival;
    AtAge(Frame,.94f);
    assert(Throat.Amount>0 && Throat.U<FResponse(Frame,Parent).Arrival.U);
    AtAge(Frame,.72f);
    assert(FResponse(Frame,Parent).Arrival.U==Throat.U);
    AtAge(Frame,2.f);
    assert(Quiet(FResponse(Frame,Parent)));
    Frame.Beats.assign({{160,LL_LOSS,11,12,{35,5,0},1}});
    AtAge(Frame,0.f);
    Glow={};
    Remnants(Glass,Glow,Frame,{-100,0,0},{1,0,0});
    assert(Glow.Points.Num()==14 && Quiet(FResponse(Frame,Child)));
    assert(std::abs(Glow.Points.front().X-73)<.001);
    AtAge(Frame,1.5f);
    Glow={};
    Remnants(Glass,Glow,Frame,{-100,0,0},{1,0,0});
    assert(Glow.Points.IsEmpty());
    std::puts("PASS reciprocal losses, pearl contacts, zero credit, rewind and death at the final position");
}

#ifdef RECORDED_EVENTS
static void Sweep(unsigned Seed, int Tick, int Holder, int Reed, LLShoreLight Light,
                  unsigned WorldHash, unsigned TideHash, bool Hit)
{
    std::vector<uint8> State(ll_size());
    assert(ll_init_rules(State.data(),Seed,LL_RULE_WORKING_SHORE_V1));
    ll_step(State.data(),Tick-1);
    const auto Same=[&](const LLShoreLight& Key)
    {
        return Key.slot==Light.slot && Key.born==Light.born && Key.generation==Light.generation;
    };
    LLShoreLight Key{};
    float X,Y,AfterX,AfterY;
    assert(ll_shore_light(State.data(),Light.slot,&Key,&X,&Y) && Same(Key));
    auto Step=std::make_unique<LLShoreTick>();
    assert(ll_shore_step(State.data(),Step.get()) && Step->scope.complete && Step->scope.tick==Tick);
    assert(ll_hash(State.data())==WorldHash && ll_tide_hash(State.data())==TideHash);
    assert(ll_shore_light(State.data(),Light.slot,&Key,&AfterX,&AfterY) && Same(Key));
    assert((AfterX!=X || AfterY!=Y)==Hit);
    bool Held=false, Moved=false;
    for(int I=0; I<Step->hauls; ++I)
    {
        const auto& Haul=Step->haul[I];
        if(Haul.holder==Holder && Haul.reed.slot==Reed && Haul.release==LL_SHORE_HELD) Held=true;
    }
    for(int I=0; I<Step->effects; ++I)
    {
        const auto& Effect=Step->effect[I];
        if(Same(Effect.light) && Effect.holder==Holder && Effect.reed.slot==Reed) Moved=true;
    }
    assert(Held && Moved==Hit);
    auto Picture=std::make_unique<LLPicture>();
    for(int Offset : {0,1})
    {
        if(Offset)
        {
            assert(ll_shore_step(State.data(),Step.get()) && Step->scope.complete);
            bool Eaten=false;
            for(int I=0; I<Step->meals; ++I)
            {
                const auto& Meal=Step->meal[I];
                if(Same(Meal.light) && Meal.eater==Holder) Eaten=true;
            }
            assert(Eaten==Hit);
        }
        const auto Saved=State;
        ll_view(State.data(),Picture.get());
        FLumeFrame Frame;
        FLumeBody Body;
        Body.Id=Holder;
        // Isolate this tick's mouth events from any unrelated earlier light.
        for(int I=0; I<Picture->numBeats; ++I)
        {
            const auto& Beat=Picture->beats[I];
            if(Beat.tick==Tick+Offset && Beat.kind==LL_FEED && Beat.a==Holder)
                Frame.Beats.push_back({Beat.tick,Beat.kind,Beat.a,Beat.b,{},Beat.value});
        }
        Frame.Tick=Tick+Offset+16;
        Frame.Time=Frame.Tick/16.f;
        const FResponse Response(Frame,Body);
        if(Hit && Offset) assert(Response.Digest>0);
        else assert(Quiet(Response));
        assert(Saved==State);
        std::printf("PASS sea %u tick %d #%d reed %d light %d push %d meal %d native %08x %08x\n",
            Seed,Tick+Offset,Holder,Reed,Light.slot,int(!Offset && Moved),Frame.Beats.Num(),
            ll_hash(State.data()),ll_tide_hash(State.data()));
    }
}

static void RecordedEvents()
{
    // Frozen Working Shore examples in ReedSession, including allocation keys.
    Sweep(71002,13315,122,63,{281,12353,8},2976901230u,1975200785u,false);
    Sweep(71028,23838,302,51,{172,23526,18},3203702752u,522732108u,true);
}
#endif
