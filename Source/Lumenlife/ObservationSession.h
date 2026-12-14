#pragma once

#include "ObservationRoute.h"
#include "JustNowSession.h"

struct FObservationBook : LumeObservation::TBook<LumeWatch::TCamera<FTransform>::FSnapshot> {};

struct FObservationSession
{
    LumeObservation::FRoute Route;
    TSharedPtr<FObservationBook> Book;
    TSharedPtr<FJustNowSession> Parked;
    FString Notice;
    int32 OriginalLiveFocus = 0, OriginalShot = 0;
    bool Panel = false, Journal = false, Family = false, Works = false, Orbiting = false;
    bool Side = false, MatchPlace = false;
    LumeWatch::FView CloseView;

    struct FAction
    {
        FKey Key;
        FString Label;
    };
    TArray<FAction> Actions(const FLumeClock& Clock,const FJustNow& Clip) const;
    const LumeObservation::FRecord& Shown() const;
    FString Title() const;
    FString Caption() const;
    FString Source() const;
};
