// Two separately linked simulation DLLs supply measured calls. The copy
// compiled here has its own globals and supplies untimed reference states.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Bridge/LumenCore.c"
#include "../Performance100/NativeApi.h"
#ifdef NDEBUG
#error Native playback checks require assertions
#endif

__declspec(dllimport) const NativeApi *prior111(void);
__declspec(dllimport) const NativeApi *candidate112(void);
__declspec(dllimport) int __stdcall QueryPerformanceCounter(long long *);
__declspec(dllimport) int __stdcall QueryPerformanceFrequency(long long *);

enum {
    START_TICK=9600, TICKS=2160, REPLAY=159, ROUNDS=8, RING=32,
    MODES=6, FREE_CELL=5, BLUEPRINT_MODE=4, TASTE_MODE=5
};
static const unsigned seeds[]={91932,91638};
static const int rules[]={3,4,100,101,LL_RULE_BLUEPRINT,LL_RULE_TASTE};
_Static_assert(LL_RULE_TASTE==112&&LL_TASTE_ABI==112001,"Review the digestion contract");
_Static_assert(sizeof(World)==2607084&&sizeof(LLContext)==2837384&&sizeof(LLHistory)==53660,
               "Review the two native layouts before sharing any input");

static long long frequency;
static int timing;
static long long mark(void){
    long long value=0;
    if(timing)assert(QueryPerformanceCounter(&value));
    return value;
}
static double micros(long long ticks){
    assert(ticks>=0);
    return frequency?1000000.*ticks/frequency:0;
}
static unsigned checksum(const void *data,size_t bytes){
    const byte *p=data;
    unsigned hashValue=2166136261u;
    while(bytes--)hashValue=(hashValue^*p++)*16777619u;
    return hashValue;
}
static int held(const LLContext *ctx){
    int count=0;
    for(int i=0;i<ctx->state.n;i++)count+=ctx->state.life[i].holding>0;
    return count;
}

typedef struct {LLContext ctx; LLHistory log;} Snapshot;
_Static_assert(sizeof(Snapshot)==sizeof(LLContext)+sizeof(LLHistory),"No implicit stamp padding");
static Snapshot work,copy;
static LLShoreTick shoreBill;
static LLTasteTick tasteBill;
static LLTasteFrame frame;

static unsigned read_frame(const LLContext *ctx){
    memset(&frame,0,sizeof frame);
    assert(ll_taste_frame(ctx,&frame));
    assert(frame.version==LL_TASTE_ABI&&frame.rules==LL_RULE_TASTE&&frame.seed==ctx->seed);
    assert(frame.tick==ctx->state.tick&&frame.epoch==ctx->state.epoch&&frame.count==ctx->state.n);
    for(int i=0;i<frame.count;i++){
        const LLTasteActor *actor=frame.actors+i;
        assert(actor->id==ctx->state.life[i].id&&actor->birth==ctx->state.life[i].birth);
        assert(abs(actor->units)<=LL_TASTE_UNITS&&abs(actor->parentUnits)<=LL_TASTE_UNITS);
    }
    int foods=0;
    for(int i=0;i<FOOD;i++)if(ctx->state.lights[i].type){
        const LLTasteFood *food=frame.food+foods++;
        assert(food->slot==i+1&&food->born==ctx->state.lights[i].birth);
        assert(food->generation==ctx->shore.generation[i]);
        if(ctx->state.lights[i].type==1){
            assert((food->profile==LL_TASTE_FLECK&&food->partA==900)||
                   (food->profile==LL_TASTE_GRAIN&&food->partA==100));
        }else assert(!food->profile&&!food->source&&!food->partA);
    }
    assert(foods==frame.numFood);
    return checksum(&frame,sizeof frame);
}

static void check_offer(LLContext *ctx,const LLTasteMeal *meal){
    LLContext *saved=activeContext;
    activeContext=ctx;
    float h=elevation(meal->x,meal->y)-coast();
    float habitat=h< -24?1+.24f*darkness():h<=8?1.16f:h<=32?1.09f:.94f;
    float gross=h>0?(frontier()?15.f:13.f):10.f;
    activeContext=saved;
    float expected;
    assert(ll_food_offer(&expected,LL_FOOD_YIELD_VERSION,gross*habitat,meal->ordinary,
                         meal->food.partA,meal->units,.5f));
    assert(expected==meal->offered);
}

