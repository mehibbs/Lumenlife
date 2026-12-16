#include "LumeHabitat.h"

#include "LumeFrame.h"
#include "LumeMaterials.h"
#include "LumeTaste.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"

// All local positions are centimetres, XY horizontal. Tide changes only move
// the seabed. The water datum, mountain backdrop and atmosphere remain fixed.
namespace LumeCoast
{
constexpr float Tau=6.283185307f;
static const FVector Up(0,0,1);
static const FVector Centre(9000,5850,0);
static const FVector PlanetBearing=FRotator(9.,-16.7,0).Vector();

static float Unit(float T){return FMath::Clamp(T,0.f,1.f);}
static float Fade(float L,float H,float X)
{
    const float U=Unit((X-L)/(H-L));
    return U*U*(3.f-2.f*U);
}
static FVector Azimuth(float A){return FVector(FMath::Cos(A),FMath::Sin(A),0);}
static FLinearColor Mix(const FLinearColor& A,const FLinearColor& B,float T)
{
    return A+(B-A)*Unit(T);
}
static float Grain(double X,double Y){return FMath::PerlinNoise2D(FVector2D(X,Y));}

// UE uses clockwise triangles. Every strip here runs first along its
// horizontal parameter then along its vertical one.
struct FPatch
{
    TArray<FVector> P,N;
    TArray<FVector2D> UV;
    TArray<int32> Tri;
    TArray<FLinearColor> Colours;
    TArray<FProcMeshTangent> Tangents;

