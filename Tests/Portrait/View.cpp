// Real constructor, mantle grids, fins and trails. Count swept tubes at their
// centreline. No Unreal upload, rasterisation, camera, audio or save files.
#include "PortraitMath.h"
#include "LumenCore.h"
#include "LumeFrame.h"
#include "LumeRings.h"
#include "WithinReachGrip.h"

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
    int TubeVertices=0;

    void Grid(int Start, int Sides, int Rows, bool = false) const
    {
        assert(Points.Num()==Start+(Sides+1)*(Rows+1));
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

static FLumeFrame Sample(const LLPicture& Picture, const LLActor& Actor)
{
    FLumeFrame Frame;
    Frame.Rules=LL_RULE_WILD;
    Frame.bWild=true;
    Frame.Seed=Picture.seed;
    Frame.Epoch=Picture.epoch;
    Frame.Time=Picture.tick/16.f;
    Frame.Tick=Picture.tick;
    Frame.Level=Picture.level;
    Frame.Daylight=Picture.daylight;
    Frame.Bodies.resize(1);
    auto& Body=Frame.Bodies.front();
    Body.Id=Actor.id;
    Body.Birth=Actor.birthTick;
    Body.Parent=Actor.parent;
    Body.Pairs=Actor.pairs;
    Body.Position=FVector(Actor.x,Actor.y,0)*10;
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

static void Replay(unsigned Seed)
{
    std::vector<uint8> World(ll_size());
    ll_init_wild(World.data(),Seed);
    auto Picture=std::make_unique<LLPicture>();
    for(int Tick : {277,278,2400,2880})
    {
        ll_step(World.data(),Tick-ll_tick(World.data()));
        const auto Checkpoint=World;
        ll_view(World.data(),Picture.get());
        assert(Picture->count>0);
        auto Frame=Sample(*Picture,Picture->actors[0]);
        Frame.Height.resize(181*118);
        ll_map(World.data(),Frame.Height.data());
        auto& SampleBody=Frame.Bodies.front();
        SampleBody.Position.Z=Frame.Surface(SampleBody.Position.X,SampleBody.Position.Y);
        const auto& Body=Frame.Bodies.front();
        for(int Detail : {0,1,2})
        {
            FMesh Mesh;
            LumeAnatomy::FShape Shape(Body,Frame,Mesh.Skin,Mesh.Glass,Mesh.Glow,Mesh.Eye,Detail);
            Shape.Emit();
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
    Replay(709);
    Replay(71003);
}