// Observe grants outside all brackets. The ordinary and social controls
// have no public shore observer, so attach the same meal sink here only.
static int observe(LLContext *ctx,int rule){
    int before=ctx->state.tick;
    int changed=0;
    if(rule==LL_RULE_TASTE){
        assert(ll_taste_step(ctx,&tasteBill,&shoreBill));
        assert(tasteBill.scope.complete&&tasteBill.scope.tick==before+1);
        assert(tasteBill.meals==shoreBill.meals);
        for(int i=0;i<tasteBill.meals;i++){
            const LLTasteMeal *meal=tasteBill.meal+i;
            const LLShoreMeal *paid=shoreBill.meal+i;
            assert(meal->id==paid->eater&&meal->absorbed==paid->absorbed);
            assert(meal->food.slot==paid->light.slot&&meal->food.born==paid->light.born);
            assert(meal->food.generation==paid->light.generation);
            check_offer(ctx,meal);
            changed+=meal->offered!=meal->ordinary;
        }
    }else if(rule>=100){
        assert(ll_shore_step(ctx,&shoreBill));
    }else{
        assert(!shoreRecord);
        shore_clear_record(&shoreBill);
        shoreRecord=&shoreBill;
        ll_step(ctx,1);
        shoreRecord=NULL;
    }
    if(rule>=100)assert(shoreBill.scope.complete&&shoreBill.scope.tick==before+1);
    assert(ctx->state.tick==before+1);
    return changed;
}

typedef struct {
    int min,max,bodies,holds,decisions,nonzero,diet,buds,growthEdits,dietEdits;
    int contacts,grants,pushes,changed,mealTicks,changedTicks;
    int gains,losses,capped,masked;
} Counts;
typedef struct {
    Snapshot from,to;
    Counts counts;
    unsigned opening,stamp,replayed,final;
} Window;
static Window windows[MODES];

static void tally(Counts *c,LLContext *ctx,int rule){
    const World *w=&ctx->state;
    int serial=w->serial;
    int incoming=!w->n&&w->tick+1>=w->wipe;
    for(int i=0;i<w->n;i++)c->decisions+=w->life[i].think<=w->tick+1;
    int changed=observe(ctx,rule);
    if(rule==LL_RULE_TASTE)read_frame(ctx);
    c->bodies+=w->n;
    c->holds+=held(ctx);
    for(int i=0;i<w->n;i++){
        const Mote *a=w->life+i;
        if(incoming&&!a->parent)c->decisions+=a->neural[0]>0;
        int bud=a->id>serial&&a->parent>0;
        c->buds+=bud;
        c->nonzero+=ctx->blueprint.gene[i].units!=0;
        c->growthEdits+=bud&&ctx->blueprint.gene[i].delta!=0;
        if(rule==LL_RULE_TASTE){
            const LLTasteActor *actor=frame.actors+i;
            c->diet+=actor->units!=0;
            c->dietEdits+=bud&&actor->units!=actor->parentUnits;
        }
    }
    c->contacts+=shoreBill.meals;
    c->mealTicks+=shoreBill.meals>0;
    for(int i=0;i<shoreBill.meals;i++)c->grants+=shoreBill.meal[i].absorbed>0;
    c->pushes+=shoreBill.effects;
    c->changed+=changed;
    c->changedTicks+=changed>0;
    // Match at the same pre-meal energy. A different offer can produce
    // identical credit, including a nonzero grant to a nearly full eater.
    if(rule==LL_RULE_TASTE)for(int i=0;i<tasteBill.meals;i++){
        const LLTasteMeal *meal=tasteBill.meal+i;
        float room=mx(0.f,122.f-meal->before);
        float ordinary=mn(room,meal->ordinary);
        assert(meal->absorbed==mn(room,meal->offered));
        c->gains+=meal->absorbed>ordinary;
        c->losses+=meal->absorbed<ordinary;
        c->capped+=meal->absorbed<meal->offered;
        c->masked+=meal->offered!=meal->ordinary&&meal->absorbed==ordinary;
    }
    assert(c->changed==c->gains+c->losses+c->masked);
}

