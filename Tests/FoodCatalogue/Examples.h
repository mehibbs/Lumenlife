#pragma once
#include "../../LumenCore/Core/food_catalogue.h"

// Two distinguishable compositions share an appearance. The last source
// produces the balanced profile, also available from the first source.
enum { FLECK=37, GRAIN=811, BLEND=2909, WEST=17, EAST=439, THIRD=49157 };
typedef struct { LLFoodBook book; LLFoodCue cue; LLFoodMeal meal; } FoodArchive;
static const LLFoodCatalogue single={
    LL_FOOD_VERSION,0,1,1,
    {{BLEND,500,2}},
    {{WEST,1000,1000,1,{{BLEND,1000}}}}
};
static const LLFoodCatalogue mixed={
    LL_FOOD_VERSION,0,2,2,
    {{FLECK,900,1},{GRAIN,100,1}},
    {{WEST,500,500,1,{{FLECK,1000}}},{EAST,500,500,1,{{GRAIN,1000}}}}
};
static const LLFoodCatalogue patches={
    LL_FOOD_VERSION,0,2,2,
    {{FLECK,900,1},{GRAIN,100,1}},
    {{WEST,750,250,1,{{FLECK,1000}}},{EAST,250,750,1,{{GRAIN,1000}}}}
};
static const LLFoodCatalogue three={
    LL_FOOD_VERSION,0,3,3,
    {{FLECK,900,1},{GRAIN,100,1},{BLEND,500,2}},
    {{WEST,625,125,2,{{FLECK,800},{BLEND,200}}},
     {EAST,250,500,1,{{GRAIN,1000}}},
     {THIRD,125,375,1,{{BLEND,1000}}}}
};
