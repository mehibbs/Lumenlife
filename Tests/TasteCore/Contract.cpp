#include "../../Source/ThirdParty/Lumen/LumenCore.h"
#include <type_traits>

static_assert(LL_RULE_TASTE==112 && LL_TASTE_ABI==112001);
static_assert(sizeof(LLTasteFood)==28 && sizeof(LLTasteActor)==32);
static_assert(sizeof(LLTasteFrame)==17180 && sizeof(LLTasteMeal)==68);
static_assert(std::is_trivially_copyable_v<LLTasteFrame>);
static_assert(std::is_trivially_copyable_v<LLTasteTick>);
static_assert(std::extent_v<decltype(LLPicture::actors)> == std::extent_v<decltype(LLTasteFrame::actors)>);
static_assert(std::extent_v<decltype(LLPicture::food)> == std::extent_v<decltype(LLTasteFrame::food)>);
static_assert(std::is_same_v<decltype(&ll_taste_hash),int (*)(const void*,unsigned*)>);
static_assert(std::is_same_v<decltype(&ll_taste_frame),int (*)(const void*,LLTasteFrame*)>);
static_assert(std::is_same_v<decltype(&ll_taste_step),int (*)(void*,LLTasteTick*,LLShoreTick*)>);
