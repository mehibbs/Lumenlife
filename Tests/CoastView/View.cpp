// CPU replay of the production geometry. Counts exclude engine shading,
// scene culling, upload, post processing and actual frame delivery.
#include "Adapter.h"
#include "Projection.h"
using namespace LumeCoast;

static void Validate(const FPatch& Patch)
{
    const int Count=Patch.P.Num();
    assert(Count==Patch.N.Num()&&Count==Patch.UV.Num()&&Count==Patch.Colours.Num());
    assert(Count==Patch.Tangents.Num()&&Patch.Tri.Num()%3==0);
    for(int I:Patch.Tri)assert(I>=0&&I<Count);
    for(int I=0;I<Count;++I)
    {
        assert(std::isfinite(Patch.P[I].Size()+Patch.UV[I].Size()));
        assert(std::abs(Patch.N[I].Size()-1.)<.0001);
        assert(std::abs(Patch.Tangents[I].Direction.Size()-1.)<.0001);
        const auto& C=Patch.Colours[I];
        assert(std::isfinite(C.R+C.G+C.B+C.A));
    }
}

static void Inspect(FLumeFrame Frame,FVector Camera)
{
    FSurface Ocean;
    UProceduralMeshComponent Mesh;
    Ocean.Init(Frame);
    Ocean.Colour(Frame.Level);
    Ocean.Draw(&Mesh,Frame);
    Validate(Ocean.M);
    assert(Ocean.M.P.Num()==33418&&Ocean.M.Tri.Num()==198288);
    FPatch Floating;
    const int Food=Drift(Floating,Frame,Camera);
    Validate(Floating);
    FPatch Fast;
    assert(Drift(Fast, Frame, Camera, true) == Food);
    Validate(Fast);
    assert(Fast.P.Num() <= Floating.P.Num());
    for (int Vertex = 0; Vertex < Fast.P.Num(); ++Vertex)
    {
        assert((Fast.P[Vertex] - Floating.P[Vertex]).Size() == 0.);
        const auto& Colour = Fast.Colours[Vertex];
        const auto& Original = Floating.Colours[Vertex];
        assert(Colour.R == Original.R && Colour.G == Original.G);
        assert(Colour.B == Original.B && Colour.A == Original.A);
    }
    FPatch Fringe;
    int NearWater=0;
    int MaxFringe=0;
    int Visible=0;
    for(const auto& Body:Frame.Bodies)
    {
        if(Frame.Time>=180.f)Swash(Fringe,Ocean,Frame,Body,{},false);
        Validate(Fringe);
        MaxFringe=std::max(MaxFringe,Fringe.P.Num());
        if(Body.Ground<1.f)++NearWater;
        if(std::any_of(Fringe.Colours.begin(),Fringe.Colours.end(),[](auto C){return C.A>.001f;}))
            ++Visible;
    }
    std::printf("geometry sea=%d/%d floating=%d/%d food=%d wet=%d wake=%d maxFringe=%d daylight=%.3f\n",
        Ocean.M.P.Num(),Ocean.M.Tri.Num()/3,Floating.P.Num(),Floating.Tri.Num()/3,Food,
        NearWater,Visible,MaxFringe,Frame.Daylight);
}

static void Historical()
{
    const FVector Uplands(4509.895,7012.404,1279.347);
    auto Sea=World(709,LL_RULE_WILD,1600);
    const auto Original=Sea;
    Inspect(Read(Sea),{3127.068,9733.342,781.651});
    assert(Sea==Original&&ll_hash(Sea.data())==865535867u&&ll_tide_hash(Sea.data())==3223003273u);
    ll_step(Sea.data(),7200-1600);
    Inspect(Read(Sea),Uplands);
    ll_step(Sea.data(),9470-7200);
    Inspect(Read(Sea),{1922.386,8881.315,1311.977});
    assert(ll_hash(Sea.data())==1527894600u&&ll_tide_hash(Sea.data())==3982067944u);
    ll_step(Sea.data(),9600-9470);
    Inspect(Read(Sea),Uplands);
    assert(ll_hash(Sea.data())==3312381551u&&ll_tide_hash(Sea.data())==3506400662u);
    auto Quiet=World(91932,LL_RULE_WILD,9600);
    Inspect(Read(Quiet),Uplands);
    assert(ll_hash(Quiet.data())==3813859632u&&ll_tide_hash(Quiet.data())==3657513986u);
    auto Busy=World(91638,LL_RULE_TASTE,9600);
    Inspect(Read(Busy),Uplands);
    assert(ll_hash(Busy.data())==683664373u&&ll_tide_hash(Busy.data())==3953814593u);
}