static void prepare(unsigned seed,int first,int count){
    for(int mode=0;mode<MODES;mode++){
        int rule=rules[mode];
        Window *w=windows+mode;
        memset(w,0,sizeof *w);
        assert(ll_init_rules(&w->from.ctx,seed,rule));
        ll_history_init(&w->from.ctx,&w->from.log);
        ll_history_step(&w->from.ctx,&w->from.log,first);
        assert(ll_rules(&w->from.ctx)==(unsigned)rule&&w->from.log.tick==first);
        w->opening=checksum(&w->from,sizeof w->from);
        // Check each exported DLL from its own initialization, independently
        // of replaying a precomputed stamp. The older DLL has no rule 112.
        for(int v=mode==TASTE_MODE?1:0;v<2;v++){
            const NativeApi *api=v?candidate112():prior111();
            assert(api->contextBytes==sizeof(LLContext)&&api->worldBytes==sizeof(World));
            assert(api->historyBytes==sizeof(LLHistory));
            api->start(&work.ctx,&work.log,seed,rule);
            api->history(&work.ctx,&work.log,first);
            assert(api->valid(&work.ctx)&&!memcmp(&work,&w->from,sizeof work));
        }
        w->to=w->from;
        copy=w->from;
        int draw=91;
        w->counts.min=MAX;
        for(int i=1;i<=count;i++){
            tally(&w->counts,&copy.ctx,rule);
            ll_history_step(&w->to.ctx,&w->to.log,1);
            assert(w->to.log.tick==first+i);
            assert(!memcmp(&copy.ctx,&w->to.ctx,sizeof copy.ctx));
            if(i==draw*8/3){
                int pop=copy.ctx.state.n;
                if(pop<w->counts.min)w->counts.min=pop;
                if(pop>w->counts.max)w->counts.max=pop;
                draw++;
            }
            if(i==count-240)w->stamp=checksum(&w->to,sizeof w->to);
            if(i==count-240+REPLAY)w->replayed=checksum(&w->to,sizeof w->to);
        }
        assert(draw>91&&(count!=TICKS||draw==811));
        w->final=checksum(&w->to,sizeof w->to);
    }
}

static void emit_checks(const Window *w){
    const LLContext *ctx=&work.ctx;
    LLShoreHashes hashes;
    unsigned blueprint,taste;
    assert(ll_shore_hashes(ctx,&hashes)&&ll_blueprint_hash(ctx,&blueprint)&&ll_taste_hash(ctx,&taste));
    assert(blueprint==(blueprint_rule(ctx->shore.rules)?checksum(&ctx->blueprint,sizeof ctx->blueprint):0));
    assert((taste!=0)==(ctx->shore.rules==LL_RULE_TASTE));
    if(taste)assert(taste==checksum(&ctx->social.taste,sizeof(TasteState)));
    unsigned frameHash=taste?read_frame(ctx):0;
    const Counts *c=&w->counts;
    printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,",
        c->min,c->max,c->bodies,c->holds,c->decisions,c->nonzero,c->diet,c->buds,c->growthEdits,c->dietEdits,
        c->contacts,c->grants,c->pushes,c->changed,c->mealTicks,c->changedTicks);
    printf("%d,%d,%d,%d,",c->gains,c->losses,c->capped,c->masked);
    printf("%u,%u,%u,%u,%d,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
        w->opening,w->stamp,w->replayed,w->final,work.log.tick,ctx->state.rng,ll_hash(ctx),ll_tide_hash(ctx),
        ll_social_hash(ctx),hashes.rules,hashes.body,hashes.lights,blueprint,checksum(&work.log,sizeof work.log),
        taste,frameHash);
}

static int compare_times(const void *left,const void *right){
    double a=*(const double*)left,b=*(const double*)right;
    return (a>b)-(a<b);
}

static void run_window(int cell,int arm,int round,int order,int count,int batches){
    int mode=cell==FREE_CELL?(arm?TASTE_MODE:BLUEPRINT_MODE):cell;
    int prior=cell<FREE_CELL&&!arm;
    const NativeApi *api=prior?prior111():candidate112();
    const Window *w=windows+mode;
    int historyFirst=(cell+round)%2;
    double cost[2]={0},individual[TICKS],copyUs=0,replayUs=0;
    for(int i=0;i<2*batches;i++){
        int history=(i+historyFirst)%2;
        work=w->from;
        long long begin=mark();
        if(history)api->history(&work.ctx,&work.log,count);
        else api->raw(&work.ctx,count);
        cost[history]+=micros(mark()-begin)/count/batches;
        assert(!memcmp(&work.ctx,&w->to.ctx,sizeof work.ctx));
        if(history)assert(!memcmp(&work.log,&w->to.log,sizeof work.log));
    }
    work=w->from;
    memset(&copy,0,sizeof copy);
    for(int i=1;i<=count;i++){
        long long begin=mark();
        api->history(&work.ctx,&work.log,1);
        individual[i-1]=micros(mark()-begin);
        if(i==count-240){
            begin=mark();
            memcpy(&copy.ctx,&work.ctx,api->contextBytes);
            copy.log=work.log;
            copyUs=micros(mark()-begin);
            assert(checksum(&copy,sizeof copy)==w->stamp);
        }
        if(i==count-240+REPLAY){
            begin=mark();
            api->history(&copy.ctx,&copy.log,REPLAY);
            replayUs=micros(mark()-begin);
            assert(!memcmp(&copy,&work,sizeof work)&&checksum(&copy,sizeof copy)==w->replayed);
        }
    }
    assert(!memcmp(&work,&w->to,sizeof work)&&api->valid(&work.ctx));
    if(!round)return;
    qsort(individual,count,sizeof *individual,compare_times);
    unsigned stamp=api->contextBytes+api->historyBytes;
    printf("%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%u,%u,%u,%u,%u,",
        work.ctx.seed,round,cell,order,arm,prior?111:112,rules[mode],count,batches,historyFirst,
        api->worldBytes,api->contextBytes,api->historyBytes,stamp,stamp*RING);
    printf("%.6f,%.6f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,",
        cost[0],cost[1],copyUs,replayUs,individual[count/2],individual[count*95/100],
        individual[count*99/100],individual[count-1]);
    emit_checks(w);
}

