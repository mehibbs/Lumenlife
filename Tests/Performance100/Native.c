// The paired batch runner calls two clean DLLs. Only the separate contact
// diagnostic below includes a private copy with the post-feeding hook.
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#ifdef NDEBUG
#error The native gate requires byte comparisons and assertions
#endif
static void paired_haul(void);
#include "Bridge/LumenCore.c"
#include "NativeApi.h"

__declspec(dllimport) const NativeApi *native97(void);
__declspec(dllimport) const NativeApi *native100(void);
__declspec(dllimport) int __stdcall QueryPerformanceCounter(long long *);
__declspec(dllimport) int __stdcall QueryPerformanceFrequency(long long *);
static double us;
static long long stamp(void){
    long long value;
    if(!us)return 0; // The fixture and discarded warm round never query a clock.
    assert(QueryPerformanceCounter(&value));
    return value;
}

enum { WARM=9600, COUNT=2160, END=WARM+COUNT, ROUNDS=8 };
enum { OLD_WILD, NEW_WILD, OLD_SOCIAL, NEW_SOCIAL, NEW_SHORE, ARMS };
static const char *name[ARMS]={"wild97","wild100","social97","social100","working"};
static const int mode[ARMS]={ORDINARY,ORDINARY,SOCIAL,SOCIAL,WORKING};
static const int pairs[][2]={{OLD_WILD,NEW_WILD},{OLD_SOCIAL,NEW_SOCIAL},{NEW_WILD,NEW_SHORE}};
static const NativeApi *api[ARMS];
typedef struct { LLContext ctx; LLHistory log; } Snapshot;
static Snapshot work,checkpoint;
static void start(Snapshot *p,int arm,int seed){
    // The older DLL writes only the old prefix. Require zero extension on
    // both legacy rules and compare every byte including the old padding.
    memset(p,0,sizeof *p);
    api[arm]->start(&p->ctx,&p->log,seed,mode[arm]);
}
static void equal(const Snapshot *a,const Snapshot *b){
    assert(!memcmp(&a->ctx,&b->ctx,sizeof a->ctx));
    assert(!memcmp(&a->log,&b->log,sizeof a->log));
}
static void advance_to(Snapshot *p,int arm,int target){
    assert(p->log.tick<=target&&p->log.tick==ll_tick(&p->ctx));
    api[arm]->history(&p->ctx,&p->log,target-p->log.tick);
    assert(p->log.tick==target&&ll_tick(&p->ctx)==target&&api[arm]->valid(&p->ctx));
}
static const char *fields="tick,rng,world,tide,memory,rules,body,lights,history";
static void hashes(FILE *file,int arm,Snapshot *p){
    LLContext *w=&p->ctx;
    LLShoreHashes extra;
    assert(api[arm]->valid(w)&&ll_shore_hashes(w,&extra));
    assert(ll_rules(w)==(mode[arm]==ORDINARY?LL_RULE_WILD:
                        mode[arm]==SOCIAL?LL_RULE_SOCIAL:LL_RULE_WORKING_SHORE_V1));
    assert(p->log.tick==w->state.tick&&p->log.epoch==w->state.epoch);
    fprintf(file,"%d,%u,%u,%u,%u,%u,%u,%u,%u\n",p->log.tick,w->state.rng,
        api[arm]->world(w),api[arm]->tide(w),api[arm]->social(w),
        extra.rules,extra.body,extra.lights,shore_hash(&p->log,sizeof p->log));
}
static int compare(const void *a,const void *b){
    double x=*(const double*)a,y=*(const double*)b;
    return (x>y)-(x<y);
}

// Same world, post-feeding light grid, grip and pre-haul poses. The two
// calls differ only in capture, resolution and application of reed sweeps.
// Discard the mat_finish-only branch every tick. Copying and checking are
// outside the two clocks. No accumulated population difference is possible.
static LLContext other;
static struct {
    int reverse,heldTicks,heldReeds,moved;
    long long ticks[2];
} contactCost;
static void paired_haul(void){
    int held=0;
    for(int i=0;i<s.n;i++)held+=!!s.life[i].holding;
    if(!held){materials_end();return;}
    contactCost.heldTicks++;
    contactCost.heldReeds+=held;
    LLContext *live=activeContext;
    other=*live;
    for(int k=0;k<2;k++){
        int on=k^contactCost.reverse;
        activeContext=on?live:&other;
        long long t=stamp();
        if(on)shore_end();else mat_finish();
        contactCost.ticks[on]+=stamp()-t;
    }
    activeContext=live;
    for(int i=0;i<FOOD;i++){
        const Light *p=s.lights+i;
        Light *q=other.state.lights+i;
        if(p->x==q->x&&p->y==q->y)continue;
        double dx=(double)p->x-q->x,dy=(double)p->y-q->y;
        assert(p->type==1&&live->shore.generation[i]&&dx*dx+dy*dy<=4.);
        q->x=p->x;q->y=p->y;
        contactCost.moved++;
    }
    assert(!memcmp(&other,live,sizeof other));
}
static void contacts(const Snapshot *from,const Snapshot *end,int reverse){
    memset(&contactCost,0,sizeof contactCost);
    contactCost.reverse=reverse;
    work=*from;
    ll_history_step(&work.ctx,&work.log,end->log.tick-from->log.tick);
    equal(&work,end);
}