static void Contact()
{
    FLumeFrame Frame;
    Frame.Height.resize(181*118,100);
    Frame.Level=120;
    Frame.Time=400.f;
    Frame.FirstLanding=3200;
    Frame.Daylight=.115f;
    FLumeBody Body;
    Body.Id=1;
    Body.Position=FVector(9000,5800,0);
    Body.Radius=165;
    Body.TrailCount=12;
    for(int I=0;I<Body.TrailCount;++I)Body.Trail[I]=Body.Position-FVector(0,38*I,0);
    FSurface Ocean;
    UProceduralMeshComponent Mesh;
    Ocean.Init(Frame);
    Ocean.Colour(Frame.Level);
    Ocean.Draw(&Mesh,Frame);
    const auto Open=Ocean.M.P;
    const auto Above=Ocean.Colours;
    const int Centre=(FSurface::Edge+58)*FSurface::NX+FSurface::Edge+90;
    Frame.Bodies.Add(Body);
    Ocean.Draw(&Mesh,Frame);
    FPatch Fringe;
    Swash(Fringe,Ocean,Frame,Body,{},false);
    std::printf("control resting foam=%.5f swash=%d centre green=%d open=%d\n",
        Ocean.M.UV[Centre].Y,Fringe.P.Num(),Ocean.Colours[Centre].G,Above[Centre].G);
#ifndef REFERENCE
    assert(Fringe.P.IsEmpty()&&Ocean.Colours[Centre].G<Above[Centre].G);
    for(int I=0;I<Open.Num();++I)assert(Open[I].Z==Ocean.M.P[I].Z&&Ocean.M.UV[I].Y==0.);
    // Same daylight either side of noon, opposite travel of the key.
    Frame.Daylight=.5575f;
    Frame.Time=302.f;
    const FCoastLight Evening(Frame);
    Frame.Time=482.f;
    const FCoastLight Morning(Frame);
    assert(Evening.Pitch==Morning.Pitch&&Evening.Yaw>Morning.Yaw);
    assert(Evening.Shadow.Y<0&&Morning.Shadow.Y>0);
    Frame.Time=400.f;
    Frame.Daylight=.115f;
#endif
    Body.Velocity=FVector(0,304,0);
    Frame.Bodies[0]=Body;
    Ocean.Draw(&Mesh,Frame);
    const auto Moving=Ocean.M.P;
    double Fore=0;
    double Aft=0;
    for(int I=0;I<Moving.Num();++I)
    {
        const double Foam=Ocean.M.UV[I].Y;
        if(Moving[I].Y>Body.Position.Y)Fore+=Foam;
        if(Moving[I].Y<Body.Position.Y)Aft+=Foam;
        const double Column=Moving[I].Z+174.;
        if(Foam>0.)assert(std::abs(Ocean.M.UV[I].X-Column)<.001);
    }
    assert(Aft>Fore&&Fore>0);
    for(bool Showcase:{false,true})
    {
        Swash(Fringe,Ocean,Frame,Body,{},Showcase);
        Validate(Fringe);
        assert(!Fringe.P.IsEmpty());
        std::printf("control side slip showcase=%d foam aft/fore=%.2f/%.2f fringe=%d/%d\n",
            Showcase,Aft,Fore,Fringe.P.Num(),Fringe.Tri.Num()/3);
#ifndef REFERENCE
        assert(Fringe.P.Num()==(Showcase?374:238));
        const int Samples=Showcase?33:21;
        for(int I=0;I<Samples*3;++I)
        {
            const auto& P=Fringe.P[I];
            assert(std::abs(P.Z-Ocean.At(P.X,P.Y)-.63)<.001);
            assert(P.Y<=Body.Position.Y&&P.X>Body.Position.X);
        }
        TArray<FVector4> Pads;
        Pads.Add({9000.,5800.,-5.,135.});
        Swash(Fringe,Ocean,Frame,Body,Pads,Showcase);
        assert(Fringe.P.Num()==(Showcase?374:238)+Samples*3);
        Body.TrailCount=0;
        Swash(Fringe,Ocean,Frame,Body,{},Showcase);
        assert(Fringe.P.IsEmpty());
        Body.TrailCount=12;
#endif
    }
    Frame.Time+=.03125f;
    Ocean.Draw(&Mesh,Frame);
    assert(Moving[Centre].Z!=Ocean.M.P[Centre].Z);
    Frame.Time-=.03125f;
    Ocean.Draw(&Mesh,Frame);
    for(int I=0;I<Moving.Num();++I)assert(Ocean.M.P[I].Z==Moving[I].Z);
    Frame.Bodies[0].Ground=1.f;
    Ocean.Draw(&Mesh,Frame);
    for(int I=0;I<Open.Num();++I)assert(Ocean.M.P[I].Z==Open[I].Z);
    Frame.Level=90;
    Frame.Bodies[0]=Body;
    Ocean.Colour(Frame.Level);
    Ocean.Draw(&Mesh,Frame);
    Swash(Fringe,Ocean,Frame,Body,{},false);
    for(const auto& Tint:Fringe.Colours)assert(Tint.A==0.f);
#ifndef REFERENCE
    for(const auto& UV:Ocean.M.UV)assert(UV.Y==0.);
#endif
    std::puts("PASS course, tide, dry bank and discontinuous seek");
}

#include "Light.inl"
#include "Tide.inl"
#include "Grace.inl"

#ifndef REFERENCE
static void CheckKelp(FLumeFrame Frame)
{
    FPatch First, Later;
    KelpBed(Frame,First);
    Frame.Time = 133.f;
    KelpBed(Frame,Later);
    Validate(First);
    Validate(Later);
    assert(First.P.Num() > 0 && First.P.Num() == Later.P.Num());
    for (int I = 0; I < First.P.Num(); ++I)
    {
        // Growth stays below the swimming plane. Only the material bends
        // with time, and the displacement never raises the tip.
        assert((First.P[I] - Later.P[I]).Size() == 0.);
        assert(First.P[I].Z < -180.);
        if (First.UV[I].Y == 0.) assert(First.P[I].Z == PelagicFloor);
    }
    std::printf("PASS stable submerged kelp bed, %d triangles\n",First.Tri.Num()/3);
}
#endif

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Contact();
    Ebb();
    const auto Route=Grace();
    Terrain(Route,false);
    Terrain(Route,true);
    auto Wild=World(709,LL_RULE_WILD,0);
    const auto Opening = Read(Wild);
    Terrain(Opening,false);
    Historical();
    Sweep(71028,23838,302,51,{172,23526,18},true);
    Sweep(71002,13315,122,63,{281,12353,8},false);
#ifndef REFERENCE
    CheckKelp(Opening);
    Pearl();
#endif
}