    void Reset()
    {
        P.Reset(); N.Reset(); UV.Reset(); Tri.Reset(); Colours.Reset(); Tangents.Reset();
    }
    int32 V(const FVector& Pos,const FVector& Normal,FLinearColor Colour,
            FVector2D Tex=FVector2D::ZeroVector)
    {
        const FVector Axis=FMath::Abs(Normal.X)>.96?FVector::RightVector:FVector::ForwardVector;
        Tangents.Emplace((Axis-Normal*FVector::DotProduct(Axis,Normal)).GetSafeNormal(),false);
        N.Add(Normal); UV.Add(Tex); Colours.Add(Colour);
        return P.Add(Pos);
    }
    void Face(int32 A,int32 B,int32 C){Tri.Add(A);Tri.Add(B);Tri.Add(C);}
    void Strip(int32 A,int32 Step)
    {
        Face(A,A+Step,A+1);
        Face(A+1,A+Step,A+Step+1);
    }
    void ReverseStrip(int32 A,int32 Step)
    {
        Face(A,A+1,A+Step);
        Face(A+1,A+Step+1,A+Step);
    }
    void Publish(UProceduralMeshComponent* Mesh,bool bFixed=false) const
    {
        if(Tri.IsEmpty()){if(Mesh->GetNumSections())Mesh->ClearAllMeshSections();return;}
        const TArray<FVector2D> NoUV;
        if(bFixed&&Mesh->GetNumSections()>0)
            Mesh->UpdateMeshSection_LinearColor(0,P,N,UV,NoUV,NoUV,NoUV,Colours,Tangents,false);
        else
            Mesh->CreateMeshSection_LinearColor(0,P,Tri,N,UV,NoUV,NoUV,NoUV,Colours,Tangents,false,false);
    }
    // An oriented spindle with continuously shaded sides and two polar caps.
    void Spore(const FVector& CentrePoint,const FVector& Side,const FVector& Axis,
               float R,FLinearColor Colour)
    {
        const FVector B=FVector::CrossProduct(Axis,Side).GetSafeNormal();
        const FVector Tip=Axis.GetSafeNormal();
        const int32 Start=V(CentrePoint+Axis,Tip,Colour,FVector2D(.5,1));
        V(CentrePoint-Axis,-Tip,Colour,FVector2D(.5,0));
        for(int32 I=0;I<6;++I)
        {
            const float A=I*Tau/6.f;
            const FVector D=Side*FMath::Cos(A)+B*FMath::Sin(A);
            V(CentrePoint+D*R,D,Colour,FVector2D(I/6.f,.5));
            const int32 A0=Start+2+I, A1=Start+2+(I+1)%6;
            Face(Start,A1,A0); Face(Start+1,A0,A1);
        }
    }
};

template<class T> static T* Part(AActor* Owner,const TCHAR* Name)
{
    T* Item=NewObject<T>(Owner,FName(Name),RF_Transient);
    Owner->AddInstanceComponent(Item);
    Item->SetupAttachment(Owner->GetRootComponent());
    Item->SetMobility(EComponentMobility::Movable);
    return Item;
}
static UProceduralMeshComponent* Geometry(AActor* Owner,const TCHAR* Label,
                                         const TCHAR* Material,bool bShadow)
{
    UProceduralMeshComponent* Mesh=Part<UProceduralMeshComponent>(Owner,Label);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetCastShadow(bShadow);
    if(UMaterialInterface* Mat=ULumeMaterials::Get(FName(Material))) Mesh->SetMaterial(0,Mat);
    Mesh->RegisterComponent();
    return Mesh;
}

// Keep exact elevations on the playable rectangle. Beyond its rim the
// same field tapers below the water for both the rock mesh and the shoals.
static float Shelf(const FLumeFrame& F,float X,float Y)
{
    const float OX=FMath::Max(0.f,FMath::Max(-X,X-FLumeFrame::Width));
    const float OY=FMath::Max(0.f,FMath::Max(-Y,Y-FLumeFrame::Depth));
    const float H=F.Elevation(X,Y);
    if(OX+OY==0.f)return H;
    const float Fall=FMath::Max(.58f,1.f+.53f*Grain(X*.0037,Y*.0037)+.17f*Grain(X*.009,Y*.009));
    return FMath::Max(-18.f,H-Fall*.0005f*(OX*OX+OY*OY));
}

// Compare the lip with the surrounding three metres. Pale beds crop out
// on convex shoulders, while sheltered channels collect dark sediment.
// The veins follow fixed height contours as the shelf emerges.
static FLinearColor Strata(const FLumeFrame& F,float X,float Y,float Height,float GrainValue,FLinearColor Base)
{
    const float Neighbours=F.Elevation(X-300,Y)+F.Elevation(X+300,Y)
        +F.Elevation(X,Y-300)+F.Elevation(X,Y+300);
    const float Relief=Height-.25f*Neighbours;
    const float Gully=Fade(1.f,10.f,-Relief);
    const float Spur=Fade(2.f,12.f,Relief);
    const float Layer=Height+2.7f*GrainValue;
    const float Seam=FMath::Min(FMath::Abs(Layer-132.f),FMath::Abs(Layer-157.f));
    const float Vein=(1.f-Fade(.55f,3.8f,Seam))*(.32f+.38f*Spur);
    Base=Mix(Base,FLinearColor(.023f,.052f,.066f),.62f*Gully);
    Base=Mix(Base,FLinearColor(.36f,.187f,.091f),.51f*Spur);
    return Mix(Base,FLinearColor(.41f,.349f,.234f),Vein);
}

// The rock and the wet film use identical triangles, including the skirt
// beyond the playable grid. Heights are local to the level 136 datum.
constexpr int32 ShelfColumns=389;
constexpr int32 ShelfRows=263;
constexpr float ShelfDatum=136.f;
static float ShelfCoordinate(int32 Index){return (Index-14)*50.f;}

// A single mesh with extra rows beyond the simulated rectangle. Its anchors
// are the original height samples. Midpoints also use the C core's bilerp.
// Level changes simply translate this mesh, preserving all of its detail.
static void BuildBed(const FLumeFrame& F,FPatch& M)
{
    for(int32 J=0;J<ShelfRows;++J)
    for(int32 I=0;I<ShelfColumns;++I)
    {
        const float X=ShelfCoordinate(I);
        const float Y=ShelfCoordinate(J);
        const auto Z=[&F](float A,float B)
        {
            return 8.7f*(Shelf(F,A,B)-ShelfDatum);
        };
        const float H=Z(X,Y);
        const FVector N=FVector(Z(X-33,Y)-Z(X+33,Y),Z(X,Y-33)-Z(X,Y+33),66).GetSafeNormal();
        const float V=Grain(.0017*X,.0017*Y)+.35f*Grain(X*.009,Y*.009);
        const float Seam=.012f*X+.0048f*Y+.051f*H+2.75f*V;
        const float Mineral=Unit(.45f+V*.63f+.21f*FMath::Sin(Seam)+.07f*FMath::Sin(2.93f*Seam));
        FLinearColor C=Mix(FLinearColor(.031f,.028f,.058f),FLinearColor(.216f,.153f,.169f),Mineral);
        const float Lichen=Fade(.8f,1.f,static_cast<float>(N.Z))*Fade(.01f,.62f,.23f-V);
        C=Mix(C,FLinearColor(.064f,.182f,.157f),Lichen*.61f);
        if(F.bWild){
            // The dry crowns keep rusty, wind-scoured ridges above a
            // cooler band of green as the water exposes the shelf.
            const float High=Fade(15.f,52.f,H/8.7f+7.f*V);
            C=Mix(C,FLinearColor(.35f,.167f,.086f)*(.59f+.84f*Mineral),.72f*High);
            C=Mix(C,FLinearColor(.052f,.252f,.164f),.60f*(1.f-High)*Lichen);
        }
        if(H>-210.f)C=Strata(F,X,Y,H/8.7f+ShelfDatum,V,C);
        C.A=.26f+.35f*Lichen;
        const int32 Id=M.V(FVector(X,Y,H),N,C,FVector2D(X/320.f,Y/320.f));
        if(I&&J) M.Strip(Id-ShelfColumns-1,ShelfColumns);
    }
}

#include "CoastDetail.inl"

// A submerged backdrop below the swimmers. One static batch, no collision,
// handles or food lights. Its shader bends only the tips using viewed time.
constexpr double PelagicFloor = -485.;
constexpr float KelpFadeEnd = 166.f;
static void KelpBed(const FLumeFrame& Frame, FPatch& Mesh)
{
    FRandomStream Sites(int32(Frame.Seed ^ 0xd73b321fu));
    constexpr int32 Segments = 12;
    for (int32 Site = 0; Site < 640; ++Site)
    {
        const float X = Sites.FRandRange(-500.f, FLumeFrame::Width + 500.f);
        const float Y = Sites.FRandRange(-500.f, FLumeFrame::Depth + 500.f);
        const float Patch = Grain(X*.0011, Y*.0017);
        if (Patch < -.17f) continue;
        FRandomStream Local(int32(Frame.Seed ^ (uint32(Site) * 0x9e3779b9u)));
        const float Heading = .42f + 1.72f*Patch;
        const float Size = Local.FRandRange(128.f, 254.f);
        const FLinearColor Tip = Mix(FLinearColor(.024f,.239f,.213f,.59f),
                                     FLinearColor(.124f,.118f,.283f,.47f), Fade(-.09f,.48f,Patch));
        const int32 Count = Local.RandRange(7, 14);
        for (int32 Blade = 0; Blade < Count; ++Blade)
        {
            const float Phase = Local.FRand()*Tau;
            const float Reach = Local.FRandRange(.43f,1.f)*Size;
            const float Width = Reach*Local.FRandRange(.067f,.194f);
            const FVector Along = Azimuth(Heading + Local.FRandRange(-.64f,.64f));
            const FVector Root = FVector(X,Y,PelagicFloor) + Azimuth(Phase)*Local.FRandRange(6.f,102.f);
            const float Twist = Local.FRandRange(-1.8f,1.8f);
            for (int32 J = 0; J <= Segments; ++J)
            {
                const float T = float(J)/Segments;
                const float Arc = T*(.60f*T+.18f*FMath::Sin(Phase+6.f*T));
                const FVector P = Root + (Along*Arc + Up*T)*Reach;
                const FVector Side = Azimuth(Heading + Twist*T + Phase);
                const FVector Normal = FVector::CrossProduct(Side,Up+Along*Arc).GetSafeNormal();
                const float Flute = .86f+.14f*FMath::Cos(Phase+31.f*T);
                const float Half = Width*Flute*(.035f+FMath::Sin(.5f*Tau*T));
                const FVector Edge = Side*Half;
                const int32 First = Mesh.V(P-Edge,Normal,Tip,FVector2D(0,T));
                Mesh.V(P+Normal*(Half*.42f),Normal,Tip,FVector2D(.5,T));
                Mesh.V(P+Edge,Normal,Tip,FVector2D(1,T));
                if (J > 0)
                {
                    Mesh.Strip(First-3,3);
                    Mesh.Strip(First-2,3);
                }
            }
        }
    }
}

// The central basin opens eastward. A low pass leaves room for the solar
// reflection, while the closer reef breaks into unconnected, eroded islands.
static void SeaArch(FPatch& M)
{
    const FVector Out=Azimuth(.592f), Side=FVector::CrossProduct(Up,Out);
    const FVector Base=Centre+Out*19600.-Up*320.;
    constexpr int32 Around=41;
    for(int32 J=0;J<=128;++J)
    {
        const float T=Tau*.5f*J/128.f;
        const float S=FMath::Sin(T), C=FMath::Cos(T);
        const FVector Spine=Base-Side*(1810.*C+180.*S*S)+Up*((1670.+206.*C)*S)+Out*(317.*S*C);
        const FVector Crown=(Up*S-Side*C).GetSafeNormal();
        const float Thickness=292.f+885.f*(1.f-Fade(.14f,.98f,S))+.5f*(C+1.f)*112.f;
        for(int32 I=0;I<Around;++I)
        {
            const float B=Tau*I/(Around-1.f);
            const float U=FMath::Sin(B), V=FMath::Cos(B);
            // Preserve the open slot underneath, spreading the upper strata
            // into a projecting brow and sheared, asymmetric shoulders.
            const float Roof=Fade(-.16f,.82f,U);
            const float Shoulder=1.f+Roof*(.29f+.41f*Fade(-.52f,.61f,C));
            const FVector Slab=Spine+Crown*(U*Thickness*Shoulder)+Out*(V*(Thickness+245.f));
            const float Seam=Grain(Slab.X*.0011+Slab.Z*.0027,Slab.Y*.0019);
            const float Fault=.105f*Seam+.067f*Grain(Slab.X*.0061,Slab.Y*.0042+Slab.Z*.0077);
            const FVector Pos=Spine+(Slab-Spine)*(1.f+Fault)+Up*(28.f*Seam);
            FLinearColor C0=Mix(FLinearColor(.036f,.038f,.067f),FLinearColor(.196f,.185f,.191f),
                               .38f+.32f*U*S+.24f*Seam+.36f*Fault);
            C0.A=.07f;
            const int32 Id=M.V(Pos,Up,C0,FVector2D(T,B));
            if(I&&J)M.ReverseStrip(Id-Around-1,Around);
        }
    }
    Ledge(M,Base-Side*2370.-Out*820.,Side,1920.f,1080.f,923.f);
    Ledge(M,Base+Side*2970.-Out*290.,Side,2650.f,1500.f,719.f);
    Ledge(M,Base+Side*3910.-Out*1190.,Side,2190.f,921.f,403.f);
}

static void Headlands(FPatch& M)
{
    // A broad approach, folded shoulders and a few interrupted escarpments.
    // Sampling continuous fields on the ground plane avoids stretching a
    // single angular skyline sample all the way down a cliff face.
    constexpr int32 NX=1591, Rows=25;
    constexpr float Relief[]={.042f,.081f,.128f};
    constexpr float Radius[]={24500.f,39300.f,55600.f};
    constexpr float Width[]={6680.f,9490.f,12750.f};
    const FVector Sunrise=Azimuth(.268f),Arch=Azimuth(.592f);
    for(int32 Layer=0;Layer<3;++Layer)
    for(int32 I=0;I<NX;++I)
    {
        const float A=Tau*I/(NX-1.f);
        const FVector D=Azimuth(A);
        const float X=float(D.X),Y=float(D.Y);
        const auto Noise=[&](float Octave,float Offset){
            return Grain(X*Octave+Layer*18.2f+Offset,Y*Octave-Layer*4.6f-Offset*.37f);
        };
        const float Valley=1.f-Fade(.959f,.999f,float(FVector::DotProduct(Sunrise,D)));
        const float Planet=Fade(.948f,.989f,float(FVector::DotProduct(PlanetBearing,D)));
        const float Gap=1.f-Fade(.952f,.996f,float(FVector::DotProduct(Arch,D)));
        const float Shoulders=.65f+.48f*Noise(3.7f,6.1f)+.30f*Noise(8.6f,.8f)+.157f*Noise(16.3f,1.1f);
        const float Crest=Unit(Shoulders+.055f*Layer)*(.14f+.86f*Valley)*(1.f-.57f*Planet);
        const float Ramp=Layer==0?Gap:Layer==1?.44f+.56f*Gap:1.f;
        const float Winding=.34f*Noise(4.1f,3.7f)+.107f*Noise(8.7f,9.1f);
        const float Cliffs=Fade(-.2f,.56f,Noise(6.5f,9.5f));
        const float Lean=Noise(5.4f,-6.9f);
        for(int32 J=0;J<Rows;++J)
        {
            const float T=J/(Rows-1.f), V=2.f*T-1.f;
            const float Rad=Radius[Layer]+Width[Layer]*(V+Winding);
            const float U=X*Rad/Radius[Layer],W=Y*Rad/Radius[Layer];
            const float Fold=Grain(14.*U+.85*Lean,14.*W+Layer*2.9);
            const float Groove=Grain(33.*U+1.1*Fold,33.*W+.58*Lean);
            const float Slab=Grain(75.*U,75.*W+Layer*6.4);
            const float Rill=Grain(147.*U+.55*Slab,147.*W);
            const float Along=FMath::Abs(V+(.245f*Fold+.095f*Groove)*(1.f-V*V));
            const float Strata=1.f-FMath::Pow(Along,1.14f+.83f*Cliffs);
            const float Flank=Strata*(.959f+.248f*Fold+.151f*Groove+.092f*Slab+.041f*Rill);
            const float Step=FMath::Sin(Flank*23.f+3.1f*Lean+1.6f*Groove);
            const float Height=Radius[Layer]*Relief[Layer]*Ramp*Crest*Flank*(1.f+.036f*Step)-(Layer?306.f:245.f);
            const float Mineral=.51f+.31f*Fold+.18f*Groove+.19f*Slab+.124f*Step;
            FLinearColor Shade=Mix(FLinearColor(.039f,.047f,.069f),FLinearColor(.184f,.213f,.275f),
                                   .27f*Layer+.34f*Mineral);
            Shade=Mix(Shade,FLinearColor(.32f,.35f,.43f),Fade(.075f,.121f,Height/Radius[Layer])*.65f);
            Shade=Mix(Shade,FLinearColor(.231f,.244f,.302f),.21f*Layer*(1.f-Fade(0.f,.072f,Height/Radius[Layer])));
            Shade.A=.07f;
            const int32 Id=M.V(Centre+D*Rad+Up*Height,Up,Shade,FVector2D(A*65.f,T*5.f));
            if(I&&J) M.Strip(Id-Rows-1,Rows);
        }
    }
    SeaArch(M);
    Reefs(M);
    // Replace coarse radial normals by the true face gradients, retaining
    // smooth silhouettes and separate light/shadow on each distant flank.
    for(FVector& N:M.N) N=FVector::ZeroVector;
    for(int32 I=0;I<M.Tri.Num();I+=3)
    {
        const int32 A=M.Tri[I], B=M.Tri[I+1], C=M.Tri[I+2];
        const FVector N=FVector::CrossProduct(M.P[C]-M.P[A],M.P[B]-M.P[A]);
        M.N[A]+=N; M.N[B]+=N; M.N[C]+=N;
    }
    for(int32 I=0;I<M.N.Num();++I)
    {
        FVector& N=M.N[I];
        N=N.GetSafeNormal();
        FVector Side=FVector::CrossProduct(FVector::RightVector,N).GetSafeNormal();
        if(Side.IsNearlyZero())Side=FVector::ForwardVector;
        M.Tangents[I]=FProcMeshTangent(Side,false);
    }
}

// A gas giant with wind-sheared bands. The tilted rings cross in front and
// behind the limb, with genuine depth testing in the shared planet material.
static void Giant(FPatch& M)
{
    const FVector Forward=PlanetBearing;
    const FVector East=FVector::CrossProduct(Up,Forward).GetSafeNormal();
    const FVector North=FVector::CrossProduct(Forward,East);
    const FVector Horizon=East*.95534+North*.29552;
    const FVector Zenith=North*.95534-East*.29552;
    const FVector Y=Forward*.9759+Zenith*.2182;
    const FVector Z=Zenith*.9759-Forward*.2182;
    const FVector Sunward=(East*.89+North*.31-Forward*.26).GetSafeNormal();
    constexpr float R=14400.f;
    constexpr int32 Seg=128, Rings=114;
    for(int32 J=0;J<=Rings;++J)
    for(int32 I=0;I<=Seg;++I)
    {
        const float V=J/float(Rings), U=I/float(Seg);
        const float A=(V-.5f)*Tau*.5f;
        const FVector D=Horizon*FMath::Cos(U*Tau)+Y*FMath::Sin(U*Tau);
        const FVector N=D*FMath::Cos(A)+Z*FMath::Sin(A);
        const float Storm=Grain(D.X*6.+V*11.,D.Y*7.+V*18.);
        const float Cirrus=Grain(D.Y*12.+V*36.,D.X*21.-V*23.);
        const float Latitude=V+.012f*Storm+.004f*Cirrus;
        const float Bands=.51f+.21f*FMath::Sin(Latitude*53.f)+.11f*FMath::Sin(Latitude*139.f)
                              +.087f*FMath::Sin(Latitude*209.f)+.12f*Cirrus+.08f*Storm;
        const float Light=Fade(-.31f,.68f,static_cast<float>(FVector::DotProduct(Sunward,N)));
        FLinearColor C=Mix(FLinearColor(.093f,.035f,.11f),FLinearColor(.934f,.438f,.251f),Bands);
        C=Mix(FLinearColor(.015f,.033f,.109f),C,Light*.94f+.034f);
        C.A=1.f;
        const int32 Id=M.V(N*R,N,C,FVector2D(U,V));
        if(I&&J) M.ReverseStrip(Id-Seg-2,Seg+1);
    }
    constexpr float Belts[][2]={{1.16f,1.19f},{1.23f,1.36f},{1.38f,1.42f},
                                 {1.45f,1.51f},{1.52f,1.63f},{1.67f,1.684f},{1.78f,1.79f}};
    for(const auto& Belt:Belts)
    for(int32 J=0;J<=5;++J)
    for(int32 I=0;I<=Seg;++I)
    {
        const float A=I*Tau/float(Seg);
        const FVector P=Horizon*FMath::Cos(A)+Y*FMath::Sin(A);
        const float Rad=FMath::Lerp(Belt[0],Belt[1],J*.2f);
        const float Soft=(J==0||J==5)?.37f:1.f;
        const float Shade=Unit(static_cast<float>(FVector::DotProduct(Sunward,P))+.93f);
        FLinearColor C=Mix(FLinearColor(.096f,.043f,.142f),FLinearColor(.87f,.414f,.227f),
                           Soft*Shade*(.66f+.27f*FMath::Cos(Rad*143.f)));
        const int32 Id=M.V(P*(Rad*R),Z,C,FVector2D(I/float(Seg),Rad));
        if(I&&J)M.Strip(Id-Seg-2,Seg+1);
    }
}

// Cache each wave's spatial phase once. The surface and its analytic
// derivatives then need only four sine/cosine pairs per rendered frame.
struct FWave
{
    float KX,KY,Speed,Amplitude;
};
constexpr FWave Swell[]={
    {.0029f,.0064f,1.02f,5.38f},{-.0087f,.0051f,1.47f,3.18f},
    {.0141f,-.002f,1.81f,1.32f},{-.0094f,-.0162f,2.13f,.71f}
};
struct FWavePoint
{
    float S[4],C[4];
    float Depth=0, Strength=0, Scale=0;
    FLinearColor Shade;
    FColor Packed;
    bool bTouched=false;
};

// Keep the crossing sun on the low pass. After landing, use the phase
// from night.h to distinguish morning from evening at equal brightness.
struct FCoastLight
{
    float Rise;
    float Yaw;
    float Pitch;
    FVector Shadow;

