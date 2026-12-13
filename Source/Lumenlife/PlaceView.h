#pragma once

#include "CoreMinimal.h"
#include "PlaceHistory.h"

// Exists only while the overlay holds the selected tick and current run.
struct FPlaceView
{
    FGuid Run;
    TUniquePtr<LumePlaces::FReader> Reader;
    LumePlaces::FSelection Selection;
    LumePlaces::FHistory History;
    bool WasPaused=false;
};
