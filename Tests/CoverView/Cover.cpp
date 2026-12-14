#include "Native.h"
#include "Projection.h"

namespace
{
using namespace LumeWeave;
constexpr int Finn=105;
constexpr int Leaf=118;
constexpr int Peer=115;

void CheckMesh(const FPass& Mesh)
{
    assert(Mesh.P.Num()==Mesh.Pigment.Num()&&Mesh.P.Num()==Mesh.N.Num());
    assert(Mesh.Tri.Num()%3==0);
    for(int Index:Mesh.Tri)assert(Mesh.P.IsValidIndex(Index));
    for(auto& P:Mesh.P)assert(std::isfinite(P.Size()));
}

// Recover the centre from the real sweep vertices, excluding the duplicate
// seam vertex. Project onto a 1920-wide, 60 degree view from 9 metres.
FVector Ring(const FPass& Mesh,int Start,int Sides)
{
    FVector Sum;
    for(int I=0;I<Sides;++I)Sum+=Mesh.P[Start+I];
    return Sum/Sides;
}

double ScreenError(FVector Point,FVector Target)
{
    double Error=0;
    for(FVector View:{FVector(0,0,-1),FVector(0,1,-.2),FVector(0,-1,-.2)}){
        View.Normalize();
        const FVector Delta=Point-Target;
        const double Depth=Delta|View;
        const double Pixels=960.*std::sqrt(3.)*(Delta-View*Depth).Size()/(900.+Depth);
        Error=std::max(Error,Pixels);
    }
    return Error;
}

void Shaft(const FReed& Reed,int Detail,FVector Target,bool Held)
{
    FPass Wood,Glass,Glow;
    Blade(Wood,Glass,Glow,Reed,Detail,false);
    CheckMesh(Wood);
    CheckMesh(Glass);
    CheckMesh(Glow);
    const int Sides=Detail==2?10:Detail==1?6:3;
    const int Cuts=Detail==2?8:Detail==1?4:2;
    // Dew beads follow the grid in the same translucent buffer.
    const int Rows=FStations(Reed,Detail).Steps+1;
    assert(Glass.P.Num()>=Rows*(Cuts+1));
    double Error=1.e6;
    double Radius=0;
    double CentreError=1.e6;
    for(int I=0;I<Rows;++I){
        const int Start=I*(Sides+1);
        const FVector Axis=Ring(Wood,Start,Sides);
        CentreError=std::min(CentreError,(Axis-Reed.Spine(.5f)).Size());
        const FVector Centre=Glass.P[I*(Cuts+1)+Cuts/2];
        assert((Axis-Centre).Size()<.01);
        const double Pixels=ScreenError(Axis,Target);
        if(Pixels<Error){
            Error=Pixels;
            Radius=(Wood.P[Start]-Axis).Size();
        }
    }
    std::printf("  #%d detail %d max projection error %.4f px radius %.2f cm\n",
        Reed.Piece.Id,Detail,Error,Radius);
    assert(Error<.85);
    assert(CentreError<.001);
    if(Held)assert(Radius>.05*Reed.Breadth);
}

void Grip(const FLumeFrame& F,int Id,int Slot,int Pair)
{
    const auto& Piece=F.Fronds[Slot-1];
    const FReed Reed(F,Piece,Slot);
    const auto* Body=F.Get(Id);
    assert(Body&&Body->Holding==Slot&&Piece.Owner==Id&&Reed.Grip>=0);
    const auto Hand=LumeReach::HandFor(*Body,&Piece,F);
    assert(Hand.Loaded&&Hand.Pair==Pair);
    FVector Anchor=Piece.Position+FVector(std::cos(Piece.Angle),std::sin(Piece.Angle))*Piece.GrabOffset;
    if(Hand.UseSample){
        Anchor.X=10.*Body->ShoreGrip.loadedX;
        Anchor.Y=10.*Body->ShoreGrip.loadedY;
    }
    Anchor.Z=F.Surface(Anchor.X,Anchor.Y)+.34f*Body->Radius;
    assert((FLumeWorks::SpinePoint(F,Piece,Reed.Grip)-Anchor).Size()<.45);
    for(int Detail=0;Detail<=2;++Detail)Shaft(Reed,Detail,Anchor,true);
    if(F.Rules==LL_RULE_WORKING_SHORE_V2){
        assert(Reed.Load>0&&Body->ShoreBody.poseValid);
        auto Invalid=F;
        ++Invalid.Fronds[Slot-1].Born;
        assert(FReed(Invalid,Invalid.Fronds[Slot-1],Slot).Grip<0);
    }else assert(Reed.Load==0);
}

void Junction(const FLumeFrame& F)
{
    const FReed A(F,F.Fronds[Peer-1],Leaf);
    const FReed B(F,F.Fronds[Leaf-1],Leaf);
    assert(LinkedPeer(F,A.Piece,Leaf)==&B.Piece&&B.Degree==1);
    const auto Pair=Contact(A,B);
    assert(std::abs(Pair.X-.875113)<.0001&&std::abs(Pair.Y-.869995)<.0001);
    const FVector P=A.Spine(float(Pair.X));
    const FVector Q=B.Spine(float(Pair.Y));
    assert((P-Q).SizeSquared2D()<.001);
    for(int Detail=0;Detail<=2;++Detail){
        Shaft(A,Detail,P,false);
        Shaft(B,Detail,Q,false);
        FPass Wood,Glow;
        Knot(Wood,Glow,A,B,Detail);
        CheckMesh(Wood);
        const int Sides=Detail==2?6:Detail==1?4:3;
        const int Steps=Detail==2?21:Detail==1?10:1;
        assert(ScreenError(Ring(Wood,0,Sides),P)<.01);
        assert(ScreenError(Ring(Wood,Steps*(Sides+1),Sides),Q)<.01);
    }
    auto Broken=F;
    for(auto& Id:Broken.Fronds[Peer-1].Links)if(Id==Leaf)Id=0;
    assert(!LinkedPeer(Broken,Broken.Fronds[Leaf-1],Peer));
    assert(!FReed(Broken,Broken.Fronds[Leaf-1],Leaf).Degree);
}

void Assembly()
{
    FSea Sea(71003,LL_RULE_WILD);
    assert(Sea.At(4057).Fronds.IsEmpty());
    Grip(Sea.At(4967),49,27,1);
    const auto Released=Sea.At(4968);
    assert(Released.Get(49)&&!Released.Get(49)->Holding);
    assert(FReed(Released,Released.Fronds[26],27).Degree==3);
    const auto Before=Sea.At(12584);
    assert(Sea.World==3372576946u&&Sea.Tide==3923410349u);
    Grip(Before,Finn,Leaf,1);
    const auto& Held=Before.Fronds[Leaf-1];
    assert(Held.GrabOffset==Held.Half&&!LinkedPeer(Before,Held,Peer));
    const auto Joined=Sea.At(12585);
    assert(Sea.World==884318756u&&Sea.Tide==1857522478u);
    const auto& Placed=Joined.Fronds[Leaf-1];
    assert(!Joined.Get(Finn)&&!Placed.Owner&&Placed.Maker==Finn);
    assert(Placed.Born==4058&&Placed.Revision==2&&Placed.Placed==Joined.Tick);
    assert((Held.Position-Placed.Position).Size()==0&&Held.Angle==Placed.Angle);
    const FReed Carry(Before,Held,Leaf);
    const FReed Arch(Joined,Placed,Leaf);
    assert(Arch.Grip<0&&Arch.Settle==0&&Carry.Fork==Arch.Fork);
    assert((Carry.Spine(.5f)-Arch.Spine(.5f)).Size()<.001);
    const auto Support=[](const FLumeFrame& F){
        return FLumeWorks::SpinePoint(F,F.Fronds[Peer-1],.5f);
    };
    assert((Support(Joined)-Support(Before)).Size()<2.);
    Junction(Joined);
    const auto Later=Sea.At(12589);
    const FReed Settled(Later,Later.Fronds[Leaf-1],Leaf);
    assert(Settled.Settle==1&&Settled.Spine(.5f).Z>Arch.Spine(.5f).Z+50);
    assert((Settled.Spine(.5f)-Arch.Spine(.5f)).SizeSquared2D()==0);
    assert(Support(Later).Z>Support(Joined).Z+50.);
    std::puts("PASS sparse water, ordinary release, death, reciprocal tie and fixed centre");
    Visitor(Sea.At(12916),0,false);
    Visitor(Sea.At(13855),148,false);
    Visitor(Sea.At(13881),148,true);
    const auto Visit=Sea.At(13887);
    assert(Sea.World==1710992687u&&Sea.Tide==241831406u);
    Canopy(Visit);
    Silhouette(Visit);
    Visitor(Visit,148,true);
    const auto Qualified=Sea.At(13894);
    assert(Qualified.Fronds[Leaf-1].User==148);
    Visitor(Qualified,148,true);
    Visitor(Sea.At(13925),148,false);
    Visitor(Sea.At(15481),178,true);
    Visitor(Sea.At(15609),178,true);
    Rehandling(Sea,Visit);
}

void Body()
{
    FSea Sea(709,LL_RULE_WORKING_SHORE_V2);
    const auto Free=Sea.At(3987);
    assert(!Free.Get(52)->Holding&&FReed(Free,Free.Fronds[103],104).Grip<0);
    Grip(Sea.At(3992),52,104,1);
    const auto Dropped=Sea.At(3997);
    assert(!Dropped.Get(52)->Holding&&!Dropped.Fronds[103].Owner);
    Grip(Sea.At(4116),51,18,2);
    assert(!Sea.At(4154).Fronds[17].Owner);
    std::puts("PASS measured front and middle grips, empty hand and stale birth rejection");
}

void GrowingHand()
{
    FSea Sea(71038,LL_RULE_BLUEPRINT);
    const auto Free=Sea.At(3856);
    const auto* Body=Free.Get(47);
    assert(Body&&!Body->Holding);
    assert(FReed(Free,Free.Fronds[156],157).Grip<0);
    const auto Held=Sea.At(3857);
    Grip(Held,47,157,1);
    auto Miss=Held;
    for(auto& Actor:Miss.Bodies)if(Actor.Id==47)Actor.Holding=0;
    assert(FReed(Miss,Miss.Fronds[156],157).Grip<0);
    std::puts("PASS growing hand before and after pickup, missing reciprocal hold");
}

void Miss()
{
    constexpr int Fenn=56;
    constexpr int Slot=55;
    FSea Sea(71038,LL_RULE_WORKING_SHORE_V1);
    Sea.At(5503);
    const auto Short=Sea.Attempt(Fenn,Slot);
    assert(Short.grip>.15f&&Short.actual.gap>.0025f&&Short.actual.gap<.0027f&&!Short.picked);
    const auto Free=Sea.At(5504);
    assert(!Free.Get(Fenn)->Holding&&FReed(Free,Free.Fronds[Slot-1],Slot).Grip<0);
    assert(Sea.Attempt(Fenn,Slot).picked==Slot);
    Grip(Sea.At(5505),Fenn,Slot,1);
    assert(!Sea.At(5507).Fronds[Slot-1].Owner);
    std::puts("PASS Fenn missed at 5504, caught at 5505, released at 5507");
}
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Body();
    GrowingHand();
    Miss();
    Assembly();
}
