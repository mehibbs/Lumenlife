#include "LumeShoal.h"
#include "LumeFrame.h"
#include "LumePortrait.h"
#include "WithinReachGrip.h"
#include "LumeRings.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "LumeMaterials.h"
#include "GameFramework/Actor.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace LumeAnatomy
{
    using LumeRings::Tau;
    using LumeRings::FRingSample;
    using LumeRings::UnitRing;

    float Ease(float Value, float Low = 0.f, float High = 1.f)
    {
        const float V = FMath::Clamp((Value-Low)/(High-Low), 0.f, 1.f);
        return V*V*(3.f-2.f*V);
    }

    FLinearColor Tint(const FLinearColor& A, const FLinearColor& B, float Blend)
    {
        return A + (B-A) * FMath::Clamp(Blend,0.f,1.f);
    }

    FLinearColor Dye(const FLinearColor& C, float Gain, float Alpha = 1.f)
    {
        return FLinearColor(FMath::Min(C.R*Gain,1.f), FMath::Min(C.G*Gain,1.f),
                            FMath::Min(C.B*Gain,1.f), Alpha);
    }

    // A stream of grids determines every triangle. Compare its descriptors
    // before expanding the triangles, including each mesh's offset and poles.
    struct FGrid
    {
        int32 Start,Sides,Rows;
        bool bPoles;

        bool operator==(const FGrid& Other) const
        {
            return Start==Other.Start && Sides==Other.Sides && Rows==Other.Rows && bPoles==Other.bPoles;
        }
        int32 Count() const {return 6*Sides*(Rows-int32(bPoles));}
        int32* Write(int32* Out) const
        {
            for(int32 J=0;J<Rows;++J){
                for(int32 I=0;I<Sides;++I){
                    const int32 A=Start+J*(Sides+1)+I,B=A+Sides+1;
                    if(!bPoles||J>0){
                        *Out++=A;*Out++=B;*Out++=A+1;
                    }
                    if(!bPoles||J+1<Rows){
                        *Out++=A+1;*Out++=B;*Out++=B+1;
                    }
                }
            }
            return Out;
        }
    };

    struct FLayer
    {
        TWeakObjectPtr<UProceduralMeshComponent> Mesh;
        TArray<FVector> Points, Normals;
        TArray<FVector2D> UV, Tissue;
        bool bTissue=false;
        TArray<FProcMeshTangent> Tangents;
        TArray<FLinearColor> Colours;
        TArray<int32> Indices;
        TArray<FGrid> Grids, Uploaded;
        int32 PriorCount = 0;

        void Init(AActor* Owner, const TCHAR* Material, int32 Order, bool bUseTissue=false)
        {
            bTissue=bUseTissue;
            UProceduralMeshComponent* Component = NewObject<UProceduralMeshComponent>(Owner);
            Owner->AddInstanceComponent(Component);
            Component->SetMobility(EComponentMobility::Movable);
            Component->SetupAttachment(Owner->GetRootComponent());
            Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Component->SetCanEverAffectNavigation(false);
            Component->SetCastShadow(Order==0);
            Component->SetTranslucentSortPriority(Order);
            Component->SetMaterial(0, ULumeMaterials::Get(FName(Material)));
            Component->RegisterComponent();
            Mesh = Component;
        }
        void Reset()
        {
            Points.Reset(); Normals.Reset(); UV.Reset(); Tissue.Reset();
            Tangents.Reset(); Colours.Reset(); Grids.Reset();
        }
        void Push(const FVector& P, const FVector& N, const FVector& T,
                  const FLinearColor& Colour, float U, float V, float Part=0.f, float Mask=0.f)
        {
            Points.Add(P); Normals.Add(N);
            Tangents.Emplace(T, false);
            Colours.Add(Colour); UV.Emplace(U,V);
            // UV1 distinguishes patches inside each depth-writing skin
            // or translucent film batch. Eye and glow need only UV0.
            if (bTissue) Tissue.Emplace(Part,Mask);
        }
        // Each grid runs around the ring first, then along its axis.
        // Unreal faces are clockwise when seen from outside.
        void Grid(int32 Start, int32 Sides, int32 Rows, bool bPoles=false)
        {
            Grids.Add(FGrid{Start,Sides,Rows,bPoles});
        }
        void Upload()
        {
            UProceduralMeshComponent* Component = Mesh.Get();
            if (!Component) return;
            const TArray<FVector2D> Empty;
            check(Tissue.Num()==(bTissue?Points.Num():0));
            if (Points.IsEmpty())
            {
                if (PriorCount) Component->ClearMeshSection(0);
                Uploaded.Reset();
            }
            else if (PriorCount!=Points.Num() || Uploaded!=Grids)
            {
                int32 Count=0;
                for(const FGrid& G:Grids)Count+=G.Count();
                Indices.SetNumUninitialized(Count,EAllowShrinking::No);
                int32* Out=Indices.GetData();
                for(const FGrid& G:Grids)Out=G.Write(Out);
                check(Out==Indices.GetData()+Count);
                Component->CreateMeshSection_LinearColor(0,Points,Indices,Normals,UV,Tissue,Empty,Empty,Colours,Tangents,false,false);
                Swap(Uploaded,Grids);
            }
            else
            {
                Component->UpdateMeshSection_LinearColor(0,Points,Normals,UV,Tissue,Empty,Empty,Colours,Tangents,false);
            }
            PriorCount=Points.Num();
        }
    };

    struct FJoint
    {
        FVector P;
        float Radius;
        FLinearColor Colour;
    };

    // Sweep a continuously transported ring down a limb. Differencing
    // adjacent radii gives the taper its own lighting normal.
    void Tendril(FLayer& Layer, const FJoint* Joints, int32 Count, int32 Sides)
    {
        const int32 Start=Layer.Points.Num();
        const FRingSample* Samples=UnitRing(Sides);
        FVector Axis=FVector::UpVector;
        for (int32 J=0; J<Count; ++J)
        {
            const FJoint& First=Joints[FMath::Max(0,J-1)];
            const FJoint& Last=Joints[FMath::Min(Count-1,J+1)];
            const FVector Span=Last.P-First.P;
            const double Length=Span.Size();
            const FVector Along=Length>1.e-6? Span/Length:FVector::ForwardVector;
            FVector Across=FVector::CrossProduct(Along,Axis);
            if (!Across.Normalize())
            {
                Along.FindBestAxisVectors(Axis,Across);
                Across=FVector::CrossProduct(Along,Axis);
            }
            Axis=FVector::CrossProduct(Across,Along);
            const double Slope=(Last.Radius-First.Radius)/FMath::Max(0.001,Length);
            const double Scale=1./FMath::Sqrt(1.+Slope*Slope);
            for (int32 I=0; I<=Sides; ++I)
            {
                const auto [U,S,C]=Samples?Samples[I]:FRingSample(I,Sides);
                const FVector D=Axis*C+Across*S;
                Layer.Push(Joints[J].P+D*Joints[J].Radius, (D-Along*Slope)*Scale,
                           Across*C-Axis*S, Joints[J].Colour, U, float(J)/(Count-1));
            }
        }
        Layer.Grid(Start,Sides,Count-1);
    }

    struct FAxes
    {
        FVector X,Y,Z;
        FVector Dir(double A,double B,double C) const { return X*A+Y*B+Z*C; }
    };

    // Ellipsoid with X/Y/Z semi-axes in world centimetres. Do not scale
    // normals like positions. Eye lacquer depends on a unit, smooth normal.
    void Oval(FLayer& Layer, const FVector& Centre, const FAxes& Axes, const FVector& Radius,
              FLinearColor Bottom, FLinearColor Top, int32 Sides, int32 Stacks, float Pear=0.f,
              float Cheeks=0.f, float Part=0.f, float Wetness=0.f, bool bDeformFilm=false)
    {
        const int32 Start=Layer.Points.Num();
        const FRingSample* Samples=UnitRing(Sides);
        // Keep the opaque brow inside the existing eye sockets, even on
        // a sharply tapered mantle. The outer film can wrap around them.
        const float Brow=Part==1.f ? FMath::Min(.11f,Pear) : Pear;
        for (int32 J=0; J<=Stacks; ++J)
        {
            const float V=float(J)/Stacks;
            float Z,Width; FMath::SinCos(&Z,&Width,(V-.5f)*.5f*Tau);
            Width=FMath::Max(0.f,Width);
            const FLinearColor Diffuse=Tint(Bottom,Top,Ease(V));
            // Pigment is denser near the equator of the bell. The underside
            // of a wading foot stays wet as the pad pulls free of the water.
            const float Thickness=Part==3.f ? Wetness*(1.f-.47f*Ease(V)) : Width;
            // The moving film replaces its interior normals and tangents
            // after deformation. Only its poles use the analytic frame.
            const bool bFrame=!bDeformFilm||J==0||J==Stacks;
            const bool bReuseTangent=J>0&&Pear==0.f&&Cheeks==0.f;
            for (int32 I=0; I<=Sides; ++I)
            {
                const auto [U,S,C]=Samples?Samples[I]:FRingSample(I,Sides);
                const float X=C*Width, Y=S*Width;
                // A quadratic taper joins the brow with a continuous normal.
                const float Aft=(Pear-Brow)*FMath::Min(0.f,X);
                const float Swell=1.f+(Brow-Aft)*X;
                // The mantle fills out under the face as the eyes emerge.
                // Leave a clear chamber at the flanks around the light organs.
                // Differentiate both radii so the brow takes one continuous
                // highlight, including where the soft tissue meets the shell.
                float Fill=1.f, Slope=0.f;
                if(Cheeks>0.f)
                {
                    const float Vx=FMath::Clamp((X-.064f)/.64f,0.f,1.f);
                    Fill+=Cheeks*Vx*Vx*(3.f-2.f*Vx);
                    Slope=Cheeks*(6.f/.64f)*Vx*(1.f-Vx)/Fill;
                }
                const float Front=1.f+X*Slope, SideRate=Brow-2.f*Aft+Swell*Slope;
                const FVector Offset=Axes.Dir(X*Radius.X,Y*Radius.Y*Swell,Z*Radius.Z*Swell)*Fill;
                FVector Normal=FVector::ZeroVector, Tangent=FVector::ZeroVector;
                if(bFrame)
                {
                    Normal=Axes.Dir((X-SideRate*(1-X*X)/Swell)/(Radius.X*Front),Y/(Radius.Y*Swell),Z/(Radius.Z*Swell)).GetSafeNormal();
                    // An unshaped ellipsoid has the same azimuthal tangent at every latitude.
                    Tangent=bReuseTangent?Layer.Tangents[Start+I].TangentX:
                        Axes.Dir(-S*Radius.X*Front,(C*Swell-S*Y*SideRate)*Radius.Y,-S*Z*SideRate*Radius.Z).GetSafeNormal();
                }
                FLinearColor Pigment=Diffuse;
                if (Pear>0.f)
                {
                    // Countershading follows the anatomical surface. The
                    // pale throat folds up under the eyes and tapers aft.
                    const float Throat=Ease(X,-.38f,.95f)*Ease(.18f-Z+.15f*X,0.f,.64f);
                    const float Flank=Ease(FMath::Abs(Y),.46f,.92f)*Ease(.48f-X,0.f,.6f);
                    const float Saddle=Ease(Z,.08f,.68f)*(1.f-.65f*Ease(X,.42f,.89f));
                    const float Pattern=.5f+.5f*FMath::Cos(24.f*X-5.f*Z+3.f*X*Z);
                    Pigment=Tint(Diffuse,FLinearColor(.043f,.026f,.123f,Diffuse.A),
                                 .47f*Saddle+.35f*Flank*Pattern);
                    Pigment=Tint(Pigment,FLinearColor(.97f,.78f,.56f,Diffuse.A),.63f*Throat);
                    if(Cheeks>0.f)
                    {
                        // Pigment wraps from the lateral line into the orbit.
                        // Pale guard bands blend into the throat below it.
                        const float EyeLine=.115f+.09f*(X-.64f);
                        const float Mask=Ease(X,.24f,.58f)*(1.f-Ease(X,.81f,.98f));
                        const float Vignette=Mask*Cheeks*5.5f;
                        const float Ring=FMath::Abs(Z-EyeLine);
                        Pigment=Tint(Pigment,FLinearColor(.026f,.018f,.062f),
                                     .64f*Vignette*(1.f-Ease(Ring,.11f,.34f)));
                        const float Hood=1.f-Ease(FMath::Abs(Z-EyeLine-.31f),0.f,.135f);
                        const float Cheek=1.f-Ease(FMath::Abs(Z-EyeLine+.34f),0.f,.22f);
                        Pigment=Tint(Pigment,FLinearColor(.97f,.83f,.65f),Vignette*(.24f*Hood+.47f*Cheek));
                    }
                }
                Layer.Push(Centre+Offset,Normal,Tangent,Pigment,U,V,Part,Thickness);
            }
        }
        Layer.Grid(Start,Sides,Stacks,true);
    }

    // The nutrient trail and the pulse in a recipient are distinct stages.
    // A birth, a meal and a transfer can all occupy the same tick.
    enum class EBeat : int32 { Meal=1, Pair, Gift, Drain, Birth, Death, Carrion, Pursuit };
    static bool IsDrain(EBeat Kind){return Kind==EBeat::Drain || Kind==EBeat::Pursuit;}
    static FLinearColor Nectar(EBeat Kind)
    {
        switch(Kind)
        {
        case EBeat::Meal: return FLinearColor(1.f,.37f,.018f);
        case EBeat::Pair: return FLinearColor(.21f,.55f,1.f);
        case EBeat::Gift: return FLinearColor(.028f,1.f,.59f);
        case EBeat::Birth: return FLinearColor(1.f,.39f,.76f);
        case EBeat::Carrion: return FLinearColor(.72f,.22f,1.f);
        default: return FLinearColor(1.f,.055f,.026f);
        }
    }

    // A short wave on the existing mantle grid. U measures a half-turn
    // from the nose along either flank. V runs from belly to crown.
    struct FTissueWave
    {
        float U=0.f, V=0.f, Amount=0.f;
        FLinearColor Colour=FLinearColor::Black;

        void Offer(EBeat Kind, float Along, float Height, float Weight)
        {
            if(Weight<=Amount) return;
            U=Along;
            V=Height;
            Amount=Weight;
            Colour=Nectar(Kind);
        }

        void Paint(FLayer& Layer, int32 Start, int32 Sides, int32 Rows) const
        {
            if(Amount<=.001f) return;
            constexpr float Width=.102f;
            constexpr float Height=.18f;
            const int32 Left=FMath::Max(0,int32((U-Width)*Sides));
            const int32 Right=FMath::Min(Sides/2,int32((U+Width)*Sides));
            const int32 Bottom=FMath::Max(1,int32((V-Height)*Rows));
            const int32 Top=FMath::Min(Rows-1,int32((V+Height)*Rows));
            for(int32 J=Bottom; J<=Top; ++J)
            {
                const int32 Row=Start+J*(Sides+1);
                const float Latitude=FMath::Square((float(J)/Rows-V)/Height);
                for(int32 I=Left; I<=Right; ++I)
                {
                    const float Distance=Latitude+FMath::Square((float(I)/Sides-U)/Width);
                    if(Distance>=1.f) continue;
                    const float Weight=Amount*FMath::Square(1.f-Distance);
                    const auto Illuminate=[&](int32 Index)
                    {
                        FLinearColor& DyeHere=Layer.Colours[Index];
                        DyeHere=Tint(DyeHere,Colour,.83f*Weight);
                    };
                    Illuminate(Row+I);
                    if(I!=Sides-I) Illuminate(Row+Sides-I);
                }
            }
        }
    };

    struct FResponse
    {
        float Swallow=0.f, Digest=0.f, Recoil=0.f, Cradle=0.f;
        FLinearColor Meal=FLinearColor::Black;
        FTissueWave Departure, Arrival, Opening;

        void Receive(EBeat Kind, float Age, float Credit)
        {
            // Follow the leading point of Transfer in LumeLife. Its path
            // ends at 92% of the full fade time, including on a reverse seek.
            const bool Gift=Kind==EBeat::Gift;
            const float Travel=Gift ? .97f : (IsDrain(Kind) ? .53f : .68f);
            const float SinceContact=Age-.92f*Travel;
            if(!Gift)
            {
                const float Open=Ease(SinceContact,-.29f,0.f)*(1.f-Ease(SinceContact,.04f,.24f));
                Swallow=FMath::Max(Swallow,Open);
            }
            if(Credit<=0.f || SinceContact<=0.f) return;
            const float Fill=Ease(SinceContact,0.f,.38f);
            const float Wave=Ease(SinceContact,0.f,.065f)*(1.f-Ease(SinceContact,.29f,.49f));
            if(Gift) Arrival.Offer(Kind,.25f,.89f-.34f*Fill,Wave);
            else Arrival.Offer(Kind,.27f*Fill,.45f+.12f*Fill,Wave);
            const float Bloom=Ease(SinceContact,.19f,.42f)*(1.f-Ease(SinceContact,.46f,.82f));
            const float Stored=(.29f+.71f*Ease(Credit,0.f,10.f))*Bloom;
            if(Stored>Digest)
            {
                Digest=Stored;
                Meal=Nectar(Kind);
            }
        }

        FResponse(const FLumeFrame& Frame, const FLumeBody& Subject)
        {
            const int32 Id=Subject.Id;
            for(int32 I=Frame.Beats.Num()-1;I>=0;--I)
            {
                const FLumeBeat& Event=Frame.Beats[I];
                if(Frame.Tick-Event.Tick>28)break;
                if(Event.A!=Id && Event.B!=Id)continue;
                if(Event.Tick>Frame.Tick || Event.Tick<Subject.Birth) continue;
                const float Age=Frame.Time-Event.Tick/16.f;
                if(Age<0.f)continue;
                const EBeat Kind=EBeat(Event.Kind);
                if(Kind==EBeat::Birth)
                {
                    if(Event.A==Id && (Event.Tick!=Subject.Birth || Event.B!=Subject.Parent)) continue;
                    Cradle=FMath::Max(Cradle,(1.f-Ease(Age,.64f,1.56f))*(.63f+.37f*FMath::Cos(2.f*Tau*Age)));
                    // Open from the back towards the shoulders. The cord
                    // and an independent donation can coexist on this tick.
                    const float Spread=Ease(Age,0.f,.88f);
                    Opening.Offer(Kind,.41f-.24f*Spread,.68f,1.f-Ease(Age,.5f,1.f));
                    continue;
                }
                if((IsDrain(Kind) && Event.B==Id) || (Kind==EBeat::Gift && Event.A==Id))
                {
                    const float Lift=Ease(Age,0.f,.26f);
                    Departure.Offer(Kind,.25f,.56f+.33f*Lift,1.f-Ease(Age,.13f,.36f));
                    if(IsDrain(Kind))
                    {
                        const float Shock=(1.f-Ease(Age,.04f,.75f))*(.81f+.19f*FMath::Cos(3.f*Tau*Age));
                        Recoil=FMath::Max(Recoil,Shock);
                    }
                    continue;
                }
                // Both mouths open for a pearl. The beat records only A's
                // credit. Never copy that amount into the other stomach.
                if(Kind==EBeat::Pair) Receive(Kind,Age,Event.A==Id ? Event.Value : 0.f);
                else if(Kind==EBeat::Gift && Event.B==Id) Receive(Kind,Age,Event.Value);
                else if(Event.A==Id && (Kind==EBeat::Meal || Kind==EBeat::Carrion || IsDrain(Kind)))
                {
                    Receive(Kind,Age,Event.Value);
                }
            }
        }

        void Illuminate(FLayer& Layer, int32 Start, int32 Sides, int32 Rows) const
        {
            Opening.Paint(Layer,Start,Sides,Rows);
            Departure.Paint(Layer,Start,Sides,Rows);
            Arrival.Paint(Layer,Start,Sides,Rows);
        }
    };

    // Reuse the exact interpolated positions, including terrain, birth scale
    // and stride, for the other end of an encounter across the shoal.
    struct FAnchor
    {
        int32 Id;
        FVector Centre, Throat;
        float R;
        int32 Detail;
    };

    // Only a recorded placement can date a release in a single frame.
    // Short drops without a placement use the current open hand and stance.
    inline float ReleaseFlex(const FLumeFrame& Frame, const FLumeFrond& Reed)
    {
        constexpr int32 RecoveryTicks=7;
        const int32 Age=Frame.Tick-Reed.Placed;
        if(Reed.Owner || Reed.Maker<=0 || Reed.Revision<=0 || Reed.Placed<Reed.HeldSince ||
           Reed.HeldSince<Reed.Born || Age<0 || Age>=RecoveryTicks) return 0.f;
        const float Phase=Ease(Frame.Time*float(LL_SHORE_HZ)-Reed.Placed,0.f,float(RecoveryTicks));
        return 4.f*Phase*(1.f-Phase);
    }

    struct FShape
    {
        const FLumeBody& Body;
        const FLumeFrame& Frame;
        FLayer& Skin;
        FLayer& Glass;
        FLayer& Glow;
        FLayer& Eye;
        int32 Detail;
        FResponse Action;
        TArray<FVector4>* SupportedFeet=nullptr;
        float Unfold=1.f, Shield=0.f, Fangs=0.f, Plume=0.f, Frill=0.f, Jet=0.f;
        FAxes Axes;
        FVector Centre;
        FVector Forward, Side;
        FLinearColor Base,Pale,Signal;
        float R,Phase,Ground,L,W,H,Strength;
        int32 HandPair=1;
        const LLShoreBody* Pose=nullptr;
        LumeReach::FStance Stance;
        LumeReach::FGrowthHand GrowthHand;
        float HandMorph=0.f, Carry=0.f, SpineClearance=0.f;
        float Pull=0.f, Recovery=0.f;
        bool FreeTarget=false;
        FVector Grasp=FVector::ZeroVector, FingerSpan=FVector::ZeroVector;

        bool HasBinding() const
        {
            const auto& Scope=Body.ShoreBody.scope;
            const auto& Grip=Body.ShoreGrip;
            return Body.bHasShoreBody && Body.bHasShoreGrip && Scope.complete==1 &&
                Scope.version==LL_SHORE_BODY_ABI && Scope.rules==Frame.Rules && Scope.seed==Frame.Seed &&
                Scope.epoch==Frame.Epoch && Scope.tick==Frame.Tick && Grip.id==Body.Id &&
                Grip.birth==Body.Birth && Grip.pairs==Body.Pairs && HandPair>0 && Grip.boundPair==HandPair &&
                Grip.reed.slot==Body.Holding && Grip.activePair==(Body.Holding ? HandPair : 0);
        }

        void FreeReach()
        {
            // Carry the completed free target with the body. A closed
            // hand on a miss must never reach towards a future reed.
            const auto& Sample=Body.ShoreBody;
            const double X=Body.ShoreGrip.handX-double(Sample.x);
            const double Y=Body.ShoreGrip.handY-double(Sample.y);
            const double Distance2=X*X+Y*Y;
            if(!(Sample.radius>0 && Distance2>0 && Distance2<=4.*Sample.radius*Sample.radius &&
                 FMath::Abs(Sample.angle)<=.5f*Tau+.001f)) return;
            float Sn,Cs;
            FMath::SinCos(&Sn,&Cs,Body.Angle-Sample.angle);
            Grasp=Body.Position+FVector(Cs*X-Sn*Y,Sn*X+Cs*Y,0.)*(Body.Radius/Sample.radius);
            FingerSpan=Side*(.12*Body.Radius);
            FreeTarget=true;
            HandMorph=1.f;
        }

        void BindHands()
        {
            const auto* Piece=Body.Holding>0 && Frame.Fronds.IsValidIndex(Body.Holding-1) ?
                &Frame.Fronds[Body.Holding-1] : nullptr;
            if(Piece && (Piece->Id!=Body.Holding || Piece->Owner!=Body.Id || Piece->Born<0 ||
                Piece->HeldSince<Piece->Born || Piece->HeldSince<Body.Birth || Piece->HeldSince>Frame.Tick ||
                !(Piece->Half>0 && Piece->Width>0 && FMath::Abs(Piece->GrabOffset)<=Piece->Half &&
                  FMath::Abs(Piece->Angle)<=Tau+.001f && Piece->Position.X>=0 && Piece->Position.X<=Frame.Width &&
                  Piece->Position.Y>=0 && Piece->Position.Y<=Frame.Depth))) return;
            if(LumeHasGrowth(Frame.Rules))
            {
                GrowthHand=LumeReach::GrowthHandFor(Body,Piece,Frame);
                HandPair=GrowthHand.Valid ? 1 : 0;
                HandMorph=GrowthHand.Valid ? 1.f : 0.f;
                if(!GrowthHand.Loaded || !Piece) return;
                Grasp=FVector(GrowthHand.X,GrowthHand.Y,0.);
                FingerSpan=FVector(GrowthHand.SpanX,GrowthHand.SpanY,0.);
            }
            else
            {
                const auto Hand=LumeReach::HandFor(Body,Piece,Frame);
                HandPair=Hand.Pair;
                HandMorph=Ease(Body.Ground,.22f,.66f);
                if(LumeReach::HasLoadModel(Frame.Rules))
                {
                    Pose=LumeReach::PoseFor(Body,Frame,Hand);
                    if(!Pose)
                    {
                        HandPair=0;
                        return;
                    }
                    Stance.Set(*Pose,Body.Angle);
                }
                const auto& Grip=Body.ShoreGrip;
                const bool Measured=HasBinding();
                if(!Body.Holding && !Pose && Measured && Frame.Level<256) FreeReach();
                if(!Hand.Loaded || !Piece) return;
                if(Measured)
                {
                    if(Grip.reed.born!=Piece->Born || Piece->GrabOffset!=10.f*Grip.grabOffset ||
                        Grip.loadedX!=Body.ShoreBody.grip.loadedX || Grip.loadedY!=Body.ShoreBody.grip.loadedY) return;
                }
                else
                {
                    // Ordinary seas provide a reciprocal hold and offset only.
                    if(Body.bHasShoreBody || Body.bHasShoreGrip) return;
                    if(Frame.Rules!=LL_RULE_WILD && Frame.Rules!=LL_RULE_SOCIAL &&
                       Frame.Rules!=LL_RULE_SHORE && Frame.Rules!=LL_RULE_RENEWAL) return;
                }
                float Sn,Cs;
                FMath::SinCos(&Sn,&Cs,Piece->Angle);
                const FVector Along(Cs,Sn,0.);
                Grasp=Piece->Position+Along*Piece->GrabOffset;
                if(Measured && Frame.Time*float(LL_SHORE_HZ)==Frame.Tick)
                {
                    // The native short sine can differ from the film by 0.3 cm.
                    const FVector Sample(10.*Grip.loadedX,10.*Grip.loadedY,0.);
                    if(!(FMath::Abs(Sample.X-Grasp.X)<=.32 && FMath::Abs(Sample.Y-Grasp.Y)<=.32)) return;
                    Grasp=Sample;
                }
                // In the load study both native contacts are the same
                // point. Only separate palms where we have a single target.
                if(!Pose)
                {
                    const float Room=Piece->Half-FMath::Abs(Piece->GrabOffset);
                    const float Span=FMath::Min(.17f*Body.Radius,FMath::Min(.12f*Piece->Half,Room));
                    FingerSpan=Along*((Along|Side)*Span);
                }
            }
            // Ownership is discrete. Let the arm yield around the recorded
            // contact, never ease the palm towards it after pickup.
            Grasp.Z=Frame.Surface(Grasp.X,Grasp.Y)+.34f*Body.Radius;
            SpineClearance=FMath::Clamp(.11f*Piece->Width/R,.04f,.10f);
            Carry=1.f;
            HandMorph=1.f;
            const float Reach=float((Grasp-Body.Position).Size())/Body.Radius;
            Pull=Pose ? 1.f-FMath::Clamp(Pose->propulsion,0.f,1.f) : .35f+.65f*Ease(Reach,.6f,1.85f);
        }

        FShape(const FLumeBody& B, const FLumeFrame& World, FLayer& S, FLayer& G,
               FLayer& Lum, FLayer& E, int32 Quality, float Release=0.f)
            : Body(B), Frame(World), Skin(S), Glass(G), Glow(Lum), Eye(E), Detail(Quality), Action(World,B)
        {
            // The bud is already at its real anchor. Only tissue opens out.
            if(B.Parent>0)Unfold=Ease(World.Time-B.Birth/16.f,0.f,.88f);
            if(World.bWild)
            {
                const float Growth=Unfold*(1.f-.63f*B.Juvenile);
                Shield=Ease(B.Plate,.11f,.94f)*Growth;
                Fangs=Ease(B.Fang,.07f,.93f)*Growth;
                Plume=Ease(B.Veil,.16f,.92f)*Growth;
                Frill=Ease(B.Rot,.10f,.82f)*Growth;
                Jet=Ease(B.Burst,.12f,.94f)*Growth;
            }
            R=FMath::Max(B.Radius*(.37f+.63f*Unfold),1.f);
            Phase=Frame.Time*(1.22f+.9f*B.Traits[3])+float(B.Id%127)*13.863f;
            Ground=Ease(B.Ground);
            float Sn,Cs;
            FMath::SinCos(&Sn,&Cs,B.Angle);
            Forward=FVector(Cs,Sn,0);
            Side=FVector(-Sn,Cs,0);
            if(!Frame.Fronds.IsEmpty() || LumeReach::HasLoadModel(Frame.Rules) || LumeHasGrowth(Frame.Rules)) BindHands();
            if(!B.Holding) Recovery=Release;
            const auto Slope=[&](const FVector& D)
            {
                const FVector A=B.Position+D*(.55f*R), Z=B.Position-D*(.55f*R);
                return Ground*FMath::Clamp((Frame.Surface(A.X,A.Y)-Frame.Surface(Z.X,Z.Y))/(1.1f*R),-.36f,.36f);
            };
            const float Beat=FMath::Cos((B.Stride-.032f)*2.f*Tau);
            const float Rise=.19f*Ground+.81f*Ease(B.Ground,.36f,.91f);
            const float Pitch=Slope(Forward)-.048f*Rise*Beat;
            const float Roll=Slope(Side)+.052f*Rise*FMath::Sin((B.Stride+.07f)*Tau)+.055f*(1-Ground)*FMath::Sin(Phase);
            if(Pose){
                // Positive tilt raises the front of the trunk. Never add
                // the gait's cosmetic pitch on top of measured balance.
                Axes.X=Forward*Stance.Along+FVector::UpVector*Stance.Rise;
            }else Axes.X=(Forward+FVector::UpVector*Pitch).GetSafeNormal();
            Axes.Z=FVector::CrossProduct(Axes.X,Side+FVector::UpVector*Roll).GetSafeNormal();
            Axes.Y=FVector::CrossProduct(Axes.Z,Axes.X);
            const float Compression=Rise*(.5f+.5f*Beat);
            const float Lift=FMath::Lerp(.32f+.058f*FMath::Sin(Phase*2.f),.837f+.084f*B.Traits[5]-.036f*Beat,Rise);
            // The centre of mass rolls onto the supporting side of the gait.
            const float Shift=.039f*Rise*FMath::Sin((B.Stride+.012f)*Tau);
            Centre=B.Position+(FVector::UpVector*Lift+Side*Shift)*R;
            const float Breath=FMath::Sin(Phase*2.2f);
            L=1.027f+.21f*B.Traits[0]+.014f*Breath;
            W=.705f+.095f*B.Traits[2]-.012f*Breath+.024f*Compression;
            H=.636f+.072f*B.Traits[5]+.016f*Breath-.026f*Compression;
            L+=.158f*Jet-.085f*Shield-.131f*Action.Recoil;
            W+=.088f*Shield-.066f*Jet+.042f*Action.Digest+.043f*Action.Recoil;
            H+=.068f*Shield+.059f*Action.Digest-.064f*Action.Recoil;
            // A swimmer can meet a submerged ridge before its centre is
            // ashore. Test the lower hemisphere against the signed bed,
            // preserving its draft in deeper water. The response is bounded
            // and depends only on this pose, including during reverse seeks.
            if (Frame.Level<256)
            {
                constexpr float Belly[][2]={{0,0},{.48f,0},{-.48f,0},{.86f,0},{-.86f,0},
                    {0,.73f},{0,-.73f},{.62f,.48f},{.62f,-.48f},{-.62f,.48f},{-.62f,-.48f}};
                float Intersect=0.f;
                for (const auto& Site : Belly)
                {
                    const float X=Site[0],Y=Site[1],Swell=1.f+.11f*X;
                    const FVector P=At(X*L,Y*W*Swell,-H*Swell*FMath::Sqrt(1.f-X*X-Y*Y));
                    Intersect=FMath::Max(Intersect,float((Frame.Bed(P.X,P.Y)-P.Z)/R)-.047f);
                }
                const float Limit=.395f-.17f*Ground;
                const float T=FMath::Min(Intersect,1.5f*Limit);
                Centre.Z+=Pose?R*Intersect:R*T*(1.f-FMath::Square(T/Limit)/6.75f);
            }
            // Compress the bell around the solved centre. Neither the
            // mouth nor a measured stance follows this tissue deformation.
            const float CompressionLoad=Pull*(.55f+.45f*Ground)-.48f*Recovery;
            W+=.043f*CompressionLoad;
            H-=.054f*CompressionLoad;
            Base=Tint(B.Colour,FLinearColor(.25f,.24f,.4f),.14f);
            const float Thin=1.f-Ease(B.Energy,1.f,20.f);
            Base=Tint(Base,FLinearColor(.04f,.16f,.19f),.38f*Plume+.41f*Thin);
            Pale=Tint(Base,FLinearColor(1.f,.91f,.78f),.49f);
            const FLinearColor Band=B.Signal>0?FLinearColor(.17f,.88f,1.f):FLinearColor(.92f,.32f,.94f);
            Signal=Tint(Pale,Band,.82f*FMath::Abs(B.Signal));
            // The clock interpolates Flash towards the next sample. Keep
            // that accent inside the completed intake's light envelope.
            Strength=FMath::Clamp(.20f+.22f*B.Energy/122.f+.60f*FMath::Abs(B.Signal)+.30f*B.Flash*Action.Digest
                +.22f*Action.Digest+.3f*Action.Cradle,.14f,1.f)*(1.f-.61f*Thin);
        }
        FVector At(double X, double Y, double Z) const {return Centre+Axes.Dir(X,Y,Z)*R;}
        void Pearl(const FVector& P,float Size,const FLinearColor& Colour) const
        {
            Oval(Glow,P,Axes,FVector(R*Size),Colour,Colour,Detail==2?6:5,Detail==2?4:3);
        }

        LumePortrait::FPattern Pattern{};
        LumePortrait::FStroke Stroke{};

        // A burst swimmer tapers aft. A shield or veil fills the trailing edge.
        float Shoulder() const
        {
            return .13f+.15f*Jet-.075f*Shield-.042f*Plume;
        }

        // Sample the actual deformed triangles, including the coarse skin
        // when the adult no longer has a separate translucent film.
        void MantleMarks(const FLayer& Surface, int32 First, int32 Sides, int32 Rows) const
        {
            // Keep the same control points and winding on both flanks.
            // The distant strip drops only the translucent upper lip.
            const int32 Steps=Detail==2 ? 9 : (Detail ? 6 : 3);
            const int32 Across=Detail ? 2 : 1;
            const float Clearance=R*(Detail==2 ? .004f : (Detail ? .012f : .038f));
            const FLinearColor Dyes[]={
                {.012f,.022f,.058f,.98f},
                {.96f,.91f,.73f,.96f},
                {.70f,.92f,.96f,.26f}
            };
            for(float Sign : {-1.f,1.f})
            for(bool Second : {false,true})
            {
                const int32 Start=Glass.Points.Num();
                for(int32 Step=0; Step<=Steps; ++Step)
                {
                    const float T=float(Step)/Steps;
                    const auto Band=Pattern.Band(Sign,Second,Sign>0.f ? T : 1.f-T);
                    const float Column=Band.U*Sides;
                    const int32 I=int32(Column);
                    const float X=Column-I;
                    for(int32 Lane=0; Lane<=Across; ++Lane)
                    {
                        const float AcrossBand=Detail ? float(Lane-1) : (1.6f*Lane-1.f);
                        const float Row=(Band.V+AcrossBand*Band.HalfWidth)*Rows;
                        const int32 J=int32(Row);
                        const float Y=Row-J;
                        const int32 Corner=First+J*(Sides+1)+I;
                        // FGrid splits each quad along the descending diagonal.
                        const auto Interpolate=[&](const TArray<FVector>& Values)
                        {
                            const FVector& A=Values[Corner+1];
                            const FVector& B=Values[Corner+Sides+1];
                            if(X+Y<=1.f) return A*X+B*Y+Values[Corner]*(1.f-X-Y);
                            return A*(1.f-Y)+B*(1.f-X)+Values[Corner+Sides+2]*(X+Y-1.f);
                        };
                        const FVector Normal=Interpolate(Surface.Normals).GetSafeNormal();
                        const FVector Point=Interpolate(Surface.Points)+Normal*Clearance;
                        const FVector Tangent=FVector::CrossProduct(Normal,Axes.X).GetSafeNormal();
                        Glass.Push(Point,Normal,Tangent,Dyes[Lane],.5f*Lane,T);
                    }
                }
                Glass.Grid(Start,Across,Steps);
            }
        }

        void Face(float Sign) const
        {
            // Bias gaze by real steering and close movement. The animation
            // has no channel back into the sensory inputs.
            float Yaw=.12f*Body.Motor[0]-.08f*Sign;
            float Vertical=.036f*FMath::Sin(Phase*.69f)-.23f*float(Axes.X.Z);
            if (Detail==2)
            {
                const float Sight=1320.f+1650.f*Body.Traits[1];
                float Weight=.35f, Attention=0.f, Tilt=0.f;
                for (const FLumeBody& Other : Frame.Bodies)
                {
                    if (Other.Id==Body.Id) continue;
                    const FVector D=Other.Position-Body.Position;
                    const double Distance=D.Size();
                    if (Distance<1. || Distance>Sight) continue;
                    const FVector Dir=D/Distance;
                    const float Power=Ease(float(Dir|Forward),-.1f,.6f)*FMath::Square(1.f-float(Distance)/Sight);
                    Attention+=Power*float(Dir|Side); Tilt+=Power*float(Dir.Z);
                    Weight+=Power;
                }
                Yaw+=.18f*Attention/Weight; Vertical+=.17f*Tilt/Weight;
            }
            if (Carry>0.f)
            {
                const float Aim=FMath::Clamp(float(((Grasp-Body.Position)|Side)/R),-.8f,.8f);
                Yaw+=Carry*(.21f*Aim-.055f*Sign);
                Vertical-=.17f*Carry;
            }
            const float Period=3.6f+2.6f*Body.Traits[4];
            const float Blink=FMath::Fmod(Frame.Time+float(Body.Id%127)*1.663f,Period);
            const float Open=.095f+.905f*Ease(FMath::Abs(Blink-.12f),.015f,.117f);
            const FVector CentreEye=At(.698f*L,Sign*.749f*W,.084f);
            const FVector Out=Axes.Dir(.624f,.777f*Sign,.079f).GetSafeNormal();
            const FVector Across=FVector::CrossProduct(Axes.Z,Out).GetSafeNormal();
            const FAxes Lens{Out,Across,FVector::CrossProduct(Out,Across)};
            const FLinearColor Dark(.004f,.009f,.025f);
            const float Aperture=(.194f+.024f*Body.Juvenile)*R;
            constexpr float Dome=.42f;
            if (Detail>0)
            {
                // A continuous eyelid surrounds the lacquer dome even while
                // the iris is closed. It is set into the membrane.
                Oval(Skin,CentreEye-Out*(.087f*R),Lens,FVector(.686,1.47,1.24)*Aperture,
                     Dye(Pale,.61f),Dye(Base,.26f),Detail==2?30:12,Detail==2?15:6);
            }
            const FVector Gaze=CentreEye+Lens.Dir(.125f,Yaw,Vertical-.071f*(1.f-Open))*Aperture;
            Oval(Eye,Gaze,Lens,FVector(Dome,1.,.84*Open)*Aperture,Dark,Tint(Base,Dark,.93f),
                 Detail==2?32:8,Detail==2?16:5);
            if (Detail<1) return;
            if (Detail==2)
            {
                // The edge of the lid rides the curved cornea, covering it
                // during a blink. A crease above shades the top of the iris.
                for (float Upper : {-1.f,1.f})
                {
                    FJoint Lid[19];
                    for (int32 J=0; J<19; ++J)
                    {
                        const float U=J/18.f;
                        float S,C; FMath::SinCos(&S,&C,U*Tau*.5f);
                        const float Rim=(Upper>0.f?.139f:.074f)*S;
                        const float Bulge=.019f+.156f*S+.247f*S*(1.f-Open);
                        const FVector P=Gaze+Lens.Dir(Bulge,.99f*C,Upper*.787f*S*Open)*Aperture;
                        Lid[J]={P,Aperture*(.026f+Rim),Tint(Dye(Base,.42f),
                            Upper>0.f?Dye(Base,.265f):Dye(Pale,.65f),S)};
                    }
                    Tendril(Skin,Lid,19,6);
                }
            }
            const int32 Sides=Detail==2?80:18;
            const int32 Start=Eye.Points.Num();
            const FRingSample* RingSamples=UnitRing(Sides);
            const float Pupil=.515f+.148f*(1.f-Frame.Daylight)+.032f*FMath::Abs(Body.Signal);
            // Curved iris annulus. Camera-facing iridescence is supplied by
            // the eye material, fine striae and limbal band by vertex pigment.
            for (int32 J=0; J<5; ++J)
            {
                // Start at the rim so increasing V winds toward the pupil.
                const float Q=FMath::Lerp(.949f,Pupil,J*.25f);
                const float Bulge=Dome*FMath::Sqrt(1-Q*Q);
                for (int32 I=0; I<=Sides; ++I)
                {
                    const auto [U,S,C]=RingSamples?RingSamples[I]:FRingSample(I,Sides);
                    const FVector P=Gaze+Lens.Dir(Bulge+.012f,Q*C,.84f*Q*S*Open)*Aperture;
                    const FVector N=Lens.Dir(Bulge/(Dome*Dome),Q*C,Q*S/(.84f*Open)).GetSafeNormal();
                    const FVector T=Lens.Dir(0.f,-S,.84f*Open*C).GetSafeNormal();
                    const float Rays=.55f+.20f*FMath::Sin(21*Tau*U+Body.Traits[1]*5.f)+.22f*FMath::Sin(31*Tau*U+1.3f+.16f*J);
                    const float Fade=(J==0||J==4)?.052f:(.26f+.66f*Rays)*(.83f-.62f*S);
                    const FLinearColor Iris=Tint(Base,FLinearColor(.028f,.76f,.82f),.45f+.28f*Body.Traits[1]);
                    const FLinearColor Inner=Tint(Iris,FLinearColor(1.f,.546f,.117f),.68f*Ease(-S,-.31f,.87f));
                    Eye.Push(P,N,T,Tint(Dark,J==3?Inner:Iris,Fade),U,J*.25f);
                }
            }
            Eye.Grid(Start,Sides,4);
            if (Detail==2)
            {
                // A single small catchlight and the wet lower crescent both
                // follow the blink. The eye shader reflects the broad sky.
                const float Size=.019f*R*Open;
                const FVector Glint=Gaze+Lens.Dir(.386f,-.235f,.332f*Open)*Aperture;
                Oval(Glow,Glint,Lens,FVector(.48,1.13,.80)*Size,
                     Dye(Pale,.81f,.39f),Dye(FLinearColor::White,.94f,.89f),10,6);
                FJoint Fresnel[11];
                const FLinearColor Horizon=Tint(FLinearColor(.42f,.90f,1.f),Pale,.37f*Frame.Daylight);
                for(int32 I=0;I<11;++I)
                {
                    const float U=I*.1f, Arc=.5f*Tau*U;
                    float Sn,Cs; FMath::SinCos(&Sn,&Cs,4.17f+.98f*U);
                    const float Luster=FMath::Sin(Arc);
                    const FVector P=Gaze+Lens.Dir(.249f,.847f*Cs,.847f*.84f*Sn*Open)*Aperture;
                    Fresnel[I]={P,(.003f+.013f*Luster)*Aperture,Dye(Horizon,.72f,.32f*Luster*Open)};
                }
                Tendril(Glow,Fresnel,11,4);
            }
        }

        // Recover an anchor from the 8 Hz centreline at the distance
        // travelled since touchdown. This works after arbitrary seeks.
        FVector Foot(float Phase01, float Fore, float Lateral, float& Lift) const
        {
            const float Step=1.12f*R;
            const float Travel=Step*Phase01;
            const FVector Anchor=Forward*(Fore*R+Step*.30f)+Side*(Lateral*R);
            const FVector Naive=Body.Position+Anchor-Forward*Travel;
            FVector Plant=Naive, Previous=Body.Position;
            double Remaining=Travel;
            const int32 TrailSize=FMath::Min(Body.TrailCount,int32(UE_ARRAY_COUNT(Body.Trail)));
            for (int32 K=0; K<TrailSize; ++K)
            {
                const FVector Current(Body.Trail[K].X,Body.Trail[K].Y,Body.Position.Z);
                const FVector Delta=Previous-Current;
                const double Gap=Delta.Size();
                if (Gap>.001 && Remaining<=Gap)
                {
                    const FVector Direction=Delta/Gap;
                    const FVector Old=Previous-Direction*Remaining;
                    const double Sn=FMath::Clamp(Direction|Side,-.36,.36);
                    const double Cs=FMath::Sqrt(1.-Sn*Sn);
                    const FVector Fixed=Old+(Forward*Cs+Side*Sn)*(Fore*R+Step*.30f)
                                            +(Side*Cs-Forward*Sn)*(Lateral*R);
                    Plant+=(Fixed-Naive).GetClampedToMaxSize(.46f*R);
                    break;
                }
                Remaining-=Gap;
                Previous=Current;
            }
            // Shorter flight than support keeps several feet planted.
            const float Flight=FMath::Clamp((Phase01-.675f)/.325f,0.f,1.f);
            Lift=FMath::Square(FMath::Sin(.5f*Tau*Flight));
            const FVector Next=Body.Position+Anchor+Forward*(Step-Travel)+Side*(.074f*R*Lateral*Lift);
            return Plant+(Next-Plant)*Ease(Flight);
        }

        FVector Paw(const FVector& Toe, float Sign, float Load, float Lift,
                    float Morph, float Clasp, float Scale, bool Developed) const
        {
            // A single soft metapodial pad seals the wrist. On touchdown
            // the sole adopts the local tangent plane, and its three lobes
            // compress and spread. All sizes are in physical body radii.
            const float Weight=Load*(1.f-Lift);
            const float Curl=Morph*FMath::Clamp(Body.Grip,-1.f,1.f);
            const FVector Ahead=Forward*(1.f-.4f*Clasp)+Side*(Sign*(.126f-.926f*Clasp));
            const FVector Across=FVector::CrossProduct(FVector::UpVector,Ahead);
            const auto Grade=[&](const FVector& D)
            {
                if (Load==0.f) return 0.f;
                const FVector A=Toe+D*(.105f*R), B=Toe-D*(.105f*R);
                return Load*FMath::Clamp((Frame.Surface(A.X,A.Y)-Frame.Surface(B.X,B.Y))/(.21f*R),-.78f,.78f);
            };
            const FVector X=(Ahead+FVector::UpVector*(Grade(Ahead)+.39f*Lift*Load)).GetSafeNormal();
            const FVector Up=FVector::CrossProduct(X,Across+FVector::UpVector*Grade(Across)).GetSafeNormal();
            const FVector Y=FVector::CrossProduct(Up,X);
            const FAxes Sole{X,Y,Up};
            const auto Contact=[&](FVector P,float Height)
            {
                // Convert thickness along the ground normal into vertical
                // clearance. A shallow overlap hides the seam on ridges.
                if(Load==0.f)return P;
                const double Bed=Frame.Surface(P.X,P.Y);
                const double SurfaceZ=Bed+.86*Height/Up.Z;
                P.Z+=(SurfaceZ-P.Z)*Weight;
                if(Load>.32f)P.Z=FMath::Max(P.Z,Bed+.67*Height);
                return P;
            };
            // The web widens under load and overlaps the three distal
            // lobes. Keep the worn contact side dark when the foot lifts.
            const FLinearColor Underside=Tint(Dye(Base,.12f),FLinearColor(.041f,.012f,.039f),.44f);
            const FLinearColor Palm=Tint(Dye(Base,.59f),Dye(Pale,.57f),Weight);
            const float Height=(.110f-.035f*Weight)*Scale*R;
            // For a measured hand or any held piece the input is the terminal contact.
            // Put the wrist behind it by the middle lobe's reach, or by
            // the midpoint of the opposing .146 and .174 clasp lobes.
            FVector Pad=Pose&&Clasp==0.f?Toe:Toe+X*(.036f*R*Scale);
            if(Developed || Clasp>0.f){
                const float Back=Clasp>0.f?.16f:.134f*.91f+.033f*Body.Reach;
                const float Drop=Clasp>0.f?0.f:.021f+.027f*Curl;
                Pad=Toe+Sole.Dir(-Back,0.f,Drop)*(R*Scale);
            }
            const FVector CentrePad=Contact(Pad,Height);
            const float Shore=Frame.Bed(CentrePad.X,CentrePad.Y);
            const float Wet=(1.f-Clasp)*(1.f-Ease(Shore,0.f,58.f));
            if (SupportedFeet && Weight>(Pose?0.f:.015f) && Clasp==0.f && Lift<.08f && Unfold>=1.f && Frame.Level<256)
            {
                const double BaseZ=CentrePad.Z-Height/Up.Z;
                SupportedFeet->Emplace(CentrePad.X,CentrePad.Y,BaseZ,Weight*R);
            }
            if(Detail==2)
            {
                // A soft, depth-tested occlusion lobe follows the load on
                // this pad. Keep its topology fixed even during free flight.
                const float Gap=float(CentrePad.Z)-Shore-Height;
                const float Press=Weight*Ease(Unfold,.98f,1.f)*Ease(Shore,-1.f,4.f)*(1.f-Ease(Gap,0.f,.065f*R));
                const int32 First=Glass.Points.Num();
                for(int32 J=0;J<=2;++J)
                    for(int32 I=0;I<=2;++I)
                    {
                        FVector P=CentrePad+Sole.Dir(.055f+.318f*(I-1),.254f*(J-1),0.f)*(R*Scale);
                        const float Bed=Frame.Bed(P.X,P.Y);
                        P.Z=Bed+.72;
                        const FLinearColor Shade(.008f,.005f,.016f,.78f*Press*Ease(Bed,0.f,3.f));
                        Glass.Push(P,Up,X,Shade,.5f*I,.5f*J,4.f);
                    }
                Glass.Grid(First,2,2);
            }
            Oval(Skin,CentrePad,Sole,FVector((.139f+.027f*Weight)*R*Scale,(.116f+.046f*Weight)*R*Scale,Height),
                 Underside,Palm,Detail==2?16:7,Detail==2?9:4,0.f,0.f,3.f,Wet);
            for (int32 Digit=-1; Digit<=1; ++Digit)
            {
                const float Span=(.134f-.027f*FMath::Abs(Digit))*Scale;
                const float Splay=Digit*(.056f+.057f*Weight)*Scale;
                const float Thick=.071f-.022f*Weight;
                float PadX=Span*.91f, PadY=Splay*.91f, PadZ=-.021f*Scale;
                const bool Inner=Digit*Sign<0;
                if(Morph>0.f)
                {
                    // The inner lobe draws back to oppose its two neighbours.
                    // Seizing a reed folds it underneath the spine while the
                    // other two slide over the top, without changing topology.
                    PadX+=Scale*Morph*(Inner?-.03f:.033f*Body.Reach);
                    PadY-=Scale*.033f*Digit*Curl;
                    PadZ-=Scale*.027f*Curl*Lift;
                    // A free closing hand cups air without creating a grip.
                    if(Digit) PadZ-=Scale*.043f*FMath::Max(0.f,Curl)*Lift;
                    PadX=FMath::Lerp(PadX,Scale*(Inner?.146f:.174f),Clasp);
                    PadY=FMath::Lerp(PadY,Scale*(Inner?0.f:Sign*(Digit?.054f:-.054f)),Clasp);
                    const float Gap=FMath::Min(.13f*Scale,SpineClearance+Scale*(.045f-.016f*Curl));
                    PadZ=FMath::Lerp(PadZ,Inner?-Gap:Gap,Clasp);
                }
                // The terrain may drop away faster than a toe can bend.
                // Constrain each lobe to the connecting tissue of the sole.
                const FVector Joint=CentrePad+Sole.Dir(PadX,PadY,PadZ)*R;
                FVector P=Contact(Joint,Thick*R*Scale);
                P.Z=FMath::Clamp(P.Z,Joint.Z-.022*R*Scale,Joint.Z+.028*R*Scale);
                FVector Direction=X+Y*(Digit*(.12f+.13f*Weight)*(1.f-Clasp));
                if(Clasp>0.f)Direction+=Up*((Inner?-.46f:.34f)*Clasp);
                Direction=Direction.GetSafeNormal();
                FAxes Lobe{Direction,FVector::CrossProduct(Up,Direction),Up};
                if(Clasp>0.f)
                {
                    Lobe.Y.Normalize();
                    Lobe.Z=FVector::CrossProduct(Direction,Lobe.Y);
                }
                Oval(Skin,P,Lobe,FVector(.109f+.021f*Clasp,.058f+.012f*Weight+(Inner?.025f*Clasp:0.f),Thick)*(R*Scale),
                     Underside,Tint(Palm,Pale,.26f),Detail==2?12:6,Detail==2?6:4,0.f,0.f,3.f,Wet);
            }
            return CentrePad;
        }

        void Leg(int32 Index, int32 Half) const
        {
            const float Sign=Half?1.f:-1.f;
            const float Slot=1.f-2.f*Index/(Body.Pairs-1);
            const float Osc=FMath::Sin(3.6f*Phase-1.35f*Index+.57f*Sign);
            const float Spread=Body.Ground-(.064f+.0095f*Half)*(1.f-Slot);
            float Unfurl=Ease(Spread,.067f,.407f), Load=Ease(Spread,.20f,.447f);
            const float Cycle=Body.Stride+.5f*Half+.46f*Index+.087f;
            const float Timing=Cycle-FMath::FloorToFloat(Cycle);
            const float Pace=Body.Traits[0], Mass=Body.Traits[2], Affinity=Body.Traits[5];
            const bool Hand=Index+1==HandPair;
            const bool Developed=Hand&&(GrowthHand.Valid || FreeTarget);
            const float Morph=Hand?HandMorph:0.f, Clasp=Hand?Carry:0.f;
            const float Extension=Morph*(Body.Reach-.4f);
            const float Muscle=Morph*(Body.Power-.4f);
            const float ForwardHip=(.49f+.105f*Pace)*Slot;
            const float HipSide=Sign*(.53f+.07f*(1-Slot*Slot));
            const FVector Hip=At(ForwardHip,HipSide,-.08f-.075f*Ground);
            const FVector Paddle=Hip+Axes.Dir(-.96f-.26f*Pace+.21f*Osc,Sign*(.39f+.09f*Osc),.16f+.12f*Osc)*R;
            FVector Toe=Paddle;
            float Lift=0.f;
            if(Developed || Clasp>0.f){
                if(GrowthHand.Valid)
                {
                    const auto Tip=GrowthHand.Tip(Frame,Body.Radius,Half);
                    Toe=FVector(Tip.X,Tip.Y,Tip.Z);
                }
                else
                {
                    Toe=Grasp+FingerSpan*Sign;
                    Toe.Z=Frame.Surface(Toe.X,Toe.Y)+.34f*Body.Radius;
                }
                Unfurl=1.f;
                Lift=1.f;
                Load=0.f;
            }else if(Pose&&Clasp==0.f){
                const auto Pad=Stance.Place(Body,Frame,Index,Half,R,Paddle.Z);
                Load=Unfurl=Pad.Weight;
                if(Pad.Visible)Toe=FVector(Pad.X,Pad.Y,Pad.Z);
            }else if (Unfurl>0 && Clasp<1.f)
            {
                const float Lateral=Sign*(.705f+.086f*Affinity+.063f*Mass-.078f*FMath::Abs(Slot));
                const FVector Support=Foot(Timing,(.795f+.24f*Pace)*Slot+.37f*Extension,Lateral,Lift);
                Toe+=(Support-Paddle)*Unfurl+Side*(Sign*.21f*R*FMath::Sin(Unfurl*.5f*Tau));
                const float Height=Frame.Surface(Toe.X,Toe.Y)+.063f*R;
                Toe.Z=FMath::Max(double(Height),Paddle.Z+(Height+Lift*(.145f+.061f*Affinity)*R-Paddle.Z)*Load);
            }
            const float Flex=FMath::Max(Clasp,.55f*Unfurl+.45f*Ground);
            const float Scale=(.46f+.54f*Flex)*(1.f+.27f*Muscle);
            // Use the displaced palm as the endpoint of the wrist, even
            // during the brief transition from paddle to planted foot.
            if(Detail)Toe=Paw(Toe,Sign,Load*(1.f-Clasp),Lift,Morph,Clasp,Scale,Developed);
            const float Support=Load*(1.f-Lift);
            const float Tension=Pull*Clasp;
            const float Settle=Pose ? Support*Pose->slip : 0.f;
            const FVector Root=Hip+Axes.Dir(-.065f*ForwardHip,-.29f*HipSide,
                .04f+.13f*Flex+.074f*Tension-.065f*Settle)*R;
            // Slip lowers the arch over the recorded support. The loaded
            // point already includes slip, so its position never moves twice.
            const float ArchLift=(.113f+.13f*Lift)*Flex;
            const float BendLift=ArchLift*(1.f-Settle-.63f*Tension)+.11f*Recovery;
            const float Elbow=(.19f+.04f*Osc)*(1.f-.42f*Flex)+.16f*Settle+.065f*Recovery;
            const FVector Bend=(Hip+Toe)*.5+Axes.Dir(-.23f*Slot*Flex,Sign*Elbow,BendLift)*R;
            const float Width=(.133f+.037f*Mass+.031f*Affinity)*(1.f-.046f*(Body.Pairs-2))*(.36f+.64f*Flex)*R*
                              (1.f+.48f*Muscle+.14f*Tension+.10f*Support);
            const int32 Segments=Detail==2?10:(Detail?5:2);
            FJoint Limb[12];
            // Use a single smooth curve through the shoulder rather than
            // joining a fixed root ring to a separately animated knee.
            // During retraction the toe may pass close to its own shoulder.
            // Relax the curve as the chord contracts so the tube's inside
            // radius cannot turn through itself at the waterline.
            const float Arch=Ease(float((Toe-Root).Size())/R,.48f,.98f);
            const FVector First=Root+(Toe-Root)/3., Last=Toe+(Root-Toe)/3.;
            const FVector Upper=First+(Hip+(Bend-Hip)*.28-First)*Arch;
            const FVector Lower=Last+(Bend+(Toe-Bend)*.32-Last)*Arch;
            Limb[0]={Root,.78f*Width,Dye(Base,.42f)};
            for (int32 J=0; J<=Segments; ++J)
            {
                const float U=float(J+1)/(Segments+1), V=1.f-U;
                const FVector Joint=Root*(V*V*V)+Upper*(3*V*V*U)+Lower*(3*V*U*U)+Toe*(U*U*U);
                const float Shape=1.08f-.65f*Ease(U,.15f,.94f)+.079f*FMath::Sin(U*Tau)
                     +.15f*Flex*FMath::Square(1.f-Ease(FMath::Abs(U-.62f),0,.22f))
                     +.12f*Flex*Ease(U,.83f,1.f);
                const float Brace=.8f+.20f*Ease(FMath::Abs(U-.71f),.002f,.115f);
                const FLinearColor Coat=Tint(Dye(Base,.375f),Dye(Pale,.61f),Ease(U,.45f,.98f));
                Limb[J+1]={Joint,Width*Shape,Dye(Coat,Brace)};
            }
            Tendril(Skin,Limb,Segments+2,Detail==2?12:(Detail?6:4));
        }

        void Fin(int32 Index,float Sign) const
        {
            // Keep the first and last rib even at distance. The sheet
            // spreads on propulsion and trails the measured turn.
            const int32 Steps=Detail==2?22:(Detail?10:3);
            const int32 Across=Detail==2?8:(Detail?4:1);
            const int32 Start=Glass.Points.Num();
            const float Sensory=Body.Traits[1];
            const float Offset=Index*.5f;
            const FVector Root=At((.33f-.96f*Offset)*L,Sign*(.48f+.09f*Offset)*W,(.59f-.16f*Offset)*H);
            const float Length=(.91f+.44f*Sensory+.15f*Offset)*(1.f+.25f*(1-Ground));
            const float Shape=(.151f+.078f*Sensory)*(1.f+.68f*Plume-.24f*Jet);
            const float Beat=Stroke.Phase-Index*.84f+Sign*.26f;
            const float Spread=Stroke.Drive*FMath::Sin(Beat)-.68f*Pull+.51f*Recovery;
            const auto Spine=[&](float U)
            {
                const float Curl=Stroke.Drive*FMath::Sin(Beat-3.1f*U);
                const float Edge=.47f*U+.27f*(1-Ground)*U+.17f*FMath::Sin(.5f*Tau*U);
                const float Up=U*(.59f-.24f*Offset)+.118f*FMath::Sin(U*.5f*Tau)+U*U*Curl*(.12f+.13f*(1-Ground));
                const float Fan=Edge+(.16f*Spread+.09f*Plume-.08f*Jet)*U;
                return Root+Axes.Dir(-Length*U,Sign*Fan+.54f*Stroke.Wake*U*U,Up)*R;
            };
            FJoint Midrib[23];
            for (int32 J=0; J<=Steps; ++J)
            {
                const float U=float(J)/Steps;
                const FVector P=Spine(U);
                const FVector Along=(Spine(U+.005f)-Spine(U-.005f)).GetSafeNormal();
                const float Angle=.49f+.25f*Stroke.Drive*FMath::Sin(Beat-.76f*U)-Sign*.38f*Stroke.Wake;
                const FVector Up=Axes.Dir(0,Sign*FMath::Cos(Angle),FMath::Sin(Angle));
                const FVector Normal=FVector::CrossProduct(Up,Along).GetSafeNormal();
                const FVector Rib=FVector::CrossProduct(Along,Normal);
                const float Width=R*Shape*(.04f+.96f*FMath::Sqrt(FMath::Max(0.f,FMath::Sin(U*.5f*Tau))))
                    *(1.18f-.36f*U)*(.91f+.21f*Spread);
                const float Pulse=.5f+.5f*FMath::Cos(U*Tau*2.5f-Beat*1.65f);
                const FLinearColor Hue=Tint(Base,Signal,.1f+.59f*Pulse);
                for (int32 I=0; I<=Across; ++I)
                {
                    const float V=float(I)/Across, Cross=2.f*V-1.f;
                    const float Border=FMath::Square(Cross);
                    const float Thickness=(1.f-.73f*U)*(.44f+.56f*FMath::Square(1.f-Border));
                    const FVector T=(Rib-Normal*(.41f*Cross)).GetSafeNormal();
                    const FVector N=FVector::CrossProduct(T,Along);
                    const float Ridge=I==Across/2?1.f:Border;
                    const float Flute=.5f+.5f*FMath::Cos(5.f*Tau*U-2.7f*FMath::Abs(Cross));
                    const FLinearColor RootTint=Tint(Base,Hue,Ease(U,.05f,.73f));
                    const FLinearColor Colour=Dye(Tint(RootTint,Pale,.41f*Ridge),.55f+.22f*Ridge+.17f*Flute,.53f+.43f*Ridge);
                    Glass.Push(P+Rib*(Cross*Width)+Normal*(.205f*(1.f-Border)*Width),N,T,Colour,V,U,1.f,Thickness);
                }
                Midrib[J]={P+Normal*(.205f*Width),R*(.013f-.01f*U),Dye(Hue,.74f,Strength*(.36f+.48f*Pulse))};
                // The secondary branches live on the moving membrane,
                // so they taper into a sheen without detached wire geometry.
            }
            Glass.Grid(Start,Across,Steps);
            if (Detail) Tendril(Glow,Midrib,Steps+1,4);
        }

        void Feelers(float Sign) const
        {
            const int32 Count=Detail==2?15:6;
            FJoint Antenna[16], Fringe[16];
            for (int32 J=0; J<=Count; ++J)
            {
                const float U=float(J)/Count;
                const float Wave=FMath::Sin(Phase*1.78f-2.8f*U+Sign*.32f);
                const float Aft=-.71f*L-U*(1.29f+Body.Traits[0])*(1.f-.59f*Ground);
                Fringe[J]={At(Aft,Sign*(.25f+.29f*U)+.17f*Wave*U,.14f+.17f*U*(Wave+Ground)),
                           R*(.004f+.072f*(1-U)*(1-U)),Dye(Tint(Base,Pale,U),.73f,.72f)};
                const float Span=(.53f+.33f*Body.Traits[1])*(1-.84f*Ground);
                // Keep the glowing tip clear of the upper lid as the head
                // pitches into a step. Preserve the angle at the root.
                const float Clearance=.102f*Ground*U*U;
                Antenna[J]={At(.716f*L+U*Span,Sign*(.22f+(.46f+.17f*Ground)*U+.12f*Wave*U),
                                .28f+U*(.56f-.41f*Ground)+.08f*U*Wave+.14f*FMath::Sin(.5f*Tau*U)+Clearance),
                            R*(.022f-.014f*U+.030f*FMath::Square(1.f-Ease(U,.02f,.43f))),Tint(Base,Pale,U)};
            }
            Tendril(Skin,Antenna,Count+1,Detail==2?7:4);
            Tendril(Glass,Fringe,Count+1,Detail==2?7:4);
            Pearl(Antenna[Count].P,.042f-.019f*Ground,Dye(Signal,.9f,.35f+Strength*.6f));
        }

        void Organs(float Sign) const
        {
            // Luminous comb rows follow the living shell. Their travel
            // phase follows breathing, their colour the real signal band.
            const int32 N=Detail==2?29:9;
            for (int32 Row=0; Row<(Detail==2?3:1); ++Row)
            {
                FJoint Filament[29];
                for (int32 J=0; J<N; ++J)
                {
                    const float U=float(J)/(N-1);
                    const float X=.46f-U*1.38f;
                    const float Q=(1.f+.11f*X)*FMath::Sqrt(1.f-X*X)*.955f;
                    const float Angle=-.38f+.34f*Row+.109f*FMath::Sin(U*Tau*1.6f+Row+Phase*.43f);
                    const FVector P=At(X*L,Sign*W*Q*FMath::Cos(Angle),H*Q*FMath::Sin(Angle));
                    const float Travelling=.5f+.5f*FMath::Sin(8.8f*U-Phase*2.41f+Row);
                    const float Pulse=.18f+.8f*Travelling*Travelling;
                    const FLinearColor Hue=Tint(Signal,Pale,.51f*U);
                    Filament[J]={P,R*(.003f+.004f*Pulse),Dye(Hue,.8f,.14f+.51f*Pulse*Strength)};
                    if (Detail==2 && (J%2==0))
                        Pearl(P,.011f+.009f*Travelling,Dye(Hue,.87f,.85f*Pulse*Strength));
                }
                Tendril(Glow,Filament,N,3);
            }
            const FVector Core=At(.098f,Sign*W*.894f,.129f);
            const float Pulse=.065f+.016f*FMath::Sin(Phase*2.2f)+.019f*Strength;
            Oval(Glow,Core,Axes,FVector(1.17,.68,.90)*(R*Pulse),
                 Dye(Base,.51f,.48f*Strength),Dye(Signal,.83f,.85f*Strength),Detail==2?16:7,Detail==2?9:4);
            if (Detail==2)
            {
                for (int32 I=0; I<6; ++I)
                {
                    const float Phi=Tau*I/6.f+.22f*Phase;
                    const FVector P=Core+Axes.Dir(.20f*FMath::Cos(Phi),-.025f*Sign,.148f*FMath::Sin(Phi))*R;
                    const float Size=R*(.044f+.012f*FMath::Sin(Phi+Phase*1.3f));
                    Oval(Glass,P,Axes,FVector(Size),Dye(Signal,.88f,.6f),Dye(Pale,.8f,.7f),10,6);
                }
            }
        }

        // Until the shelf appears, a Lume swims by contracting the lobes
        // of a glassy bell. The lobe count, optical signature and beating
        // rate come from this individual's inherited and learned state.
        void Pelagic(float Mature) const
        {
            const float Water=1.f-Mature;
            const float Flash=FMath::Clamp(Body.Flash,0.f,1.f)*Action.Digest;
            const float Message=FMath::Abs(Body.Signal);
            const float Charge=FMath::Sqrt(Flash);
            const float Beat=Stroke.Phase;
            const float Pump=.5f+(.12f+.38f*Stroke.Drive)*FMath::Sin(Beat);
            const float Turn=Body.Motor[0]*Stroke.Drive;
            const float Swum=float(Body.Velocity.Size()*.125*9.6);
            const float Health=Ease(Body.Energy,4.f,90.f);
            const int32 Lobes=Body.Pairs+2;
            const float Clock=.071f*Phase+.087f*Body.Memory[2];
            const float Length=FMath::Lerp(.948f+.15f*Body.Traits[0]+.032f*Pump+.155f*Jet-.13f*Action.Recoil,L,Mature);
            const float Breadth=FMath::Lerp(.857f+.111f*Body.Traits[2]-.095f*Pump+.10f*Shield-.09f*Jet+.043f*Action.Digest,W,Mature);
            const float Depth=FMath::Lerp(.58f+.094f*Pump+.051f*Action.Digest+.11f*Shield-.065f*Jet,H,Mature);
            const FVector Size=FVector(Length,Breadth,Depth)*R;
            const FLinearColor C=Tint(Body.Colour,Base,.56f*Plume+.46f*Action.Recoil);
            const FLinearColor Ink(C.R*C.R*C.R,C.G*C.G*C.G,C.B*C.B*C.B);
            const FLinearColor Band=Body.Signal>0?FLinearColor(.055f,.82f,1.f):FLinearColor(.77f,.18f,1.f);
            const FLinearColor Tissue=Tint(Ink,Band,.27f*Message);
            const FLinearColor Frost=Tint(Tint(Tissue,FLinearColor(.68f,1.f,.98f),.46f),Signal,
                FMath::Max(Action.Digest,FMath::Max(Action.Cradle,Action.Recoil)));
            const FLinearColor Sun=Tint(FLinearColor(1.f,.355f,.067f),FLinearColor(1.f,.835f,.377f),Pump);
            const float GlowScale=Water*(.56f+.21f*Health+.23f*Strength);
            // A meal or gift raises Flash. The first surge reaches the rim
            // over the following decisions. Replaying this frame is stateless.
            const auto Surge=[&](float U){
                const float Ring=1.24f*(1.f-Flash);
                return Charge*(1.f-Ease(FMath::Abs(U-Ring),0.f,.27f));
            };
            const float Radial=Water*(.088f+.064f*Body.Traits[1]+.015f*Pump);
            const auto Edge=[&](float A){
                return Radial*(.74f*FMath::Cos(Lobes*A-Clock+.27f*FMath::Sin(Beat))
                    +.29f*FMath::Sin((Lobes+2)*A+Beat*.58f)+.11f*FMath::Cos(3.f*Lobes*A-.27f*Beat));
            };
            const auto Surface=[&](float A,float Z,float Scale){
                float Sn,Cs; FMath::SinCos(&Sn,&Cs,A);
                const float Lat=FMath::Sqrt(FMath::Max(0.f,1.f-Z*Z));
                const float Width=Lat*(1.f+Edge(A)*Lat*Lat);
                const float X=Width*Cs, Swell=1.f+Shoulder()*Lat*Cs;
                return At(Length*Scale*X,Breadth*Width*Sn*Swell*Scale,Depth*Z*Swell*Scale);
            };

            const float Heart=.132f+.031f*Pump+.034f*Charge+.068f*Action.Digest+.04f*Action.Cradle;
            const FVector Core=At(.048f*Water,.044f*Water*FMath::Sin(.77f*Phase),.024f*Water);
            const FLinearColor ShellBase=Tint(Base,Signal,Strength*.28f);
            const float Solid=Ease(Mature,.14f,.96f);
            const FVector Nucleus=FVector(1.06,.92,.95)*(Heart*R);
            Oval(Skin,Core,Axes,Nucleus+(Size*(Detail?.842f:.94f)-Nucleus)*Solid,
                Tint(Dye(Tissue,.049f),Dye(Base,.28f),Mature),
                Tint(Dye(Tissue,.53f),Dye(Tint(ShellBase,Pale,.36f),.68f+.19f*Health),Mature),
                Detail==2?44:(Detail?17:7),Detail==2?23:(Detail?9:4),Shoulder()*Mature,
                (Detail?.175f:.048f)*Ease(Mature,.58f,.985f),1.f);
            const int32 Sides=Detail==2?104:(Detail?34:16);
            const int32 Rows=Detail==2?36:(Detail?14:6);
            const int32 Start=Glass.Points.Num();
            const float Visible=(Detail?1.f:Water)*(1.f-.46f*Plume);
            Oval(Glass,Centre,Axes,Size,
                Dye(Tint(Tissue,Base,Mature),.34f+.24f*Mature,Visible*(.33f+.29f*Mature)),
                Dye(Tint(Tissue,Pale,Mature),.62f+.21f*Mature,Visible*(.43f+.33f*Mature)),Sides,Rows,Shoulder(),0.f,2.f+Mature,0.f,true);
            // Deform a real closed film, then recover surface derivatives
            // so reflected light follows the moving contour at macro scale.
            TArray<float,TInlineAllocator<104>> Flutes;
            for(int32 I=0;I<Sides;++I)Flutes.Add(Edge(Tau*I/Sides));
            for(int32 J=1;J<Rows;++J)
            {
                const float Z=FMath::Sin((float(J)/Rows-.5f)*Tau*.5f);
                const float EdgeLight=Ease(FMath::Abs(Z),.68f,1.f);
                for(int32 I=0;I<Sides;++I)
                {
                    const int32 AtVertex=Start+J*(Sides+1)+I;
                    FVector& P=Glass.Points[AtVertex];
                    const float Wave=Flutes[I]*(1.f-Z*Z);
                    const FVector D=P-Centre;
                    P+=D*Wave-Axes.Z*((D|Axes.Z)*Wave);
                    Glass.Colours[AtVertex].A*=1.f-Water*.43f*EdgeLight;
                    Glass.Tissue[AtVertex].Y=FMath::Clamp(.54f-2.3f*Wave+.42f*(1.f-EdgeLight),.14f,1.f);
                    if (I==0)
                    {
                        Glass.Points[AtVertex+Sides]=P;
                        Glass.Tissue[AtVertex+Sides]=Glass.Tissue[AtVertex];
                        Glass.Colours[AtVertex+Sides]=Glass.Colours[AtVertex];
                    }
                }
            }
            for(int32 J=1;J<Rows;++J)
                for(int32 I=0;I<=Sides;++I)
                {
                    const int32 Row=Start+J*(Sides+1), K=Row+I;
                    const FVector Across=(Glass.Points[Row+(I+1)%Sides]-Glass.Points[Row+(I+Sides-1)%Sides]).GetSafeNormal();
                    const FVector Along=Glass.Points[K+Sides+1]-Glass.Points[K-Sides-1];
                    Glass.Normals[K]=FVector::CrossProduct(Across,Along).GetSafeNormal();
                    Glass.Tangents[K]=FProcMeshTangent(Across,false);
                }

            Action.Illuminate(Glass,Start,Sides,Rows);
            MantleMarks(Glass,Start,Sides,Rows);

            // The nucleus is nested inside moving, differently coloured
            // membranes. Its warm centre expands while outer tissues flex.
            Oval(Glow,Core,Axes,FVector(1.14,1.,1.08)*(R*Heart),
                 Dye(Tissue,.51f,.36f*GlowScale),Dye(Frost,.77f,(.47f+.46f*Charge)*GlowScale),
                 Detail==2?36:9,Detail==2?20:5);
            if(Detail)
            {
                Oval(Glass,Core,Axes,FVector(1.19,1.,1.12)*(R*(.259f+.044f*Pump)),
                    Dye(Tissue,.61f,.31f*Water),Dye(Frost,.63f,.42f*Water),Sides/2,Rows/2);
                Pearl(Core+Axes.Dir(.03f,.023f,Heart)*R,.058f+.04f*Flash,Dye(Sun,.98f,GlowScale*.84f));
            }
            const int32 Count=Detail==2?96:(Detail?36:18);
            FJoint Rim[97];
            for(int32 I=0;I<=Count;++I)
            {
                const float A=Tau*I/Count;
                const float Wave=.5f+.5f*FMath::Sin(A*Lobes+Beat*1.42f);
                const float Z=.09f*FMath::Sin(Lobes*A-Beat*.37f);
                const float Pulse=Surge(.93f);
                Rim[I]={Surface(A,Z,.992f),R*(.008f+.007f*Wave+.01f*Pulse+(Detail?0.f:.018f)),
                    Dye(Tint(Tissue,Frost,.15f+.51f*Wave+.3f*Pulse),.92f,GlowScale*(.32f+.39f*Wave+.29f*Pulse))};
                // The ciliary fringe moves in a travelling wave. Each tuft
                // sweeps backward with the actual turn command.
                if(Detail==2 && I<Count)
                {
                    const float Reach=.043f+.061f*Wave+.031f*Body.Traits[1];
                    const float Drift=.013f+.038f*Wave+.034f*Turn;
                    const FVector End=Surface(A+Drift,Z+.032f+.12f*Wave,1.f+Reach);
                    const FJoint Fringe[]={
                        {Rim[I].P,.0067f*R,Dye(Frost,.83f,.51f*GlowScale)},
                        {Surface(A+.27f*Drift,Z+.027f,1.f+.61f*Reach),.0049f*R,Dye(Tint(Tissue,Frost,.53f),.89f,.49f*GlowScale)},
                        {End,.0034f*R,Dye(Frost,.86f,.32f*GlowScale)}};
                    Tendril(Glow,Fringe,3,3);
                }
            }
            Tendril(Glow,Rim,Count+1,Detail==2?5:3);
            if(Detail)
            {
                const int32 Steps=Detail==2?16:8;
                for(int32 K=0;K<Lobes*2;++K)
                {
                    const float RootAngle=K*.5f*Tau/Lobes+Clock/Lobes;
                    const float Fold=.47f*Body.Memory[K%10];
                    FJoint Vessel[17];
                    for(int32 J=0;J<=Steps;++J)
                    {
                        const float T=float(J)/Steps;
                        const float A=RootAngle+(1.f-T)*(.84f+.34f*FMath::Sin(T*5.41f-Phase+K)+Fold);
                        const float Z=.16f+.37f*FMath::Sin(.5f*Tau*T)+.094f*FMath::Sin(T*6.7f+K+.54f*Phase);
                        const float Pulse=Surge(T);
                        const float Flick=.5f+.5f*FMath::Sin(9.1f*T-Beat+K);
                        const FVector P=Surface(A,Z,.201f+.77f*T);
                        Vessel[J]={P,R*(.012f-.007f*T+.009f*Pulse),
                            Dye(Tint(Tissue,Frost,.34f+Flick*.44f+Pulse*.22f),.88f,
                                GlowScale*(.23f+.21f*Flick+.46f*Pulse))};
                        if(Detail==2 && (J+K)%4==0)
                        {
                            const float Cross=A+.135f*FMath::Cos(K*2.f);
                            const FJoint Branch[]={
                                {P,.0056f*R,Dye(Frost,.72f,.29f*GlowScale)},
                                {Surface(Cross,Z+.044f,.236f+.77f*T),.0039f*R,Dye(Frost,.79f,.26f*GlowScale)},
                                {Surface(Cross+.084f,Z+.16f,.29f+.68f*T),.0018f*R,Dye(Tissue,.71f,.035f*GlowScale)}};
                            Tendril(Glow,Branch,3,3);
                            Pearl(P,.008f+.011f*Flick,Dye(Frost,.83f,(.17f+.33f*Pulse)*GlowScale));
                        }
                    }
                    Tendril(Glow,Vessel,Steps+1,Detail==2?4:3);
                    const float Orb=.069f+.031f*FMath::Sin(.74f*Phase+K*1.77f);
                    const FVector Pocket=Surface(RootAngle+.19f*FMath::Sin(Phase*.34f+K),
                        .14f+.49f*FMath::Cos(1.52f*K+.41f*Phase),.47f+.145f*FMath::Sin(2.37f*K));
                    Oval(Glass,Pocket,Axes,FVector(1.18,1.,.88)*(Orb*R),
                        Dye(Tissue,.64f,.53f*Water),Dye(Frost,.81f,.62f*Water),
                        Detail==2?12:7,Detail==2?7:4);
                    Pearl(Pocket+Axes.Dir(.17f,.24f,.67f)*(Orb*R),.35f*Orb,
                        Dye(K%3?Frost:Sun,.94f,GlowScale*(.46f+.48f*Surge(.55f))));
                }
            }

            // At 8 Hz the solver logs the real path, including sudden turns.
            // Fractional delay keeps these flexible ribbons continuous while
            // the camera is tracking between samples.
            const float Now=Frame.Time*8.f;
            const float Fraction=Now-FMath::FloorToFloat(Now);
            const float Spread=.32f+.32f*Pump+.13f*Plume-.11f*Jet;
            const float Flex=.25f+.75f*Stroke.Drive;
            const int32 Filaments=Detail==2?5:(Detail?3:2);
            for(int32 K=0;K<Filaments;++K)
            {
                const float Slot=2.f*K/(Filaments-1)-1.f;
                const float Reach=(1.62f+.95f*Body.Traits[0]+.75f*Jet-.53f*FMath::Abs(Slot))*(.13f+.87f*Unfold);
                const int32 Steps=Detail==2?24:(Detail?13:6);
                FJoint Veil[25],Spark[25];
                for(int32 J=0;J<=Steps;++J)
                {
                    const float U=float(J)/Steps;
                    const float Delay=9.6f*U-Fraction;
                    const int32 Index=FMath::FloorToInt(Delay);
                    FVector History=FVector::ZeroVector;
                    if(Index>=0 && Index+1<Body.TrailCount)
                    {
                        const FVector2D& Old=Body.Trail[Index];
                        const FVector2D& Older=Body.Trail[Index+1];
                        const float Sub=Delay-Index;
                        const FVector Delta(Old.X+(Older.X-Old.X)*Sub-Body.Position.X,
                                            Old.Y+(Older.Y-Old.Y)*Sub-Body.Position.Y,0.);
                        History=(Delta+Forward*(Swum*U)).GetClampedToMaxSize(1.25*R);
                    }
                    const float Swing=FMath::Sin(8.61f*U-Beat*1.23f+2.14f*Slot);
                    const float Swirl=FMath::Cos(5.31f*U-Beat*.89f+2.64f*Slot);
                    const FVector P=At(-.61f*Length-Reach*U,.38f*Slot+(Spread*Slot-.26f*Turn)*U*U+.186f*Swing*U*Flex,
                        -.047f+.14f*Slot+.16f*Swirl*U*Flex)+History*(.47f*U);
                    const float Pulse=Surge(.4f+.6f*U);
                    const float Sweep=.5f+.5f*FMath::Sin(14.6f*U-Beat*1.62f+K);
                    const float Width=.004f+(.069f+.041f*FMath::Abs(Slot)+.12f*Plume)*FMath::Square(1.f-U);
                    Veil[J]={P,R*Width,Dye(Tissue,.7f,(.68f-.49f*U)*Water)};
                    // A bright, narrowing core keeps the turning filament
                    // visible well beyond the end of its thicker sheath.
                    Spark[J]={P,R*((Detail?.011f:.017f)+.010f*(1.f-U)),Dye(Tint(Tissue,Frost,.23f+Sweep*.34f),.84f,
                       GlowScale*(1.f-Ease(U,.64f,1.f))*(.27f+.30f*Sweep+.34f*Pulse))};
                }
                if(Detail)Tendril(Glass,Veil,Steps+1,Detail==2?7:5);
                Tendril(Glow,Spark,Steps+1,Detail==2?5:3);
            }
        }

        // Bud the appendages from their anatomical attachment points. The
        // distal segments unfold with the rest of the chain. At full size
        // the positions agree exactly with those of the shore renderer.
        template<class FDraw>
        void Bud(const FVector& Root, float Growth, FDraw&& DrawPart) const
        {
            if(Growth<.006f)return;
            const int32 First[]={Skin.Points.Num(),Glass.Points.Num(),Glow.Points.Num(),Eye.Points.Num()};
            DrawPart();
            if(Growth>=1.f)return;
            FLayer* Layers[]={&Skin,&Glass,&Glow,&Eye};
            for(int32 I=0;I<4;++I)
            {
                FLayer& Layer=*Layers[I];
                for(int32 J=First[I];J<Layer.Points.Num();++J)
                {
                    FVector& P=Layer.Points[J];
                    P=Root+(P-Root)*Growth;
                    if(I==1||I==2)Layer.Colours[J].A*=Growth;
                }
            }
        }

        void Metamorphosis(float Mature) const
        {
            Pelagic(Mature);
            const bool HasHand=Carry>0.f || ((GrowthHand.Valid || FreeTarget) && Frame.Level<256);
            if(Mature<=0.f && !HasHand && !Pose) return;
            for(int32 Half=0;Half<2;++Half)
            {
                const float Sign=Half?1.f:-1.f;
                Bud(At(.48f,Sign*.43f,.11f),Ease(Mature,.41f,.86f),[&](){Face(Sign);});
                Bud(At(-.29f,Sign*.33f,.13f),Ease(Mature,.04f,.69f),[&](){
                    for(int32 I=0; I<3; I+=Detail ? 1 : 2) Fin(I,Sign);
                });
                if(Detail)
                {
                    Bud(At(.33f,Sign*.27f,.16f),Ease(Mature,.24f,.91f),[&](){Feelers(Sign);});
                    Bud(At(0.,Sign*.34f,.035f),Ease(Mature,.19f,.91f),[&](){Organs(Sign);});
                }
                else Bud(At(.11f,Sign*.36f,.16f),Ease(Mature,.24f,.91f),[&](){
                    Pearl(At(.11f,Sign*.88f*W,.28f),.122f,Dye(Signal,.8f,Strength));
                });
                for(int32 I=0;I<Body.Pairs;++I)
                {
                    // A young carrier can already have a full-length
                    // physical grip while its decorative tissue unfolds.
                    if((HasHand && I+1==HandPair) || (Pose && Frame.Level<256)){
                        Leg(I,Half);
                        continue;
                    }
                    const float Offset=float(I)/(Body.Pairs-1);
                    Bud(At(.4f-.8f*Offset,Sign*.37f,-.09f),Ease(Mature,.48f+.13f*Offset,.935f+.057f*Offset),
                        [&](){Leg(I,Half);});
                }
            }
        }

        void Anatomy() const;
        void Emit(LumePortrait::FCacheEntry& Cached)
        {
            Pattern=Cached.Resolve(Frame,Body);
            Stroke=LumePortrait::FStroke::At(Body,Frame.Time,Side,Pattern.Phase);
            if(Detail&&Frame.Level<256)
            {
                // Occlusion from the belly is broad and soft. Draw it before
                // the membranes, and suppress it over water or a steep drop.
                // This affects diffuse fill visually, never measured shelter.
                const int32 First=Glass.Points.Num();
                const float Span=1.32f*R;
                constexpr int32 Steps=6;
                for(int32 J=0;J<=Steps;++J)
                for(int32 I=0;I<=Steps;++I){
                    const float U=I/float(Steps),V=J/float(Steps);
                    FVector P=Centre+Span*(Forward*((2.f*U-1.f)*L)+Side*((2.f*V-1.f)*W));
                    const float Bed=Frame.Bed(P.X,P.Y);
                    const float Gap=(Centre.Z-Bed)/R-H;
                    const float Occlusion=(1.f-Ease(Gap,.15f,1.35f))*Ease(Bed,.5f,7.f);
                    P.Z=Bed+1.35f;
                    Glass.Push(P,FVector::UpVector,Forward,FLinearColor(.004f,.007f,.017f,.54f*Occlusion),U,V,4.f);
                }
                Glass.Grid(First,Steps,Steps);
            }
            float Tissue=1.f;
            if(Frame.Level==256 && Frame.Time<179.f)
            {
                // All timings are derived from the world clock and inherited
                // affinity. A rewind reconstructs the whole transition.
                const float Delay=1.f-FMath::Clamp(Body.Traits[5],0.f,1.f);
                Tissue=Ease(Frame.Time,132.f+17.f*Delay,175.f+4.f*Delay);
            }
            const float Extent=FMath::Min(Tissue,Unfold);
            if(Extent<1.f)Metamorphosis(Extent);
            else Adult();
            Anatomy();
        }

        void Adult() const
        {
            const int32 Sides=Detail==2?62:(Detail?22:10), Rows=Detail==2?36:(Detail?13:6);
            const FVector Shell=FVector(L,W,H)*R;
            const float Health=Ease(Body.Energy,4.f,90.f);
            const FLinearColor ShellBase=Tint(Base,Signal,Strength*.28f);
            FLayer& Surface=Detail ? Glass : Skin;
            const int32 First=Surface.Points.Num();
            Oval(Skin,Centre,Axes,Shell*(Detail?.842f:.94f),Dye(Base,.28f),
                 Dye(Tint(ShellBase,Pale,.36f),.68f+.19f*Health),Sides,Rows,Shoulder(),Detail?.175f:.048f,1.f);
            if (Detail)
                Oval(Glass,Centre,Axes,Shell,Dye(Base,.58f,.62f-.29f*Plume),Dye(Pale,.83f,.76f-.32f*Plume),Sides,Rows,Shoulder(),0.f,3.f);
            Action.Illuminate(Surface,First,Sides,Rows);
            MantleMarks(Surface,First,Sides,Rows);
            for (int32 Half=0; Half<2; ++Half)
            {
                const float Sign=Half?1.f:-1.f;
                Face(Sign);
                for (int32 I=0; I<Body.Pairs; ++I) Leg(I,Half);
                for(int32 I=0; I<3; I+=Detail ? 1 : 2) Fin(I,Sign);
                if (Detail)
                {
                    Feelers(Sign);
                    Organs(Sign);
                }
                else
                {
                    Pearl(At(.11f,Sign*.88f*W,.28f),.122f,Dye(Signal,.8f,Strength));
                }
            }
        }
    };

#include "LumeLife.inl"
}

