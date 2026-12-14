#pragma once
#include "../FlowView/Canvas.h"

namespace RenewalCheck
{
using namespace ShoreCanvas;
using FKey=EKeys::Key;

// Execute the HUD include, projecting through the same lens as the stage.
// The type metrics intentionally overestimate the width of ordinary text.
struct FSurface : FlowCheck::FSurface
{
    float Smallest=0;
    void Fit(const FString& Text,float X,float Y,float Size,float Span,int Ink,float Align=0)
    {
        assert(Span>0);
        if(Text.S.empty())return;
        Smallest=std::min(Smallest,Size*std::min(1.f,Span/TextWidth(Text,Size)));
        FCanvas::Fit(Text,X,Y,Size,Span,Ink,Align);
    }
    bool Target(float X,float Y,float Span,float Tall,FKey Key)
    {
        if(Key==EKeys::AnyKey)return false;
        assert(X>=0&&Y>=0&&Span*K>=30&&Tall*K>=30&&X+Span*K<=W+.1f&&Y+Tall*K<=H+.1f);
        for(const auto& R:Hits){
            assert(R.Key!=Key);
            assert(R.X+R.W<=X||X+Span*K<=R.X||R.Y+R.H<=Y||Y+Tall*K<=R.Y);
        }
        return FCanvas::Target(X,Y,Span,Tall,Key);
    }
    void Paint(const LumeRenewal::FPanel& Model)
    {
        Captions.clear();Hits.clear();Strokes.clear();Smallest=1000;
        K=std::min(W/1440.f,H/810.f);
        Lens=Model.Camera(W/H);
        struct FSiteHost {const LumeRenewal::FPanel* Renewal;};
        const FSiteHost Host{&Model};
        const auto* A=&Host;
        const auto* PC=this;
#define TEXT(Value) L##Value
#include "../../Source/Lumenlife/RenewalPanel.inl"
#undef TEXT
    }
};
}
