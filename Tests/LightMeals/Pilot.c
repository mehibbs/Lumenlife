// A trace of the original allocation, debit, gain and removal sites.
// Run.ps1 compiles this copy separately from the plain native world.
#include <assert.h>
#include <stdio.h>
#include "../FoodCatalogue/Examples.h"
#ifdef NDEBUG
#error The meal pilot requires assertions
#endif
static void attempt(int type);
static void arrive(int i);
static void before_meal(int actor,int i);
static void paid(int actor,int i,float ordinary,float value);
static void depart(int i,int expired);
#include "LumenCore.c"

__declspec(dllimport) int reference_begin(void *ctx,unsigned bytes,unsigned seed,unsigned rules);
__declspec(dllimport) void reference_step(void *ctx);

typedef struct {
    int attempts,arrivals,expired,eaten;
} Count;
typedef struct {
    LLFoodItem item;
    float x,y;
    int type,expires,pushes;
    unsigned generation;
} Stock;
typedef struct {
    LLFoodBook book;
    Stock pool[FOOD];
    Count count[3];
    int moves,moved,expired,eaten,zero,older;
    double absorbed;
} Trace;
static Trace logbook;
static LLContext world,plain;
static LLShoreTick frame;
static FILE *stops;

static void attempt(int type){
    assert(type==1||type==2);
    logbook.count[type].attempts++;
}

static void arrive(int i){
    Stock *shelf=logbook.pool+i;
    const Light *p=s.lights+i;
    assert(!shelf->type&&p->birth==s.tick);
    assert(++shelf->generation==activeContext->shore.generation[i]);
    logbook.count[p->type].arrivals++;
    shelf->type=p->type;shelf->x=p->x;shelf->y=p->y;
    shelf->expires=(s.tick/HZ+(p->type==1?87:113))*HZ;
    shelf->pushes=0;
    if(p->type==1){
        assert(ll_food_assign(&logbook.book,s.epoch,i+1,s.tick,shelf->generation,p->x,p->y,&shelf->item));
    }
}

static const LLFoodItem *current(int i){
    const Stock *shelf=logbook.pool+i;
    const Light *p=s.lights+i;
    const LLFoodItem *item=&shelf->item;
    assert(p->type==1&&shelf->type==1&&shelf->expires==(p->birth/HZ+87)*HZ);
    assert(shelf->x==p->x&&shelf->y==p->y&&item->tag.era<=(unsigned)s.epoch);
    const LLFoodProfile *profile=ll_food_resolve(&logbook.book,item,i+1,p->birth,
        activeContext->shore.generation[i],item->tag);
    assert(profile&&((item->tag.source==WEST&&profile->partA==900)||
                     (item->tag.source==EAST&&profile->partA==100)));
    return item;
}

static void depart(int i,int expired){
    Stock *shelf=logbook.pool+i;
    const Light *p=s.lights+i;
    assert(p->type&&p->type==shelf->type);
    assert(expired?s.tick==shelf->expires:s.tick<shelf->expires);
    if(p->type==1){
        const LLFoodItem *item=current(i);
        if(!expired&&item->tag.era<(unsigned)s.epoch)logbook.older++;
        if(shelf->pushes){
            if(expired)logbook.expired++;
            else logbook.eaten++;
        }
        shelf->item=(LLFoodItem){0};
    }
    Count *c=logbook.count+p->type;
    if(expired)c->expired++;
    else c->eaten++;
    shelf->type=0;
}

static float expected[HAB_COUNT],before;
static int meals;
static void before_meal(int actor,int i){
    current(i);
    Mote *a=s.life+actor;
    const Light *p=s.lights+i;
    assert(d2(a->x,a->y,p->x,p->y)<sq(rBody(a)+7));
    before=a->energy;
    // Compare the complete post-debit footprint on a disposable copy.
    static LLContext scratch;
    memcpy(scratch.state.fertility,s.fertility,sizeof expected);
    activeContext=&scratch;
    habitat_used(p->x,p->y,1);
    memcpy(expected,s.fertility,sizeof expected);
    activeContext=&world;
}

static void paid(int actor,int i,float ordinary,float value){
    const Mote *a=s.life+actor;
    assert(!memcmp(expected,s.fertility,sizeof expected));
    assert(value==mx(0,mn(ordinary,122-before))&&a->energy==mn(122,before+value));
    logbook.absorbed+=value;
    logbook.zero+=value==0;
    assert(shoreRecord==&frame&&frame.meals==meals++);
    depart(i,0);
}