struct FLumeShoal::FBuffers
{
    LumeAnatomy::FLayer Skin, Glass, Glow, Eye;
    TWeakObjectPtr<UPointLightComponent> BioLight;
    TWeakObjectPtr<UMaterialInstanceDynamic> Film;
    TArray<FVector4> Pads;
    TArray<FLumeBody> LastBodies;
    TArray<FLumeFrond> LastFronds;
    TArray<LumePortrait::FCacheEntry> Portraits;
    TArray<FLumeBeat> LastEvents;
    TArray<FLumeRemains> LastRemains;
    bool bLastWild=false;
    bool bNextLiveCrowd=false;
    bool bLastLiveCrowd=false;
    FVector LastCamera=FVector::ZeroVector, LastLook=FVector::ZeroVector;
    bool bCull=!FParse::Param(FCommandLine::Get(),TEXT("LumeFullGeometry"));
    uint32 LastSeed=0;
    uint32 LastRules=0;
    int32 LastEra=0;
    int32 LastTick=INDEX_NONE,LastFocus=0,LastLevel=0,LastTier=-1;
    float LastTime=0.f,LastDay=0.f;

    // A world seed fixes its height field. The camera controls LOD and draw
    // order, and interpolation can change poses within one simulation tick.
    // Compare the saved presentation only when those cheap keys all match.
    bool AlreadyDrawn(const FLumeFrame& F,const FVector& Camera,const FVector& Look,int32 Tier)
    {
        if (Tier==LastTier&&LastTick==F.Tick && LastTime==F.Time && LastDay==F.Daylight &&
            LastSeed==F.Seed && LastRules==F.Rules && LastEra==F.Epoch && LastFocus==F.Focus && LastLevel==F.Level &&
            LastCamera==Camera && LastLook==Look && LastBodies.Num()==F.Bodies.Num() &&
            bLastWild==F.bWild && LastEvents.Num()==F.Beats.Num() && LastRemains.Num()==F.Remains.Num() &&
            LastFronds.Num()==F.Fronds.Num() &&
            (F.Fronds.IsEmpty() || FMemory::Memcmp(LastFronds.GetData(),F.Fronds.GetData(),
                                                    sizeof(FLumeFrond)*F.Fronds.Num())==0) &&
            (F.Beats.IsEmpty() || FMemory::Memcmp(LastEvents.GetData(),F.Beats.GetData(),
                                                  sizeof(FLumeBeat)*F.Beats.Num())==0) &&
            (F.Remains.IsEmpty() || FMemory::Memcmp(LastRemains.GetData(),F.Remains.GetData(),
                                                    sizeof(FLumeRemains)*F.Remains.Num())==0) &&
            (F.Bodies.IsEmpty() || FMemory::Memcmp(LastBodies.GetData(),F.Bodies.GetData(),
                                                   sizeof(FLumeBody)*F.Bodies.Num())==0))
            return true;
        LastTier=Tier;LastTick=F.Tick; LastTime=F.Time; LastDay=F.Daylight;
        LastSeed=F.Seed; LastFocus=F.Focus; LastLevel=F.Level;
        LastRules=F.Rules;
        LastEra=F.Epoch;
        Portraits.SetNum(F.Bodies.Num(),EAllowShrinking::No);
        LastFronds=F.Fronds;
        LastCamera=Camera; LastLook=Look; LastBodies=F.Bodies;
        bLastWild=F.bWild; LastEvents=F.Beats; LastRemains=F.Remains;
        return false;
    }
};

