#pragma once
#include "../../Source/Lumenlife/WithinReachPanel.h"
#include <cassert>
#include <cmath>
#include <cstdarg>
#include <cwchar>
#include <string>
#include <vector>

// Record the actual HUD include's labels and hit rectangles without a GPU.
// Orthographic projection and conservative text metrics are test doubles.
namespace ShoreCanvas
{
using int32=int;
using TCHAR=wchar_t;
using FLinearColor=int;
constexpr int Mint=1,White=2,Gray=3,Navy=4,Petrol=5,Gold=6,Panel=7;
constexpr double UE_TWO_PI=6.283185307179586;
namespace EKeys {enum Key { Invalid,AnyKey,Left,Right,SpaceBar,One,Two,B,V,Tab,F5,F7,Escape,PageUp,PageDown };}
namespace FMath {
    using std::max;
    float Max(float A,float B){return max(A,B);}
    int Clamp(int X,int A,int B){return std::clamp(X,A,B);}
    int CeilToInt(double X){return int(std::ceil(X));}
    double Cos(double X){return std::cos(X);}
    double Sin(double X){return std::sin(X);}
    double Sqrt(double X){return std::sqrt(X);}
}
struct FString
{
    std::wstring S;
    FString(const wchar_t* In):S(In){}
    const wchar_t* operator*() const {return S.c_str();}
    static FString Printf(const wchar_t* Pattern,...)
    {
        wchar_t Out[512]{};
        va_list Args;
        va_start(Args,Pattern);
        const int Written=vswprintf_s(Out,512,Pattern,Args);
        va_end(Args);
        assert(Written>0);
        return Out;
    }
};
FString LumeName(int Id,unsigned Seed){assert(Id>0&&Seed);return L"Lume";}
struct FVector2D
{
    double X,Y;
    FVector2D(double U=0,double V=0):X(U),Y(V){}
    FVector2D operator+(FVector2D B) const {return {X+B.X,Y+B.Y};}
    FVector2D operator-(FVector2D B) const {return {X-B.X,Y-B.Y};}
    FVector2D operator*(double K) const {return {X*K,Y*K};}
    double Size() const {return std::hypot(X,Y);}
};
struct FVector {double X,Y,Z;FVector(double A,double B,double C):X(A),Y(B),Z(C){}};
struct FStage {const LumeReach::FPanel* Reach;};
struct FCanvas
{
    struct FHit {float X,Y,W,H;EKeys::Key Key;};
    float W=1280,H=720,K=1;
    std::vector<FHit> Hits;
    std::wstring Captions;
    int Lines=0;
    FVector2D Centre;

    bool ProjectWorldLocationToScreen(FVector At,FVector2D& Out) const
    {
        assert(std::isfinite(At.Z));
        Out={W*.5+(At.X-Centre.X)*K,H*.5+(At.Y-Centre.Y)*K*.35};
        return true;
    }
    static FLinearColor Alpha(int C,float){return C;}
    static void EdgeWash(bool,float){}
    void DrawLine(float X,float Y,float U,float V,int,float){assert(std::isfinite(X+Y+U+V));++Lines;}
    void DrawRect(int,float X,float Y,float Width,float Height) const
    {
        assert(X>=-.1f&&Y>=-.1f&&X+Width<=W+.1f&&Y+Height<=H+.1f);
    }
    void Box(float X,float Y,float Width,float Height,int C) const {DrawRect(C,X,Y,Width*K,Height*K);}
    float TextWidth(const FString& S,float Px) const {return float(S.S.size())*.70f*Px;}
    void Fit(const FString& S,float X,float Y,float Px,float Span,int C,float Align=0)
    {
        Box(X-Align*Span*K,Y,Span,Px,C);
        Captions+=S.S+L"\n";
    }
    bool Target(float X,float Y,float Width,float Height,EKeys::Key Key)
    {
        assert(Key!=EKeys::Invalid);
        Hits.push_back({X,Y,Width*K,Height*K,Key});
        return false;
    }
    void Button(const FString& S,float X,float Y,float Span,EKeys::Key Key)
    {
        Target(X,Y,Span,38,Key);Fit(S,X,Y,18,Span,White);
    }
    bool Says(const wchar_t* Text) const {return Captions.find(Text)!=std::wstring::npos;}
    bool Offers(EKeys::Key Key) const
    {
        return std::any_of(Hits.begin(),Hits.end(),[&](const auto& Hit){return Hit.Key==Key;});
    }
    void Draw(const LumeReach::FPanel& Model)
    {
        Lines=0;Captions.clear();Hits.clear();
        K=std::min(W/1440.f,H/810.f);
        Centre={10.*Model.Scene.Centre.X,10.*Model.Scene.Centre.Y};
        const FStage Stage{&Model};
        const auto* A=&Stage;
        const auto* PC=this;
#define TEXT(Value) L##Value
#include "../../Source/Lumenlife/WithinReachPanel.inl"
#undef TEXT
    }
};
}
