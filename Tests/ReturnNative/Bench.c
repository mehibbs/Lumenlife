// The executable builds reference states with a third native linkage.
// Neither DLL is handed the other arm's globals or clock allocations.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Bridge/LumenCore.c"
#include "../Performance100/NativeApi.h"
#include "Clock.h"
#ifdef NDEBUG
#error Assertions required
#endif

__declspec(dllimport) const NativeApi *core112(void);
__declspec(dllimport) const NativeApi *core128(void);
__declspec(dllimport) const ReturnClock *clock112(void);
__declspec(dllimport) const ReturnClock *clock128(void);
__declspec(dllimport) int __stdcall QueryPerformanceCounter(long long *);
__declspec(dllimport) int __stdcall QueryPerformanceFrequency(long long *);

enum { WINDOW=2160, REPLAY=159, ROUNDS=8, MODES=6 };
static const unsigned seeds[]={91932,91638};
static const int modes[]={3,4,100,101,110,112};

typedef struct {
    LLContext data;
    LLHistory notes;
} Snapshot;
_Static_assert(sizeof(Snapshot)==2891044&&sizeof(Snapshot)==sizeof(LLContext)+sizeof(LLHistory),
               "Review checkpoint layout or padding");

typedef struct {
    unsigned seed;
    int rule,first,count,stamp,clockTarget,batches;
    int minimum,maximum,bodies,holds,decisions;
    Snapshot start,base,rewound,preview,end;
} Case;

static Case sample;
static Snapshot work,copy;
static double scale;

static long long mark(void)
{
    long long value=0;
    if(scale)assert(QueryPerformanceCounter(&value));
    return value;
}

static unsigned digest(const Snapshot *image)
{
    return shore_hash(image,sizeof *image);
}

static void equal(const Snapshot *actual,const Snapshot *expected)
{
    assert(!memcmp(actual,expected,sizeof *actual));
}

static void prepare(int scene,int mode,int smoke)
{
    Case *c=&sample;
    memset(c,0,sizeof *c);
    c->seed=seeds[scene];
    c->rule=modes[mode];
    c->first=smoke?160:9600;
    c->count=smoke?256:WINDOW;
    c->batches=smoke?1:scene?2:8;
    // The 11.2 smoke copies at 176, so use the preceding real stamp at
    // 160 for its clock seek. Both paths use 11520 for the full window.
    c->stamp=c->first+c->count-240;
    c->clockTarget=c->stamp-c->stamp%160+REPLAY;
    assert(ll_init_rules(&work.data,c->seed,c->rule));
    ll_history_init(&work.data,&work.notes);
    ll_history_step(&work.data,&work.notes,c->first);
    c->start=work;
    c->minimum=MAX;
    int draw=91;
    World *world=&work.data.state;
    for(int step=1;step<=c->count;step++){
        int restart=!world->n&&world->tick+1>=world->wipe;
        for(int i=0;i<world->n;i++)c->decisions+=world->life[i].think<=world->tick+1;
        ll_history_step(&work.data,&work.notes,1);
        assert(world->tick==c->first+step&&work.notes.tick==world->tick);
        if(world->tick==c->stamp)c->base=work;
        if(world->tick==c->stamp+REPLAY)c->rewound=work;
        if(world->tick==c->clockTarget)c->preview=work;
        c->bodies+=world->n;
        for(int i=0;i<world->n;i++){
            c->holds+=world->life[i].holding>0;
            if(restart&&!world->life[i].parent)c->decisions+=world->life[i].neural[0]>0;
        }
        if(step==draw*8/3){
            if(world->n<c->minimum)c->minimum=world->n;
            if(world->n>c->maximum)c->maximum=world->n;
            draw++;
        }
    }
    assert(draw==(smoke?97:811));
    c->end=work;
    for(int arm=0;arm<2;arm++){
        const NativeApi *core=arm?core128():core112();
        const ReturnClock *clock=arm?clock128():clock112();
        assert(core->contextBytes==sizeof(LLContext)&&core->worldBytes==sizeof(World));
        assert(core->historyBytes==sizeof(LLHistory));
        core->start(&work.data,&work.notes,c->seed,c->rule);
        core->history(&work.data,&work.notes,c->first);
        equal(&work,&c->start);
        clock->open(c->seed,c->rule);
        clock->seek(c->first);
        clock->verify(&work.data,&work.notes,c->first);
        clock->seek(c->end.notes.tick);
        clock->verify(&c->end.data,&c->end.notes,c->end.notes.tick);
    }
}

static int compare(const void *left,const void *right)
{
    double a=*(const double *)left;
    double b=*(const double *)right;
    return (a>b)-(a<b);
}

