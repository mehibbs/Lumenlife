#pragma once
// Standalone vector arithmetic and collection of primitive centres.
// No rasterisation, materials, upload, or engine world.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>
#ifdef NDEBUG
#error Assertions required
#endif
#define TEXT(X) X
#define UE_ARRAY_COUNT(X) std::size(X)
using TCHAR=char;
using uint8=uint8_t;
using int32=int32_t;
using uint32=uint32_t;
constexpr float Tau=6.28318531f;
template<class T> struct TArray:std::vector<T>{
    int Num() const{return int(this->size());}
    bool IsEmpty() const{return this->empty();}
    bool IsValidIndex(int I) const{return I>=0&&I<Num();}
    template<class P> const T* FindByPredicate(P Accept) const{
        for(const auto& Item:*this)if(Accept(Item))return &Item;
        return nullptr;
    }
    template<class... A> void Emplace(A... Args){this->emplace_back(Args...);}
};
struct FMath{
    template<class T> static T Min(T A,T B){return std::min(A,B);}
    template<class T> static T Max(T A,T B){return std::max(A,B);}
    template<class T> static T Square(T X){return X*X;}
    template<class T> static T Abs(T X){return std::abs(X);}
    template<class T> static T Sqrt(T X){return std::sqrt(X);}
    template<class T> static T Clamp(T X,T A,T B){return std::clamp(X,A,B);}
    template<class T> static T Lerp(T A,T B,float T0){return A+(B-A)*T0;}
    static double Lerp(double A,double B,double T){return A+(B-A)*T;}
    static int FloorToInt(float X){return int(std::floor(X));}
    static float FloorToFloat(float X){return std::floor(X);}
    static float Sin(float A){return std::sin(A);}
    static float Cos(float A){return std::cos(A);}
    static void SinCos(float* S,float* C,float A){*S=Sin(A);*C=Cos(A);}
    static float SmoothStep(float A,float B,float V){float U=Clamp((V-A)/(B-A),0.f,1.f);return U*U*(3.f-2.f*U);}
};
struct FVector{
    static const FVector UpVector,ZeroVector;
    double X,Y,Z;
    FVector(double A=0,double B=0,double C=0):X(A),Y(B),Z(C){}
    FVector operator+(FVector V) const{return {X+V.X,Y+V.Y,Z+V.Z};}
    FVector operator-(FVector V) const{return {X-V.X,Y-V.Y,Z-V.Z};}
    FVector operator*(double A) const{return {X*A,Y*A,Z*A};}
    FVector operator/(double A) const{return *this*(1./A);}
    FVector& operator+=(FVector V){return *this=*this+V;}
    FVector& operator-=(FVector V){return *this=*this-V;}
    double operator|(FVector V) const{return X*V.X+Y*V.Y+Z*V.Z;}
    double Size() const{return std::sqrt(*this|*this);}
    FVector GetSafeNormal() const{return Size()>1.e-9?*this/Size():ZeroVector;}
    void Normalize(){*this=GetSafeNormal();}
    FVector GetClampedToMaxSize(double Limit) const{return Size()>Limit?GetSafeNormal()*Limit:*this;}
    static FVector CrossProduct(FVector A,FVector B){return {A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X};}
};
inline const FVector FVector::UpVector{0,0,1},FVector::ZeroVector{};
using FVector2D=FVector;
struct FVector4{FVector4(double,double,double,double){}};
struct FLinearColor{
    static const FLinearColor White,Black;
    float R,G,B,A;
    FLinearColor(float r=0,float g=0,float b=0,float a=1):R(r),G(g),B(b),A(a){}
    FLinearColor operator*(float K) const{return {R*K,G*K,B*K,A*K};}
    FLinearColor operator+(FLinearColor C) const{return {R+C.R,G+C.G,B+C.B,A+C.A};}
    FLinearColor operator-(FLinearColor C) const{return *this+C*(-1);}
};
inline const FLinearColor FLinearColor::White{1,1,1},FLinearColor::Black{};
struct FLayer{
    TArray<FVector> Points;
    TArray<FLinearColor> Colours;
    void Grid(int,int,int){}
    void Push(FVector P,FVector,FVector,FLinearColor C,float,float,float){
        Points.push_back(P);Colours.push_back(C);
    }
};
struct FAxes{
    FVector X,Y,Z;
    FVector Dir(double A,double B,double C) const{return X*A+Y*B+Z*C;}
};
struct FJoint{FVector P;float Radius;FLinearColor Colour;};
static void Oval(FLayer& L,FVector P,FAxes,FVector,FLinearColor,FLinearColor,int,int,float,float,float,float){
    L.Push(P,{},{},{},0,0,0);
}
static void Tendril(FLayer& L,const FJoint* J,int Count,int){
    for(int I=0;I<Count;I++)assert(std::isfinite(J[I].P.Size())&&J[I].Radius>0);
    L.Push(J[Count-1].P,{},{},{},0,0,0);
}
