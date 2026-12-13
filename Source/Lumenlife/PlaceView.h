#pragma once

#include "CoreMinimal.h"
#include "PlaceRoutes.h"

// Exists only while the overlay holds the selected tick and current run.
struct FPlaceView
{
    FGuid Run;
    TUniquePtr<LumePlaces::FReader> Reader;
    LumePlaces::FSelection Selection;
    bool WasPaused=false;
};
