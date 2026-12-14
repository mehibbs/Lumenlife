#pragma once

#include "FrondFollow.h"

struct FFrondPicker
{
    LumeFrond::FChoices Choices;
    LumeWatch::FRun Run{};
    double Cursor = 0.;
    float Gain = 1.f;
    bool Paused = false, Hidden = false;
};

struct FFrondReturn
{
    LumeWatch::TCamera<FTransform>::FSnapshot Camera;
    LumeWatch::FView Close;
    double Cursor = 0., Rate = 1.;
    int32 LiveFocus = 0;
    bool Paused = false, Hidden = false, Panel = false, Works = false, Journal = false, Family = false;
};
