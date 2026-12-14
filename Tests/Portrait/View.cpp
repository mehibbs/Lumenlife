// Real constructor, mantle grids, fins and trails. Count swept tubes at their
// centreline. No Unreal upload, rasterisation, camera, audio or save files.
#include "PortraitMath.h"
#include "LumenCore.h"
#include "LumeFrame.h"
#include "LumeRings.h"
#include "WithinReachGrip.h"
#ifndef REFERENCE
#include "LumePortrait.h"
#endif

inline FVector operator*(double Scale, FVector Direction)
{
    return Direction*Scale;
}

struct FProcMeshTangent
{
    FVector TangentX;
    FProcMeshTangent(FVector Direction, bool) : TangentX(Direction) {}
};

struct FLayer
{
    TArray<FVector> Points, Normals, Tissue;
    TArray<FProcMeshTangent> Tangents;
    TArray<FLinearColor> Colours;
    TArray<int> Marks;
    TArray<FVector> Tips;
    int TubeVertices=0;

    void Grid(int Start, int Sides, int Rows, bool Poles = false)
    {
        assert(Points.Num()==Start+(Sides+1)*(Rows+1));
        if(!Poles && Sides<=2 && Tissue[Start].X==0) Marks.Add(Start);
        if(!Poles && Tissue[Start].X==1)
        {
            const int End=Points.Num()-1;
            Tips.Add((Points[End]+Points[End-Sides])*.5);
        }
    }
    void Push(FVector P, FVector N, FVector T, FLinearColor Colour, float, float, float Part=0, float Mask=0)
    {
        assert(std::isfinite(P.Size()+N.Size()+T.Size()+Colour.A));
        Points.Add(P);
        Normals.Add(N);
        Tangents.Emplace(T,false);
        Colours.Add(Colour);
        Tissue.Emplace(Part,Mask);
    }
};

struct FJoint
{
    FVector P;
    float Radius;
    FLinearColor Colour;
};

static void Tendril(FLayer& Layer, const FJoint* Joints, int Count, int Sides)
{
    for(int I=0; I<Count; ++I)
    {
        assert(std::isfinite(Joints[I].P.Size()) && Joints[I].Radius>0);
    }
    Layer.TubeVertices+=Count*(Sides+1);
}

namespace LumeAnatomy
{
    using LumeRings::FRingSample;
    using LumeRings::UnitRing;
    using LumeRings::Tau;
#include "Geometry.inl"
}

struct FMesh
{
    FLayer Skin, Glass, Glow, Eye;
    int Vertices() const
    {
        int Total=0;
        for(const auto* Layer : {&Skin,&Glass,&Glow,&Eye})
        {
            Total+=Layer->Points.Num()+Layer->TubeVertices;
        }
        return Total;
    }
};

static FLumeFrame Sample(void* World)
{
    auto Snapshot=std::make_unique<LLPicture>();
    ll_view(World,Snapshot.get());
    const auto& Picture=*Snapshot;
    assert(Picture.count>0);
    const auto& Actor=Picture.actors[0];
    FLumeFrame Frame;
    Frame.Rules=LL_RULE_WILD;
    Frame.bWild=true;
    Frame.Seed=Picture.seed;
    Frame.Epoch=Picture.epoch;
    Frame.Time=Picture.tick/16.f;
    Frame.Tick=Picture.tick;
    Frame.Level=Picture.level;
    Frame.Daylight=Picture.daylight;
    Frame.Height.resize(181*118);
    ll_map(World,Frame.Height.data());
    Frame.Bodies.resize(1);
    auto& Body=Frame.Bodies.front();
    Body.Id=Actor.id;
    Body.Birth=Actor.birthTick;
    Body.Parent=Actor.parent;
    Body.Pairs=Actor.pairs;
    Body.Position=FVector(Actor.x,Actor.y,0)*10;
    Body.Position.Z=Frame.Surface(Body.Position.X,Body.Position.Y);
    Body.Velocity=FVector(Actor.vx,Actor.vy,0)*10;
    Body.Radius=Actor.radius*10;
    Body.Angle=Actor.angle;
    Body.Ground=Actor.ground;
    Body.Stride=Actor.stride;
    Body.Energy=Actor.energy;
    Body.Juvenile=Actor.juvenile;
    Body.Fang=Actor.fang;
    Body.Plate=Actor.plate;
    Body.Veil=Actor.veil;
    Body.Burst=Actor.burst;
    Body.Rot=Actor.rot;
    Body.Signal=Actor.signal;
    Body.Flash=Actor.flash;
    Body.TrailCount=Actor.trailCount;
    for(int I=0; I<Actor.trailCount; ++I)
    {
        Body.Trail[I]=FVector2D(Actor.trail[I][0]*10,Actor.trail[I][1]*10);
    }
    std::copy_n(Actor.gene,std::size(Actor.gene),Body.Traits);
    std::copy_n(Actor.motor,std::size(Actor.motor),Body.Motor);
    std::copy_n(Actor.memory,std::size(Actor.memory),Body.Memory);
    return Frame;
}

