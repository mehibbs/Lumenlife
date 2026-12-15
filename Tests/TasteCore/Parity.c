#include <assert.h>
#include <stdio.h>
#include "../../LumenCore/LumenCore.c"
#include "../MealCore/MealRecords.h"
#ifdef NDEBUG
#error Taste verification requires assertions
#endif

__declspec(dllimport) int study_open(void *,size_t,unsigned,MealState *,MealTick *);
__declspec(dllimport) int study_tick(void *,MealState *,MealTick *,LLShoreTick *);
__declspec(dllimport) int study_legacy(void *,size_t,unsigned);

_Static_assert(sizeof(LLContext)==2837384 && sizeof(World)==2607084,"Historical layout");
_Static_assert(sizeof(LLShoreTick)==50228 && sizeof(LLHistory)==53660,"Historical receipts");
_Static_assert(offsetof(LLContext,blueprint)==2833280,"Historical checkpoint prefix");

static LLContext live,reference,resumed;
static LLTasteFrame frame;
static LLTasteTick tape;
static LLShoreTick studyShore,nativeShore;
static MealState sidecar;
static MealTick studyEvents;
static LLPicture picture;
static LLTasteActor totals[512];
static FILE *stops;
static int positive,negative,zero,pushed,meals;
static double paid;

static void legacy(void){
    const unsigned rules[]={1,2,3,4,100,101,10101,10102,103,10301,10302,104,10401,105,110,11001,11002};
    for(size_t k=0;k<sizeof rules/sizeof rules[0];k++){
        memset(&live,0xa5,sizeof live);
        assert(study_legacy(&reference,sizeof reference,rules[k]));
        assert(ll_init_rules(&live,71038,rules[k]));
        ll_step(&live,16);
        assert(ll_valid(&live)&&!memcmp(&live,&reference,sizeof live));
        assert(ll_social_hash(&live)==ll_social_hash(&reference));
    }
    printf("PASS 17 older opening contexts, native %zu bytes, taste %zu within existing storage\n",
           sizeof live,sizeof(TasteState));
}

static void same_physics(void){
    assert(live.shore.rules==112 && live.blueprint.rules==112);
    assert(reference.shore.rules==110 && reference.blueprint.rules==110);
    assert(!live.social.enabled && !reference.social.enabled);
    // Compare all of World, including decision and movement tapes, the RNG,
    // terrain and Tide. Normalize just the two rule words temporarily.
    assert(!memcmp(&live,&reference,offsetof(LLContext,social)));
    reference.shore.rules=reference.blueprint.rules=112;
    size_t after=offsetof(LLContext,shore);
    assert(!memcmp((byte*)&live+after,(byte*)&reference+after,sizeof live-after));
    reference.shore.rules=reference.blueprint.rules=110;
    const byte *left=(const byte*)&live.social+offsetof(SocialState,bodies);
    const byte *right=(const byte*)&reference.social+offsetof(SocialState,bodies);
    assert(!memcmp(left+sizeof(TasteState),right+sizeof(TasteState),
                   sizeof live.social.bodies-sizeof(TasteState)));
}
static void food_key(LLTasteFood row,const LLFoodItem *expected){
    assert(row.slot==(int)expected->slot && row.born==(int)expected->born);
    assert(row.era==(int)expected->tag.era && row.generation==expected->generation);
    assert(row.profile==expected->tag.profile && row.source==expected->tag.source);
    assert(row.partA==(row.profile==FLECK?900:row.profile==GRAIN?100:0));
}
static void accounts(void){
    for(int i=0;i<studyEvents.births;i++){
        const MealBirth *b=studyEvents.birth+i;
        assert(b->id>0 && b->id<512 && !totals[b->id].id);
        totals[b->id]=(LLTasteActor){b->id,b->birth,b->applied,b->gene.inherited,0,0,0,0};
    }
    assert(tape.meals==studyEvents.meals && tape.meals==nativeShore.meals);
    for(int i=0;i<tape.meals;i++){
        const LLTasteMeal *m=tape.meal+i;
        const MealBite *bite=studyEvents.meal+i;
        const LLFoodMeal *old=&bite->meal;
        food_key(m->food,&old->item);
        assert(m->id==(int)old->contact.actor && m->birth==old->contact.birth && m->units==bite->applied);
        assert(m->x==old->x && m->y==old->y && m->before==old->before && m->after==old->after);
        assert(m->ordinary==old->energy.ordinary && m->offered==old->energy.offered);
        assert(m->absorbed==old->energy.absorbed && m->absorbed==nativeShore.meal[i].absorbed);
        assert(m->absorbed==mx(0,mn(m->offered,122-m->before)));
        LLTasteActor *sum=totals+m->id;
        if(m->food.profile==FLECK){
            sum->flecks++;
            sum->fleckEnergy+=m->absorbed;
        }else{
            assert(m->food.profile==GRAIN);
            sum->grains++;
            sum->grainEnergy+=m->absorbed;
        }
        paid+=m->absorbed;
        meals++;
        positive+=m->absorbed>bite->ordinaryAbsorbed;
        negative+=m->absorbed<bite->ordinaryAbsorbed;
        zero+=m->absorbed==0;
    }
    for(int i=0;i<studyEvents.pushes;i++){
        const MealPush *push=studyEvents.push+i;
        int index=push->effect.light.slot-1;
        assert(live.state.lights[index].type==1);
        food_key(taste_food(&live,index),&push->item);
        pushed++;
    }
}
static void current_frame(void){
    assert(ll_taste_frame(&live,&frame));
    assert(frame.version==LL_TASTE_ABI && frame.seed==live.seed && frame.rules==112);
    assert(frame.epoch==live.state.epoch && frame.tick==live.state.tick && frame.count==live.state.n);
    ll_view(&live,&picture);
    assert(frame.numFood==picture.numFood && frame.count==picture.count);
    for(int i=0;i<frame.count;i++){
        const LLTasteActor *actor=frame.actors+i;
        assert(actor->id==picture.actors[i].id && actor->id==sidecar.actor[i].id);
        assert(actor->flecks+actor->grains==picture.actors[i].meals);
        assert(!memcmp(actor,totals+actor->id,sizeof *actor));
    }
    int j=0;
    for(int i=0;i<FOOD;i++){
        const MealLight *p=sidecar.light+i;
        if(!p->type)continue;
        assert(j<frame.numFood);
        const LLMote *view=picture.food+j;
        assert(view->x==p->x && view->y==p->y && view->kind==p->type);
        food_key(frame.food[j++],&p->item);
    }
    assert(j==frame.numFood);
}
static void checkpoint(void){
    unsigned taste,blueprint;
    assert(ll_valid(&live) && ll_taste_hash(&live,&taste) && taste);
    assert(ll_blueprint_hash(&live,&blueprint) && blueprint);
    assert(ll_rules(&live)==112 && !ll_social_hash(&live));
    fprintf(stops,"%u,%d,%u,%u,%u,%u,%u,%u,%d,%d,%d,%d,%d,%.9f\n",
        live.seed,live.state.tick,ll_hash(&live),ll_tide_hash(&live),live.state.rng,
        shore_hash(&reference.blueprint,sizeof reference.blueprint),blueprint,taste,meals,pushed,
        positive,negative,zero,paid);
    printf("PASS native 112 sea %u tick %d, world %u blueprint %u taste %u, %d meals, %d pushes\n",
           live.seed,live.state.tick,ll_hash(&live),blueprint,taste,meals,pushed);
}