static void window(FILE *file,int seed,int cell,int round,int order,int arm,
                   const Snapshot *from,const Snapshot *end){
    const NativeApi *core=api[arm];
    int batches=seed==91932?8:2,first=(round+cell)%2;
    double cost[2]={0};
    for(int i=0;i<2*batches;i++){
        int observe=(i+first)%2;
        work=*from;
        long long t=stamp();
        if(observe)core->history(&work.ctx,&work.log,COUNT);
        else core->raw(&work.ctx,COUNT);
        cost[observe]+=(stamp()-t)*us/(batches*COUNT);
        assert(!memcmp(&work.ctx,&end->ctx,sizeof work.ctx));
        if(observe)equal(&work,end);
    }
    // Match the 9.7 separate history tail pass and the 720 population
    // samples after the 90 warm frames. Also count every living body-tick.
    work=*from;
    int lo=MAX,hi=0,frame=91,bodies=0;
    double copyUs=0,replayUs=0,times[COUNT];
    for(int i=0;i<COUNT;i++){
        long long t=stamp();
        core->history(&work.ctx,&work.log,1);
        times[i]=(stamp()-t)*us;
        int n=work.ctx.state.n;
        bodies+=n;
        if(i+1==frame*8/3){
            if(n<lo)lo=n;
            if(n>hi)hi=n;
            frame++;
        }
        if(work.log.tick==END-240){
            t=stamp();
            memcpy(&checkpoint.ctx,&work.ctx,core->contextBytes);
            checkpoint.log=work.log;
            copyUs=(stamp()-t)*us;
        }
        if(work.log.tick==END-81){
            t=stamp();
            core->history(&checkpoint.ctx,&checkpoint.log,159);
            replayUs=(stamp()-t)*us;
            equal(&work,&checkpoint);
        }
    }
    assert(frame==811);
    equal(&work,end);
    if(!round)return;
    qsort(times,COUNT,sizeof *times,compare);
    fprintf(file,"%d,%d,%d,%d,%s,%d,%d,%.7f,%.7f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%d,%d,",
            seed,cell,round,order,name[arm],first,batches,cost[0],cost[1],copyUs,replayUs,
            times[COUNT/2],times[COUNT*95/100],times[COUNT*99/100],times[COUNT-1],lo,hi,bodies);
    hashes(file,arm,&work);
}

// The same storage serves the two windows and the independent long route.
static const int points[]={9600,28800,115040,115199,115200,116080};
enum { POINTS=sizeof points/sizeof *points };
static Snapshot route[ARMS][POINTS];
static void prepare(int seed,const int *ticks,int count){
    for(int arm=0;arm<ARMS;arm++){
        start(&work,arm,seed);
        start(&checkpoint,arm,seed);
        for(int i=0;i<count;i++){
            advance_to(&work,arm,ticks[i]);
            // Independent raw continuation, including the long route. No
            // history, observer callbacks or sampled time in this control.
            api[arm]->raw(&checkpoint.ctx,ticks[i]-ll_tick(&checkpoint.ctx));
            assert(!memcmp(&checkpoint.ctx,&work.ctx,sizeof work.ctx));
            route[arm][i]=work;
            if(arm==NEW_WILD||arm==NEW_SOCIAL)equal(&work,&route[arm-1][i]);
        }
    }
}
static void matrix(FILE *windows,FILE *held,int scene,double scale){
    const int ticks[]={WARM,END};
    int seed=scene?91638:91932;
    prepare(seed,ticks,2);
    for(int round=0;round<=ROUNDS;round++){
        us=round?scale:0;
        for(int cell=0;cell<3;cell++)for(int order=1;order<=2;order++){
            int arm=pairs[cell][(round+order+scene)%2];
            // Reference snapshots have shorter contexts. Never copy their
            // unused suffix as part of the measured checkpoint.
            memset(&checkpoint,0,sizeof checkpoint);
            window(windows,seed,cell,round,order,arm,&route[arm][0],&route[arm][1]);
        }
    }
    for(int round=0;round<=ROUNDS;round++){
        us=round?scale:0;
        contacts(&route[NEW_SHORE][0],&route[NEW_SHORE][1],(round+1+scene)%2);
        if(!round)continue;
        fprintf(held,"%d,%d,%d,%d,%d,%d,%.4f,%.4f,",seed,round,contactCost.reverse,
            contactCost.heldTicks,contactCost.heldReeds,contactCost.moved,
            contactCost.ticks[0]*us,contactCost.ticks[1]*us);
        hashes(held,NEW_SHORE,&work);
    }
}

