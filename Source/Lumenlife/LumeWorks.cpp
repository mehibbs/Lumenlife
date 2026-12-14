#include "LumeWorks.h"
#include "LumeFrame.h"
#include "LumeRings.h"
#include "LumeMaterials.h"
#include "WithinReachGrip.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/Actor.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"
#include <type_traits>

namespace LumeWeave
{
using LumeRings::Tau;
static const FVector Up(0,0,1);
static float Sat(float X){return FMath::Clamp(X,0.f,1.f);}
static FLinearColor Mix(const FLinearColor& A,const FLinearColor& B,float V)
{
    return A+(B-A)*Sat(V);
}

// The reeds and their joints share just three mesh components. Keep their
// arrays live, and reuse a section only when the entire index stream matches.
struct FPass
{
    TWeakObjectPtr<UProceduralMeshComponent> Geometry;
    TArray<FVector> P,N;
    TArray<FVector2D> UV;
    TArray<FProcMeshTangent> Tangents;
    TArray<FLinearColor> Pigment;
    TArray<int32> Tri,LastTri;
    int32 Previous=0;

    void Init(AActor* Owner,const TCHAR* Label,const TCHAR* Material,int32 Order)
    {
        auto* Mesh=NewObject<UProceduralMeshComponent>(Owner,FName(Label),RF_Transient);
        Owner->AddInstanceComponent(Mesh);
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetupAttachment(Owner->GetRootComponent());
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetTranslucentSortPriority(Order);
        Mesh->SetCastShadow(Order==0);
        Mesh->SetMaterial(0,ULumeMaterials::Get(FName(Material)));
        Mesh->RegisterComponent();
        Geometry=Mesh;
    }
    void Reset()
    {
        P.Reset();N.Reset();UV.Reset();Tangents.Reset();Pigment.Reset();Tri.Reset();
    }
    int32 V(const FVector& A,const FVector& Normal,const FLinearColor& C,float U=0,float T=0)
    {
        const FVector Ref=FMath::Abs(Normal.X)>.9?FVector::RightVector:FVector::ForwardVector;
        Tangents.Emplace(FVector::CrossProduct(Normal,Ref).GetSafeNormal(),false);
        N.Add(Normal);UV.Emplace(U,T);Pigment.Add(C);
        return P.Add(A);
    }
    void Strip(int32 A,int32 Step)
    {
        Tri.Add(A);Tri.Add(A+Step);Tri.Add(A+1);
        Tri.Add(A+1);Tri.Add(A+Step);Tri.Add(A+Step+1);
    }
    void Draw()
    {
        auto* Mesh=Geometry.Get();
        if(!Mesh)return;
        const TArray<FVector2D> Empty;
        if(!P.Num()){
            if(Previous)Mesh->ClearMeshSection(0);
            LastTri.Reset();
        }else if(Previous==P.Num()&&Tri==LastTri){
            Mesh->UpdateMeshSection_LinearColor(0,P,N,UV,Empty,Empty,Empty,Pigment,Tangents,false);
        }else{
            Mesh->CreateMeshSection_LinearColor(0,P,Tri,N,UV,Empty,Empty,Empty,Pigment,Tangents,false,false);
            LastTri=Tri;
        }
        Previous=P.Num();
    }
};

// Transport the cross section along a strand. Toning down the underside and
// lighting the facing edge helps the helix read at the scale of a paw.
template<class FCurve> static void Fibre(FPass& D,FCurve Curve,FLinearColor C,
                                         int32 Steps,int32 Sides,float Base,float Tip,bool Taper=false,
                                         const float* Stations=nullptr,float Grip=-1.f)
{
    FVector Guide=Up;
    FVector P=Curve(0.f),Prev=P;
    const auto* Samples=LumeRings::UnitRing(Sides);
    for(int32 I=0;I<=Steps;I++){
        const float T=Stations?Stations[I]:float(I)/Steps;
        const FVector Next=I<Steps?Curve(Stations?Stations[I+1]:float(I+1)/Steps):P;
        FVector Span=Next-Prev;
        if(!Span.Normalize())Span=FVector::ForwardVector;
        FVector Side=FVector::CrossProduct(Span,Guide);
        if(!Side.Normalize()){
            Guide=FVector::RightVector;
            Side=FVector::CrossProduct(Span,Guide).GetSafeNormal();
        }
        Guide=FVector::CrossProduct(Side,Span);
        const float End=Taper?FMath::Min(1.f,7.f*FMath::Min(T,1.f-T)):1.f;
        float Radius=FMath::Lerp(Base,Tip,T)*(.015f+.985f*End*(2.f-End));
        if(Grip>=0.f){
            // Even a hand at the very end needs a shaft between the pads.
            const float Clasp=1.f-FMath::SmoothStep(.01f,.095f,FMath::Abs(T-Grip));
            Radius=FMath::Max(Radius,.65f*Base*Clasp);
        }
        for(int32 J=0;J<=Sides;J++){
            const auto [U,S,A]=Samples?Samples[J]:LumeRings::FRingSample(J,Sides);
            const FVector Radial=Side*A-Guide*S;
            const FVector Normal=End<1.f?(Radial+Span*((T<.5f?-1.f:1.f)*(1.f-End))).GetSafeNormal():Radial;
            FLinearColor Shade=C*((.73f+.27f*float(Normal.Z))*(.46f+.54f*End));Shade.A=C.A;
            const int32 K=D.V(P+Radial*Radius,Normal,Shade,U,T);
            if(I&&J)D.Strip(K-Sides-2,Sides+1);
        }
        Prev=P;P=Next;
    }
}

// A smooth bead with a small, bright crown and no visible seam at its poles.
static void Drop(FPass& D,const FVector& P,float R,FLinearColor C,int32 Sides)
{
    const int32 Top=D.V(P+Up*R,Up,C,0,1),Bottom=D.V(P-Up*R,-Up,C);
    for(int32 I=0;I<Sides;I++){
        float S,A; FMath::SinCos(&S,&A,Tau*I/Sides);
        for(int32 J=0;J<3;J++){
            const FVector Normal(A*(J==1?1.:.74536),S*(J==1?1.:.74536),(J-1)*.666667);
            D.V(P+Normal*R,Normal,C,float(I)/Sides,.25f*(J+1));
        }
        const int32 First=Top+2+3*I,Other=Top+2+3*((I+1)%Sides);
        D.Tri.Add(Bottom);D.Tri.Add(First);D.Tri.Add(Other);
        for(int32 J=0;J<2;J++){
            D.Tri.Add(First+J);D.Tri.Add(First+J+1);D.Tri.Add(Other+J);
            D.Tri.Add(Other+J);D.Tri.Add(First+J+1);D.Tri.Add(Other+J+1);
        }
        D.Tri.Add(Top);D.Tri.Add(Other+2);D.Tri.Add(First+2);
    }
}

static bool LinkedOnce(const FLumeFrond& Piece,int32 Peer)
{
    int32 Count=0;
    for(int32 Link:Piece.Links)if(Link==Peer)++Count;
    return Count==1;
}

static const FLumeFrond* LinkedPeer(const FLumeFrame& Frame,const FLumeFrond& Piece,int32 Id)
{
    if(Id<=0||Id==Piece.Id||!Frame.Fronds.IsValidIndex(Id-1))return nullptr;
    const auto& Peer=Frame.Fronds[Id-1];
    if(Peer.Id!=Id||!LinkedOnce(Piece,Id)||!LinkedOnce(Peer,Piece.Id))return nullptr;
    return &Peer;
}

static float PlacementFlex(const FLumeFrame& F,const FLumeFrond& Piece)
{
    if(Piece.Owner||Piece.Placed<=0||Piece.Placed>F.Tick||Piece.Placed<Piece.HeldSince)return 1.f;
    return FMath::SmoothStep(0.f,4.f,F.Time*16.f-Piece.Placed);
}

static float ArchHeight(float Supports,float Branches)
{
    const float Single=.36f+.088f*Branches;
    if(Supports<=1.f)return FMath::Lerp(.024f,Single,Supports);
    const float Pair=.755f+.042f*Branches;
    if(Supports<=2.f)return FMath::Lerp(Single,FMath::Min(.97f,Pair),Supports-1.f);
    return FMath::Min(.97f,Pair+.12f*(Supports-2.f));
}

struct FReed
{
    const FLumeFrame& World;
    const FLumeFrond& Piece;
    FVector Axis,Side;
    float Span,Breadth,Curve,ColourKey,Fresh,Damp;
    float Hold=0.f,Grip=-1.f,Load=0.f,Settle=1.f,ReleaseLift=0.f;
    float Fork,ForkSide,Fray,Crease=-1.f;
    float FootA=0,FootB=0;
    int32 Degree=0;
    FLinearColor Stem,Tip,Petal,Fire;

