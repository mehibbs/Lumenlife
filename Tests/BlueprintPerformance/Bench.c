// Only the two explicit measurement modes enable the counter. An untimed
// smoke still executes the copy, replay, validation and both call orders.
#include "Checkpoints.h"
__declspec(dllimport) int __stdcall QueryPerformanceCounter(long long *);
__declspec(dllimport) int __stdcall QueryPerformanceFrequency(long long *);
static long long frequency;
static int timing;
static long long mark(void){
    long long t=0;
    if(timing)assert(QueryPerformanceCounter(&t));
    return t;
}
static double micros(long long delta){
    assert(delta>=0);
    return frequency?1000000.*delta/frequency:0;
}
enum { MODES=7, PAIRS=8, ROUNDS=8, POSES=6 };
static const int rules[MODES]={3,4,100,101,11001,11002,110};
// First four cells hold the rule fixed across revisions. In the last two
// the freely evolving populations may differ. Keep their work counts.
static const int pairs[PAIRS][2]={{0,0},{1,1},{2,2},{3,3},{2,4},{4,5},{5,6},{2,6}};
static const NativeApi *core(int cell,int arm){
    return cell<4&&!arm?prior106():candidate110();
}
static Snapshot from[MODES],to[MODES],work,copy;

static void physics(const Snapshot *a,const Snapshot *b){
    const size_t extra=offsetof(LLContext,shore)+sizeof(unsigned);
    assert(!memcmp(a,b,offsetof(LLContext,shore)));
    assert(!memcmp((const byte*)a+extra,(const byte*)b+extra,PRIOR-extra));
    assert(!memcmp(&a->log,&b->log,sizeof a->log));
}
static void prepare(unsigned seed,int first,int count){
    for(int mode=0;mode<MODES;mode++){
        int rule=rules[mode];
        // Independent reference in the executable, not a timed DLL. The
        // shorter legacy DLL always receives a zero-padded allocation.
        assert(ll_init_rules(&work.ctx,seed,rule));
        ll_history_init(&work.ctx,&work.log);
        ll_history_step(&work.ctx,&work.log,first);
        from[mode]=work;
        ll_history_step(&work.ctx,&work.log,count);
        to[mode]=work;
        for(int v=mode<4?0:1;v<2;v++){
            const NativeApi *api=v?candidate110():prior106();
            start(api,&work,seed,rule);
            copy=work;
            for(int stop=0;stop<2;stop++){
                int ticks=stop?count:first;
                api->history(&work.ctx,&work.log,ticks);
                api->raw(&copy.ctx,ticks);
                assert(!memcmp(&copy.ctx,&work.ctx,sizeof work.ctx)&&api->valid(&work.ctx));
                same(&work,stop?&to[mode]:&from[mode]);
            }
        }
        if(mode==4||mode==5){
            physics(&from[mode],&from[2]);
            physics(&to[mode],&to[2]);
        }
    }
}

