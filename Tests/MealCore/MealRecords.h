#ifndef LL_MEAL_RECORDS_H
#define LL_MEAL_RECORDS_H

// C11 study records, outside the native rule and player save layout.
// The generated LumenCore/LumenCore.c includes this header automatically.
#include <LumenCore/Core/food_yield.h>
#include <Tests/FoodCatalogue/Examples.h>
#include <Source/ThirdParty/Lumen/LumeShore.h>

enum { MEAL_ABI=112001, MEAL_ACTORS=256, MEAL_SLOTS=320, MEAL_SUPPLIES=704 };
enum { MEAL_BALANCED, MEAL_MARKER, MEAL_ACTIVE, MEAL_STANDING };
enum { MEAL_ARRIVED=1, MEAL_REJECTED, MEAL_EXPIRED, MEAL_EATEN, MEAL_BLIGHT };
enum {
    MEAL_BIRTH_EVENT=1, MEAL_DEATH_EVENT, MEAL_SUPPLY_EVENT, MEAL_EXPOSURE_EVENT,
    MEAL_COST_EVENT, MEAL_BITE_EVENT, MEAL_PUSH_EVENT
};

typedef struct {
    int era,entry,id,birth,parent,origin,parentOrigin,applied;
    LLFoodAllocation gene; // units preserve the inert marker, applied controls conversion
} MealBirth;
typedef struct {
    int type,expires,pushes;
    LLFoodItem item; // pearls use slot/born/generation and creation era, no profile
    float x,y;       // current XY, distinct from item.originX and item.originY
} MealLight;
typedef struct {
    int tick,era,kind,type,actor;
    MealLight light; // empty on a rejected allocation, no source is drawn
} MealSupply;
typedef struct {
    int tick,era,id,birth;
    float movement,signal; // movement already includes grip and carry
} MealCost;
typedef struct {
    int tick,era,id,birth,origin,units,applied;
} MealDeath;
typedef struct {
    int tick,era,id,birth,remains;
    float x,y,angle,vision,mouth,attenuation;
    LLFoodItem nearest; // closest solitary before remains, slot zero if none
    // Index by state.book.table.profile[], in ascending profile ID order.
    // Count current range, those outside automatic feeding, and encounters
    // newly in range since the preceding decision (including a new generation).
    int available[LL_FOOD_CAP],outside[LL_FOOD_CAP],entered[LL_FOOD_CAP];
} MealExposure;
typedef struct {
    LLFoodMeal meal; // contact key, item, feeding XY, before/after, debit and energy
    int units,applied,origin,pushes;
    float ordinaryAbsorbed,fang,rot;
} MealBite;
typedef struct {
    int tick,era;
    LLFoodItem item;
    LLShoreEffect effect;
} MealPush;

// Flat checkpoint metadata. A serial and birth are stable across compaction.
// Native actor and light indices in these arrays are zero based.
typedef struct {
    unsigned version,run,rng;
    int arm,tick,era,serial;
    LLFoodBook book;
    MealBirth actor[MEAL_ACTORS];
    MealLight light[MEAL_SLOTS];
    uint32_t seen[MEAL_ACTORS][MEAL_SLOTS/32];
} MealState;

// Only entries below each count are defined. The initial frame has tick 0.
// 'complete' becomes true after all native operations have finished.
typedef struct {
    unsigned version,seed,run;
    int arm,tick,era,complete;
    int births,deaths,supplies,exposures,costs,meals,pushes;
    MealBirth birth[MEAL_ACTORS];
    MealDeath death[MEAL_ACTORS];
    MealSupply supply[MEAL_SUPPLIES];
    MealExposure exposure[MEAL_ACTORS];
    MealCost cost[MEAL_ACTORS];
    MealBite meal[MEAL_SLOTS];
    MealPush push[MEAL_SLOTS];
} MealTick;

// Optional synchronous read-only observer. Index selects the just-written
// element of the event's array. Never retain these pointers or step inside
// the callback. Pass NULL,NULL to detach. Not saved in the sidecar.
typedef void (*MealSink)(void *user,const MealTick *events,int event,int index);

#endif