TConstArrayView<FVector4> FLumeShoal::WetPads() const
{
    if (!Buffers.IsValid()) return {};
    return Buffers->Pads;
}

void FLumeShoal::Init(AActor* Owner)
{
    if (Buffers.IsValid() || !IsValid(Owner) || !Owner->GetRootComponent()) return;
    Buffers = MakeShared<FBuffers>();
    Buffers->Skin.Init(Owner,TEXT("Skin"),0,true);
    Buffers->Glass.Init(Owner,TEXT("Glass"),2,true);
    Buffers->Film=Buffers->Glass.Mesh->CreateDynamicMaterialInstance(0);
    Buffers->Glow.Init(Owner,TEXT("Glow"),3);
    Buffers->Eye.Init(Owner,TEXT("Eye"),0);
    // Only the observed animal carries a dynamic light. All other visible
    // light comes from vertex emission in the four shared mesh batches.
    UPointLightComponent* Light=NewObject<UPointLightComponent>(Owner);
    Owner->AddInstanceComponent(Light);
    Light->SetMobility(EComponentMobility::Movable);
    Light->SetupAttachment(Owner->GetRootComponent());
    Light->SetCastShadows(false);
    Light->SetIntensityUnits(ELightUnits::Lumens);
    Light->SetIntensity(0.f);
    Light->RegisterComponent();
    Buffers->BioLight=Light;
}