static void pilot(unsigned seed){
    positive=negative=zero=pushed=meals=0;
    paid=0;
    memset(totals,0,sizeof totals);
    memset(&nativeShore,0,sizeof nativeShore);
    memset(&studyShore,0,sizeof studyShore);
    memset(&tape,0,sizeof tape);
    assert(study_open(&reference,sizeof reference,seed,&sidecar,&studyEvents));
    assert(ll_init_rules(&live,seed,LL_RULE_TASTE));
    same_physics();
    accounts();
    current_frame();
    for(int tick=1;tick<=9600;tick++){
        int restore=tick==1002 || tick==6412 || tick%401==0;
        if(restore)resumed=live;
        assert(study_tick(&reference,&sidecar,&studyEvents,&studyShore) && studyEvents.complete);
        assert(ll_taste_step(&live,&tape,&nativeShore) && tape.scope.complete && nativeShore.scope.complete);
        assert(tape.scope.tick==tick && tape.scope.seed==seed && tape.scope.epoch==live.state.epoch);
        assert(tape.scope.version==LL_TASTE_ABI && tape.scope.rules==LL_RULE_TASTE);
        assert(studyShore.scope.rules==110 && nativeShore.scope.rules==112);
        studyShore.scope.rules=112;
        assert(!memcmp(&studyShore,&nativeShore,sizeof studyShore));
        same_physics();
        accounts();
        current_frame();
        if(restore){
            ll_step(&resumed,1);
            assert(!memcmp(&live,&resumed,sizeof live));
        }
        if(tick==1920 || tick==9600)checkpoint();
    }
    assert(positive && negative && pushed);
}

#include "Bounds.inc"

int main(void){
    legacy();
    replacement();
    reuse();
    last_meal();
    corruption();
    assert(!fopen_s(&stops,"Stops.csv","wb"));
    fputs("seed,tick,hash,tide,rng,blueprint,liveBlueprint,taste,eaten,pushes,gain,loss,zero,absorbed\n",stops);
    pilot(71001);
    pilot(71038);
    pilot(71013);
    assert(!ferror(stops) && !fclose(stops));
    return 0;
}