    FReed(const FLumeFrame& F,const FLumeFrond& B,int32 Featured):World(F),Piece(B)
    {
        float S,C;
        FMath::SinCos(&S,&C,B.Angle);
        Axis=FVector(C,S,0.);
        Side=FVector(-Axis.Y,Axis.X,0.);
        Span=FMath::Max(1.f,B.Half);
        Breadth=FMath::Max(1.f,B.Width);
        const FLumeBody* Carrier=B.Owner>0?F.Get(B.Owner):nullptr;
        if(Carrier&&Carrier->Holding==B.Id)BindHand(*Carrier);
        if(!B.Owner&&B.Placed>0&&B.Placed<=F.Tick&&B.Placed>=B.HeldSince){
            // After another grab the old offset no longer identifies this
            // placement. Leave the mark off until the next recorded move.
            if(B.Maker&&B.Revision>0&&B.HeldSince>=B.Born)Crease=Sat(.5f+.5f*B.GrabOffset/Span);
            // The completed placement already owns its links. Only vertical
            // flex settles over the next four ticks, including after a seek.
            Settle=PlacementFlex(F,B);
            if(Settle<1.f){
                const auto* Maker=F.Get(B.Maker);
                ReleaseLift=Maker?.34f*Maker->Radius:.5f*Breadth;
            }
        }
        float Supports=0.f,Branches=0.f;
        bool Served=B.Uses>0;
        for(const int32 J:B.Links){
            const auto* Peer=LinkedPeer(F,B,J);
            if(!Peer)continue;
            ++Degree;
            Served|=Peer->Uses>0;
            // Ties are immediate, but the supporting leaf takes up the
            // new load over the same interval as the placed leaf.
            const float Tension=PlacementFlex(F,*Peer);
            Supports+=Tension;
            for(const int32 K:Peer->Links)if(K!=B.Id&&LinkedPeer(F,*Peer,K))Branches+=Tension;
        }
        const uint32 Key=uint32(B.Id)*2654435761u+F.Seed*3457u;
        // The fork stays with the leaf through each move until it regrows.
        const uint32 Vein=Key^(uint32(B.Born)*2246822519u);
        ColourKey=float((Vein>>11)&255u)/255.f;
        Fork=.22f+.40f*float((Vein>>20)&255u)/255.f;
        ForkSide=(Vein&256u)?1.f:-1.f;
        // Neighbouring reeds can germinate in the same tick. Stagger
        // unfurling in simulation time, except for already handled pieces.
        if(!Degree&&!B.Owner&&!B.Maker&&B.Age<3.f){
            const float Delay=1.45f*float(Key&255u)/255.f;
            const float Open=FMath::SmoothStep(Delay,Delay+1.55f,B.Age);
            Span*=.008f+.992f*Open;
            Breadth*=.008f+.992f*Open*Open;
        }
        Fresh=(1.f-Sat(B.Wear))*(1.f-.15f*Sat(B.Age/150.f));
        Fray=FMath::SmoothStep(.06f,.79f,B.Wear);
        Damp=Sat(B.Wet);
        // Links compress a long reed into an arch. Ends always meet the
        // ground, and the exact grasp centre is shared with the hand mesh.
        Curve=ArchHeight(Supports,Branches)*(.84f+.16f*Fresh);
        if(Degree){
            const FVector A=B.Position-Axis*Span,Z=B.Position+Axis*Span;
            FootA=F.Surface(A.X,A.Y);FootB=F.Surface(Z.X,Z.Y);
        }
        const float Worked=Sat(float(B.Uses)*.17f+(B.Maker?.28f:0.f)+.14f*Degree);
        const FLinearColor Amber=Mix(FLinearColor(.41f,.106f,.039f),FLinearColor(.64f,.274f,.065f),ColourKey);
        Stem=Mix(FLinearColor(.086f,.069f,.097f),Amber,.12f+.31f*Fresh+.43f*Worked);
        Tip=Mix(Stem,FLinearColor(.88f,.55f,.23f),.19f+.5f*Worked);
        if(B.bSite)Tip=Mix(Tip,FLinearColor(1.f,.65f,.24f),.25f);
        Petal=Mix(FLinearColor(.32f,.144f,.122f),FLinearColor(.069f,.385f,.29f),Damp);
        Petal=Mix(Petal,FLinearColor(.27f,.102f,.13f),.56f*(1.f-Fresh));
        Petal.A=.26f+.25f*Damp+.23f*float(Degree>0);
        Fire=Mix(FLinearColor(1.f,.23f,.038f),FLinearColor(1.f,.53f,.145f),Damp);
        Fire.A=Degree&&Served?(.073f+.092f*Worked+.038f*float(B.bSite)+.016f*float(B.Id==Featured))*
                   (.78f+.22f*Fresh)*(.76f+.24f*F.Daylight):0.f;
    }
    void BindHand(const FLumeBody& Carrier)
    {
        if(FMath::Abs(Piece.GrabOffset)>Span)return;
        const auto Hand=LumeReach::HandFor(Carrier,&Piece,World);
        if(!Hand.Loaded)return;
        if(LumeReach::HasLoadModel(World.Rules)){
            const auto* Pose=LumeReach::PoseFor(Carrier,World,Hand);
            if(!Pose)return;
            Load=Sat(Pose->load*.5f+Pose->slip*.5f);
        }
        if(LumeHasGrowth(World.Rules)&&!LumeReach::GrowthHandFor(Carrier,&Piece,World).Loaded)return;
        Hold=.34f*Carrier.Radius;
        Grip=.5f+.5f*Piece.GrabOffset/Span;
    }