static void check_tick(void){
    assert(meals==frame.meals);
    for(int k=0;k<frame.effects;k++){
        const LLShoreEffect *e=frame.effect+k;
        int i=e->light.slot-1;
        assert(i>=0&&i<FOOD&&(!k||frame.effect[k-1].light.slot<e->light.slot));
        Stock *shelf=logbook.pool+i;
        assert(e->fromX==shelf->x&&e->fromY==shelf->y);
        assert(e->toX!=e->fromX||e->toY!=e->fromY);
        LLShoreLight key;
        float x,y;
        assert(ll_shore_light(&world,i+1,&key,&x,&y));
        assert(key.slot==i+1&&key.born==e->light.born&&key.generation==e->light.generation);
        assert(x==e->toX&&y==e->toY);
        shelf->x=x;shelf->y=y;
        const LLFoodItem *item=current(i);
        assert(s.tick<shelf->expires);
        for(int j=0;j<meals;j++)assert(frame.meal[j].light.slot!=i+1);
        if(!shelf->pushes++){
            assert(item->originX==e->fromX&&item->originY==e->fromY);
            logbook.moved++;
        }
        logbook.moves++;
    }
    int stock[3]={0},moved=0;
    for(int i=0;i<FOOD;i++){
        const Stock *p=logbook.pool+i;
        assert(p->generation==world.shore.generation[i]&&p->type==s.lights[i].type);
        if(!p->type)continue;
        stock[p->type]++;
        assert(s.tick<p->expires&&p->x==s.lights[i].x&&p->y==s.lights[i].y);
        moved+=p->pushes>0;
    }
    for(int k=1;k<=2;k++){
        const Count *c=logbook.count+k;
        assert(c->attempts>=c->arrivals&&c->arrivals==stock[k]+c->eaten+c->expired);
    }
    assert(logbook.moved==moved+logbook.eaten+logbook.expired);
}

static void checkpoint(void){
    LLShoreHashes h;
    assert(ll_valid(&world)&&ll_shore_hashes(&world,&h));
    fprintf(stops,"%u,%u,%d,%u,%u,%u,%u,%u,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9f\n",
        world.seed,ll_rules(&world),s.tick,ll_hash(&world),ll_tide_hash(&world),ll_social_hash(&world),
        h.rules,h.body,h.lights,s.rng,s.epoch,s.n,s.births,s.deaths,s.serial,s.materials.grips,
        logbook.count[1].eaten,logbook.zero,logbook.moves,logbook.absorbed);
}

static void replay(unsigned seed){
    const unsigned rules=LL_RULE_BLUEPRINT;
    memset(&logbook,0,sizeof logbook);
    memset(&frame,0,sizeof frame);
    meals=0;
    assert(ll_food_open(&logbook.book,seed,rules,&mixed));
    assert(reference_begin(&plain,sizeof plain,seed,rules)&&ll_init_rules(&world,seed,rules));
    assert(!memcmp(&world,&plain,sizeof world));
    assert(logbook.count[1].arrivals==51&&logbook.count[2].arrivals==7);
    check_tick();
    for(int tick=1;tick<=9600;tick++){
        meals=0;
        reference_step(&plain);
        assert(ll_shore_step(&world,&frame)&&frame.scope.complete&&frame.scope.tick==tick);
        assert(frame.scope.seed==seed&&frame.scope.rules==rules&&frame.scope.epoch==s.epoch);
        assert(s.tick==tick&&!memcmp(&world,&plain,sizeof world));
        check_tick();
        if(tick==1920||tick==9600)checkpoint();
    }
    assert(logbook.moves&&logbook.expired);
    printf("PASS %u every tick, %d pushes of %d lights, %d expired, %d eaten, %d still present, "
           "%d meals from an earlier era\n",seed,logbook.moves,logbook.moved,logbook.expired,
           logbook.eaten,logbook.moved-logbook.expired-logbook.eaten,logbook.older);
}

int main(void){
    assert(!fopen_s(&stops,"Stops.csv","wb"));
    fputs("seed,rules,tick,hash,tideHash,socialHash,ruleHash,bodyHash,lightHash,rng,epoch,population,"
          "births,deaths,serial,grips,singles,zeroMeals,moves,singleEnergy\n",stops);
    replay(71001);replay(71038);replay(71013);
    assert(!ferror(stops)&&!fclose(stops));
    return 0;
}
