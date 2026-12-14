#pragma once
#include "Native.h"

constexpr int ObservedSlot=118;
constexpr int BranchSlot=115;

// Orthographic rays on a fixed 9.6 m square, two centimetres per pixel.
// This tests actual geometric coverage and apertures before lighting. It
// neither estimates the native shade discount nor renders Unreal materials.
struct FProjection
{
    static constexpr int Size=480;
    static constexpr double Scale=.5;
    FVector Origin,Across,Up;
    explicit FProjection(FVector Centre):Origin(Centre),Across(1,0,0),Up(0,1,0){}
    void Look(float Yaw,float Elevation)
    {
        Across={-std::sin(Yaw),std::cos(Yaw),0};
        Up={std::cos(Yaw)*std::sin(Elevation),std::sin(Yaw)*std::sin(Elevation),std::cos(Elevation)};
    }
    FVector Pixel(FVector Point) const
    {
        const auto D=(Point-Origin)*Scale;
        return {Size*.5+(D|Across),Size*.5-(D|Up),0};
    }
};

struct FMask
{
    std::vector<uint8> Pixels=std::vector<uint8>(FProjection::Size*FProjection::Size);

    static double Cross(FVector A,FVector B){return A.X*B.Y-A.Y*B.X;}
    void Project(const LumeWeave::FPass& Mesh,const FProjection& Lens,uint8 Bit)
    {
        constexpr int Size=FProjection::Size;
        for(int I=0;I<Mesh.Tri.Num();I+=3){
            const FVector A=Lens.Pixel(Mesh.P[Mesh.Tri[I]]);
            const FVector B=Lens.Pixel(Mesh.P[Mesh.Tri[I+1]]);
            const FVector C=Lens.Pixel(Mesh.P[Mesh.Tri[I+2]]);
            const double Area=Cross(B-A,C-A);
            if(std::abs(Area)<1.e-9)continue;
            const int Left=std::max(0,int(std::min({A.X,B.X,C.X})));
            const int Right=std::min(Size-1,int(std::max({A.X,B.X,C.X})));
            const int Top=std::max(0,int(std::min({A.Y,B.Y,C.Y})));
            const int Bottom=std::min(Size-1,int(std::max({A.Y,B.Y,C.Y})));
            for(int Y=Top;Y<=Bottom;++Y){
                for(int X=Left;X<=Right;++X){
                    const FVector D=FVector(X+.5,Y+.5,0)-A;
                    const double U=Cross(D,C-A)/Area;
                    const double V=Cross(B-A,D)/Area;
                    if(U>=0&&V>=0&&U+V<=1)Pixels[Y*Size+X]|=Bit;
                }
            }
        }
    }
};

static void Coverage(const FLumeFrame& F,int Detail,const FProjection& Lens,const char* Label)
{
    using namespace LumeWeave;
    constexpr uint8 FilmA=1,FilmB=2,SolidA=4,SolidB=8,Fold=16;
    FMask Mask;
    for(int Slot:{ObservedSlot,BranchSlot}){
        const FReed Reed(F,F.Fronds[Slot-1],ObservedSlot);
        FPass Wood,Glass,Glow,Fans;
        Blade(Wood,Glass,Glow,Reed,Detail,false);
        LeafFans(Fans,Reed,Detail);
        Mask.Project(Glass,Lens,Slot==ObservedSlot?FilmA:FilmB);
        Mask.Project(Wood,Lens,Slot==ObservedSlot?SolidA:SolidB);
        Mask.Project(Fans,Lens,Fold);
        for(const auto& Dye:Glass.Pigment)assert(Dye.A>0&&Dye.A<=1);
        if(Detail){
            const int Cuts=Detail==2?8:4;
            const auto& Colour=Glass.Pigment;
            assert(Colour[Cuts/4].A<Colour[0].A*.65f);
            assert(Colour[Cuts/4].A<Colour[Cuts/2].A*.65f);
        }
    }
    int Film=0,Open=0,Layers=0,ThroughBoth=0,Thick=0;
    for(uint8 Sample:Mask.Pixels){
        const bool Clear=(Sample&(SolidA|SolidB))==0;
        if(Sample&Fold){
            assert(!Clear);
            ++Thick;
        }
        if(!(Sample&(FilmA|FilmB)))continue;
        ++Film;
        if(Clear)++Open;
        if((Sample&(FilmA|FilmB))==(FilmA|FilmB)){
            ++Layers;
            if(Clear)++ThroughBoth;
        }
    }
    std::printf("  %s detail %d film %d open %d folds %d overlap %d open through both %d\n",
        Label,Detail,Film,Open,Thick,Layers,ThroughBoth);
    assert(Film>500&&Thick>100&&Open>Film/4&&Open<Film*9/10);
    assert(Layers>0&&ThroughBoth>0&&ThroughBoth<Layers);
}