// Native reconstruction only. No save envelopes, disk IO, ledger or drawing.
static void long_replay(FILE *file,int arm,int round,int order){
    const NativeApi *core=api[arm];
    const Snapshot *expected=route[arm];
    for(int i=0;i<=4;i+=4){
        long long t=stamp();
        start(&work,arm,709);
        core->history(&work.ctx,&work.log,points[i]);
        double elapsed=(stamp()-t)*us;
        equal(&work,expected+i);
        fprintf(file,"%d,%d,%s,restore,0,%.4f,",round,order,name[arm],elapsed);
        hashes(file,arm,&work);
    }
    for(int i=1;i<=8;i++){
        checkpoint=expected[2];
        long long t=stamp();
        core->history(&checkpoint.ctx,&checkpoint.log,159);
        double elapsed=(stamp()-t)*us;
        equal(&checkpoint,expected+3);
        fprintf(file,"%d,%d,%s,rewind,%d,%.4f,",round,order,name[arm],i,elapsed);
        hashes(file,arm,&checkpoint);
    }
    advance_to(&checkpoint,arm,116080);
    advance_to(&work,arm,116080);
    equal(&work,&checkpoint);
    equal(&work,expected+5);
    fprintf(file,"%d,%d,%s,continue,0,0,",round,order,name[arm]);
    hashes(file,arm,&work);
}
static FILE *output(const char *path,const char *prefix){
    FILE *file;
    assert(!fopen_s(&file,path,"w")&&file);
    fprintf(file,"%s,%s\n",prefix,fields);
    return file;
}
static void measure(void){
    long long hz;
    assert(QueryPerformanceFrequency(&hz)&&hz>0);
    double scale=1000000./hz;
    FILE *windows=output("Windows.csv","seed,cell,round,order,arm,historyFirst,batches,rawUs,historyUs,copyUs,replay159Us,p50Us,p95Us,p99Us,maxUs,min,max,bodies");
    FILE *held=output("Held.csv","seed,round,contactFirst,heldTicks,heldReeds,moved,baseUs,contactUs");
    for(int scene=0;scene<2;scene++)matrix(windows,held,scene,scale);
    assert(!ferror(windows)&&!fclose(windows)&&!ferror(held)&&!fclose(held));
    FILE *file=output("Replay.csv","round,order,arm,operation,repeat,us");
    prepare(709,points,POINTS);
    const int sequence[]={OLD_WILD,NEW_WILD,NEW_SHORE,OLD_SOCIAL,NEW_SOCIAL};
    us=scale;
    for(int round=1;round<=2;round++)for(int i=0;i<ARMS;i++)
        long_replay(file,sequence[round==1?i:ARMS-1-i],round,i+1);
    assert(!ferror(file)&&!fclose(file));
}
static void fixture(void){
    // No clock calls, benchmark seeds, measurement windows or long replay.
    const int ticks[]={277};
    prepare(709,ticks,1);
    assert(ll_hash(&route[OLD_WILD][0].ctx)==15181611u);
    assert(ll_hash(&route[OLD_SOCIAL][0].ctx)==1761443520u);
    Snapshot *before=&route[NEW_SHORE][0],*after=&route[NEW_SHORE][1];
    advance_to(before,NEW_SHORE,10868);
    *after=*before;
    advance_to(after,NEW_SHORE,10869);
    for(int order=0;order<2;order++){
        contacts(before,after,order);
        assert(contactCost.heldTicks==1&&contactCost.moved==1&&ll_hash(&work.ctx)==631505320u);
        assert(!contactCost.ticks[0]&&!contactCost.ticks[1]);
    }
    printf("PASS untimed 709, legacy prefixes and histories, held move in both orders, contexts %u/%u, history %zu\n",
           api[OLD_WILD]->contextBytes,api[NEW_WILD]->contextBytes,sizeof(LLHistory));
}
int main(int argc,char **argv){
    api[OLD_WILD]=api[OLD_SOCIAL]=native97();
    api[NEW_WILD]=api[NEW_SOCIAL]=api[NEW_SHORE]=native100();
    for(int arm=0;arm<ARMS;arm++){
        const NativeApi *core=api[arm];
        assert(core->worldBytes==sizeof(World)&&core->historyBytes==sizeof(LLHistory));
        assert(core->contextBytes==(core==api[OLD_WILD]?offsetof(LLContext,shore):sizeof(LLContext)));
    }
    if(argc==2&&!strcmp(argv[1],"check"))fixture();
    else if(argc==2&&!strcmp(argv[1],"measure"))measure();
    else return 2;
    return 0;
}
