#pragma once

#include "Revisit.h"

// One mark for this run. Keep the measured point, lens and nearby facts,
// never another frame, checkpoint or history ring.
struct FRevisitMark
{
    LumeRevisit::FObservation Then;
    LumeWatch::FView View;
    LumeWatch::TCamera<FTransform>::FLens Lens;
};

// Keep coverage out of the mark passed to other observers. It might
// include dates after the cursor they have permission to inspect.
struct FRevisitSite : FRevisitMark
{
    LumeRevisit::FVacancy Vacancy;
};

struct FRevisitSession
{
    TSharedPtr<FRevisitSite> Site;
    LumeRevisit::FComparison Pair;
    LumeWatch::TCamera<FTransform>::FSnapshot Caller;
    LumeWatch::TCamera<FTransform>::FLens Lens;
    double Lift = 0.;
    int32 Focus = 0, Row = 0;
    float Gain = 1.f;
    bool Earlier = false, Available = false, Paused = false, Hidden = false, Past = false;
    FString DifferenceText() const;
};
