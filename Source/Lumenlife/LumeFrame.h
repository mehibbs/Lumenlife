#pragma once
#include "CoreMinimal.h"
#include "LumeShore.h"

// Snapshots are read-only presentations of the live 16Hz C simulation.
// Coordinates are centimetres in Unreal's X,Y plane. Water datum is Z=0.
// Ground points and body centres share the exact same height function.
struct FLumeBody
{
    int32 Id=0, Parent=0, Family=0, Generation=0, Pairs=2, Decisions=0;
    int32 Birth=0,Children=0,Meals=0,Gifts=0,Lessons=0;
    float Fang=0,Plate=0,Veil=0,Burst=0,Rot=0,Juvenile=0;
    int32 Raids=0,Pursuits=0,Scavenges=0;
    float Gathered=0,Stolen=0,Recycled=0;
    FVector Position=FVector::ZeroVector; // foot anchor at surface height, excludes body lift
    FVector Velocity=FVector::ZeroVector;
    FLinearColor Colour=FLinearColor::White;
    float Angle=0, Radius=1, Energy=0, Signal=0, Ground=0, Stride=0, Flash=0;
    float Traits[6]={}; // speed, senses, size, learning, imitation, land affinity
    float Motor[4]={}, Memory[10]={}, Preference[4]={}, Inherited[4]={};
    int32 Holding=0;
    float Reach=0,Power=0,Grip=0;
    int32 TrailCount=0;
    FVector2D Trail[12]{};
    // Completed tick in native XY, ten centimetres per unit. A free hand
    // can lack a binding. Only an active pair has a loaded point.
    LLShoreGrip ShoreGrip{};
    // Mechanics and contact endpoints require ShoreBody.poseValid. No
    // temporary pose is stored in a family row or a rewind checkpoint.
    LLShoreBody ShoreBody{};
    bool bOnLand=false,bHasShoreGrip=false,bHasShoreBody=false;
    // Taste at this completed tick. Allocations are signed eighths. A
    // contact can remove a light even when the energy store is full.
    int32 DietUnits=0,ParentDietUnits=0,Flecks=0,Grains=0;
    float FleckEnergy=0,GrainEnergy=0;
};
struct FLumeFrond
{
    int32 Id=0,Owner=0,Maker=0,Generation=0,Builder=0,User=0,Uses=0,Shared=0,Returns=0,HeldSince=0;
    int32 Born=0,Revision=0,Placed=0;
    int32 Links[3]{};
    FVector Position=FVector::ZeroVector;
    float Angle=0,Half=0,Width=0,Wet=0,Wear=0,GrabOffset=0,Age=0;
    bool bSite=false;
};
struct FLumeFood
{
    FVector Position=FVector::ZeroVector;
    int32 Type=1;
    // Solitary Taste lights only. Component A is in thousandths.
    int32 Profile=0,SourceId=0,PartA=0;
};
struct FLumeBeat
{
    int32 Tick=0,Kind=0,A=0,B=0;
    FVector Position=FVector::ZeroVector;
    float Value=0;
};
struct FLumeRemains
{
    int32 Id=0;
    FVector Position=FVector::ZeroVector;
    float Radius=0,Fresh=0;
    FLinearColor Colour=FLinearColor::White;
};
struct FLumeFrame
{
    uint32 Rules=LL_RULE_UNKNOWN;
    bool bWild=false;
    TArray<FLumeBeat> Beats;
    TArray<FLumeRemains> Remains;
    int32 Tick=0, Epoch=0, FirstLanding=0, Pioneer=0, Focus=0, Level=256;
    uint32 Seed=306;
    float Time=0, Daylight=1; // simulation seconds, 0 to 1 sunlight
    TArray<FLumeBody> Bodies;
    TArray<FLumeFood> Food;
    TArray<FLumeFrond> Fronds;
    TArray<uint8> Height; // 181 x 118, 100 cm spacing along X, Y
    static constexpr float Width=18000.f, Depth=11700.f;
    float Elevation(double X,double Y) const
    {
        if(Height.Num()!=181*118) return 0.f;
        const float U=FMath::Clamp(static_cast<float>(X*.01),0.f,180.f);
        const float V=FMath::Clamp(static_cast<float>(Y*.01),0.f,117.f);
        const int32 Col=FMath::Min(179,FMath::FloorToInt(U)), Row=FMath::Min(116,FMath::FloorToInt(V));
        const int32 I=Col+Row*181;
        return FMath::Lerp(FMath::Lerp(float(Height[I]),float(Height[I+1]),U-Col),
                           FMath::Lerp(float(Height[I+181]),float(Height[I+182]),U-Col),V-Row);
    }
    // Shared by the visible squall and the rain bed before the film.
    float ApproachingRain() const
    {
        return FirstLanding ? 0.f : .79f*FMath::SmoothStep(182.f,209.f,Time)*(1.f-FMath::SmoothStep(244.f,270.f,Time));
    }
    float Bed(double X,double Y) const{return 8.7f*(Elevation(X,Y)-Level);}
    const TCHAR* HabitatAt(const FVector& P) const
    {
        const float Z=Elevation(P.X,P.Y)-Level;
        return Z< -24.f?TEXT("Deep water"):Z<=8.f?TEXT("Shallows"):Z<=32.f?TEXT("Green coast"):TEXT("Dry uplands");
    }
    float Surface(double X,double Y) const{return FMath::Max(0.f,Bed(X,Y));}
    const FLumeBody* Get(int32 Id) const
    {
        return Bodies.FindByPredicate([Id](const FLumeBody& B){return B.Id==Id;});
    }
};
