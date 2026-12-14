#pragma once

#include "CoreMinimal.h"
#include "GuideFilm.h"

class SWidget;

namespace LumeGuide
{
// Attach over the frozen shelf after Open succeeds. Detach on Back and
// before changing the page, run or scope. The guide outlives this widget.
TSharedRef<SWidget> FilmViewer(TSharedRef<FFilm> Film, FSimpleDelegate Back, float TextScale);
}