    explicit FCoastLight(const FLumeFrame& F)
    {
        const float Sun=Unit((F.Daylight-.115f)/.885f);
        const float Elapsed=F.FirstLanding>0?F.Time-F.FirstLanding/16.f:0.f;
        Rise=Fade(12.f,64.f,Elapsed);
        const float Phase=(Elapsed-12.f)*Tau/360.f;
        Yaw=-163.f+39.f*Rise*FMath::Sin(Phase);
        Pitch=6.f-(14.f+31.f*Rise)*Sun;
        const float Direction=FMath::Lerp(-127.f,Yaw,Fade(.09f,.51f,Sun));
        Shadow=Azimuth(Direction*Tau/360.f)*(.52f-.23f*Sun*Rise);
    }
};

struct FSurface
{
    // 100 cm sample spacing near land. Geometric falloff extends the plane
    // to the outer ridge without a T-junction or a world-sized dense grid.
    static constexpr int32 Edge=18,NX=181+Edge*2,NY=118+Edge*2;
    FPatch M;
    TArray<FWavePoint> Wave;
    TArray<FColor> Colours;
    float S[4]={},C[4]={};
    static float Local(int32 I,int32 Count)
    {
        const int32 CentreIndex=FMath::Clamp(I,Edge,Count-Edge-1);
        const float A=static_cast<float>(I-CentreIndex);
        const float Span=FMath::Max(0.f,FMath::Abs(A)-7.f);
        // Extend just the outer skirt behind the headlands. At a low
        // viewing angle the old far edge left a line of sky below the pass.
        const float Horizon=FMath::Max(0.f,Span-8.f);
        return (CentreIndex-Edge)*100.f+A*100.f+FMath::Sign(A)*(Span*Span*543.f+Horizon*Horizon*9800.f);
    }
    void Init(const FLumeFrame& F)
    {
        M.Reset();Wave.SetNum(NX*NY);
        Colours.SetNumUninitialized(NX*NY);
        for(int32 J=0;J<NY;++J)
        for(int32 I=0;I<NX;++I)
        {
            const float X=Local(I,NX),Y=Local(J,NY);
            const int32 Id=M.V(FVector(X,Y,0),Up,FLinearColor::Black,FVector2D(X/800.f,Y/800.f));
            if(I&&J)M.Strip(Id-NX-1,NX);
            FWavePoint& Q=Wave[Id];
            Q.Depth=Shelf(F,X,Y);
            Q.Strength=1.f-Fade(0.f,7.3f,FMath::Max(FMath::Abs(I-(NX-1)*.5f)-90.f,
                                                   FMath::Abs(J-(NY-1)*.5f)-58.f));
            for(int32 K=0;K<4;++K)
            {
                const float Phase=Swell[K].KX*X+Swell[K].KY*Y;
                FMath::SinCos(&Q.S[K],&Q.C[K],Phase);
            }
        }
    }
    void Colour(int32 Level)
    {
        for(FWavePoint& Q:Wave)
        {
            const float Thickness=FMath::Max(0.f,(Level-Q.Depth)*8.7f);
            const float T=Q.Strength*FMath::Exp(-Thickness*.0052f);
            Q.Shade=Mix(FLinearColor(.006f,.021f,.065f),FLinearColor(.014f,.192f,.246f),T);
            const float ShelfLight=Q.Strength*(1.f-Fade(14.f,143.f,Thickness));
            Q.Shade=Mix(Q.Shade,FLinearColor(.107f,.367f,.292f),ShelfLight*.88f);
            Q.Packed=Q.Shade.ToFColor(false);
            Q.Scale=Q.Strength*(.23f+.77f*Fade(0.f,112.f,Thickness));
        }
    }
    // Sample the two triangles from M.Strip exactly, including local
    // swimmer displacement. Used after the water has reached its datum.
    float At(double X,double Y) const
    {
        const double U=FMath::Clamp(X*.01,-6.,186.);
        const double V=FMath::Clamp(Y*.01,-6.,123.);
        const int32 I=FMath::FloorToInt(U),J=FMath::FloorToInt(V);
        const double A=U-I,B=V-J;
        const int32 Id=(J+Edge)*NX+I+Edge;
        const double East=M.P[Id+1].Z,North=M.P[Id+NX].Z;
        return float(A+B<1.? (1.-A-B)*M.P[Id].Z+A*East+B*North :
            (A+B-1.)*M.P[Id+NX+1].Z+(1.-B)*East+(1.-A)*North);
    }
    void Draw(UProceduralMeshComponent* Mesh,const FLumeFrame& F)
    {
        for(int32 K=0;K<4;++K) FMath::SinCos(&S[K],&C[K],Swell[K].Speed*F.Time);
        for(int32 I=0;I<Wave.Num();++I)
        {
            FWavePoint& Q=Wave[I];
            Q.bTouched=false;
            float H=0,DX=0,DY=0;
            for(int32 K=0;K<4;++K)
            {
                const FWave& W=Swell[K];
                const float D=W.Amplitude*(Q.C[K]*C[K]-Q.S[K]*S[K]);
                H+=W.Amplitude*(Q.S[K]*C[K]+Q.C[K]*S[K]);
                DX+=W.KX*D;
                DY+=W.KY*D;
            }
            M.P[I].Z=H*Q.Scale;
            M.N[I]=FVector(-DX*Q.Scale,-DY*Q.Scale,1.);
            M.UV[I].Y=0.;
        }
        // Bounded work per swimmer, including local bioluminescent lighting.
        const FCoastLight Light(F);
        for(const FLumeBody& B:F.Bodies)
        {
            if(B.Ground>=1.f||B.Radius<=0.f)continue;
            const float X=static_cast<float>(B.Position.X),Y=static_cast<float>(B.Position.Y);
            const int32 CX=Edge+FMath::Clamp(FMath::RoundToInt(.01f*X),0,180);
            const int32 CY=Edge+FMath::Clamp(FMath::RoundToInt(.01f*Y),0,117);
            const float Wet=1.f-B.Ground;
            const FVector Motion(B.Velocity.X,B.Velocity.Y,0.);
            const FVector Course=Motion.GetSafeNormal();
            const float Drive=Fade(8.f,340.f,float(Motion.Size()));
            const FVector OffsetShadow=Light.Shadow*B.Radius;
            const float Reach=3.33f*B.Radius+93.f;
            const int32 Half=FMath::Min(Edge-1,FMath::CeilToInt(Reach*.01f));
            for(int32 J=CY-Half;J<=CY+Half;++J)
            for(int32 I=CX-Half;I<=CX+Half;++I)
            {
                const int32 At=J*NX+I;
                const float A=static_cast<float>(M.P[At].X)-X,D=static_cast<float>(M.P[At].Y)-Y;
                const float R=FMath::Sqrt(A*A+D*D+1.f);
                if(R>=Reach)continue;
                FWavePoint& Sample=Wave[At];
                const float Immersion=Fade(0.f,18.f,8.7f*(F.Level-Sample.Depth));
                if(Immersion<=0.f)continue;
                const float Amount=Wet*Immersion*(1.f-Fade(.22f,1.f,R/Reach));
                const float Aft=-float(A*Course.X+D*Course.Y);
                const float Across=float(D*Course.X-A*Course.Y);
                const float Offset=FMath::Abs(Across)-(.62f*B.Radius+.37f*Aft);
                const float Wing=Drive*Fade(-.61f,.44f,Aft/B.Radius)
                    *(1.f-Fade(0.f,.59f*B.Radius+39.f,FMath::Abs(Offset)));
                const float Phase=(R-.53f*Drive*Aft)*.025f-F.Time*3.78f+1.73f*B.Id;
                float Sin,Cos;
                FMath::SinCos(&Sin,&Cos,Phase);
                const float Height=Amount*(1.63f*Drive+Wing*3.45f);
                const float Slope=.025f*Cos*Height;
                M.P[At].Z+=Height*Sin;
                M.N[At].X-=Slope*(A/R+.53f*Drive*Course.X);
                M.N[At].Y-=Slope*(D/R+.53f*Drive*Course.Y);
                // The contact shadow can persist without a moving wake.
                // Break the foam at the body and let it catch the outer V.
                const float Distance2=FMath::Square(A-float(OffsetShadow.X))+FMath::Square(D-float(OffsetShadow.Y));
                const float Shade=Amount*(1.f-Fade(.12f,2.25f,Distance2/(B.Radius*B.Radius)));
                const float Foam=Amount*(.042f*Drive+.71f*Wing)*Fade(.62f,1.08f,R/B.Radius);
                M.UV[At].Y=FMath::Max(M.UV[At].Y,double(Foam));
                if(!Sample.bTouched)M.Colours[At]=Sample.Shade;
                Sample.bTouched=true;
                M.Colours[At]=M.Colours[At]*(1.f-.51f*Shade);
                M.Colours[At]+=B.Colour*(Amount*.019f*(1.f+Unit(B.Flash))*(1.f-Shade));
                M.Colours[At].A=1.f;
            }
        }
        for(int32 I=0;I<Wave.Num();++I)
        {
            // The signed, moving water column drives foam, independently of
            // the animated light that a swimmer contributes to the vertex.
            const FWavePoint& Q=Wave[I];
            Colours[I]=Q.bTouched?M.Colours[I].ToFColor(false):Q.Packed;
            M.UV[I].X=8.7f*(F.Level-Q.Depth)+M.P[I].Z+1300.f*(1.f-Q.Strength);
            M.N[I].Normalize();
            M.Tangents[I]=FProcMeshTangent(FVector(M.N[I].Z,0,-M.N[I].X).GetSafeNormal(),false);
        }
        if(Mesh->GetNumSections()>0)
            Mesh->UpdateMeshSection(0,M.P,M.N,M.UV,Colours,M.Tangents);
        else
            Mesh->CreateMeshSection(0,M.P,M.Tri,M.N,M.UV,Colours,M.Tangents,false);
    }
};


#include "CoastWater.inl"

static void Starfield(FPatch& M)
{
    // Soft light from a tilted belt of stars. The additive surface is behind
    // the planet, so the disc and rings naturally occult its filaments.
    auto Belt=[](float A){return .41f-.235f*FMath::Sin(A*2.f+.17f);};
    constexpr int32 Columns=289, Bands=33;
    for(int32 J=0;J<Bands;++J)
    for(int32 I=0;I<Columns;++I)
    {
        const float A=Tau*I/(Columns-1.f), B=-.04f+J*(1.31f/(Bands-1.f));
        const FVector D=Azimuth(A)*FMath::Cos(B)+Up*FMath::Sin(B);
        const float Clouds=Grain(D.X*8.+D.Z*6.,D.Y*6.+D.Z*9.);
        const float Dust=Grain(D.X*36.+D.Z*13.,D.Y*23.+D.Z*48.);
        const float Lane=B-Belt(A)+Clouds*.049f;
        const float Glow=1.f-Fade(.014f,.205f,FMath::Abs(Lane));
        const float Gap=Fade(.001f,.033f,FMath::Abs(Lane-.014f*Dust));
        const float DustLight=Glow*(.38f+.62f*Gap)*Unit(.61f+Clouds*.45f+Dust*.33f);
        FLinearColor C=Mix(FLinearColor(.057f,.103f,.24f),FLinearColor(.154f,.069f,.24f),.5f+Clouds);
        C.A=Fade(-.04f,.028f,B)*(1.f-Fade(.88f,1.26f,B))*(.007f+.023f*(1.f-Fade(.05f,.40f,B))+.058f*DustLight);
        const int32 Id=M.V(D*204000.f,-D,C);
        if(I&&J) M.ReverseStrip(Id-Columns-1,Columns);
    }
    FRandomStream Rng(5509);
    for(int32 I=0;I<2910;++I)
    {
        const float A=Rng.FRand()*Tau;
        const float B=I<1950 ? Rng.FRandRange(.045f,1.31f) :
                      Belt(A)+.14f*(Rng.FRand()+Rng.FRand()-1.f);
        const FVector Side=Azimuth(A+Tau*.25f);
        const FVector D=Azimuth(A)*FMath::Cos(B)+Up*FMath::Sin(B);
        const FVector N=FVector::CrossProduct(D,Side);
        const FVector Pos=D*196000.f;
        const float Power=FMath::Pow(Rng.FRand(),4.f);
        const float Size=Rng.FRandRange(104.f,186.f)+203.f*Power;
        FLinearColor C=Mix(FLinearColor(.46f,.68f,1.f),FLinearColor(.99f,.585f,.347f),FMath::Square(Rng.FRand()));
        C.A=(.145f+.56f*Power)*Fade(.045f,.145f,B);
        const int32 Pt=M.V(Pos,-D,C);
        C.A=0.f;
        for(int32 K=0;K<4;++K)
        {
            M.V(Pos+(K<2?N:Side)*((K%2?1.f:-1.f)*Size),-D,C);
        }
        M.Face(Pt,Pt+4,Pt+2); M.Face(Pt,Pt+1,Pt+4);
        M.Face(Pt,Pt+3,Pt+1); M.Face(Pt,Pt+2,Pt+3);
    }
}

// A single squall. Film time is used during the slow motion crossing so
// the same rain, illumination and bolt recur on replay. No simulation
// state or random stream is touched, including during a camera cut.
struct FSquall
{
    float Rain=0,Light=0,Clock=0;
    FSquall(const FLumeFrame& F,double Film,bool Clear){
        if(Clear)return;
        if(Film>=0.){
            Clock=float(Film);
            Rain=(.79f+.21f*Fade(0.f,3.7f,Clock))*(1.f-Fade(10.96f,13.98f,Clock));
            Light=Fade(10.24f,10.56f,Clock)*(1.f-Fade(10.56f,11.39f,Clock));
        }else if(!F.FirstLanding){
            Rain=F.ApproachingRain();
            Clock=F.Time;
        }
    }
};

// A ribbon with a feathered falloff across its width. Rain falls in
// centimetres, with shorter exposure for drops closest to the lens.
static void Filament(FPatch& M,const FVector& A,const FVector& B,const FVector& Camera,
                     float Width,FLinearColor C)
{
    const FVector Normal=(Camera-A).GetSafeNormal();
    const FVector Across=FVector::CrossProduct(B-A,Normal).GetSafeNormal()*Width;
    FLinearColor Edge=C;Edge.A=0.f;
    const int32 I=M.V(A-Across,Normal,Edge);
    M.V(A,Normal,C);M.V(A+Across,Normal,Edge);
    M.V(B-Across,Normal,Edge);M.V(B,Normal,C);M.V(B+Across,Normal,Edge);
    M.Strip(I,3);M.Strip(I+1,3);
}

static void Discharge(FPatch& M,FRandomStream& Bits,const FVector& Eye,FVector P,
                      const FVector& End,int32 Steps,float Width,float Power,bool Main)
{
    const FVector Axis=Azimuth(.713f+Tau*.25f);
    for(int32 I=0;I<Steps;I++){
        const FVector Guide=(End-P)/double(Steps-I);
        const float Step=float(Guide.Size());
        const FVector Jag=Axis*Bits.FRandRange(-.94f,.94f)+Up*Bits.FRandRange(-.22f,.48f);
        const FVector Next=I==Steps-1?End:P+Guide+Jag*FMath::Min(227.f,Step);
        const float G=Power*(Main?1.f-.26f*I/Steps:1.f-.79f*I/Steps);
        Filament(M,P,Next,Eye,Width*8.5f,FLinearColor(.27f,.52f,1.f,.148f*G));
        Filament(M,P,Next,Eye,Width*2.9f,FLinearColor(.40f,.60f,1.f,.36f*G));
        Filament(M,P,Next,Eye,Width,FLinearColor(.89f,.96f,1.f,G));
        if(Main && (I==13||I==18||I==24||I==29||I==32||I==35)){
            FVector BranchEnd=P+Axis*Bits.FRandRange(910.f,2090.f)*(I%2?1.:-1.)-Up*Bits.FRandRange(640.f,1480.f);
            Discharge(M,Bits,Eye,P,BranchEnd,15,Width*.68f,G*.91f,false);
        }
        P=Next;
    }
}

static void Weather(FPatch& M,const FSquall& S,const FLumeFrame& F,const FVector& Eye,const FVector& Look,
                    const FSurface& Sea)
{
    M.Reset();
    const float T=S.Clock;
    const FVector DriftAxis=FVector(254.,-379.,-1530.);
    const FVector Anchor=Eye+Look*1340.;
    // Wrap a three dimensional field around the camera. Every track has
    // its own fall speed and fades at the edges of the moving volume.
    FRandomStream Rng(int32(F.Seed^0x072ec4c9u));
    auto Wrap=[](double Delta){return Delta-4140.*FMath::FloorToDouble(Delta/4140.+.5);};
    for(int32 I=0;I<2170;I++){
        const float X=Rng.FRand()*4140.f,Y=Rng.FRand()*4140.f,Z=Rng.FRand()*4140.f;
        const float Speed=Rng.FRandRange(.69f,1.1f);
        const FVector D=FVector(X,Y,Z)+DriftAxis*(T*Speed)-Anchor;
        const FVector Q(Wrap(D.X),Wrap(D.Y),Wrap(D.Z));
        const FVector P=Anchor+Q;
        const float R=float((P-Eye).Size());
        if(R<220.f||FVector::DotProduct(P-Eye,Look)<.68*R||P.Z<=F.Surface(P.X,P.Y)+26.f)continue;
        const float A=Fade(220.f,610.f,R)*(1.f-Fade(1460.f,2070.f,float(Q.GetAbsMax())));
        const float Size=FMath::Clamp(.00071f*R,.54f,1.96f);
        const float Bright=(.043f+.115f*(Speed-.69f)+S.Light*.053f)*A*S.Rain;
        Filament(M,P,P+DriftAxis*(Speed*.016),Eye,Size,FLinearColor(.47f,.69f,.98f,Bright));
    }
    // Little rings on the surface around the subject. Centres are fixed to
    // the sea, with no HUD projection. Never draw rings over dry ground.
    if(const FLumeBody* Body=F.Get(F.Focus)){
        const int32 X0=FMath::FloorToInt(Body->Position.X/225.), Y0=FMath::FloorToInt(Body->Position.Y/225.);
        for(int32 Y=Y0-6;Y<=Y0+6;Y++)for(int32 X=X0-6;X<=X0+6;X++){
            FRandomStream R(int32(uint32(X)*46237u+uint32(Y)*8089u+F.Seed));
            float U=FMath::Frac(T*1.49f+R.FRand());
            const float PX=(X+R.FRand())*225.f,PY=(Y+R.FRand())*225.f;
            if(F.Bed(PX,PY)>-33.f)continue;
            const FVector C(PX,PY,0.);
            const float Alpha=.056f*S.Rain*FMath::Sin(3.14159f*U)*(1.f-Fade(820.f,1270.f,float((C-Body->Position).Size())));
            if(Alpha<.002f)continue;
            const float Radius=3.f+U*24.f;
            FVector Prev;
            for(int32 J=0;J<=12;J++){
                FVector Next=C+Azimuth(Tau*J/12.f)*Radius;
                Next.Z=Sea.At(Next.X,Next.Y)+.52f;
                if(J)Filament(M,Prev,Next,Eye,1.19f,FLinearColor(.42f,.74f,1.f,Alpha*(.64f+.36f*FMath::Cos(Tau*J/6.f+U))));
                Prev=Next;
            }
        }
    }
    if(S.Light>.01f){
        // One branching strike beyond the reef. Hold its shape through a
        // single soft rise and decay. There is no fullscreen flash.
        FRandomStream Arc(15736);
        const FVector Foot=FVector(Eye.X,Eye.Y,0.)+Azimuth(.706f)*18600.;
        const FVector Top=Foot+Up*6350.-Azimuth(.706f+Tau*.25f)*1090.;
        const float Pulse=Fade(10.40f,10.55f,T)*(1.f-Fade(10.60f,11.06f,T));
        if(Pulse>.005f){
            Discharge(M,Arc,Eye,Top,Foot,48,21.2f,Pulse,true);
            // Broken highlights run along the wind-driven waves towards
            // the lens. Land occludes the reflective patch like any mesh.
            const FVector Across=Azimuth(.706f+Tau*.25f);
            for(int32 I=0;I<285;I++){
                const float V=I/285.f,Spread=Arc.FRandRange(-1.f,1.f);
                const float D=2250.f+V*11000.f;
                const FVector Point=FVector(Eye.X,Eye.Y,10.)+Azimuth(.706f)*D+
                    Across*(Spread*D*(.036f-.025f*V)+14.f*FMath::Sin(T*6.f+I));
                if(F.Bed(Point.X,Point.Y)>-60.f)continue;
                const float Size=Arc.FRandRange(.0016f,.0115f)*D;
                const float G=Pulse*(.047f+.114f*V)*(1.f-FMath::Abs(Spread));
                const FVector Span=(Across+Up*Arc.FRandRange(-.11f,.11f))*Size;
                Filament(M,Point-Span,Point+Span,Eye,D*.0028f,FLinearColor(.34f,.62f,1.f,G));
            }
        }
    }
}

static int32 Drift(FPatch& M,const FLumeFrame& F,const FVector& Camera,
                   [[maybe_unused]] bool bFastView=false)
{
    M.Reset();
    for(const FLumeFood& Food:F.Food)
    {
        // Completed XY only. The presentation lift is also projected by
        // the reed and flow studies. Never infer motion from compact slots.
        const bool bPearl=Food.Type==2;
        const int32 Profile=F.Rules==LL_RULE_TASTE&&Food.Type==1?Food.Profile:0;
        const float Phase=static_cast<float>(Food.Position.X*.00213+Food.Position.Y*.00173);
        const float Breath=FMath::Sin(F.Time*1.7f+Phase);
        const FVector CentrePoint=Food.Position+Up*((bPearl?47.f:19.f)+4.7f*Breath);
        // Equal linear luminance under Glow8 for the two Taste profiles.
        constexpr float Green=.47f+(.2126f*(1.f-.083f)+.0722f*(.045f-.686f))/.7152f;
        const FLinearColor C=bPearl?FLinearColor(.322f,.764f,1.f,.83f):
            Profile==LL_TASTE_FLECK?FLinearColor(.083f,Green,.686f,.91f):
            FLinearColor(1.f,.47f,.045f,.91f);
        const bool Deep=F.bWild&&F.Elevation(Food.Position.X,Food.Position.Y)<F.Level-24;
        const float Bloom=Deep?1.f+.21f*(1.f-F.Daylight):1.f;
        const float Distance=float((Camera-CentrePoint).Size());
        const float Attenuation=1.f-.51f*Fade(2950.f,10500.f,Distance);
        FVector ToView=(Camera-CentrePoint).GetSafeNormal();
        if(ToView.IsNearlyZero())ToView=Up;
        FVector U=FVector::CrossProduct(Up,ToView).GetSafeNormal();
        if(U.IsNearlyZero())U=FVector::RightVector;
        const FVector V=FVector::CrossProduct(ToView,U);
        for(int32 J=0;J<(bPearl?3:1);++J)
        {
            // The same three discs now form a single paired pearl. A soft
            // central membrane connects two fixed lobes about its true centre.
            const bool Membrane=bPearl&&J==0;
            const float Offset=bPearl&&!Membrane?(J==1?-12.f:12.f):0.f;
            const FVector P=CentrePoint+U*Offset;
            const float Opacity=Attenuation*(Membrane?.24f:1.f);
            const float Core=Membrane?14.f:bPearl?7.3f:6.2f;
            const float Edge=Membrane?26.f:bPearl?14.5f:12.4f;
            const float Radius=Edge*Bloom*(1.f+.035f*Breath);
            FLinearColor CentreTint=Mix(C,FLinearColor(1.f,1.f,.94f,1.f),.57f);
            CentreTint.A=Opacity;
            const int32 Start=M.V(P,ToView,CentreTint);
            for(int32 K=0;K<10;++K){
                const float A=K*Tau*.1f;
                float Sine,Cosine;
                FMath::SinCos(&Sine,&Cosine,A);
                const FVector Dir=U*Cosine+V*Sine;
                FLinearColor Mid=C;
                Mid.A=Opacity*.55f;
                // Five bright and five dim sectors form a grainy rim.
                // Redistribute opacity within the same disc, leaving the
                // nucleus, outer boundary and cached indices unchanged.
                if(Profile==LL_TASTE_GRAIN)Mid.A+=Opacity*(K%2?-.37f:.37f);
                FLinearColor Halo=C;
                Halo.A=0;
                M.V(P+Dir*Core,ToView,Mid);
                M.V(P+Dir*Radius,ToView,Halo);
                const int32 Id=Start+1+K*2,Next=Start+1+((K+1)%10)*2;
                M.Face(Start,Next,Id);
                M.Face(Id,Next,Next+1);
                M.Face(Id,Next+1,Id+1);
            }
        }
    }
    const int32 FoodVertices=M.P.Num();
    // Silt rises from the exposed shoals. All positions are functions of
    // seed and simulation time, including when scrubbing back to the tide.
    const float WaterColumn=1.f-Fade(153.f,175.f,F.Time);
    if(WaterColumn>0.f)
    {
        // A small drifting volume in front of the far water sheet creates
        // parallax on the descent. Its seam fades before the next wrap.
        FRandomStream Silt(int32(F.Seed^0xac48d3efu));
        auto Fold=[](double X){return X-2800.*FMath::FloorToDouble(X/2800.+.5);};
        for(int32 K=0;K<620;++K)
        {
            const float T=F.Time*Silt.FRandRange(.43f,1.13f);
            const float X=Silt.FRand()*2800.f,Y=Silt.FRand()*2800.f;
            const float Z=Silt.FRandRange(-422.f,712.f);
            const FVector D(Fold(X+8.f*T-Camera.X),Fold(Y-5.f*T-Camera.Y),Z-Camera.Z);
            const float Range=float(D.Size());
            const float A=WaterColumn*.21f*Fade(80.f,293.f,Range)*(1.f-Fade(930.f,1390.f,Range));
            const float Size=Silt.FRandRange(.28f,1.56f);
            const FVector P=Camera+D+Up*(17.f*FMath::Sin(T*.47f+K));
            M.Spore(P,FVector::RightVector,FVector(.53,0.,1.)*Size*1.51,Size,FLinearColor(.34f,.671f,.76f,A));
        }
    }
    FRandomStream RNG(static_cast<int32>(F.Seed^0x76ac8143u));
    // Keep drifting pollen sparse beside the bright cores of real food.
    // At 10x keep a fixed subset of the same paths. Never trim food or
    // change particle membership as the lens pans across the shore.
    constexpr int32 PollenCount = 784;
    const int32 VisiblePollen = bFastView ? PollenCount / 4 : PollenCount;
    for (int32 I = 0; I < VisiblePollen; ++I)
    {
        const float A=RNG.FRand()*Tau;
        const float X=RNG.FRand()*FLumeFrame::Width,Y=RNG.FRand()*FLumeFrame::Depth;
        const float Phase=FMath::Frac(RNG.FRand()+(.018f+.022f*RNG.FRand())*F.Time);
        const float Size=RNG.FRandRange(.61f,2.96f);
        const float Distance=FMath::Abs(X-static_cast<float>(Camera.X))+FMath::Abs(Y-static_cast<float>(Camera.Y));
        // Keep the number of spores stable as the camera moves so this
        // remains a vertex-buffer update rather than a topology change.
        if(F.Bed(X,Y)<-182.f && WaterColumn<=0.f) continue;
        const float Height=F.Surface(X,Y)+23.f+360.f*Phase-342.f*WaterColumn;
        const FVector P=FVector(X,Y,Height)+Azimuth(A+F.Time*.29f)*64.f;
        const float Alpha=FMath::Sin(Phase*Tau*.5f)*(.032f+.092f*Fade(1.f,3.f,Size))*
                          (1.f-Fade(3500.f,6500.f,Distance))*(F.Bed(X,Y)<-182.f?WaterColumn:1.f);
        M.Spore(P,FVector::ForwardVector,Up*Size*1.3f,Size,FLinearColor(.29f,.785f,.92f,Alpha));
    }
    return FoodVertices;
}
} // namespace LumeCoast