static void run_windows(int smoke){
    puts("seed,round,cell,order,arm,version,rule,count,batches,historyFirst,worldBytes,contextBytes,historyBytes,stampBytes,ringBytes,"
         "rawUs,historyUs,copyUs,replay159Us,p50Us,p95Us,p99Us,maxUs,min,max,bodies,holds,decisions,nonzero,"
         "diet,buds,growthEdits,dietEdits,contacts,grants,pushes,changed,mealTicks,changedTicks,gain,loss,capped,masked,"
         "opening,stamp,replay,final,"
         "tick,rng,world,tide,memory,rules,body,lights,blueprint,history,taste,frame");
    for(int scene=0;scene<2;scene++){
        int count=smoke?256:TICKS;
        prepare(seeds[scene],smoke?160:START_TICK,count);
        for(int round=0;round<=(smoke?2:ROUNDS);round++){
            timing=!smoke&&round;
            for(int cell=0;cell<=FREE_CELL;cell++)for(int order=1;order<=2;order++)
                run_window(cell,(round+order+scene)%2,round,order,count,smoke?1:scene?2:8);
        }
    }
}

// One historical control reaches the working shore. The short paired
// windows end before there can be a reed sweep. Check the observer's
// counters against independent meal records outside the benchmark.
static void check_observer(void){
    Counts totals={0};
    const NativeApi *api=candidate112();
    assert(ll_init_rules(&work.ctx,71038,LL_RULE_TASTE));
    api->start(&copy.ctx,&copy.log,71038,LL_RULE_TASTE);
    puts("seed,tick,hash,tide,rng,liveBlueprint,taste,decisions,changes,eaten,grants,pushes,changed,gain,loss,capped,masked");
    for(int tick=1;tick<=START_TICK;tick++){
        tally(&totals,&work.ctx,LL_RULE_TASTE);
        if(tick!=1920&&tick!=START_TICK)continue;
        api->history(&copy.ctx,&copy.log,tick-copy.log.tick);
        assert(copy.log.tick==tick&&!memcmp(&work.ctx,&copy.ctx,sizeof work.ctx));
        unsigned blueprint,taste;
        assert(ll_valid(&work.ctx)&&ll_blueprint_hash(&work.ctx,&blueprint)&&ll_taste_hash(&work.ctx,&taste));
        printf("71038,%d,%u,%u,%u,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",tick,ll_hash(&work.ctx),
            ll_tide_hash(&work.ctx),work.ctx.state.rng,blueprint,taste,totals.decisions,totals.dietEdits,
            totals.contacts,totals.grants,totals.pushes,totals.changed,totals.gains,totals.losses,totals.capped,totals.masked);
    }
}

#include "Matched.inc"

int main(int argc,char **argv){
    if(argc!=2)return 2;
    if(!strcmp(argv[1],"observer")){
        check_observer();
        assert(!timing&&!frequency);
        return ferror(stdout)!=0;
    }
    int smoke=!strcmp(argv[1],"smoke")||!strcmp(argv[1],"fixture");
    if(!smoke){
        if(strcmp(argv[1],"windows")&&strcmp(argv[1],"matched"))return 2;
        assert(QueryPerformanceFrequency(&frequency)&&frequency>0);
    }
    if(!strcmp(argv[1],"smoke")||!strcmp(argv[1],"windows"))run_windows(smoke);
    else run_matched(smoke);
    if(smoke)assert(!timing&&!frequency);
    return ferror(stdout)!=0;
}