    FVector Spine(float U) const
    {
        const float V=2.f*U-1.f;
        const float Bend=1.f-V*V;
        FVector P=Piece.Position+Axis*(V*Span);
        const float Floor=World.Bed(P.X,P.Y);
        const float Shore=FMath::Max(0.f,Floor);
        const float Water=1.f-FMath::SmoothStep(-31.f,1.f,Floor);
        const float Buoyancy=Water*(3.7f+3.4f*FMath::Sin(World.Time*1.26f+.0041f*float(P.X)+.0092f*float(P.Y)));
        if(Hold>0.f||Settle<1.f){
            // Both palm offsets lie on the flat part. The loaded point
            // already includes slip. Only unsupported tissue bends further.
            const float Reach=FMath::Abs(V-Piece.GrabOffset/Span);
            const float Flex=FMath::SmoothStep(.23f,1.f-.22f*Load,Reach);
            P.Z=Shore+FMath::Lerp(Hold>0.f?Hold:ReleaseLift,2.f+Buoyancy,Flex);
            if(Hold>0.f)return P;
        }
        const double Released=P.Z;
        if(Degree){
            // The arch springs between two anchors. Following the terrain at
            // every point here would project each rock crease into the canopy.
            const float Rise=Span*Curve*Bend*(1.f+.15f*(ColourKey-.5f)*V);
            P.Z=FMath::Max(Shore-4.f,FMath::Lerp(FootA,FootB,U)+Rise-4.f)+Buoyancy;
        }else{
            P.Z=Shore+Buoyancy+(Span*Curve+Breadth*.044f)*Bend-1.f;
        }
        if(Settle<1.f)P.Z=FMath::Lerp(Released,P.Z,double(Settle));
        return P;
    }
    // Damage follows the edge in material coordinates. Native wear can
    // decrease when pieces join again. Never shorten the shaft or its ties.
    float Split(float U,float V) const
    {
        const float Centre=V*ForkSide>0.f?.77f-.12f*ColourKey:Fork;
        const float Width=.041f+.066f*Fray;
        return Fray*(1.f-FMath::SmoothStep(0.f,Width,FMath::Abs(U-Centre)))*FMath::Abs(V);
    }