#ifndef REFERENCE
using namespace LumePortrait;

static void Identity()
{
    const FLife Founder{LL_RULE_WILD,709,1,1,-31};
    assert(Founder.Pigment()==0x97123286u);
    auto Pattern=FPattern::From(Founder);
    assert(Pattern.Mark==EMark::Crescents);
    bool Seen[3]={};
    // Include both flanks and the outer edges of each band. Drawing samples
    // the surrounding triangles, so neither coordinate may reach a pole/seam.
    for(int Serial=1; Serial<=256; ++Serial)
    {
        Pattern=FPattern::From({LL_RULE_WILD,709,1,Serial,-31});
        Seen[int(Pattern.Mark)]=true;
        for(int Step=0; Step<=18; ++Step)
        for(bool Second : {false,true})
        {
            const auto Left=Pattern.Band(-1,Second,Step/18.f);
            const auto Right=Pattern.Band(1,Second,Step/18.f);
            assert(std::abs(Left.U+Right.U-1.f)<1.e-6f);
            assert(std::abs(Left.V-Right.V)<.015f);
            for(auto Band : {Left,Right})
            {
                assert(Band.U>0 && Band.U<1 && Band.HalfWidth>0);
                assert(Band.V>Band.HalfWidth && Band.V+Band.HalfWidth<1);
            }
        }
    }
    assert(Seen[0] && Seen[1] && Seen[2]);
    std::puts("PASS versioned founder, three bilateral patterns, UV bounds for 256 fixture keys");
}

static void Stroke()
{
    FLumeBody Body;
    Body.Radius=100;
    Body.TrailCount=3;
    Body.Trail[2]=FVector2D(-80,40);
    Body.Trail[1]=FVector2D(-40,20);
    Body.Motor[0]=1;
    const auto At=[&](float Seconds)
    {
        return FStroke::At(Body,Seconds,FVector(0,1,0),.35f);
    };
    const auto Still=At(10.0625f);
    assert(Still.Drive==0 && Still.Wake==0);
    Body.Velocity=FVector(400,0,0);
    const auto Moving=At(10.0625f);
    assert(Moving.Phase==Still.Phase && Moving.Drive==1);
    assert(std::abs(Moving.Wake-.3f)<1.e-6f);
    Body.TrailCount=2;
    assert(At(10).Wake==0);
    Body.Ground=1;
    assert(At(10).Drive==0);
    Body.Ground=0;
    Body.Traits[0]=1;
    assert(At(10.0625f).Phase>Moving.Phase);
    std::puts("PASS rest, fractional trail, missing history, ground and speed-dependent cadence");
}

static float Luma(FLinearColor C, float Exposure)
{
    return std::min(1.f,Exposure*(.2126f*C.R+.7152f*C.G+.0722f*C.B));
}

// Clip away one flank and the head in local space. This checks the geometry
// and pre-shader pigment only. It cannot score a viewer or lit visibility.
static void Marks(const LumeAnatomy::FShape& Shape)
{
    const auto& Glass=Shape.Glass;
    assert(Glass.Marks.Num()==4);
    const int Stride=Shape.Detail ? 3 : 2;
    const int Steps=Shape.Detail==2 ? 9 : (Shape.Detail ? 6 : 3);
    for(float Sign : {-1.f,1.f})
    {
        bool Visible=false;
        for(int Start : Glass.Marks)
        for(int Step=1; Step<Steps; ++Step)
        {
            const int I=Start+Stride*Step;
            const FVector Local=Glass.Points[I]-Shape.Centre;
            if((Local|Shape.Axes.Y)*Sign<=0 || (Local|Shape.Axes.X)>0) continue;
            Visible=true;
            assert((Glass.Points[I+1]-Glass.Points[I]).Size()>.01*Shape.R);
            for(float Exposure : {.5f,2.f})
            {
                assert(Luma(Glass.Colours[I+1],Exposure)-Luma(Glass.Colours[I],Exposure)>.35f);
            }
        }
        assert(Visible);
    }
}

