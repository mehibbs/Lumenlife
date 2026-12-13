#pragma once

// Recorded research only. No live state, animal lookup or simulation calls.
namespace LumeLightHistory
{
    struct FPoint {float X,Y;};
    struct FSample
    {
        int Tick,Sender;
        FPoint Source;
        float Emission,Band,MaskedBand,Turn,MaskedTurn;
        FPoint Recorded[96],Replay[96];
    };
    inline constexpr int Sea=71001,Receiver=5;
    inline constexpr FSample Samples[]={
#include "LightPaths.inl"
    };
    static_assert(sizeof(Samples)/sizeof(FSample)==3);
    static_assert(Samples[1].Turn>0 && Samples[1].MaskedTurn<0 && Samples[2].MaskedBand>0);

    // Include both paths in the bounds so the camera cannot move on reveal.
    struct FMap
    {
        float X,Y,Scale;
        explicit FMap(const FSample& Sample)
        {
            float Left=0,Right=0,Top=0,Bottom=0;
            const auto Include=[&](FPoint P){
                if(P.X<Left)Left=P.X;
                if(P.X>Right)Right=P.X;
                if(P.Y<Top)Top=P.Y;
                if(P.Y>Bottom)Bottom=P.Y;
            };
            Include(Sample.Source);
            for(FPoint P:Sample.Recorded)Include(P);
            for(FPoint P:Sample.Replay)Include(P);
            const float Horizontal=448.f/(Right-Left),Vertical=166.f/(Bottom-Top);
            Scale=Horizontal<Vertical?Horizontal:Vertical;
            X=313.f-(Left+Right)*.5f*Scale;
            Y=151.f-(Top+Bottom)*.5f*Scale;
        }
        FPoint Project(FPoint P) const{return {X+P.X*Scale,Y+P.Y*Scale};}
    };
}
