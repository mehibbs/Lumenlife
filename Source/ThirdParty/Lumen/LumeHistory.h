#pragma once
// Value-only observation state. Store it beside its exact simulation tick.
// This header is shared with the C++ observer and never enters a world save.
#ifdef __cplusplus
extern "C" {
#endif

enum {
    LL_START=1, LL_BORN=2, LL_DIED=3, LL_PAIR=4, LL_TAUGHT=6, LL_GIFT=7,
    LL_ASHORE=10, LL_EXTINCT=11, LL_LANDBORN=17, LL_MEAL=30
};
enum {
    LL_BOND_NONE=0, LL_BOND_CHILD=1, LL_BOND_PARENT=2, LL_BOND_PUPIL=3,
    LL_BOND_KIN=4, LL_BOND_NEW=5
};
enum { LL_HISTORY_CAP=512, LL_TEACHERS=24, LL_RADIUS=235 };
enum {
    LL_FIRST_CHILD, LL_OUTSIDE_LESSON, LL_THIRD_GEN, LL_LANDFALL,
    LL_FIRST_LAND_CHILD, LL_HARBOUR, LL_FORTY, LL_TENTH_GEN, LL_NINETY, LL_PAGES
};
typedef struct {
    int tick,type,a,b,detail,root,otherRoot;
    float x,y; // World units. The Unreal frame uses ten centimetres per unit.
} LLMemory;
typedef struct {
    int id,root,parent,gen;
    int forebears[5]; // immediate parent first
    int firstMeal;
    int teachers[LL_TEACHERS]; // Most recently observed distinct teachers first.
} LLPerson;
typedef struct {
    int count,total;
    int score,bestScore,bestTick,peakPopulation,peakTick;
    int shoreBirths,gifts,lessons,generation,births,deaths;
    int tick,epoch,serial;
    int scorePart[3],localBorn,localLessons,localGifts;
    LLMemory marks[LL_PAGES]; // first occurrence, never overwritten
    LLPerson people[256]; // Same order as LLPicture. Root is an ID, not a colour.
    // Read from max(0,total-LL_HISTORY_CAP) to total-1, modulo LL_HISTORY_CAP.
    // TAUGHT uses a=pupil, b=teacher. BORN uses a=offspring, b=parent.
    LLMemory events[LL_HISTORY_CAP];
} LLHistory;

// Initialise immediately after world creation, before the first step.
// A later scan cannot recover past roots, first meals or expired events.
// ll_history_step advances both buffers, consuming each tick's native events
// in order before adding first meals. total is cumulative even after wrap.
// For rewind copy context and history from the same completed tick and
// advance the copies together. Never apply the elapsed ticks twice.
void ll_history_init(void *ctx,LLHistory *h);
void ll_history_step(void *ctx,LLHistory *h,int ticks);
// Returns a living ID and optionally a LL_BOND_* reason. Zero means no match.
int ll_successor(const LLHistory *h,int id,int parent,int root,int *bond);

#ifdef __cplusplus
}
#endif
