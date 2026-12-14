#pragma once
#include "../FlowView/Canvas.h"

namespace FlowCheck
{
struct FCrossingSurface : FSurface
{
    void Paint(const LumeCrossing::FPanel& Model)
    {
        Captions.clear();Strokes.clear();Controls.clear();
        K=std::min(W/1440.f,H/810.f);
        Lens=Model.Camera(W/H);
        struct FStageView {const LumeCrossing::FPanel* Passage;};
        const FStageView Stage{&Model};
        const auto* A=&Stage;
        const auto* PC=this;
#define TEXT(Value) L##Value
#include "../../Source/Lumenlife/CrossingPanel.inl"
#undef TEXT
    }
};
}
