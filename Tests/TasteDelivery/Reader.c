// Native launch reference only. As in BlueprintPerformance, compile
// the same export twice to give the direct and framed readers separate
// active contexts, spatial indexes and other transient state.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Bridge/LumenCore.c"
#include "../Performance100/NativeApi.h"
#include "../Performance100/LiveTrace.h"
#ifdef NDEBUG
#error Launch references require assertions
#endif

__declspec(dllimport) const NativeApi *candidate112(void);
typedef struct { LLContext ctx; LLHistory log; } Snapshot;
enum { START_TICK=9600, SPAN=2160, MAX_TICK=116080 };
static Snapshot direct,opening,framed,stops[4];
static LLShoreTick shore;
static LLTasteTick taste;

static void agree(const Snapshot *a,const Snapshot *b){
    assert(!memcmp(a,b,sizeof *a));
}

static void begin(unsigned seed,int rule,int first){
    const NativeApi *api=candidate112();
    assert(api->contextBytes==sizeof(LLContext)&&api->worldBytes==sizeof(World));
    assert(api->historyBytes==sizeof(LLHistory));
    memset(&direct,0,sizeof direct);
    memset(&opening,0,sizeof opening);
    assert(ll_init_rules(&direct.ctx,seed,rule));
    ll_history_init(&direct.ctx,&direct.log);
    api->start(&opening.ctx,&opening.log,seed,rule);
    agree(&direct,&opening);
    for(int i=0;i<first;i+=137)ll_history_step(&direct.ctx,&direct.log,first-i<137?first-i:137);
    if(first)api->history(&opening.ctx,&opening.log,first);
    assert(api->valid(&opening.ctx)&&ll_valid(&direct.ctx)&&ll_rules(&direct.ctx)==(unsigned)rule);
    assert(direct.log.tick==first&&ll_tick(&opening.ctx)==first);
    agree(&direct,&opening);
}

static void hashes(FILE *out,const Snapshot *p){
    LLShoreHashes h;
    unsigned gene,food;
    const LLContext *c=&p->ctx;
    assert(ll_shore_hashes(c,&h)&&ll_blueprint_hash(c,&gene)&&ll_taste_hash(c,&food));
    assert(ll_tick(c)==p->log.tick&&gene&&(ll_rules(c)==LL_RULE_TASTE?food!=0:food==0));
    fprintf(out,"%u,%u,%u,%u,%u,%u,%u,%u,%u\n",ll_hash(c),ll_tide_hash(c),ll_social_hash(c),
        h.rules,h.body,h.lights,gene,food,shore_hash(&p->log,sizeof p->log));
}

static void launch(FILE *initial,unsigned seed,int rule,int first){
    const NativeApi *api=candidate112();
    const int quarters[]={1,4,12,40};
    const char *rates[]={"0.25","1","3","10"};
    const char *mode=rule==LL_RULE_TASTE?"Taste":"Blueprint";
    int population[SPAN+1];
    begin(seed,rule,first);
    const World *w=&opening.ctx.state;
    fprintf(initial,"%u,%s,%d,%d,%d,%u,",seed,mode,w->tick,w->n,w->serial,w->rng);
    hashes(initial,&opening);
    population[0]=w->n;
    int next=0;
    for(int i=1;i<=SPAN;i++){
        ll_history_step(&direct.ctx,&direct.log,1);
        assert(direct.log.tick==first+i);
        population[i]=direct.ctx.state.n;
        if(i==54*quarters[next])stops[next++]=direct;
    }
    assert(next==4);
    for(int rate=0;rate<4;rate++){
        double cursor=first;
        int low=MAX,high=0;
        framed=opening;
        for(int draw=1;draw<=810;draw++){
            cursor+=(1.f/60.f)*16.*(quarters[rate]/4.);
            int due=(int)cursor-framed.log.tick;
            if(due)api->history(&framed.ctx,&framed.log,due);
            int at=draw*quarters[rate]/15;
            assert(framed.log.tick==first+at&&framed.ctx.state.n==population[at]);
            if(draw<=90)continue;
            if(low>population[at])low=population[at];
            if(high<population[at])high=population[at];
        }
        agree(&framed,stops+rate);
        assert(api->valid(&framed.ctx)&&ll_valid(&framed.ctx));
        printf("%u,%s,%s,%d,%d,%d,%u,",seed,mode,rates[rate],framed.log.tick,low,high,framed.ctx.state.rng);
        hashes(stdout,&framed);
    }
}