static void Reacquire(FLumeFrame Frame)
{
    FCacheEntry Cache;
    Frame.Time+=.5f/16;
    const FLumeFrame Saved=Frame;
    const auto Draw=[&](int Detail)
    {
        FMesh Mesh;
        const auto& Body=Frame.Bodies.front();
        LumeAnatomy::FShape Shape(Body,Frame,Mesh.Skin,Mesh.Glass,Mesh.Glow,Mesh.Eye,Detail);
        Shape.Emit(Cache);
        const FLife Expected{Frame.Rules,Frame.Seed,Frame.Epoch,Body.Id,Body.Birth};
        const auto Fresh=FPattern::From(Expected);
        assert(Cache.Life==Expected && Shape.Pattern.Mark==Fresh.Mark);
        assert(Shape.Pattern.Phase==Fresh.Phase && Shape.Pattern.Span==Fresh.Span);
        Marks(Shape);
        return Mesh.Glass.Points;
    };
    const auto Original=Draw(2);
    const auto Life=Cache.Life;
    const auto AssertSame=[&](const TArray<FVector>& Points)
    {
        assert(Points.Num()==Original.Num());
        for(int I=0; I<Points.Num(); ++I) assert((Points[I]-Original[I]).Size()==0);
    };
    Frame.Focus=Life.Serial;
    Frame.Daylight=1.f-Frame.Daylight;
    Frame.Bodies.front().Colour=FLinearColor::Black;
    AssertSame(Draw(2));
    // Synthetic twins share a parent, body, time and colour. Swap the same
    // cache slot through different lives and worlds, then seek back.
    Frame.Bodies.front().Parent=99;
    const auto Twin=Draw(1);
    Frame.Bodies.front().Id++;
    const auto Sibling=Draw(1);
    assert(Cache.Life.Pigment()!=Life.Pigment());
    assert(Twin.Num()==Sibling.Num());
    bool Different=false;
    for(int I=0; I<Twin.Num(); ++I)
    {
        if((Twin[I]-Sibling[I]).Size()>1.) Different=true;
    }
    assert(Different);
    for(int Change=0; Change<4; ++Change)
    {
        Frame=Saved;
        if(Change==0) ++Frame.Epoch;
        if(Change==1) ++Frame.Seed;
        if(Change==2) ++Frame.Bodies.front().Birth;
        if(Change==3) Frame.Rules=LL_RULE_SOCIAL;
        Draw(0);
        assert(Cache.Life.Pigment()!=Life.Pigment());
    }
    Frame=Saved;
    Frame.Tick+=16;
    Frame.Time+=1.f;
    Frame.Bodies.front().Juvenile=0;
    Frame.Bodies.front().Radius*=1.25f;
    Draw(0);
    assert(Cache.Life==Life);
    Frame.Bodies.clear();
    assert(!Frame.Get(Life.Serial));
    Frame=Saved;
    Cache={};
    AssertSame(Draw(2));
    std::puts("PASS focus, twins, slot reuse, wrong origin, growth, absent body and fractional frame restore");
}

