// A trace of the original allocation, debit, gain and removal sites.
// Run.ps1 compiles this copy separately from the plain native world.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../FoodCatalogue/Examples.h"
#include "../../LumenCore/Core/food_yield.h"
#ifdef NDEBUG
#error The meal pilot requires assertions
#endif
static void attempt(int type);
static void arrive(int i);
static void admit(int actor,int parent);
static void remove_actor(int actor,int last);
static void charge(int actor,float cost);
static void before_meal(int actor,int i);
static float marker(float ordinary);
static void paid(int actor,int i,float ordinary,float value);
static void depart(int i,int expired);
static int copying;
#define LL_LAB 1
#include "LumenCore.c"

__declspec(dllimport) int reference_begin(void *ctx,unsigned bytes,unsigned seed,unsigned rules);
__declspec(dllimport) void reference_step(void *ctx);

enum { MIX,ONE,TWIN,PATCH,REVERSE,EXTRA,MENUS };
typedef struct {
    int attempts,arrivals,expired,eaten;
} Count;
typedef struct {
    LLFoodItem item[MENUS];
    LLFoodTag live[MENUS];
    float x,y;
    int type,expires,pushes;
    int firstPush,lastPush,holder,reed,reedBorn,revision;
    unsigned generation;
} Stock;
typedef struct {
    LLFoodBook book[MENUS];
    Stock pool[FOOD];
    Count count[3];
    int moves,moved,expired,eaten,zero,older;
    double absorbed,grip,load;
} Trace;
static Trace logbook;
static LLContext world,plain;
static LLShoreTick frame;
static FILE *stops,*items,*supply,*swept;

static FILE *table(const char *path,const char *header){
    FILE *file=NULL;
    assert(!fopen_s(&file,path,"wb"));
    assert(fprintf(file,"%s\n",header)>0);
    return file;
}
static void finish(FILE *file){
    assert(!ferror(file)&&!fclose(file));
}

static void catalogues(unsigned seed,unsigned rules){
    LLFoodCatalogue hidden=mixed,reverse=patches;
    hidden.profile[0].partA=hidden.profile[1].partA=500;
    for(int k=0;k<reverse.sources;k++){
        uint16_t low=reverse.source[k].low;
        reverse.source[k].low=reverse.source[k].high;
        reverse.source[k].high=low;
    }
    const LLFoodCatalogue *menus[MENUS]={&mixed,&single,&hidden,&patches,&reverse,&three};
    for(int k=0;k<MENUS;k++)assert(ll_food_open(logbook.book+k,seed,rules,menus[k]));
}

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
    if(p->type==1)for(int k=0;k<MENUS;k++){
        assert(ll_food_assign(logbook.book+k,s.epoch,i+1,s.tick,shelf->generation,p->x,p->y,shelf->item+k));
        shelf->live[k]=shelf->item[k].tag;
    }
}

static unsigned fraction(int i,int menu){
    const Stock *shelf=logbook.pool+i;
    const Light *p=s.lights+i;
    const LLFoodItem *item=shelf->item+menu;
    assert(p->type==1&&shelf->type==1&&shelf->expires==(p->birth/HZ+87)*HZ);
    assert(shelf->x==p->x&&shelf->y==p->y&&item->tag.era<=(unsigned)s.epoch);
    const LLFoodProfile *profile=ll_food_resolve(logbook.book+menu,item,i+1,p->birth,
        activeContext->shore.generation[i],shelf->live[menu]);
    assert(profile);
    return profile->partA;
}

static const LLFoodItem *current(int i){
    const LLFoodItem *item=logbook.pool[i].item;
    unsigned part=fraction(i,MIX);
    assert((item->tag.source==WEST&&part==900)||(item->tag.source==EAST&&part==100));
    for(int k=1;k<MENUS;k++){
        fraction(i,k);
        assert(item[k].tag.era==item->tag.era&&item[k].originX==item->originX&&item[k].originY==item->originY);
    }
    return item;
}

static void record_item(int i,const char *exitKind){
    const Stock *shelf=logbook.pool+i;
    const LLFoodItem *item=current(i);
    fprintf(items,"%u,%u,%u,%u,%u,%.9g,%.9g,%d,%s,%d,%d,%.9g,%.9g",world.seed,item->tag.era,
        item->slot,item->born,item->generation,item->originX,item->originY,shelf->expires,
        exitKind,s.tick,shelf->pushes,shelf->x,shelf->y);
    for(int k=0;k<MENUS;k++)fprintf(items,",%u,%u",item[k].tag.source,item[k].tag.profile);
    fputc('\n',items);
    if(shelf->pushes)fprintf(swept,"%u,%u,%u,%u,%u,%u,%u,%.9g,%.9g,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%d,%s,%d\n",
        world.seed,item->tag.era,item->slot,item->born,item->generation,item->tag.source,item->tag.profile,
        item->originX,item->originY,shelf->firstPush,shelf->holder,shelf->reed,shelf->reedBorn,shelf->revision,
        shelf->lastPush,shelf->pushes,shelf->x,shelf->y,shelf->expires,exitKind,s.tick);
}

