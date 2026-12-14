#pragma once
#include "CoastMath.h"

inline const FVector FVector::ForwardVector(1,0,0),FVector::RightVector(0,1,0);
inline FVector operator*(double Scale,FVector Direction){return Direction*Scale;}
struct FVector4{double X,Y,Z,W;};
template<class T> using TConstArrayView=TArray<T>;

struct FMath : FBaseMath
{
    using FBaseMath::FloorToInt;
    static int FloorToInt(double X){return int(std::floor(X));}
    static double FloorToDouble(double X){return std::floor(X);}
    static float Frac(float X){return X-std::trunc(X);}
    static int RoundToInt(float X){return int(std::round(X));}
    static int CeilToInt(float X){return int(std::ceil(X));}
    static float Exp(float X){return std::exp(X);}
    static float Sign(float X){return float((X>0)-(X<0));}
    template<class T> static T Lerp(T A,T B,double U){return A+(B-A)*U;}
    using FBaseMath::Lerp;
    // A continuous surrogate for engine grain. The native playable shelf
    // and all depth measurements inside it are independent of this function.
    static float PerlinNoise2D(FVector2D P){return float(.46*std::sin(P.X)*std::cos(P.Y));}
};

struct FRandomStream
{
    uint32 State;
    explicit FRandomStream(int32 Seed):State(Seed){}
    float FRand()
    {
        State=State*196314165u+907633515u;
        return float(State>>9)/8388608.f;
    }
    float FRandRange(float A,float B){return A+(B-A)*FRand();}
    int RandRange(int A,int B){return A+int(FRand()*(B-A+1));}
};

struct FColor{uint8 R,G,B,A;};
struct FLinearColor
{
    static const FLinearColor White,Black;
    float R,G,B,A;
    FLinearColor(float Red=0,float Green=0,float Blue=0,float Alpha=1):R(Red),G(Green),B(Blue),A(Alpha){}
    FLinearColor operator*(float Scale) const{return {R*Scale,G*Scale,B*Scale,A*Scale};}
    FLinearColor operator+(FLinearColor C) const{return {R+C.R,G+C.G,B+C.B,A+C.A};}
    FLinearColor operator-(FLinearColor C) const{return *this+C*(-1);}
    FLinearColor& operator+=(FLinearColor C){return *this=*this+C;}
    FColor ToFColor(bool) const
    {
        const auto Pack=[](float Value){return uint8(std::round(255.f*std::clamp(Value,0.f,1.f)));};
        return {Pack(R),Pack(G),Pack(B),Pack(A)};
    }
};
inline const FLinearColor FLinearColor::White(1,1,1),FLinearColor::Black;

struct FProcMeshTangent
{
    FVector Direction;
    FProcMeshTangent(FVector Axis,bool):Direction(Axis){}
};
struct UProceduralMeshComponent
{
    int Sections=0;
    int GetNumSections() const{return Sections;}
    void ClearAllMeshSections(){Sections=0;}
    template<class... T> void CreateMeshSection_LinearColor(const T&...){Sections=1;}
    template<class... T> void UpdateMeshSection_LinearColor(const T&...){assert(Sections);}
    template<class... T> void CreateMeshSection(const T&...){Sections=1;}
    template<class... T> void UpdateMeshSection(const T&...){assert(Sections);}
};

#include "LumenCore.h"
#include "LumeFrame.h"
#include "Taste.inl"

namespace LumeCoast
{
const FVector Up(0,0,1);
#pragma warning(push)
#pragma warning(disable:4505) // Not every fixture exercises every builder.
#include "Geometry.inl"
#pragma warning(pop)
}

using FWorld=std::vector<uint8>;
static FWorld World(uint32 Seed,uint32 Rule,int Tick)
{
    FWorld Data(ll_size());
    assert(ll_init_rules(Data.data(),Seed,Rule));
    ll_step(Data.data(),Tick);
    return Data;
}

static FLumeFrame Read(FWorld& Data)
{
    const auto Before=Data;
    auto Snapshot=std::make_unique<LLPicture>();
    ll_view(Data.data(),Snapshot.get());
    const LLPicture& Picture=*Snapshot;
    FLumeFrame Frame;
    Frame.Height.SetNum(181*118);
    ll_map(Data.data(),Frame.Height.data());
    Frame.Seed=Picture.seed;
    Frame.Rules=ll_rules(Data.data());
    Frame.Tick=Picture.tick;
    Frame.Time=Picture.tick/16.f;
    Frame.Epoch=Picture.epoch;
    Frame.FirstLanding=Picture.firstLanding;
    Frame.bWild=Picture.wild!=0;
    Frame.Level=Picture.level;
    Frame.Daylight=Picture.daylight;
    for(int I=0;I<Picture.count;++I)
    {
        const auto& A=Picture.actors[I];
        FLumeBody Body;
        Body.Id=A.id;
        Body.Birth=A.birthTick;
        Body.Position=FVector(10*A.x,10*A.y,Frame.Surface(10*A.x,10*A.y));
        Body.Velocity=FVector(10*A.vx,10*A.vy,0);
        Body.Radius=10*A.radius;
        Body.Ground=A.ground;
        Body.Angle=A.angle;
        Body.Flash=A.flash;
        Body.TrailCount=A.trailCount;
        for(int J=0;J<A.trailCount;++J)
            Body.Trail[J]=FVector2D(10*A.trail[J][0],10*A.trail[J][1]);
        Frame.Bodies.Add(Body);
    }
    for(int I=0;I<Picture.numFood;++I)
    {
        const auto& Light=Picture.food[I];
        const float X=10*Light.x;
        const float Y=10*Light.y;
        Frame.Food.Add({FVector(X,Y,Frame.Surface(X,Y)),Light.kind});
    }
    if(Frame.Rules==LL_RULE_TASTE)ProjectTaste(Data.data(),Frame);
    assert(Before==Data);
    std::printf("native %u rule=%u tick=%d era=%d world=%u tide=%u level=%d bodies=%d food=%d\n",
        Frame.Seed,Frame.Rules,Frame.Tick,Frame.Epoch,ll_hash(Data.data()),ll_tide_hash(Data.data()),
        Frame.Level,Frame.Bodies.Num(),Frame.Food.Num());
    return Frame;
}