static void Fan()
{
    FLumeFrame Frame;
    Frame.bWild=true;
    Frame.Rules=LL_RULE_WILD;
    Frame.Seed=709;
    Frame.Epoch=1;
    Frame.Tick=3200;
    Frame.Time=Frame.Tick/16.f;
    FLumeBody Body;
    Body.Id=1;
    Body.Radius=100;
    Body.Birth=-31;
    Body.Velocity=FVector(400,0,0);
    FCacheEntry Cache;
    const auto Tips=[&](int Detail)
    {
        FMesh Mesh;
        LumeAnatomy::FShape Shape(Body,Frame,Mesh.Skin,Mesh.Glass,Mesh.Glow,Mesh.Eye,Detail);
        Shape.Emit(Cache);
        Marks(Shape);
        auto& Ends=Mesh.Glass.Tips;
        assert(Ends.Num()==(Detail ? 6 : 4));
        for(auto& Tip : Ends)
        {
            const FVector Local=(Tip-Shape.Centre)/Shape.R;
            Tip=FVector(Local|Shape.Axes.X,Local|Shape.Axes.Y,Local|Shape.Axes.Z);
        }
        return Ends;
    };
    double Minimum=10, Maximum=0;
    for(int Step=0; Step<=48; ++Step)
    {
        Frame.Tick=3200+Step;
        Frame.Time=(Frame.Tick+.5f)/16.f;
        const auto Low=Tips(0);
        for(int Detail : {1,2})
        {
            const auto Full=Tips(Detail);
            for(int Side=0; Side<2; ++Side)
            {
                assert((Low[2*Side]-Full[3*Side]).Size()<1.e-6);
                assert((Low[2*Side+1]-Full[3*Side+2]).Size()<1.e-6);
            }
        }
        const double Width=Low[2].Y-Low[0].Y;
        Minimum=std::min(Minimum,Width);
        Maximum=std::max(Maximum,Width);
    }
    assert(Maximum-Minimum>.5);
    Body.Velocity=FVector::ZeroVector;
    const auto Rest=Tips(0);
    Frame.Tick+=12;
    Frame.Time+=.75f;
    const auto Later=Tips(2);
    // Allow shoulder breathing with the body. The fan itself stays folded.
    assert(std::abs((Rest[2].Y-Rest[0].Y)-(Later[3].Y-Later[0].Y))<.03);
    Body.Veil=1;
    const auto Broad=Tips(0);
    Body.Veil=0;
    Body.Burst=1;
    const auto Narrow=Tips(0);
    assert(Broad[2].Y-Narrow[2].Y>.15);
    std::puts("PASS 49 fractional poses across details, moving and resting fan, veil and burst outlines");
}
#endif

static void Replay(unsigned Seed)
{
    std::vector<uint8> World(ll_size());
    ll_init_wild(World.data(),Seed);
#ifndef REFERENCE
    LumePortrait::FCacheEntry Cache;
#endif
    for(int Tick : {277,278,2400,2880})
    {
        ll_step(World.data(),Tick-ll_tick(World.data()));
        const auto Checkpoint=World;
        const auto Frame=Sample(World.data());
#ifndef REFERENCE
        if(Tick==277) Reacquire(Frame);
#endif
        const auto& Body=Frame.Bodies.front();
        for(int Detail : {0,1,2})
        {
            FMesh Mesh;
            LumeAnatomy::FShape Shape(Body,Frame,Mesh.Skin,Mesh.Glass,Mesh.Glow,Mesh.Eye,Detail);
#ifdef REFERENCE
            Shape.Emit();
#else
            Shape.Emit(Cache);
            Marks(Shape);
            auto Restored=Checkpoint;
            const auto Loaded=Sample(Restored.data());
            FCacheEntry Cold;
            FMesh Again;
            LumeAnatomy::FShape Copy(Loaded.Bodies.front(),Loaded,Again.Skin,Again.Glass,Again.Glow,Again.Eye,Detail);
            Copy.Emit(Cold);
            assert(Cold.Life==Cache.Life && Restored==Checkpoint);
            assert(Again.Glass.Points.Num()==Mesh.Glass.Points.Num());
            for(int I=0; I<Mesh.Glass.Points.Num(); ++I)
            {
                assert((Again.Glass.Points[I]-Mesh.Glass.Points[I]).Size()==0);
            }
#endif
            const auto Throat=Shape.At(1.06f*Shape.L,0.,-.09f);
            std::printf("anchor %u %d %d %d %d %d %08x %08x %a %a %a %a %a %a %a\n",
                Seed,Tick,Frame.Epoch,Body.Id,Body.Birth,Detail,ll_hash(World.data()),ll_tide_hash(World.data()),
                Shape.R,Shape.Centre.X,Shape.Centre.Y,Shape.Centre.Z,Throat.X,Throat.Y,Throat.Z);
            std::printf("vertices %d\n",Mesh.Vertices());
        }
        assert(World==Checkpoint);
    }
}

int main()
{
#ifndef REFERENCE
    Identity();
    Stroke();
    Fan();
#endif
    Replay(709);
    Replay(71003);
#ifndef REFERENCE
    std::puts("PASS native copies unchanged and all glass grid points identical on cold restore");
#endif
}