    // A folded blade. Thin ridges float above the translucent lamina.
    FVector Edge(float U,float V) const
    {
        if(V==0.f)return Spine(U);
        const float S=FMath::Sin(.5f*Tau*U);
        const float Fold=(.04f+.08f*Damp+.15f*float(Degree>0))*V*V;
        const float Border=FMath::Abs(V);
        const float Scallop=1.f+.055f*FMath::Sin(5.f*Tau*U+ColourKey*Tau+.8f*V)*Border*Border;
        const float Width=Breadth*(.002f+.78f*S*(.70f+.59f*U))*Scallop*(1.f-.46f*Split(U,V));
        const float Twist=(.135f*ColourKey+.06f)*FMath::Sin(U*5.f+ColourKey*3.f);
        const float Droop=(1.f-Settle+.16f*Load)*.22f*Border*Border;
        FVector Q=Spine(U)+Side*(V*Width)+Up*(Width*(Fold+Twist*V-Droop));
        const float Ground=World.Surface(Q.X,Q.Y);
        if(!Degree&&Hold<=0.f)Q.Z=FMath::Lerp(Q.Z,double(Ground)+1.,double(.74f*V*V));
        Q.Z=FMath::Max(Q.Z,Ground-3.);
        return Q;
    }
};

static FVector2D Contact(const FReed& A,const FReed& B);

// Include the actual grip and tie coordinates in both mesh strips. A low
// detail chord through a steep bank can otherwise miss a palm by centimetres.
struct FStations
{
    static constexpr int32 MaxSteps=30;
    static constexpr int32 MaxTies=std::extent_v<decltype(FLumeFrond::Links)>;
    float Along[MaxSteps+1+2+MaxTies]; // uniform samples, centre, grip, ties
    int32 Steps;

    FStations(const FReed& R,int32 Detail)
    {
        Steps=Detail==2?MaxSteps:Detail==1?16:R.Degree?11:7;
        for(int32 I=0;I<=Steps;++I)Along[I]=float(I)/Steps;
        if((Steps%2)&&(R.Degree||R.Grip>=0.f||R.Crease>=0.f))Insert(.5f);
        if(R.Grip>=0.f)Insert(R.Grip);
        else if(R.Crease>=0.f)Insert(R.Crease);
        if(!R.Degree)return;
        for(int32 Id:R.Piece.Links){
            const auto* Peer=LinkedPeer(R.World,R.Piece,Id);
            if(!Peer)continue;
            const FReed Other(R.World,*Peer,0);
            // Match Knot's order even for parallel bars with several minima.
            Insert(float(Id>R.Piece.Id?Contact(R,Other).X:Contact(Other,R).Y));
        }
    }

    void Insert(float U)
    {
        int32 At=0;
        while(At<Steps&&Along[At]<U)++At;
        if(FMath::Abs(Along[At]-U)<.00001f||(At&&U-Along[At-1]<.00001f))return;
        for(int32 I=Steps;I>=At;--I)Along[I+1]=Along[I];
        Along[At]=U;
        ++Steps;
    }
};

static void Signature(FPass& Wood,const FReed& R,int32 Detail)
{
    const float Side=R.ForkSide;
    const auto Branch=[&](float T){
        return R.Edge(R.Fork+.19f*T,Side*T*(1.18f-.32f*T))+Up*(.012f*R.Breadth);
    };
    const FLinearColor Colour=Mix(R.Tip,FLinearColor(.88f,.76f,.39f),.42f);
    Fibre(Wood,Branch,Colour,Detail?8:3,Detail?4:3,.032f*R.Breadth,.008f*R.Breadth);
    if(!Detail)return;
    Fibre(Wood,[&](float T){
        return R.Edge(R.Fork+.095f-.046f*T,Side*(.51f+.39f*T))+Up*(.012f*R.Breadth);
    },Colour,5,3,.018f*R.Breadth,.004f*R.Breadth);
}

// Each blade has four primary veins on each side. Follow their actual
// sweep at every detail, with translucent windows between thicker folds.
static float VeinAt(float Root,float Side,float T)
{
    return Root+T*(.12f+.018f*Side)*(1.35f-.35f*T);
}

static void LeafFans(FPass& Wood,const FReed& R,int32 Detail)
{
    // Only the visible folds cast onto the bank and other leaves. Their
    // separation admits the habitat light directly, including at low sun.
    const int32 Rows=Detail==2?7:Detail?4:2;
    // A carried piece may already have ties. Keep its pleats narrow
    // through release, then let them open as the arch takes the load.
    const float Spread=R.Grip>=0.f?.48f:.48f+.52f*R.Settle;
    const FLinearColor Wax=Mix(R.Petal,FLinearColor(.16f,.49f,.32f),.38f*R.Damp);
    const FLinearColor Lip=Mix(Wax,R.Tip,.47f);
    for(float Side:{-1.f,1.f}){
        for(int32 I=0;I<4;++I){
            const float Root=.065f+.20f*I+.021f*Side;
            const float Phase=R.ColourKey*Tau+I*2.4f+Side;
            const float Reach=.84f+.10f*FMath::Sin(Phase);
            const float Width=(.039f+.009f*FMath::Cos(Phase))*(1.f-.49f*R.Fray)*Spread;
            for(int32 J=0;J<=Rows;++J){
                const float T=Side>0.f?float(J)/Rows:float(Rows-J)/Rows;
                const float V=Side*T*Reach;
                const float U=VeinAt(Root,Side,T*Reach);
                const float Fold=FMath::Sin(.5f*Tau*T);
                const float Half=Width*(.07f+.93f*Fold);
                const FVector A=R.Edge(U-Half,V);
                const FVector B=R.Edge(U+Half,V);
                const FVector Across=R.Side+Up*(V*.58f);
                const FVector Normal=FVector::CrossProduct(B-A,Across).GetSafeNormal();
                const float Lift=R.Breadth*(.008f+.032f*Fold);
                const int32 K=Wood.V(A+Normal*Lift,Normal,Mix(Wax,R.Stem,.36f),U-Half,T);
                Wood.V(B+Normal*(Lift*.5f),Normal,Mix(Lip,Wax,.44f*T),U+Half,T);
                if(J)Wood.Strip(K-2,2);
            }
        }
    }
}

// Clear a little film where a living body's footprint actually overlaps it.
// This is a local visibility treatment, independent of past users, placement
// credit and the larger thermal neighbourhood in the simulation.
struct FVisitors
{
    TArray<const FLumeBody*,TInlineAllocator<4>> Nearby;