static void run(int mode,int round,int order,int arm)
{
    const NativeApi *core=arm?core128():core112();
    const ReturnClock *clock=arm?clock128():clock112();
    const Case *c=&sample;
    int historyFirst=(mode+round)%2;
    double costs[2]={0};
    for(int batch=0;batch<2*c->batches;batch++){
        int history=(historyFirst+batch)%2;
        work=c->start;
        long long begin=mark();
        if(history)core->history(&work.data,&work.notes,c->count);
        else core->raw(&work.data,c->count);
        costs[history]+=(mark()-begin)*scale/c->count/c->batches;
        assert(!memcmp(&work.data,&c->end.data,sizeof work.data));
        if(history)equal(&work,&c->end);
    }

    double individual[WINDOW];
    double copyUs=0;
    double replayUs=0;
    work=c->start;
    memset(&copy,0,sizeof copy);
    for(int i=0;i<c->count;i++){
        long long begin=mark();
        core->history(&work.data,&work.notes,1);
        individual[i]=(mark()-begin)*scale;
        assert(work.notes.tick==c->first+i+1);
        if(work.notes.tick==c->stamp){
            begin=mark();
            memcpy(&copy.data,&work.data,core->contextBytes);
            copy.notes=work.notes;
            copyUs=(mark()-begin)*scale;
            equal(&copy,&c->base);
        }
        if(work.notes.tick==c->stamp+REPLAY){
            begin=mark();
            core->history(&copy.data,&copy.notes,REPLAY);
            replayUs=(mark()-begin)*scale;
            equal(&copy,&work);
            equal(&copy,&c->rewound);
        }
    }
    equal(&work,&c->end);
    assert(core->valid(&work.data));

    // Keep copy and native reconstruction separate from a complete clock
    // seek. The latter includes choosing and copying its own rewind stamp.
    long long begin=mark();
    clock->seek(c->clockTarget);
    double seekUs=(mark()-begin)*scale;
    clock->verify(&c->preview.data,&c->preview.notes,c->end.notes.tick);
    clock->seek(c->end.notes.tick);
    clock->verify(&c->end.data,&c->end.notes,c->end.notes.tick);
    if(!round)return;

    qsort(individual,c->count,sizeof *individual,compare);
    const LLContext *last=&c->end.data;
    LLShoreHashes flags;
    unsigned blueprint,taste;
    assert(ll_shore_hashes(last,&flags)&&ll_blueprint_hash(last,&blueprint)&&ll_taste_hash(last,&taste));
    printf("%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,",c->seed,c->rule,round,order,arm?128:112,
        c->first,c->count,c->batches,historyFirst,c->stamp,c->clockTarget,c->end.notes.tick);
    printf("%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,",costs[0],costs[1],copyUs,replayUs,
        seekUs,individual[c->count/2],individual[c->count*95/100],individual[c->count*99/100],individual[c->count-1]);
    printf("%d,%d,%d,%d,%d,%u,%u,%u,%u,",c->minimum,c->maximum,c->bodies,c->holds,c->decisions,
        digest(&c->start),digest(&c->base),digest(&c->rewound),digest(&c->end));
    printf("%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",last->state.rng,ll_hash(last),ll_tide_hash(last),ll_social_hash(last),
        flags.rules,flags.body,flags.lights,blueprint,taste,shore_hash(&c->end.notes,sizeof(LLHistory)));
    fflush(stdout);
}

int main(int argc,char **argv)
{
    if(argc!=2)return 2;
    int smoke=!strcmp(argv[1],"smoke");
    long long frequency=0;
    if(!smoke){
        if(strcmp(argv[1],"measure"))return 2;
        assert(QueryPerformanceFrequency(&frequency)&&frequency>0);
    }
    puts("seed,rule,round,order,version,first,count,batches,historyFirst,stampTick,seekTick,tick,"
         "rawUs,historyUs,copyUs,replay159Us,seekUs,p50Us,p95Us,p99Us,maxUs,"
         "min,max,bodies,holds,decisions,opening,stamp,replay,final,rng,world,tide,memory,rules,body,lights,blueprint,taste,history");
    for(int scene=0;scene<2;scene++){
        for(int mode=0;mode<MODES;mode++){
            prepare(scene,mode,smoke);
            for(int round=0;round<=(smoke?2:ROUNDS);round++){
                scale=round&&frequency?1000000./frequency:0;
                for(int order=1;order<=2;order++)
                    run(mode,round,order,(round+order+scene)%2);
            }
            clock112()->close();
            clock128()->close();
        }
    }
    if(smoke)assert(!scale&&!frequency);
    return ferror(stdout)!=0;
}