static int compare(const void *left,const void *right){
    double a=*(const double*)left,b=*(const double*)right;
    return (a>b)-(a<b);
}
static void window(int cell,int arm,int round,int order,int count,int batches){
    int mode=pairs[cell][arm],historyFirst=(cell+round)%2;
    const NativeApi *api=core(cell,arm);
    double cost[2]={0},individual[COUNT],copyUs=0,replayUs=0;
    for(int i=0;i<2*batches;i++){
        int history=(i+historyFirst)%2;
        work=from[mode];
        long long t=mark();
        if(history)api->history(&work.ctx,&work.log,count);
        else api->raw(&work.ctx,count);
        cost[history]+=micros(mark()-t)/count/batches;
        assert(!memcmp(&work.ctx,&to[mode].ctx,sizeof work.ctx));
        if(history)same(&work,&to[mode]);
    }
    work=from[mode];
    memset(&copy,0,sizeof copy);
    int frame=91,lo=MAX,hi=0,bodies=0,holds=0,decisions=0,changed=0;
    for(int i=1;i<=count;i++){
        const World *w=&work.ctx.state;
        int incoming=!w->n&&w->tick+1>=w->wipe;
        for(int k=0;k<w->n;k++)decisions+=w->life[k].think<=w->tick+1;
        long long t=mark();
        api->history(&work.ctx,&work.log,1);
        individual[i-1]=micros(mark()-t);
        bodies+=w->n;
        holds+=held(&work.ctx);
        for(int k=0;k<w->n;k++){
            if(incoming&&!w->life[k].parent)decisions+=w->life[k].neural[0]>0;
            changed+=work.ctx.blueprint.gene[k].units!=0;
        }
        if(i==frame*8/3){
            if(w->n<lo)lo=w->n;
            if(w->n>hi)hi=w->n;
            frame++;
        }
        if(i==count-240){
            t=mark();
            memcpy(&copy.ctx,&work.ctx,api->contextBytes);
            copy.log=work.log;
            copyUs=micros(mark()-t);
        }
        if(i==count-240+REPLAY){
            t=mark();
            api->history(&copy.ctx,&copy.log,REPLAY);
            replayUs=micros(mark()-t);
            same(&copy,&work);
        }
    }
    assert(frame>91&&(count!=COUNT||frame==811));
    same(&work,&to[mode]);
    if(!round)return;
    qsort(individual,count,sizeof *individual,compare);
    unsigned stamp=api->contextBytes+api->historyBytes;
    printf("%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%u,%u,%u,%u,%u,",
        work.ctx.seed,round,cell,order,arm,api==prior106()?106:110,rules[mode],count,batches,historyFirst,
        api->worldBytes,api->contextBytes,api->historyBytes,stamp,stamp*RING);
    printf("%.6f,%.6f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%d,%d,%d,%d,%d,%d,%u,",
        cost[0],cost[1],copyUs,replayUs,individual[count/2],individual[count*95/100],
        individual[count*99/100],individual[count-1],lo,hi,bodies,holds,decisions,changed,
        work.log.tick,work.ctx.state.rng);
    hashes(&work);
    puts("");
}
static void windows(int smoke){
    puts("seed,round,cell,order,arm,version,rule,count,batches,historyFirst,worldBytes,contextBytes,historyBytes,stampBytes,ringBytes,"
         "rawUs,historyUs,copyUs,replay159Us,p50Us,p95Us,p99Us,maxUs,min,max,bodies,holds,decisions,nonzero,tick,rng,"
         "world,tide,memory,rules,body,lights,blueprint,history");
    for(int scene=0;scene<2;scene++){
        int count=smoke?256:COUNT;
        prepare(seeds[scene],smoke?160:WARM,count);
        for(int round=0;round<=(smoke?2:ROUNDS);round++){
            timing=!smoke&&round;
            for(int cell=0;cell<PAIRS;cell++)for(int order=1;order<=2;order++)
                window(cell,(round+order+scene)%2,round,order,count,smoke?1:scene?2:8);
        }
    }
}

