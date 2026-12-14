#include <assert.h>
#include <stdio.h>
#include "MealRecords.h"

_Static_assert(MEAL_SLOTS==320 && MEAL_ACTORS==256, "Update sidecar capacities");
_Static_assert(sizeof(LLFoodItem)==44 && sizeof(LLFoodAllocation)==12, "Check catalogue ABI");
_Static_assert(sizeof(MealBirth)==44 && sizeof(MealLight)==64, "Check metadata layout");
_Static_assert(sizeof(MealState)==sizeof(LLFoodBook)+7*4+MEAL_ACTORS*(44+40)+MEAL_SLOTS*64,
               "Check flat study checkpoint");

static void read_record(void *user,const MealTick *events,int event,int index){
    assert(event==MEAL_BIRTH_EVENT && index==0 && events->births==1);
    *(int*)user=events->birth[index].id;
}
int main(void){
    static MealTick frame;
    static MealState state;
    MealSink callback=read_record;
    assert(ll_food_open(&state.book,71001,LL_RULE_BLUEPRINT,&mixed));
    assert(state.book.table.profiles==2 && state.book.table.sources==2);
    assert(state.book.table.profile[0].id==FLECK && state.book.table.profile[1].id==GRAIN);
    frame.birth[0].id=1;
    frame.births=1;
    int result=0;
    callback(&result,&frame,MEAL_BIRTH_EVENT,0);
    assert(result==1);
    printf("PASS meal ABI %d, state %zu, frame %zu, actor %zu, light %zu\n",
           MEAL_ABI,sizeof state,sizeof frame,sizeof(MealBirth),sizeof(MealLight));
    return 0;
}
