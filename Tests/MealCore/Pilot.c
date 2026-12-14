#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#define LL_LAB 1
#include <Bridge/LumenCore.c>

__declspec(dllimport) int meal_reference_init(void *world,size_t bytes,unsigned seed);
__declspec(dllimport) int meal_reference_step(void *world,LLShoreTick *shore);
__declspec(dllimport) int meal_reference_lab(const void *data,size_t bytes);

typedef struct {
    LLContext world;
    MealState state;
    MealTick events;
    LLShoreTick shore;
    unsigned char counters[sizeof lab];
} Sample;
static Sample arms[3];
static LLContext reference;
static LLShoreTick original;
static int seen[MEAL_PUSH_EVENT+1];

static void listen(void *user,const MealTick *frame,int event,int index){
    int *counts=user;
    assert(event>=MEAL_BIRTH_EVENT && event<=MEAL_PUSH_EVENT);
    assert(counts[event]++==index && frame->tick==s.tick && frame->era==s.epoch);
}
static void verify_events(const MealTick *frame){
    assert(frame->complete && frame->version==MEAL_ABI);
    assert(seen[MEAL_BIRTH_EVENT]==frame->births && seen[MEAL_DEATH_EVENT]==frame->deaths);
    assert(seen[MEAL_SUPPLY_EVENT]==frame->supplies && seen[MEAL_EXPOSURE_EVENT]==frame->exposures);
    assert(seen[MEAL_COST_EVENT]==frame->costs && seen[MEAL_BITE_EVENT]==frame->meals);
    assert(seen[MEAL_PUSH_EVENT]==frame->pushes);
    memset(seen,0,sizeof seen);
}

static size_t bank(int serial){
    // The active lab never writes cohort masks. Reserve every possible
    // admission on this tick, including replacement founders.
    assert(!lab.switching && serial+MAX<MAX_IDS);
    return (unsigned char*)(lab.byId+serial+MAX+1)-(unsigned char*)&lab;
}
static void check_native(Sample *sample){
    assert(!memcmp(&sample->world,&reference,sizeof reference));
    assert(sample->world.state.rng==reference.state.rng);
    assert(!memcmp(&sample->shore,&original,sizeof original));
    assert(meal_reference_lab(sample->counters,bank(reference.state.serial)));
}
static void start(Sample *sample,unsigned seed,int arm){
    memset(sample,0,sizeof *sample);
    configure("active");
    assert(meal_init(&sample->world,&sample->state,&sample->events,seed,arm,1));
    verify_events(&sample->events);
    assert(sample->events.births==30 && sample->events.supplies==58);
    memcpy(sample->counters,&lab,sizeof lab);
    assert(!memcmp(&sample->world,&reference,sizeof reference));
}
static void next_step(Sample *sample){
    const size_t bytes=bank(sample->world.state.serial);
    memcpy(&lab,sample->counters,bytes);
    assert(meal_step(&sample->world,&sample->state,&sample->events,&sample->shore));
    verify_events(&sample->events);
    assert(sample->events.meals==sample->shore.meals && sample->events.pushes==sample->shore.effects);
    memcpy(sample->counters,&lab,bytes);
}

static void pilot(unsigned seed){
    assert(meal_reference_init(&reference,sizeof reference,seed));
    memset(&original,0,sizeof original);
    meal_listen(listen,seen);
    for(int arm=0;arm<3;arm++)start(&arms[arm],seed,arm);
    int first=0,random=0;
    for(int tick=1;tick<=9600;tick++){
        assert(meal_reference_step(&reference,&original) && original.scope.complete);
        for(int arm=0;arm<3;arm++){
            next_step(arms+arm);
            if(arm!=MEAL_ACTIVE)check_native(arms+arm);
        }
        const Sample *active=arms+MEAL_ACTIVE;
        if(!first && memcmp(&reference,&active->world,sizeof reference))first=tick;
        if(!random && reference.state.rng!=active->world.state.rng)random=tick;
    }
    meal_listen(NULL,NULL);
    printf("PASS %u tick 9600 fixed and marker, first physical %d, first RNG %d\n",seed,first,random);
}
int main(void){
    pilot(71001);
    pilot(71038);
    pilot(71013);
    return 0;
}