static void Canopy(const FLumeFrame& F)
{
    const auto& Piece=F.Fronds[ObservedSlot-1];
    FProjection Overhead(Piece.Position);
    FProjection Sun(Piece.Position);
    // Existing daylight key after the first landing has fully risen.
    assert(F.Time-F.FirstLanding/16.f>64.f);
    const float Light=FMath::Clamp((F.Daylight-.115f)/.885f,0.f,1.f);
    assert(Light*45.f>6.f);
    Sun.Look(-163.f*Tau/360.f,(Light*45.f-6.f)*Tau/360.f);
    for(int Detail=0;Detail<=2;++Detail){
        Coverage(F,Detail,Overhead,"overhead");
        Coverage(F,Detail,Sun,"daylight");
    }

    // A veiled replay must not acquire a solid occluder.
    LumeWeave::FPass Wood,Glass,Glow;
    const LumeWeave::FReed Reed(F,Piece,ObservedSlot);
    LumeWeave::Blade(Wood,Glass,Glow,Reed,2,true);
    assert(Wood.P.IsEmpty()&&!Glass.P.IsEmpty());
    // The same rig under a changed daylight value alters film colour only.
    auto Dusk=F;
    Dusk.Daylight=0;
    LumeWeave::FPass Dim;
    LumeWeave::Blade(Wood,Dim,Glow,LumeWeave::FReed(Dusk,Dusk.Fronds[ObservedSlot-1],ObservedSlot),2,true);
    assert(Dim.Tri==Glass.Tri);
    constexpr int WindowVertex=2;
    assert((Glass.P[WindowVertex]-Dim.P[WindowVertex]).Size()==0);
    assert(Glass.Pigment[WindowVertex].G>Dim.Pigment[WindowVertex].G&&Glass.Pigment[WindowVertex].A==Dim.Pigment[WindowVertex].A);
    std::puts("PASS real overlap, clear apertures, solid folds, replay veil");
}

// Compare the same projected leaf with and without the current bodies.
// A stale last user cannot keep the live film clear. The comparison is
// purely visual and excludes the simulation's wider thermal neighbourhood.
static void Visitor(const FLumeFrame& F,int VisitorId,bool Overlap)
{
    using namespace LumeWeave;
    const auto& Leaf=F.Fronds[ObservedSlot-1];
    assert(Leaf.Born==4058&&!Leaf.Owner);
    auto Empty=F;
    Empty.Bodies.clear();
    const FReed Occupied(F,Leaf,ObservedSlot);
    const FReed Control(Empty,Empty.Fronds[ObservedSlot-1],ObservedSlot);
    const auto* Body=F.Get(VisitorId);
    if(VisitorId)assert(Body);
    int Changed=0;
    for(int Detail=0;Detail<=2;++Detail){
        FPass Wood,Film,Glow,Bare;
        Blade(Wood,Film,Glow,Occupied,Detail,false);
        Blade(Wood,Bare,Glow,Control,Detail,false);
        assert(Film.Tri==Bare.Tri);
        int Affected=0;
        for(int I=0;I<Film.P.Num();++I){
            assert((Film.P[I]-Bare.P[I]).Size()==0);
            const auto& Colour=Film.Pigment[I];
            const float Alpha=Bare.Pigment[I].A;
            if(Colour.A==Alpha)continue;
            assert(Body&&Colour.A>0&&Colour.A<Alpha);
            assert((Film.P[I]-Body->Position).SizeSquared2D()<Body->Radius*Body->Radius);
            ++Affected;
        }
        assert((Affected>0)==Overlap);
        Changed+=Affected;
    }
    std::printf("  visitor %d last user %d uses %d changed film vertices across tiers %d\n",
        VisitorId,Leaf.User,Leaf.Uses,Changed);
}