    explicit FVisitors(const FReed& R)
    {
        if(!R.Degree||R.Piece.Owner)return;
        for(const auto& Body:R.World.Bodies){
            if(Body.Radius<=0.f)continue;
            const double Limit=R.Span+R.Breadth+Body.Radius;
            if((Body.Position-R.Piece.Position).SizeSquared2D()<Limit*Limit)Nearby.Add(&Body);
        }
    }

    float At(const FVector& Point) const
    {
        float Amount=0.f;
        for(const auto* Body:Nearby){
            const FVector Delta=Point-Body->Position;
            const float Radius=Body->Radius;
            const float Distance2=float(Delta.SizeSquared2D());
            if(Distance2>=Radius*Radius)continue;
            const float Overlap=1.f-FMath::SmoothStep(.08f,1.f,Distance2/(Radius*Radius));
            const float Above=FMath::SmoothStep(-.5f,.1f,float(Delta.Z)/Radius);
            Amount=FMath::Max(Amount,Overlap*Above);
        }
        return Amount;
    }

    FLinearColor Filter(const FReed& R,const FVector& Point,float Border,FLinearColor C) const
    {
        // Thin film between the ribs transmits the view through successive
        // layers. Let the thicker rim keep its outline.
        const float Window=4.f*Border*(1.f-Border);
        const float Light=Window*R.World.Daylight;
        C=Mix(C,FLinearColor(.37f,.67f,.41f,C.A),.25f*Light*R.Fresh);
        C.A*=1.f-.42f*Window;
        const float Passing=At(Point);
        C=Mix(C,FLinearColor(.29f,.68f,.54f,C.A),.42f*Passing*Border);
        C.A*=1.f-.56f*Passing;
        return C;
    }
};

static void Blade(FPass& Wood,FPass& Glass,FPass& Glow,const FReed& R,int32 Detail,bool Veiled)
{
    // Preserve the same translucent film at every distance. Background
    // surfaces carry a subtle midrib in their dye rather than solid fill.
    const FStations Stations(R,Detail);
    const FVisitors Visitors(R);
    const int32 Steps=Stations.Steps;
    const int32 Cuts=Detail==2?8:Detail==1?4:2;
    const float W=R.Breadth;
    const bool Lit=R.Fire.A>0.f;
    // Fade the pressure mark in with the same reach as the forelegs. Use
    // the recorded grip location so the shadow slides when the reed slips.
    const float Clasp=R.Hold>0.f?FMath::SmoothStep(0.f,2.5f,R.World.Time*16.f-R.Piece.HeldSince):0.f;
    const auto Pressure=[&](float U){
        const float Offset=FMath::Abs((2.f*U-1.f)*R.Span-R.Piece.GrabOffset);
        return Clasp*(1.f-FMath::SmoothStep(.23f*R.Hold,1.42f*R.Hold+1.f,Offset));
    };
    for(int32 I=0;I<=Steps;I++){
        const float U=Stations.Along[I];
        const float Pad=Pressure(U);
        const FVector Along=R.Spine(Sat(U+.043f))-R.Spine(Sat(U-.043f));
        const FVector SpineNormal=FVector::CrossProduct(Along,R.Side).GetSafeNormal();
        for(int32 J=0;J<=Cuts;J++){
            const float V=2.f*J/Cuts-1.f;
            const FVector Normal=(SpineNormal-R.Side*(V*(R.Degree?.51f:.19f))).GetSafeNormal();
            const float Border=FMath::Abs(V);
            const FVector Point=R.Edge(U,V);
            FLinearColor C=Mix(R.Petal,R.Tip,.19f*Border*Border+.075f*U);
            if(!Detail&&J==1)C=Mix(C,R.Stem,.42f);
            const float Grain=.5f+.5f*FMath::Sin(27.f*U-1.4f*Border+R.ColourKey*Tau);
            C=Mix(C,R.Tip,.09f*Grain*R.Fresh);
            C=Mix(C,FLinearColor(.65f,.34f,.12f),.73f*R.Split(U,V));
            C=Mix(C,FLinearColor(.024f,.013f,.027f),.74f*Pad*(1.f-Border));
            C.A=R.Petal.A*(.75f+.18f*Border+.07f*FMath::Sin(6.f*Tau*U))*(Detail?1.f:.82f);
            if(R.Degree)C=Visitors.Filter(R,Point,Border,C);
            const int32 K=Glass.V(Point,Normal,C,U,.5f+.5f*V);
            if(I&&J){
                const int32 A=K-Cuts-2;
                Glass.Tri.Add(A);Glass.Tri.Add(A+1);Glass.Tri.Add(K-1);
                Glass.Tri.Add(K-1);Glass.Tri.Add(A+1);Glass.Tri.Add(K);
            }
        }
    }
    if(Veiled||(!Detail&&!R.Degree&&R.Grip<0.f&&R.Crease<0.f))return;

    const auto Stem=[&](float U){return R.Spine(U);};
    const int32 Base=Wood.Pigment.Num();
    const int32 Sides=Detail==2?10:Detail==1?6:3;
    Fibre(Wood,Stem,R.Stem,Steps,Sides,.104f*W,.029f*W,true,Stations.Along,R.Grip);
    for(int32 J=0;J<=Steps;++J){
        const float U=Stations.Along[J];
        const float Occlusion=.57f*Pressure(U);
        const float Ridge=.5f+.5f*FMath::Sin((9.f*U+R.ColourKey)*Tau);
        const float Rub=R.Crease<0.f?0.f:1.f-FMath::SmoothStep(.01f,.085f,FMath::Abs(U-R.Crease));
        for(int32 K=0;K<=Sides;++K){
            FLinearColor& Colour=Wood.Pigment[Base+J*(Sides+1)+K];
            Colour=Mix(Colour,R.Tip,.32f*Ridge*Ridge);
            Colour=Mix(Colour,FLinearColor(.86f,.53f,.24f),.65f*Rub);
            Colour=Mix(Colour,FLinearColor(.024f,.013f,.027f),Occlusion);
        }
    }
    Signature(Wood,R,Detail);
    if(R.Degree)LeafFans(Wood,R,Detail);
    if(!Detail)return;
    for(const float Side:{-1.f,1.f}){
        Fibre(Wood,[&](float U){return R.Edge(U,Side);},R.Tip,Steps,Detail==2?5:3,.022f*W,.009f*W,true,Stations.Along);
        // Capillaries track the fluted edges. Worn areas lose their
        // secondary veins, leaving a record of the tissue's use.
        const int32 Ribs=Detail==2?8:4;
        for(int32 J=0;J<Ribs;J++){
            const float Start=.065f+J*(.80f/Ribs)+.021f*Side;
            const float Sweep=.12f+.018f*Side;
            const auto Ray=[&](float T){
                return R.Edge(VeinAt(Start,Side,T),T*Side)+Up*(.008f*W);
            };
            Fibre(Wood,Ray,Mix(R.Stem,R.Tip,.38f+J*.047f),Detail==2?7:4,3,.019f*W,.005f*W);
            if(Detail==2&&R.Fresh>.25f&&J%2==0){
                Fibre(Wood,[&](float T){
                    return R.Edge(Start+.516f*Sweep-T*.028f,(.43f+.47f*T)*Side);
                },R.Stem,4,3,.009f*W,.002f*W);
            }
            // Only the members of a useful canopy illuminate their fibres.
            if(Lit&&(J%2==0||Detail==1)){
                Fibre(Glow,Ray,R.Fire,6,3,.025f*W,.006f*W,true);
            }
        }
    }

    const auto Seam=[&](float U){
        const float Edge=FMath::Min(1.f,7.f*FMath::Min(U,1.f-U));
        return R.Spine(U)+Up*(W*(.102f-.073f*U)*Edge*(2.f-Edge));
    };
    if(Lit)Fibre(Glow,Seam,R.Fire,Steps,4,.04f*W,.017f*W,true,Stations.Along);
    if(Detail<2)return;
    for(int32 I=0;I<FMath::FloorToInt(3.8f*R.Damp*R.Fresh);I++){
        const float U=.22f+I*.18f+R.ColourKey*.054f;
        const FVector P=Seam(U)+R.Side*((I%2?.036f:-.036f)*W);
        const float Size=W*(.023f+.019f*R.Fresh)*(I==0?1.28f:1.f);
        Drop(Glass,P,Size,FLinearColor(.42f,.78f,.73f,.84f),8);
        if(Lit)Drop(Glow,P+Up*Size*.4f,Size*.8f,R.Fire,6);
    }
}

// Return the closest points on two finite, planar bars, including crossings
// and parallel contacts. The curved visual spine is sampled at those same
// material coordinates, so ties remain attached as both pieces weather.
static FVector2D Contact(const FReed& A,const FReed& B)
{
    const FVector S=A.Piece.Position-A.Axis*A.Span;
    const FVector T=B.Piece.Position-B.Axis*B.Span;
    const FVector X=A.Axis*(2.f*A.Span),Y=B.Axis*(2.f*B.Span);
    const auto Cross=[](const FVector& U,const FVector& V){return U.X*V.Y-U.Y*V.X;};
    const double Determinant=Cross(X,Y);
    if(FMath::Abs(Determinant)>1.e-4){
        const double U=Cross(T-S,Y)/Determinant,V=Cross(T-S,X)/Determinant;
        if(U>=0.&&U<=1.&&V>=0.&&V<=1.)return FVector2D(U,V);
    }
    FVector2D Best(0.,0.);
    double Error=1.e30;
    const auto Test=[&](double U,double V){
        const double D=(S+X*U-T-Y*V).SizeSquared2D();
        if(D<Error){Best=FVector2D(U,V);Error=D;}
    };
    for(const double U:{0.,1.}){
        Test(U,FMath::Clamp(FVector::DotProduct(S+X*U-T,Y)/Y.SizeSquared(),0.,1.));
        Test(FMath::Clamp(FVector::DotProduct(T+Y*U-S,X)/X.SizeSquared(),0.,1.),U);
    }
    return Best;
}

static void Knot(FPass& Wood,FPass& Glow,const FReed& A,const FReed& B,int32 Detail)
{
    const FVector2D UV=Contact(A,B);
    const FVector P=A.Spine(float(UV.X)),Q=B.Spine(float(UV.Y));
    const FVector Centre=(P+Q)*.5;
    const float R=.093f*FMath::Min(A.Breadth,B.Breadth);
    const FLinearColor C=Mix(A.Tip,B.Tip,.5f);
    const FLinearColor Fire=Mix(A.Fire,B.Fire,.5f);
    const FVector Vector=Q-P;
    const float Length=float(Vector.Size());
    if(Length>R*.2f){
        const FVector Axis=Vector/Length;
        const FVector N=FVector::CrossProduct(Axis,FMath::Abs(Axis.Z)>.9?A.Side:Up).GetSafeNormal();
        const FVector Tangent=FVector::CrossProduct(Axis,N);
        if(Detail){
            // Wind the two free fibres around the gap between bent reeds.
            for(const float Sign:{-1.f,1.f}){
                const auto Turn=[&](float T){
                    const float Phase=Tau*T*(Detail==2?1.7f:1.f);
                    const float Braid=FMath::SmoothStep(0.f,.15f,FMath::Min(T,1.f-T));
                    return P+Vector*T+(N*FMath::Sin(Phase)+Tangent*FMath::Cos(Phase))*(Sign*.54f*R*Braid);
                };
                Fibre(Wood,Turn,Sign<0?A.Stem:C,Detail==2?21:10,Detail==2?6:4,R*.61f,R*.52f);
                if(Detail==2&&Fire.A>0.f&&Sign>0)Fibre(Glow,Turn,Fire,21,4,R*.69f,R*.59f);
            }
        }else{
            Fibre(Wood,[&](float T){return P+Vector*T;},A.Stem,1,3,R*.8f,R*.8f);
        }
    }
    if(!Detail){
        if(Length<R)Drop(Wood,Centre,R,A.Stem,4);
        return;
    }
    // Tight bands ring only the two actual joined pieces.
    if(Detail==2){
        const auto Band=[&](const FReed& Reed,float U){
            const FVector Along=(Reed.Spine(Sat(U+.05f))-Reed.Spine(Sat(U-.05f))).GetSafeNormal();
            const FVector Across=FVector::CrossProduct(Along,Reed.Side);
            const FVector Anchor=Reed.Spine(U);
            Fibre(Wood,[&](float T){
                const float Phase=Tau*2.4f*T;
                return Anchor+Along*(R*1.7f*(T-.5f))+
                       (Reed.Side*FMath::Cos(Phase)+Across*FMath::Sin(Phase))*R*1.12f;
            },C,25,4,R*.22f,R*.19f);
        };
        Band(A,float(UV.X));Band(B,float(UV.Y));
    }
    Drop(Wood,Centre,R*1.07f,Mix(A.Stem,C,.35f),Detail==2?10:6);
    if(Fire.A>0.f)Drop(Glow,Centre+Up*(.18f*R),R*1.14f,Fire,Detail==2?9:5);
}
}

