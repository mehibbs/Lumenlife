#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "FieldGuide.h"

class ALumeStage;
class UCameraComponent;

// Optional continuation after the standard isolated shelf proof has
// captured the first clean picture and written private text.
struct FGuideFilmProof
{
    void Step(ALumeStage& Stage, UCameraComponent& Camera, const FString& Folder,
              TFunctionRef<bool(FKey)> Click, TFunctionRef<void(const TCHAR*)> Fail,
              TFunctionRef<void()> AdvanceOneSecond);

private:
    enum class EStep
    {
        First, Leave, Advance, Open, Page, Add, Capture, Delivered, Tools, Launch,
        Title, TypeTitle, Next, Caption, TypeCaption, Save, Preview, Gap, Last,
        PagePlay, PageStop, PageBack, Read, Back, Review, Cancel, ReviewAgain, Confirm, Written, Close, Return, Exit
    };

    EStep At = EStep::First;
    int Count = 1;
    FGuid Run;
    LumeGuide::FId Page{};
    LumeGuide::FId Selected{};
    LumeGuide::FHash FirstImage{};
    LumeGuide::FHash LastImage{};
    LumeGuide::FLens Lens;
    LumeGuide::FView Held;
    double Speed = 0.;
    int32 Focus = 0;
    bool Silent = false;
};