struct FLumeCoastStage
{
    // Non-owning component references. Owner retains registered components
    // until EndPlay. Rebuilding a stage never spawns actors per frame.
    TWeakObjectPtr<AActor> Holder;
    UProceduralMeshComponent* Rock=nullptr;
    UProceduralMeshComponent* Damp=nullptr;
    LumeCoast::FWetBank Bank;
    UProceduralMeshComponent* Sea=nullptr;
    UProceduralMeshComponent* Floor=nullptr;
    UProceduralMeshComponent* Kelp=nullptr;
    UMaterialInstanceDynamic* Blades=nullptr;
    UMaterialInstanceDynamic* Deep=nullptr;
    UMaterialInstanceDynamic* Basalt=nullptr;
    float LastDepth=-1;
    UProceduralMeshComponent* Garden=nullptr;
    UProceduralMeshComponent* Lamps=nullptr;
    UProceduralMeshComponent* Particles=nullptr;
    UProceduralMeshComponent* Rain=nullptr;
    UProceduralMeshComponent* Wake=nullptr;
    LumeCoast::FPatch Fringe;
    int32 WakeCount=-1;
    int32 LastFocus=INDEX_NONE;
    LumeCoast::FPatch Drops;
    float Storm=-1,Light=-1,CloudTime=-1;
    int32 DropCount=-1;
    UProceduralMeshComponent* Planet=nullptr;
    UProceduralMeshComponent* Stars=nullptr;
    UProceduralMeshComponent* Clouds=nullptr;
    UMaterialInstanceDynamic* Vapour=nullptr;
    UMaterialInstanceDynamic* Waves=nullptr;
    UDirectionalLightComponent* Key=nullptr;
    UDirectionalLightComponent* Fill=nullptr;
    UDirectionalLightComponent* Moon=nullptr;
    USkyLightComponent* Sky=nullptr;
    UExponentialHeightFogComponent* Mist=nullptr;
    UPointLightComponent* SubjectLight=nullptr;
    LumeCoast::FSurface Ocean;
    LumeCoast::FPatch Floating;
    int32 LastTide=INDEX_NONE;
    int32 LastParticles=INDEX_NONE;
    bool bLastFastView = false;
    int32 LastFoodVertices=INDEX_NONE;
    uint32 LastRules=LL_RULE_UNKNOWN;
    float LastDay=-1.f;
    float LastTime=-1.f;
    FVector LastCamera=FVector::ZeroVector;
    uint32 Seed=0;
    bool Wild=false;
    bool Showcase=false;
};