struct FLumeWorks::FBuffers
{
    LumeWeave::FPass Wood,Glass,Glow;
    TWeakObjectPtr<UCameraComponent> Lens;
    TArray<FLumeFrond> LastPieces;
    bool bCull=!FParse::Param(FCommandLine::Get(),TEXT("LumeFullGeometry"));
    FVector Camera=FVector::ZeroVector,Direction=FVector::ZeroVector;
    FVector ClipPoint=FVector::ZeroVector;
    bool bClip=false;
    int32 LastTier=-1,LastFeatured=0,LastLevel=0,LastTick=-1;
    int32 LastEpoch=-1,LastCount=-1;
    uint32 LastSeed=0,LastRules=0;
    float LastTime=-1.f,LastDay=-1.f;
};

FVector FLumeWorks::SpinePoint(const FLumeFrame& Frame,const FLumeFrond& Reed,float Along)
{
    return LumeWeave::FReed(Frame,Reed,0).Spine(FMath::Clamp(Along,0.f,1.f));
}

void FLumeWorks::Init(AActor* Owner)
{
    if(Buffers.IsValid()||!IsValid(Owner)||!Owner->GetRootComponent())return;
    Buffers=MakeShared<FBuffers>();
    Buffers->Lens=Owner->FindComponentByClass<UCameraComponent>();
    Buffers->Wood.Init(Owner,TEXT("ReedSkeleton"),TEXT("Bloom"),0);
    Buffers->Glass.Init(Owner,TEXT("ReedWindows"),TEXT("Glass"),1);
    Buffers->Glow.Init(Owner,TEXT("BoundLumens"),TEXT("Glow"),2);
}

