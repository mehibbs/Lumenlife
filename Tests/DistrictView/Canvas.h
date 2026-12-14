#pragma once
#include "../FlowView/Canvas.h"

namespace DistrictCheck
{
using namespace ShoreCanvas;
namespace EKeys {enum Key {AnyKey,Left,Right,Up,Down,PageUp,PageDown,V,SpaceBar,Tab,Escape};}
using FKey=EKeys::Key;
struct FSurface : FlowCheck::FSurface
{
    struct FButton {float X,Y,W,H;FKey Key;};
    std::vector<FButton> ButtonsSeen;
    float Smallest=0;
    void Fit(const FString& Text,float X,float Y,float Size,float Span,int Ink,float Align=0)
    {
        assert(Span>0);
        Smallest=std::min(Smallest,Size*std::min(1.f,Span/TextWidth(Text,Size)));
        FCanvas::Fit(Text,X,Y,Size,Span,Ink,Align);
    }
    bool Target(float X,float Y,float Span,float Tall,FKey Key)
    {
        if(Key==EKeys::AnyKey)return false;
        assert(X>=0&&Y>=0&&Span*K>=30&&Tall*K>=30&&X+Span*K<=W+.1f&&Y+Tall*K<=H+.1f);
        for(const auto& R:ButtonsSeen){
            assert(R.Key!=Key);
            assert(R.X+R.W<=X||X+Span*K<=R.X||R.Y+R.H<=Y||Y+Tall*K<=R.Y);
        }
        ButtonsSeen.push_back({X,Y,Span*K,Tall*K,Key});return false;
    }
    bool Has(FKey Key) const
    {
        return std::any_of(ButtonsSeen.begin(),ButtonsSeen.end(),[&](const auto& B){return B.Key==Key;});
    }
    void Paint(const LumeDistrict::FPanel& Model)
    {
        Captions.clear();Strokes.clear();ButtonsSeen.clear();Smallest=1000;
        K=std::min(W/1440.f,H/810.f);
        Lens=Model.Camera(W/H);
        struct FHostView {const LumeDistrict::FPanel* District;};
        const FHostView Host{&Model};
        const auto* A=&Host;
        const auto* PC=this;
#define TEXT(Value) L##Value
#include "../../Source/Lumenlife/DistrictPanel.inl"
#undef TEXT
    }
};
}
