#pragma once
#include "Native.h"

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
    for(int Slot:{118,115}){
        const FReed Reed(F,F.Fronds[Slot-1],118);
        FPass Wood,Glass,Glow,Fans;
        Blade(Wood,Glass,Glow,Reed,Detail,false);
        LeafFans(Fans,Reed,Detail);
        Mask.Project(Glass,Lens,Slot==118?FilmA:FilmB);
        Mask.Project(Wood,Lens,Slot==118?SolidA:SolidB);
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
    const auto& Piece=F.Fronds[117];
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
    const LumeWeave::FReed Reed(F,Piece,118);
    LumeWeave::Blade(Wood,Glass,Glow,Reed,2,true);
    assert(Wood.P.IsEmpty()&&!Glass.P.IsEmpty());
    // The same rig under a changed daylight value alters film colour only.
    auto Dusk=F;
    Dusk.Daylight=0;
    LumeWeave::FPass Dim;
    LumeWeave::Blade(Wood,Dim,Glow,LumeWeave::FReed(Dusk,Dusk.Fronds[117],118),2,true);
    assert(Dim.Tri==Glass.Tri);
    assert((Glass.P[2]-Dim.P[2]).Size()==0);
    assert(Glass.Pigment[2].G>Dim.Pigment[2].G&&Glass.Pigment[2].A==Dim.Pigment[2].A);
    std::puts("PASS real overlap, clear apertures, solid folds, replay veil");
}