#define HASHES "world,tide,memory,rules,body,lights,blueprint,taste,history"
static void endpoints(int smoke){
    const unsigned seeds[]={91932,91638};
    FILE *initial=NULL;
    assert(!fopen_s(&initial,smoke?"SmokeOpenings.csv":"Openings.csv","wb"));
    fputs("seed,mode,tick,pop,lives,rng," HASHES "\n",initial);
    puts("seed,mode,speed,tick,min,max,rng," HASHES);
    for(int scene=0;scene<(smoke?1:2);scene++){
        unsigned seed=smoke?71038:seeds[scene];
        launch(initial,seed,LL_RULE_BLUEPRINT,smoke?0:START_TICK);
        launch(initial,seed,LL_RULE_TASTE,smoke?0:START_TICK);
    }
    assert(!ferror(initial)&&!fclose(initial));
}

static void sample(const Live100Counts *counter,int full){
    const World *w=&direct.ctx.state;
    int held=0;
    for(int i=0;i<w->n;i++)held+=w->life[i].holding>0;
    printf("%d,%d,%d,%u,%u,%u,%d,%d,%d,%d,",w->tick,w->n,w->serial,w->rng,
        counter->decisions,counter->sequence,held,shore.hauls,shore.effects,shore.meals);
    if(full)hashes(stdout,&direct);
    else puts(",,,,,,,,");
}

static void live(unsigned seed,int first,int last,int save1,int save2){
    const NativeApi *api=candidate112();
    Live100Counts counter={0,0,2166136261u};
    begin(seed,LL_RULE_TASTE,first);
    puts("tick,pop,lives,rng,decisions,sequence,held,hauls,effects,meals," HASHES);
    sample(&counter,1);
    framed=opening;
    const World *w=&direct.ctx.state;
    for(int tick=first+1;tick<=last;tick++){
        // The live hook sees completed decisions. The reader counts due
        // decisions in pre-move slot order. Replacement founders alone can
        // act on their admission tick. Ordinary buds enter after movement.
        int incoming=!w->n&&tick>=w->wipe;
        for(int i=0;i<w->n;i++){
            const Mote *a=w->life+i;
            if(a->think<=tick)live100_choice(&counter,tick,a->id,(unsigned)a->neural[0]+1);
        }
        api->history(&direct.ctx,&direct.log,1);
        assert(w->tick==tick&&direct.log.tick==tick);
        if(incoming)for(int i=0;i<w->n;i++){
            const Mote *a=w->life+i;
            if(!a->parent&&a->neural[0]){
                assert(a->neural[0]==1);
                live100_choice(&counter,tick,a->id,1);
            }
        }
        assert(ll_taste_step(&framed.ctx,&taste,&shore)&&taste.scope.complete&&shore.scope.complete);
        assert(shore.scope.tick==tick&&taste.scope.tick==tick&&taste.meals==shore.meals);
        assert(framed.ctx.state.n==w->n&&framed.ctx.state.rng==w->rng&&framed.ctx.state.serial==w->serial);
        const int full=tick==last||tick==save1||tick==save2;
        if(full||!(tick%160))assert(!memcmp(&direct.ctx,&framed.ctx,sizeof direct.ctx));
        sample(&counter,full);
    }
    ll_history_step(&opening.ctx,&opening.log,last-first);
    agree(&direct,&opening);
}

static int tick_arg(const char *arg){
    char *end=NULL;
    long t=strtol(arg,&end,10);
    if(*end||t<=START_TICK||t>MAX_TICK)return 0;
    return (int)t;
}
int main(int argc,char **argv){
    if(argc==2&&!strcmp(argv[1],"smoke"))endpoints(1);
    else if(argc==2&&!strcmp(argv[1],"trace"))live(71038,980,1020,0,0);
    else if(argc==2&&!strcmp(argv[1],"endpoints"))endpoints(0);
    else if((argc==3||argc==5)&&!strcmp(argv[1],"live")){
        int last=tick_arg(argv[2]);
        int a=argc==5?tick_arg(argv[3]):0;
        int b=argc==5?tick_arg(argv[4]):0;
        if(!last||(argc==5&&(!a||a>=b||b>last)))return 2;
        live(91638,START_TICK,last,a,b);
    }else return 2;
    return ferror(stdout)!=0;
}
