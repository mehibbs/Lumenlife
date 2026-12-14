#pragma once

#include "HabitView.h"
#include "InputCoreTypes.h"

namespace LumeHabit
{
inline FKey ApproachKey(int Index)
{
    static const FKey Keys[] = {EKeys::F1, EKeys::F2, EKeys::F3, EKeys::F4, EKeys::F5, EKeys::F6, EKeys::F7};
    static_assert(UE_ARRAY_COUNT(Keys) == Count);
    return Keys[Index];
}

// Only the foreground recording calls this. Neither a key nor a click
// can fall through to a new world, a save row or the live atlas.
template<class TPressed>
bool HandleInput(FView& View, TPressed Pressed)
{
    if (Pressed(EKeys::Escape) || Pressed(EKeys::BackSpace) || Pressed(EKeys::Home))
        return true;

    if (Pressed(EKeys::Left) || Pressed(EKeys::MouseScrollUp))
        View.Select((View.Index() + Count - 1) % Count);
    else if (Pressed(EKeys::Right) || Pressed(EKeys::MouseScrollDown))
        View.Select((View.Index() + 1) % Count);
    else if (Pressed(EKeys::R)) View.Show(EPage::Recording);
    else if (Pressed(EKeys::W)) View.Show(EPage::Weights);
    else if (Pressed(EKeys::C)) View.Show(EPage::Cue);
    else if (Pressed(EKeys::D)) View.Show(EPage::Delay);
    else if (Pressed(EKeys::Tab))
        View.Show(EPage((int(View.Page()) + 1) % (int(EPage::Delay) + 1)));
    else
    {
        for (int Index = 0; Index < Count; ++Index)
        {
            if (Pressed(ApproachKey(Index)))
            {
                View.Select(Index);
                break;
            }
        }
    }
    return false;
}
}