// Matched single steps start from the same actor slots, neural state, food,
// material poses, RNG and genealogy. Only the test copy loses the binding.
static LLContext pose[2],after[2],source;
static void detach(LLContext *c){
    for(int i=0;i<c->state.n;i++){
        Mote *a=c->state.life+i;
        if(!a->holding)continue;
        LLFrond *r=c->state.materials.pieces+a->holding-1;
        assert(r->owner==a->id);
        r->owner=a->holding=0;
        r->slipX=r->slipY=r->torque=0;
        if(c->shore.rules==101)c->shore.pair[i]=0;
    }
}
typedef void (*Step)(void *,int);
static void empty(void *ctx,int ticks){(void)ctx;(void)ticks;}
__declspec(noinline) static long long sample(Step operation,int arm){
    work.ctx=pose[arm];
    volatile const byte *data=(const byte*)&work.ctx;
    for(size_t i=0;i<offsetof(World,life)+work.ctx.state.n*sizeof(Mote);i+=64)(void)data[i];
    for(size_t i=offsetof(World,lights);i<sizeof work.ctx;i+=64)(void)data[i];
    long long begin=mark();
    operation(&work.ctx,1);
    long long span=mark()-begin;
    assert(!memcmp(&work.ctx,operation==empty?&pose[arm]:&after[arm],sizeof work.ctx));
    return span;
}
static void matched(int cell,int loaded,int smoke){
    pose[1]=source;
    if(!loaded)detach(&pose[1]);
    pose[0]=pose[1];
    if(cell>=4){
        // The active arm's source is genuine. Preserve its instructions
        // under marker expression, or remove them for the rule 100 copy.
        unsigned rule=rules[pairs[cell][0]];
        pose[0].shore.rules=rule;
        if(rule==100)memset(&pose[0].blueprint,0,sizeof pose[0].blueprint);
        else pose[0].blueprint.rules=rule;
    }
    assert(!memcmp(&pose[0],&pose[1],offsetof(LLContext,shore)));
    size_t offset=offsetof(LLContext,shore)+offsetof(ShoreState,pair);
    assert(!memcmp((const byte*)&pose[0]+offset,(const byte*)&pose[1]+offset,PRIOR-offset));
    Step op[]={core(cell,0)->raw,core(cell,1)->raw,empty};
    for(int arm=0;arm<2;arm++){
        assert(ll_valid(&pose[arm])&&ll_rules(&pose[arm])==(unsigned)rules[pairs[cell][arm]]);
        after[arm]=pose[arm];
        op[arm](&after[arm],1);
        assert(ll_valid(&after[arm])&&ll_tick(&after[arm])==ll_tick(&source)+1);
        work.ctx=pose[arm];
        ll_step(&work.ctx,1);
        assert(!memcmp(&work.ctx,&after[arm],sizeof work.ctx));
    }
    if(cell<4)assert(!memcmp(&after[0],&after[1],sizeof after[0]));
    if(cell==4)assert(!memcmp(&after[0],&after[1],offsetof(LLContext,shore)));
    unsigned input=ll_hash(&pose[1]),a=ll_hash(&after[0]),b=ll_hash(&after[1]);
    for(int round=0;round<=(smoke?1:ROUNDS);round++){
        timing=!smoke&&round;
        for(int stage=0;stage<2;stage++){
            int cycles=2<<stage,first=(round+stage+source.state.tick)%2;
            int order[]={2,first,1-first,1-first,first,2};
            long long sum[3]={0};
            for(int n=0;n<cycles;n++)for(int j=0;j<6;j++){
                int k=order[j];
                sum[k]+=sample(op[k],k==2?(j==5):k);
            }
            if(!round)continue;
            printf("%u,%d,%d,%u,%u,%d,%d,%d,%d,%d,%u,%u,%u,%u,%d,%d,%d,%d,%lld,%lld,%lld,%lld\n",
                source.seed,cell,source.state.tick,ll_rules(&pose[0]),ll_rules(&pose[1]),loaded,
                source.state.n,held(&pose[1]),held(&after[0]),held(&after[1]),source.state.rng,
                input,a,b,round,cycles,first,2*cycles,frequency,sum[2],sum[0],sum[1]);
        }
    }
}
static void poses(int smoke){
    puts("seed,cell,tick,ruleA,ruleB,loaded,pop,held,heldA,heldB,rng,input,worldA,worldB,round,cycles,first,calls,hz,empty,a,b");
    for(int cell=0;cell<PAIRS;cell++){
        if(cell==5)continue; // Fixed and marker already share an entire trajectory.
        if(smoke&&cell!=6)continue;
        assert(ll_init_rules(&source,smoke?71038:91638,rules[pairs[cell][1]]));
        ll_step(&source,smoke?3857:WARM);
        for(int count=0;count<(smoke?1:POSES);){
            int before=ll_tick(&source);
            assert(before<(smoke?3900:END));
            if(held(&source)){
                matched(cell,0,smoke);
                matched(cell,1,smoke);
                ll_step(&source,1);
                assert(!memcmp(&source,&after[1],sizeof source));
                count++;
            }else ll_step(&source,1);
            assert(ll_tick(&source)==before+1);
        }
    }
}
int main(int argc,char **argv){
    if(argc!=2)return 2;
    int smoke=!strcmp(argv[1],"smoke")||!strcmp(argv[1],"fixture");
    if(!smoke){
        if(strcmp(argv[1],"windows")&&strcmp(argv[1],"poses"))return 2;
        assert(QueryPerformanceFrequency(&frequency)&&frequency>0);
    }
    if(!strcmp(argv[1],"smoke")||!strcmp(argv[1],"windows"))windows(smoke);
    else poses(smoke);
    if(smoke)assert(!frequency&&!timing);
    return ferror(stdout)!=0;
}
