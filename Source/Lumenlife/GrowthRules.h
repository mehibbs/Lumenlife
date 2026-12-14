#pragma once
#include "LumeShore.h"

// Both playable descendants use the same inherited front hand.
// The fixed recordings retain their own exact rule numbers.
inline constexpr bool LumeHasGrowth(unsigned Rules)
{
    return Rules==LL_RULE_BLUEPRINT||Rules==LL_RULE_TASTE;
}