void FLumeShoal::SetLiveCrowdDetail(bool Enabled)
{
    if (Buffers)
        Buffers->bNextLiveCrowd = Enabled;
}

void FLumeShoal::Draw(const FLumeFrame& Frame, const FVector& Camera, const FVector& Look,int32 Tier)
{
    if (!Buffers.IsValid()) return;
    FBuffers& B=*Buffers;
    const bool Crowd = B.bNextLiveCrowd && B.bCull && Frame.Time >= 180.f && Frame.Bodies.Num() > 20;
    B.bNextLiveCrowd = false;
    // A pause or photo can change detail without advancing the clock.
    if (B.bLastLiveCrowd != Crowd)
        B.LastTier = INDEX_NONE;
    B.bLastLiveCrowd = Crowd;
    if (B.AlreadyDrawn(Frame,Camera,Look,Tier)) return;
    if(UMaterialInstanceDynamic* Film=B.Film.Get())
    {
        static const FName TimeName(TEXT("LumeTime"));
        Film->SetScalarParameterValue(TimeName,Frame.Time);
    }
    B.Skin.Reset(); B.Glass.Reset(); B.Glow.Reset(); B.Eye.Reset(); B.Pads.Reset();
    struct FEntry
    {
        const FLumeBody* Body;
        double Distance;
        int32 Detail;
        float Recovery=0.f;
    };
    TArray<FEntry,TInlineAllocator<256>> Entries;
    for (const FLumeBody& Body : Frame.Bodies)
    {
        if (Body.Pairs<2 || Body.Pairs>4 || Body.Radius<=0.f) continue;
        const FVector Offset=Body.Position-Camera;
        const double Relative=Offset.Size()/Body.Radius;
        // Crowded coasts use a conservative ~58 degree half-angle. Keep
        // six body radii outside the cone for feelers, legs and reflections,
        // everyone close enough to shadow the subject, and the focus itself.
        // Only the reconstructed mesh is omitted. The brain keeps running.
        if(B.bCull && Frame.Time>=180.f && Frame.Bodies.Num()>20 && Body.Id!=Frame.Focus &&
            Relative>12. && FVector::DotProduct(Offset,Look)<Body.Radius*(.53*Relative-6.))continue;
        Entries.Add(FEntry{&Body,Relative,0});
    }
    // Resolve only recent releases against visible living bodies. A death
    // can place a piece too, but has no body left to animate on that tick.
    for(const auto& Reed : Frame.Fronds)
    {
        const float Flex=LumeAnatomy::ReleaseFlex(Frame,Reed);
        if(Flex<=0.f) continue;
        for(auto& Entry : Entries)
        {
            if(Entry.Body->Id!=Reed.Maker || Entry.Body->Birth>Reed.HeldSince) continue;
            Entry.Recovery=FMath::Max(Entry.Recovery,Flex);
            break;
        }
    }
    // Bound the cost of crowds. Allocate detail by angular size, draw
    // translucent fins back to front, and keep the tracked Lume sharp.
    Entries.Sort([](const FEntry& A,const FEntry& Z)
    {
        return A.Distance==Z.Distance ? A.Body->Id<Z.Body->Id : A.Distance<Z.Distance;
    });
    const FLumeBody* Focus=Frame.Get(Frame.Focus);
    // Foreground and kin take priority at every speed. Only lower the
    // angular cutoff and the number of detailed background subjects.
    const int32 NearBudget=Tier==0?2:1;
    const bool FastView = Tier == 2;
    const int32 Budget = Crowd ? 6 : Tier == 0 ? 10 : Tier == 1 ? 6 : 2;
    const int32 KinBudget = Crowd ? 7 : FastView ? 3 : 8;
    const double MaxSize = (Frame.Time < 155.f ? 55. : 44.) * (Tier == 0 ? 1. : Tier == 1 ? .82 : .5);
    const double KinRange = Crowd ? 44. : FastView ? 32. : 76.;
    int32 Close=0, Mid=0;
    // Keep the other participant detailed while the transfer is visible.
    // Spend a close slot rather than growing the geometry budget. A replay
    // in progress must never make an animal appear before its birth.
    if(Focus && Frame.bWild)
    {
        for(int32 I=Frame.Beats.Num()-1;I>=0;--I)
        {
            const FLumeBeat& Event=Frame.Beats[I];
            if(Frame.Tick-Event.Tick>22) break;
            if(Event.Tick>Frame.Tick) continue;
            const auto Kind=LumeAnatomy::EBeat(Event.Kind);
            if(!(LumeAnatomy::IsDrain(Kind) || Kind==LumeAnatomy::EBeat::Birth ||
                  Kind==LumeAnatomy::EBeat::Gift || Kind==LumeAnatomy::EBeat::Pair)) continue;
            const int32 Other=Event.A==Frame.Focus?Event.B:Event.B==Frame.Focus?Event.A:0;
            if(!Other) continue;
            FEntry* Partner=Entries.FindByPredicate([Other](const FEntry& Entry){
                return Entry.Body->Id==Other && Entry.Distance<24.;
            });
            if(Partner)
            {
                Partner->Detail=2;
                ++Close;
                break;
            }
        }
    }
    for (FEntry& Item : Entries)
    {
        if (Item.Detail==2) continue;
        // Distances are in body radii. In a crowd, spend the extra close slots
        // on a real grip or a large foreground body. The chosen subject
        // and a participant in its transfer always keep their full mesh.
        double CloseRange = Tier == 0 ? 16. : 12.;
        if (!Item.Body->Holding && (Crowd || FastView))
            CloseRange = Crowd ? 10. : 5.;
        if (Item.Body->Id == Frame.Focus)
            Item.Detail = 2;
        else if (Item.Distance < CloseRange && Close < NearBudget)
        {
            Item.Detail = 2;
            ++Close;
        }
        else if (Item.Distance < KinRange && Focus && Mid < KinBudget &&
            (Item.Body->Parent==Focus->Id || Item.Body->Id==Focus->Parent)) { Item.Detail=1; ++Mid; }
        else if (Item.Distance<MaxSize && Mid<Budget) { Item.Detail=1; ++Mid; }
    }
    Entries.Sort([](const FEntry& A,const FEntry& Z)
    {
        const double D0=A.Distance*A.Body->Radius, D1=Z.Distance*Z.Body->Radius;
        return D0==D1 ? A.Body->Id<Z.Body->Id : D0>D1;
    });
    UPointLightComponent* Light=B.BioLight.Get();
    bool bLit=false;
    LumeAnatomy::FAnchors Poses;
    LumeAnatomy::Remnants(B.Glass,B.Glow,Frame,Camera,Look);
    for (const FEntry& Item : Entries)
    {
        LumeAnatomy::FShape Shape(*Item.Body,Frame,B.Skin,B.Glass,B.Glow,B.Eye,Item.Detail,Item.Recovery);
        if (Item.Body->Id==Frame.Focus) Shape.SupportedFeet=&B.Pads;
        const int32 Slot=int32(Item.Body-Frame.Bodies.GetData());
        Shape.Emit(B.Portraits[Slot]);
        Poses.Add(LumeAnatomy::FAnchor{Item.Body->Id,Shape.Centre,Shape.At(1.06f*Shape.L,0.,-.09f),
                                         Shape.R,Item.Detail});
        if (Light && Item.Body->Id==Frame.Focus)
        {
            Light->SetWorldLocation(Shape.Centre+Shape.Axes.Z*(.35f*Shape.R));
            Light->SetLightColor(Shape.Signal,false);
            Light->SetSourceRadius(.51f*Shape.R);
            Light->SetAttenuationRadius(3.14f*Shape.R);
            const float Pulse=FMath::Max(Shape.Action.Digest,Shape.Action.Cradle);
            Light->SetIntensity(Shape.Strength*(202.f-116.f*Frame.Daylight+194.f*Pulse));
            bLit=true;
        }
    }
    LumeAnatomy::Exchanges(B.Glass,B.Glow,Frame,Poses);
    if (Light && !bLit) Light->SetIntensity(0.f);
    B.Skin.Upload(); B.Glass.Upload(); B.Glow.Upload(); B.Eye.Upload();
}