void FLumeWorks::Draw(const FLumeFrame& F,const FVector& Eye,int32 Tier,int32 Featured,const FLumeBeat* Clip)
{
    using namespace LumeWeave;
    if(!Buffers)return;
    FBuffers& B=*Buffers;
    if(F.Fronds.IsEmpty()&&B.LastPieces.IsEmpty())return;
    const auto* Lens=B.Lens.Get();
    const FVector Forward=Lens?Lens->GetForwardVector():FVector::ZeroVector;
    if(B.LastPieces.Num()==F.Fronds.Num()&&B.LastTime==F.Time&&B.LastSeed==F.Seed&&
       B.LastRules==F.Rules&&B.LastEpoch==F.Epoch&&B.LastCount==F.Bodies.Num()&&
       B.LastTick==F.Tick&&B.LastDay==F.Daylight&&B.bClip==(Clip!=nullptr)&&
       (!Clip||B.ClipPoint.Equals(Clip->Position,.01))&&
       B.LastLevel==F.Level&&B.LastFeatured==Featured&&B.LastTier==Tier&&
       B.Camera.Equals(Eye,.01)&&B.Direction.Equals(Forward,.00001)&&
       FMemory::Memcmp(B.LastPieces.GetData(),F.Fronds.GetData(),sizeof(FLumeFrond)*F.Fronds.Num())==0)return;
    B.LastTime=F.Time;B.LastLevel=F.Level;B.LastSeed=F.Seed;
    B.LastRules=F.Rules;
    B.LastEpoch=F.Epoch;
    B.LastCount=F.Bodies.Num();
    B.LastFeatured=Featured;B.LastTier=Tier;B.LastPieces=F.Fronds;
    B.LastTick=F.Tick;B.LastDay=F.Daylight;
    B.Camera=Eye;B.Direction=Forward;B.bClip=Clip!=nullptr;
    if(Clip)B.ClipPoint=Clip->Position;
    B.Wood.Reset();B.Glass.Reset();B.Glow.Reset();

    struct FEntry
    {
        const FLumeFrond* Piece;
        float Range,Priority;
        int32 Detail;
    };
    TArray<FEntry,TInlineAllocator<192>> Visible;
    for(const FLumeFrond& Piece:F.Fronds){
        const FVector Delta=Piece.Position-Eye;
        const float Range=float(Delta.Size());
        const bool Hero=Piece.Id==Featured;
        if(B.bCull&&!Hero&&Lens&&FVector::DotProduct(Delta,Forward)<.48f*Range-4.f*Piece.Half-520.f)continue;
        bool Neighbour=false;
        if(Featured)for(int32 J:Piece.Links)Neighbour|=J==Featured;
        const float Scale=Piece.Half/FMath::Max(Range,1.f);
        const float Facing=Lens?Sat(float(FVector::DotProduct(Delta,Forward))/FMath::Max(1.f,Range)):1.f;
        const float Interest=Hero?10.f:((Neighbour?1.8f:1.f)+(Piece.Owner?.22f:0.f))*
                             (.17f+.83f*Facing*Facing);
        Visible.Add(FEntry{&Piece,Range,Scale*Interest,0});
    }

    // Spend the highest tessellation on the largest objects on screen and
    // the focal knot, then draw glass back to front, even while paused.
    Visible.Sort([](const FEntry& A,const FEntry& D){
        return A.Priority==D.Priority?A.Piece->Id<D.Piece->Id:A.Priority>D.Priority;
    });
    int32 High=Tier==0?3:1,Medium=Tier==0?10:(Tier==1?6:3);
    for(FEntry& E:Visible){
        if(E.Piece->Id==Featured)E.Detail=2;
        else if(High>0&&E.Priority>.094f){E.Detail=2;--High;}
        else if(Medium>0&&E.Priority>.031f){E.Detail=1;--Medium;}
    }
    Visible.Sort([](const FEntry& A,const FEntry& D){
        return A.Range==D.Range?A.Piece->Id<D.Piece->Id:A.Range>D.Range;
    });
    for(const FEntry& E:Visible){
        const FLumeFrond& Piece=*E.Piece;
        FReed R(F,Piece,Featured);
        // During an atlas close-up, render the shelter crossing the
        // contact as a thin translucent film. Keep the grip and every
        // connected blade in place, without an opaque rib across a face.
        bool Veiled=false;
        if(Clip&&!Piece.Owner){
            const FVector Gap=Clip->Position-Piece.Position;
            const double Along=FMath::Clamp(FVector::DotProduct(Gap,R.Axis),-double(R.Span),double(R.Span));
            const double Range=(Gap-R.Axis*Along).Size2D()-R.Breadth;
            const float Clear=1.f-FMath::SmoothStep(225.f,335.f,float(Range));
            R.Petal.A*=1.f-.86f*Clear;
            Veiled=Clear>.5f;
        }
        Blade(B.Wood,B.Glass,B.Glow,R,E.Detail,Veiled);
        // Links are reciprocal and one-based. Draw each contact once.
        for(const int32 J:Piece.Links){
            if(J<=Piece.Id)continue;
            const auto* Peer=LinkedPeer(F,Piece,J);
            if(!Peer)continue;
            const FReed Other(F,*Peer,Featured);
            Knot(B.Wood,B.Glow,R,Other,J==Featured?2:E.Detail);
        }
    }
    B.Wood.Draw();B.Glass.Draw();B.Glow.Draw();
}