static void depart(int i,int expired){
    Stock *shelf=logbook.pool+i;
    const Light *p=s.lights+i;
    assert(p->type&&p->type==shelf->type);
    assert(expired?s.tick==shelf->expires:s.tick<shelf->expires);
    if(p->type==1){
        record_item(i,expired?"expired":"eaten");
        if(!expired&&shelf->item->tag.era<(unsigned)s.epoch)logbook.older++;
        if(shelf->pushes){
            if(expired)logbook.expired++;
            else logbook.eaten++;
        }
        memset(shelf->item,0,sizeof shelf->item);
        memset(shelf->live,0,sizeof shelf->live);
    }
    Count *c=logbook.count+p->type;
    if(expired)c->expired++;
    else c->eaten++;
    shelf->type=0;
}

#include "Copies.h"

static void check_tick(void){
    assert(meals==frame.meals);
    for(int i=0;i<MAX;i++)assert(actors[i].id==(i<s.n?s.life[i].id:0));
    for(int i=0;i<frame.efforts;i++){
        logbook.grip+=frame.effort[i].grip;
        logbook.load+=frame.effort[i].carry;
    }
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
            shelf->firstPush=s.tick;shelf->holder=e->holder;
            shelf->reed=e->reed.slot;shelf->reedBorn=e->reed.born;shelf->revision=e->revision;
            logbook.moved++;
        }
        shelf->lastPush=s.tick;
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
    fprintf(stops,"%u,%u,%d,%u,%u,%u,%u,%u,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9f,"
        "%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f\n",
        world.seed,ll_rules(&world),s.tick,ll_hash(&world),ll_tide_hash(&world),ll_social_hash(&world),
        h.rules,h.body,h.lights,s.rng,s.epoch,s.n,s.births,s.deaths,s.serial,s.materials.grips,
        logbook.count[1].eaten,logbook.zero,logbook.moves,logbook.absorbed,lab.solo+lab.paired,
        lab.given,lab.cost+lab.light,lab.light,logbook.grip,logbook.load,lab.cost);
}

static void replay(unsigned seed){
    const unsigned rules=LL_RULE_BLUEPRINT;
    memset(&logbook,0,sizeof logbook);
    memset(&frame,0,sizeof frame);
    memset(actors,0,sizeof actors);
    configure("active");
    meals=0;
    catalogues(seed,rules);
    assert(reference_begin(&plain,sizeof plain,seed,rules)&&ll_init_rules(&world,seed,rules));
    assert(!memcmp(&world,&plain,sizeof world));
    assert(logbook.count[1].arrivals==51&&logbook.count[2].arrivals==7);
    check_tick();
    /* TEST:pilot-initial */
    for(int tick=1;tick<=9600;tick++){
        meals=0;
        reference_step(&plain);
        assert(ll_shore_step(&world,&frame)&&frame.scope.complete&&frame.scope.tick==tick);
        assert(frame.scope.seed==seed&&frame.scope.rules==rules&&frame.scope.epoch==s.epoch);
        assert(s.tick==tick&&!memcmp(&world,&plain,sizeof world));
        check_tick();
        /* TEST:pilot-completed */
        if(tick==1920||tick==9600)checkpoint();
    }
    assert(logbook.moves&&logbook.expired);
    for(int i=0;i<FOOD;i++)if(s.lights[i].type==1)record_item(i,"stock");
    const Count *a=logbook.count+1,*b=logbook.count+2;
    fprintf(supply,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9f,%.9f,%.9f,%.9f\n",
        seed,a->attempts,a->attempts-a->arrivals,a->arrivals,a->expired,a->eaten,a->arrivals-a->expired-a->eaten,
        b->attempts,b->attempts-b->arrivals,b->arrivals,b->expired,b->eaten,b->arrivals-b->expired-b->eaten,
        logbook.moves,logbook.moved,logbook.older,lab.paired,lab.solo-logbook.absorbed,lab.taken,lab.drain);
    printf("PASS %u every tick, %d pushes of %d lights, %d expired, %d eaten, %d still present, "
           "%d meals from an earlier era\n",seed,logbook.moves,logbook.moved,logbook.expired,
           logbook.eaten,logbook.moved-logbook.expired-logbook.eaten,logbook.older);
}

int main(void){
    stops=table("Stops.csv","seed,rules,tick,hash,tideHash,socialHash,ruleHash,bodyHash,lightHash,rng,epoch,population,"
          "births,deaths,serial,grips,singles,zeroMeals,moves,singleEnergy,food,giftEnergy,cost,signalCost,allGrip,allLoad,movement");
    items=table("Items.csv","seed,created,slot,born,generation,originX,originY,expires,end,tick,pushes,x,y,"
          "mixedSource,mixedProfile,singleSource,singleProfile,hiddenSource,hiddenProfile,"
          "patchSource,patchProfile,reverseSource,reverseProfile,thirdSource,thirdProfile");
    supply=table("Supply.csv","seed,attempts,rejected,arrived,expired,eaten,stock,pairAttempts,pairRejected,pearls,"
          "pairExpired,pairEaten,pairStock,pushes,moved,earlierEra,pairEnergy,remains,taken,drain");
    swept=table("Swept.csv","seed,created,slot,born,generation,source,profile,originX,originY,firstPush,holder,reed,"
          "reedBorn,revision,lastPush,pushes,x,y,expires,end,tick");
    start_trials();
    replay(71001);replay(71038);replay(71013);
    end_trials();
    finish(stops);finish(items);finish(supply);finish(swept);
    printf("Native context %u, live tag %zu, allocation %zu, book %zu bytes\n",
        ll_size(),sizeof(LLFoodTag),sizeof(LLFoodAllocation),sizeof(LLFoodBook));
    return 0;
}