static void Silhouette(const FLumeFrame& F)
{
    using namespace LumeWeave;
    const auto& Leaf=F.Fronds[ObservedSlot-1];
    assert(F.Get(148));
    const auto& Ivy=*F.Get(148);
    FPass Wood,Glass,Glow;
    Blade(Wood,Glass,Glow,FReed(F,Leaf,ObservedSlot),2,false);
    // A radius disc is a bound for projected overlap, not the animal mesh.
    // Keep the lens centred on the placement from the same two banks.
    for(int Side:{0,-1,1}){
        FProjection Lens(Leaf.Position);
        if(Side)Lens.Look(Side>0?0.f:LumeRings::Tau*.5f,.16f);
        FMask Mask;
        Mask.Project(Wood,Lens,1);
        Mask.Project(Glass,Lens,2);
        const FVector Centre=Lens.Pixel(Ivy.Position+FVector::UpVector*(Ivy.Radius*.8f));
        const double Radius=Ivy.Radius*FProjection::Scale;
        int Covered=0,Clear=0;
        for(int Y=0;Y<Lens.Size;++Y){
            for(int X=0;X<Lens.Size;++X){
                if((Centre-FVector(X+.5,Y+.5,0)).SizeSquared2D()>Radius*Radius)continue;
                if(Mask.Pixels[Y*Lens.Size+X])++Covered;
                else ++Clear;
            }
        }
        std::printf("  Ivy projection %d covered %d clear %d\n",Side,Covered,Clear);
        assert(Covered>0&&Clear>Covered);
    }
}

static void Rehandling(FSea& Sea,const FLumeFrame& Visit)
{
    using namespace LumeWeave;
    const auto& Leaf=Visit.Fronds[ObservedSlot-1];
    const FReed First(Visit,Leaf,ObservedSlot);
    assert(First.Crease==1.f&&First.Grip<0);
    const auto Before=Sea.At(15918);
    const auto Pickup=Sea.At(15919);
    const auto Held=Sea.At(16044);
    const auto Moved=Sea.At(16045);
    assert(Sea.World==1201799081u&&Sea.Tide==2714091386u);
    const FReed Carry(Held,Held.Fronds[ObservedSlot-1],ObservedSlot);
    const FReed New(Moved,Moved.Fronds[ObservedSlot-1],ObservedSlot);
    assert(!Before.Fronds[ObservedSlot-1].Owner&&Pickup.Fronds[ObservedSlot-1].Owner==184);
    assert(Carry.Piece.Owner==184&&Carry.Grip>=0&&Carry.Crease<0);
    assert(FVisitors(Carry).Nearby.IsEmpty());
    assert(!New.Piece.Owner&&New.Piece.Maker==184&&New.Piece.Revision==3);
    assert(New.Grip<0&&New.Crease==Carry.Grip&&New.Crease!=First.Crease);
    assert(First.Fork==New.Fork&&First.ForkSide==New.ForkSide&&First.ColourKey==New.ColourKey);
    assert((Leaf.Position-New.Piece.Position).SizeSquared2D()>100.*100.);
    assert((New.Piece.Position-Carry.Piece.Position).Size()==0);
    assert(!LinkedPeer(Held,Carry.Piece,BranchSlot)&&LinkedPeer(Moved,New.Piece,BranchSlot));
    assert(Carry.Fray>New.Fray&&Carry.Piece.Wear>New.Piece.Wear);
    // Compare wear alone at the same lens, elevation and placement.
    auto Worn=Moved;
    Worn.Fronds[ObservedSlot-1].Wear=Carry.Piece.Wear;
    const FReed OldEdge(Worn,Worn.Fronds[ObservedSlot-1],ObservedSlot);
    const auto Width=[](const FReed& R){
        return std::abs((R.Edge(R.Fork,-R.ForkSide)-R.Spine(R.Fork))|R.Side);
    };
    assert(Width(OldEdge)+2.<Width(New));
    std::printf("  wear %.4f to %.4f, same-pose edge %.2f to %.2f cm\n",
        Carry.Piece.Wear,New.Piece.Wear,Width(OldEdge),Width(New));

    auto Reused=Moved;
    ++Reused.Fronds[ObservedSlot-1].Born;
    const FReed Replacement(Reused,Reused.Fronds[ObservedSlot-1],ObservedSlot);
    assert(Replacement.Fork!=New.Fork||Replacement.ForkSide!=New.ForkSide);
    const auto Next=Sea.At(16711);
    assert(Next.Fronds[ObservedSlot-1].User==193&&!LinkedPeer(Next,Next.Fronds[ObservedSlot-1],BranchSlot));
    Visitor(Next,193,false);
    const auto Late=Sea.At(28570);
    assert(Sea.World==644346402u&&Sea.Tide==266338379u);
    const auto& Last=Late.Fronds[ObservedSlot-1];
    assert(Last.Maker==253&&Last.Revision==6&&Last.Placed==23284&&Last.User==328);
    assert(FReed(Late,Last,ObservedSlot).Fork==First.Fork);
    Visitor(Late,328,false);
    std::puts("PASS live overlap, empty intervals, later placements, wear and shade without overlap");
}
