#pragma once
#ifdef TASTE_NATIVE
#include "LumeTaste.h"
static_assert(LL_RULE_TASTE==112&&LL_TASTE_FLECK==37&&LL_TASTE_GRAIN==811);
#else
#include "LumeShore.h"
enum { LL_RULE_TASTE=112, LL_TASTE_FLECK=37, LL_TASTE_GRAIN=811 };
#endif
