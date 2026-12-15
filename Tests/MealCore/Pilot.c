#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#define LL_LAB 1
#include <LumenCore/LumenCore.c>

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
#include "Audit.inc"

static void listen(void *user,const MealTick *frame,int event,int index){
    int *counts=user;
    assert(event>=MEAL_BIRTH_EVENT && event<=MEAL_PUSH_EVENT);
    assert(counts[event]++==index && frame->tick==s.tick && frame->era==s.epoch);
    survey_event(frame,event,index);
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
    assert(meal_init(&sample->world,&sample->state,&sample->events,seed,arm,arm+1));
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
    audit_step(sample);
    memcpy(sample->counters,&lab,bytes);
}

#include "Boundary.inc"
#include "Tables.inc"

static void pilot(unsigned seed){
    memset(checks,0,sizeof checks);
    assert(meal_reference_init(&reference,sizeof reference,seed));
    memset(&original,0,sizeof original);
    meal_listen(listen,seen);
    for(int arm=0;arm<3;arm++)start(&arms[arm],seed,arm);
    int first=0,random=0;
    for(int tick=1;tick<=9600;tick++){
        assert(meal_reference_step(&reference,&original) && original.scope.complete);
        for(int arm=0;arm<3;arm++){
            Sample *sample=arms+arm;
            int replay=replay_next(sample,tick);
            if(replay)resumeCopy=*sample;
            next_step(sample);
            if(arm!=MEAL_ACTIVE)check_native(sample);
            else{
                if(!first && memcmp(&reference,&sample->world,sizeof reference))first=tick;
                if(!random && reference.state.rng!=sample->world.state.rng)random=tick;
            }
            if(tick==1920||tick==9600)
                checkpoint(sample,arm==MEAL_ACTIVE?first:0,arm==MEAL_ACTIVE?random:0);
            if(replay)check_resume(sample);
        }
        const MealState *fixed=&arms[MEAL_BALANCED].state;
        const MealState *marker=&arms[MEAL_MARKER].state;
        assert(!memcmp(fixed->light,marker->light,sizeof fixed->light));
        assert(!memcmp(fixed->seen,marker->seen,sizeof fixed->seen));
    }
    meal_listen(NULL,NULL);
    assert(first==checks[MEAL_ACTIVE].first && first>0 && random>first);
    assert(checks[MEAL_ACTIVE].gain && checks[MEAL_ACTIVE].loss);
    assert(!checks[MEAL_BALANCED].changes && checks[MEAL_MARKER].changes);
    reject_metadata(arms+MEAL_ACTIVE);
    for(int i=0;i<3;i++){
        Audit *a=checks+i;
        printf("arm %d entries %d changes %d decisions %d old %d eaten %d pushes %d +/- %d/%d\n",
               i,a->entries,a->changes,a->decisions,a->oldMeals,a->lights[1].eaten,a->pushes,a->gain,a->loss);
    }
    printf("PASS %u tick 9600 fixed and marker, first physical %d, first RNG %d\n",seed,first,random);
}
int main(void){
    open_tables();
    pilot(71001);
    pilot(71038);
    pilot(71013);
    close_tables();
    assert(restoredReset && restoredPush);
    printf("PASS %d resumed ticks including %d resets and %d pushes, 30 rejected metadata cases\n",
           resumed,restoredReset,restoredPush);
    fixtures();
    return 0;
}