void FLumeHabitat::Init(AActor* Owner)
{
    using namespace LumeCoast;
    if(!IsValid(Owner)||!Owner->GetRootComponent()||(Stage&&Stage->Holder.Get()==Owner)) return;
    Stage=MakeShared<FLumeCoastStage>();
    FLumeCoastStage& S=*Stage;
    S.Holder=Owner;
    S.Showcase=FParse::Param(FCommandLine::Get(),TEXT("LumeShowcase"))||
               FParse::Param(FCommandLine::Get(),TEXT("LumeCapture"));
    S.Key=Part<UDirectionalLightComponent>(Owner,TEXT("CoastSun"));
    S.Key->SetRelativeRotation(FRotator(-8.,-163.,0.));
    S.Key->SetAtmosphereSunLight(true);
    S.Key->SetAtmosphereSunLightIndex(0);
    S.Key->SetLightSourceAngle(2.15f);
    S.Key->ContactShadowLength = .035f;
    S.Key->SetSpecularScale(.78f);
    S.Key->SetDynamicShadowDistanceMovableLight(21800.f);
    S.Key->SetVolumetricScatteringIntensity(1.14f);
    S.Key->SetIntensity(9.5f);
    S.Key->RegisterComponent();

    S.Fill=Part<UDirectionalLightComponent>(Owner,TEXT("CoastPlanetshine"));
    S.Fill->SetAtmosphereSunLight(false);
    S.Fill->SetCastShadows(false);
    S.Fill->SetSpecularScale(.28f);
    S.Fill->SetRelativeRotation(FRotator(-50.,-31.,0.));
    S.Fill->SetLightColor(FLinearColor(.29f,.62f,1.f));
    S.Fill->SetIntensity(1.32f);
    S.Fill->RegisterComponent();
    // The second atmospheric light keeps the sea and the dark side of the
    // islands readable while the sun travels below the horizon.
    S.Moon=Part<UDirectionalLightComponent>(Owner,TEXT("OrbitalDawn"));
    S.Moon->SetAtmosphereSunLight(true);
    S.Moon->SetAtmosphereSunLightIndex(1);
    S.Moon->SetRelativeRotation(FRotator(-18.,-127.,0.));
    S.Moon->SetCastShadows(false);
    S.Moon->SetLightSourceAngle(5.f);
    S.Moon->SetSpecularScale(.46f);
    S.Moon->SetLightColor(FLinearColor(.237f,.59f,1.f));
    S.Moon->SetIntensity(0.f);
    S.Moon->RegisterComponent();

    USkyAtmosphereComponent* Air=Part<USkyAtmosphereComponent>(Owner,TEXT("CoastAir"));
    Air->SetMieAnisotropy(.79f);
    Air->SetMieScatteringScale(.0033f);
    Air->SetRayleighScatteringScale(.055f);
    Air->SetMultiScatteringFactor(1.35f);
    Air->RegisterComponent();
    S.Mist=Part<UExponentialHeightFogComponent>(Owner,TEXT("CoastMist"));
    S.Mist->SetFogHeightFalloff(.325f);
    S.Mist->SetFogDensity(.023f);
    S.Mist->SetFogMaxOpacity(.59f);
    S.Mist->SetStartDistance(927.f);
    S.Mist->SetFogCutoffDistance(0.f);
    S.Mist->SetDirectionalInscatteringExponent(10.f);
    S.Mist->SetDirectionalInscatteringStartDistance(1900.f);
    S.Mist->SetVolumetricFog(true);
    S.Mist->SetVolumetricFogDistance(16384.f);
    S.Mist->SetVolumetricFogScatteringDistribution(.61f);
    S.Mist->SetVolumetricFogExtinctionScale(.86f);
    S.Mist->RegisterComponent();

    S.Sky=Part<USkyLightComponent>(Owner,TEXT("CoastSkylight"));
    S.Sky->SetRealTimeCaptureEnabled(true);
    S.Sky->SetLowerHemisphereColor(FLinearColor(.021f,.043f,.07f));
    S.Sky->SetIntensity(1.f);
    S.Sky->RegisterComponent();
    S.SubjectLight=Part<UPointLightComponent>(Owner,TEXT("LumeSpill"));
    S.SubjectLight->SetCastShadows(false);
    S.SubjectLight->SetUseInverseSquaredFalloff(false);
    S.SubjectLight->SetSourceRadius(48.f);
    S.SubjectLight->SetSpecularScale(.34f);
    S.SubjectLight->SetLightFalloffExponent(2.26f);
    S.SubjectLight->SetIntensity(0.f);
    S.SubjectLight->RegisterComponent();

    S.Floor=Geometry(Owner,TEXT("PelagicShelf"),TEXT("Current"),false);
    S.Floor->SetTranslucentSortPriority(-50);
    S.Deep=S.Floor->CreateDynamicMaterialInstance(0);
    FPatch Plain;
    for(int32 Y=-1;Y<2;Y+=2)
    for(int32 X=-1;X<2;X+=2)
        Plain.V(Centre+FVector(80000.*X,80000.*Y,PelagicFloor),Up,FLinearColor::White);
    Plain.Strip(0,2);Plain.Publish(S.Floor);
    S.Kelp=Geometry(Owner,TEXT("KelpBed"),TEXT("Kelp"),false);
    S.Kelp->SetTranslucentSortPriority(-40);
    S.Blades=S.Kelp->CreateDynamicMaterialInstance(0);
    S.Kelp->SetVisibility(false);
    S.Rock=Geometry(Owner,TEXT("IntertidalStone"),TEXT("Stone"),true);
    S.Damp=Geometry(Owner,TEXT("WetBank"),TEXT("Glass"),false);
    S.Damp->SetTranslucentSortPriority(-1);
    S.Basalt=S.Rock->CreateDynamicMaterialInstance(0);
    S.Garden=Geometry(Owner,TEXT("TidalGarden"),TEXT("Bloom"),true);
    S.Lamps=Geometry(Owner,TEXT("LuminousPollen"),TEXT("Glow"),false);
    S.Sea=Geometry(Owner,TEXT("LiquidMirror"),TEXT("Water"),false);
    S.Waves=S.Sea->CreateDynamicMaterialInstance(0);
    S.Particles=Geometry(Owner,TEXT("LivingTide"),TEXT("Glow"),false);
    S.Wake=Geometry(Owner,TEXT("BreakingWake"),TEXT("Glow"),false);
    S.Wake->SetTranslucentSortPriority(1);
    S.Rain=Geometry(Owner,TEXT("FirstRain"),TEXT("Glow"),false);
    S.Rain->SetTranslucentSortPriority(5);
    S.Rain->SetVisibility(false);
    S.Planet=Geometry(Owner,TEXT("RingedGiant"),TEXT("Planet"),false);
    S.Stars=Geometry(Owner,TEXT("DistantSky"),TEXT("Glow"),false);

    UProceduralMeshComponent* Range=Geometry(Owner,TEXT("OuterHeadlands"),TEXT("Stone"),false);
    if(S.Basalt)Range->SetMaterial(0,S.Basalt);
    FPatch M;
    Headlands(M); M.Publish(Range);
    M.Reset(); Giant(M); M.Publish(S.Planet);
    M.Reset(); Starfield(M); M.Publish(S.Stars);
    // The distant layer sits in front of the planet, above the relief.
    S.Clouds=Geometry(Owner,TEXT("CloudBanks"),TEXT("Stratus"),false);
    S.Clouds->SetTranslucentSortPriority(1);
    S.Vapour=S.Clouds->CreateDynamicMaterialInstance(0);
    M.Reset();
    for(int32 J=0;J<=9;J++)
    for(int32 I=0;I<=64;I++){
        const float Alt=.099f*J;
        const FVector Ray=Azimuth(Tau*I/64.f)*FMath::Cos(Alt)+Up*FMath::Sin(Alt);
        const int32 P=M.V(Ray*112000.,-Ray,FLinearColor::White);
        if(J&&I)M.ReverseStrip(P-66,65);
    }
    M.Publish(S.Clouds);
}

