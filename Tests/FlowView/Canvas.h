#pragma once
// Reuse the observer's headless HUD types. This fixture projects XYZ using
// the panel's real lens and executes the same draw and hit-list code as play.
#include "../ShoreView/Canvas.h"

namespace FlowCheck
{
using namespace ShoreCanvas;
namespace EKeys
{
    enum Key {AnyKey,Left,Right,SpaceBar,One,Two,V,C,Tab,Escape};
}
using FKey=EKeys::Key;
struct FHost {const LumeFlow::FPanel* Flow;};
struct FSurface : ShoreCanvas::FCanvas
{
    struct FRect {float X,Y,W,H;FKey Key;};
    struct FStroke {float X,Y,U,V;int Ink;};
    LumeFlow::FShot Lens;
    std::vector<FRect> Controls;
    std::vector<FStroke> Strokes;

    bool ProjectWorldLocationToScreen(FVector P,FVector2D& Out) const
    {
        assert(Lens.Valid());
        const double C=std::cos(Lens.Heading),D=std::sin(Lens.Heading);
        const double X=P.X/10.-Lens.X,Y=P.Y/10.-Lens.Y,Z=P.Z/10.-Lens.Z;
        const double S=std::sin(Lens.Altitude),L=std::cos(Lens.Altitude);
        const double Depth=Lens.Distance+(C*X+D*Y)*L-Z*S;
        if(Depth<=0)return false;
        const double Scale=W*.5/(Depth*std::tan(.5*Lens.Fov));
        Out={W*.5+(C*Y-D*X)*Scale,H*.5-((C*X+D*Y)*S+L*Z)*Scale};
        return true;
    }
    void DrawLine(float X,float Y,float U,float V,int Ink,float Thickness)
    {
        assert(Thickness>0&&std::isfinite(X+Y+U+V));
        Strokes.push_back({X,Y,U,V,Ink});
    }
    bool Target(float X,float Y,float Span,float Tall,FKey Key)
    {
        if(Key==EKeys::AnyKey)return false;
        const FRect B{X,Y,Span*K,Tall*K,Key};
        assert(X>=0&&Y>=0&&B.W>=30&&B.H>=30&&X+B.W<=W+.1f&&Y+B.H<=H+.1f);
        for(const auto& R:Controls)assert(
            X+B.W<=R.X||R.X+R.W<=X||Y+B.H<=R.Y||R.Y+R.H<=Y);
        Controls.push_back(B);
        return false;
    }
    bool Has(FKey Key) const
    {
        return std::any_of(Controls.begin(),Controls.end(),[&](const auto& B){return B.Key==Key;});
    }
    void Paint(const LumeFlow::FPanel& Model)
    {
        Captions.clear();Strokes.clear();Controls.clear();
        K=std::min(W/1440.f,H/810.f);
        Lens=Model.Camera(W/H);
        const FHost Host{&Model};
        const auto* A=&Host;
        const auto* PC=this;
#define TEXT(Value) L##Value
#include "../../Source/Lumenlife/FlowPanel.inl"
#undef TEXT
    }
};
}
