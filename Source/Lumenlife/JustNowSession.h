#pragma once

#include "JustNow.h"
#include "WatchView.h"
#include "InputCoreTypes.h"

class SWidget;

struct FJustNowSession
{
    FJustNow Clip;
    LumeWatch::TCamera<FTransform>::FSnapshot View;
    TWeakPtr<SWidget> KeyboardFocus;
    double Speed = 1.;
    float Gain = 1.f;
    bool Paused = false, Hidden = false;
    bool HoldFrame = false;
    int32 Focused = 0;

    struct FAction
    {
        FKey Key;
        const TCHAR* Text;
    };
    using FActions = TArray<FAction, TInlineAllocator<7>>;
    FActions Actions(bool CanSelect) const;
};