void FLumeHabitat::Draw(const FLumeFrame& F,const FVector& Camera,const FVector& Look,double Film,bool bCalm,
                        TConstArrayView<FVector4> Pads, bool bFastView)
{
    using namespace LumeCoast;
    if(!Stage||!Stage->Holder.IsValid()||F.Height.Num()!=181*118)return;
    FLumeCoastStage& S=*Stage;
    if(S.LastTide==INDEX_NONE||S.Seed!=F.Seed||S.Wild!=F.bWild)
    {
        S.Wild=F.bWild;
        S.Seed=F.Seed;
        S.LastTide=INDEX_NONE;
        S.LastTime=-1.f;
        S.LastParticles=INDEX_NONE;
        S.LastDay=-1.f;
        S.LastDepth=-1.f;
        S.Kelp->ClearAllMeshSections();
        FPatch Soil,Plants,Lanterns;
        BuildBed(F,Soil);
        S.Bank.Cache(Soil);
        Outcrops(F,Soil,Plants,Lanterns);
        Scree(F,Soil,S.Showcase);
        Soil.Publish(S.Rock);
        Grow(F,Plants,Lanterns,S.Showcase);
        Plants.Publish(S.Garden); Lanterns.Publish(S.Lamps);
        S.Ocean.Init(F);
    }
    const float Depth=1.f-Fade(156.f,180.f,F.Time);
    const bool Underwater = F.Time < KelpFadeEnd;
    if (Underwater && !S.Kelp->GetNumSections())
    {
        FPatch Forest;
        KelpBed(F,Forest);
        Forest.Publish(S.Kelp);
    }
    if (S.Kelp->IsVisible() != Underwater) S.Kelp->SetVisibility(Underwater);
    if (Underwater && S.Blades && S.LastTime != F.Time)
        S.Blades->SetScalarParameterValue(TEXT("LumeTime"),F.Time);
    const FSquall Gale(F,Film,bCalm);
    const bool WeatherChange=Gale.Rain!=S.Storm||Gale.Light!=S.Light;
    const bool bTide=S.LastTide!=F.Level;
    // A paused recording can replace another rule at exactly this seed and
    // time. Neither the compact food slots nor the actors carry across.
    const bool bAdvance=bTide||S.LastTime!=F.Time||S.LastRules!=F.Rules;
    const bool bRefocus=S.LastFocus!=F.Focus;
    if(bTide)
    {
        const FVector TideOffset=Up*((ShelfDatum-F.Level)*8.7f);
        S.Bank.Draw(S.Damp,F.Level);
        S.Rock->SetRelativeLocation(TideOffset);
        S.Garden->SetRelativeLocation(TideOffset);
        S.Lamps->SetRelativeLocation(TideOffset);
        S.Ocean.Colour(F.Level);
        S.LastTide=F.Level;
    }
    if(bAdvance&&F.Time>=155.f)S.Ocean.Draw(S.Sea,F);
    if(bAdvance||bRefocus)
    {
        const FLumeBody* Swimmer=F.Get(F.Focus);
        if(Swimmer&&F.Time>=180.f)Swash(S.Fringe,S.Ocean,F,*Swimmer,Pads,S.Showcase);
        else S.Fringe.Reset();
        if(!S.Fringe.P.IsEmpty()||S.WakeCount>0)
            S.Fringe.Publish(S.Wake,S.WakeCount==S.Fringe.P.Num());
        S.WakeCount=S.Fringe.P.Num();
        S.LastFocus=F.Focus;
    }
    const bool bWet=Gale.Rain>.001f;
    if(bWet!=S.Rain->IsVisible()) S.Rain->SetVisibility(bWet);
    if(bWet&&(bAdvance||bRefocus||S.CloudTime!=Gale.Clock||WeatherChange||!S.LastCamera.Equals(Camera,.01))){
        Weather(S.Drops,Gale,F,Camera,Look,S.Ocean);
        // Each streak uses six vertices and identical indices in one batch.
        S.Drops.Publish(S.Rain,S.DropCount==S.Drops.P.Num());
        S.DropCount=S.Drops.P.Num();
    }
    // One visual clock for the moving wet band, clouds, sea and water column.
    const float Sun=Unit((F.Daylight-.115f)/.885f);
    static const FName LightName(TEXT("SkyPower")), TimeName(TEXT("LumeTime")), RainName(TEXT("Squall"));
    for(UMaterialInstanceDynamic* Surface:{S.Deep,S.Waves,S.Basalt,S.Vapour})
    {
        if(!Surface)continue;
        if(WeatherChange)Surface->SetScalarParameterValue(RainName,Gale.Rain);
        if(bAdvance){
            Surface->SetScalarParameterValue(LightName,Sun);
            Surface->SetScalarParameterValue(TimeName,F.Time);
        }
    }
    if(WeatherChange&&S.Vapour){
        S.Vapour->SetScalarParameterValue(FName(TEXT("Corona")),Gale.Light);
    }
    S.Storm=Gale.Rain;S.Light=Gale.Light;S.CloudTime=Gale.Clock;
    const bool bDepthChange=Depth!=S.LastDepth;
    if(bDepthChange){
        const bool Under=Depth>0.f;
        S.Rock->SetVisibility(!Under); S.Garden->SetVisibility(!Under);S.Lamps->SetVisibility(!Under);
        S.Floor->SetVisibility(F.Time<172.f);
        S.Sea->SetVisibility(F.Time>=155.f);
        S.Sea->SetRelativeLocation(Up*(-600.*(1.-Fade(172.f,180.f,F.Time))));
        S.LastDepth=Depth;
    }
    // The surface is a full screen of refracted light until the surfacing
    // move begins. Re-enable its geometry before the two layers dissolve.
    if(F.Time>=155.f && !S.Sea->IsVisible())S.Sea->SetVisibility(true);
    if(F.Time<155.f && S.Sea->IsVisible())S.Sea->SetVisibility(false);
    if(WeatherChange||bDepthChange||S.LastDay!=F.Daylight||bTide||(bAdvance&&F.FirstLanding>0))
    {
        // A warm grazing key catches plate rims and stone. The diffuse sky
        // stays cool, even when a break in the storm reveals the sun.
        // Keep the low sun in the crossing. On subsequent days a higher
        // arc lights the landward side of the shelf and shortens shadows.
        const FCoastLight Light(F);
        const FRotator Direction(Light.Pitch,Light.Yaw,0.);
        S.Key->SetRelativeRotation(Direction);
        if (S.Waves)
        {
            const FVector ToSun = -Direction.Vector();
            S.Waves->SetVectorParameterValue(TEXT("SunDirection"),
                FLinearColor(float(ToSun.X),float(ToSun.Y),float(ToSun.Z)));
        }
        S.Key->SetIntensity((.21f+(11.2f-3.1f*Light.Rise)*Sun)*(1.f-.89f*Depth)*(1.f-.73f*Gale.Rain));
        S.Moon->SetIntensity(2.37f*(1.f-Fade(.035f,.78f,Sun)));
        S.Key->SetLightColor(Mix(FLinearColor(.19f,.34f,1.f),FLinearColor(1.f,.781f,.596f),Sun));
        S.Fill->SetIntensity(1.23f+.24f*Sun-.41f*Depth+.76f*Gale.Rain+2.13f*Gale.Light);
        S.Mist->SetFogDensity(.030f-.027f*Depth+.018f*Gale.Rain);
        S.Sky->SetIntensity((1.18f-.91f*Depth)*(1.f-.39f*Gale.Rain));
        S.Mist->SetFogInscatteringColor(Mix(FLinearColor(.044f,.132f,.263f),FLinearColor(.165f,.31f,.421f),Sun));
        S.Mist->SetDirectionalInscatteringColor(Mix(FLinearColor(.084f,.143f,.226f),FLinearColor(.64f,.358f,.191f),Sun*(1.f-.71f*Gale.Rain)));
        S.LastDay=F.Daylight;
    }
    if(const FLumeBody* Lume=F.Get(F.Focus))
    {
        // A fresh bud borrows the existing spill light for the duration
        // of the membrane opening. Both parent and bud use the same anchor.
        const FLumeBody* Bud=Lume->Parent?Lume:nullptr;
        if(!Bud||F.Tick-Bud->Birth>=18){
            for(const FLumeBody& Child:F.Bodies)
                if(Child.Parent==Lume->Id&&F.Tick-Child.Birth<18){Bud=&Child;break;}
        }
        const float Age=Bud?F.Time-Bud->Birth/16.f:2.f;
        const float Pulse=Fade(0.f,.12f,Age)*(1.f-Fade(.46f,1.08f,Age));
        const FVector Anchor=Lume->Position+Up*(Lume->Radius*(.47f+.39f*Lume->Ground));
        const FVector Source=Pulse>0.f?FMath::Lerp(Anchor,Bud->Position+Up*(.62f*Bud->Radius),double(Pulse)):Anchor;
        S.SubjectLight->SetRelativeLocation(Source);
        S.SubjectLight->SetLightColor(Mix(Lume->Colour,FLinearColor(1.f,.195f,.439f),Pulse),false);
        S.SubjectLight->SetAttenuationRadius(Lume->Radius*(2.41f-.41f*Pulse));
        S.SubjectLight->SetIntensity(.29f+Lume->Flash*.62f+.22f*FMath::Abs(Lume->Signal)+1.51f*Pulse);
    }
    else S.SubjectLight->SetIntensity(0.f);

    // Put the stars at infinity, with no jitter or camera parallax.
    S.Planet->SetRelativeLocation(Camera+PlanetBearing*145000.);
    S.Stars->SetRelativeLocation(Camera);
    S.Clouds->SetRelativeLocation(Camera);
    if(S.Clouds->IsVisible()!=(F.Time>=154.f))S.Clouds->SetVisibility(F.Time>=154.f);
    if (!bAdvance && bFastView == S.bLastFastView && S.LastCamera.Equals(Camera,.01)) return;
    S.bLastFastView = bFastView;
    S.LastRules=F.Rules;
    S.LastCamera=Camera;
    S.LastTime=F.Time;
    // A seek can trade eight 21-vertex food discs for 21 eight-vertex
    // spores. Reuse indices only if the boundary between them also matches.
    const int32 FoodVertices=Drift(S.Floating,F,Camera,bFastView);
    S.Floating.Publish(S.Particles,S.LastParticles==S.Floating.P.Num()&&S.LastFoodVertices==FoodVertices);
    S.LastFoodVertices=FoodVertices;
    S.LastParticles=S.Floating.P.Num();
}
