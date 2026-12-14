// Repeat the 9.7 batch, tail and replay calls. A clean, separately linked
// core supplies both endpoints, even in the instrumented executable.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef NDEBUG
#error Enable assertions
#endif
__declspec(dllimport) int __stdcall QueryPerformanceCounter(long long *);
__declspec(dllimport) int __stdcall QueryPerformanceFrequency(long long *);
static double us;
static long long stamp(void){
    long long value=0;
    if(us)assert(QueryPerformanceCounter(&value));
    return value;
}
#ifdef PHASES
static long long sensing,learning,contacts,gridTime,haul;
static int choices;
#endif
#include "Bridge/LumenCore.c"
#include "../Performance100/NativeApi.h"
__declspec(dllimport) const NativeApi *native97(void);
__declspec(dllimport) const NativeApi *native105(void);
__declspec(dllimport) const NativeApi *native106(void);

enum { WARM=9600,COUNT=2160,END=WARM+COUNT };
static const int rules[]={3,4,100,101};
typedef struct {LLContext ctx;LLHistory log;} Snapshot;
static Snapshot from[4],to[4],work,copy;
static void equal(const Snapshot *a,const Snapshot *b){
    assert(!memcmp(&a->ctx,&b->ctx,sizeof a->ctx)&&!memcmp(&a->log,&b->log,sizeof a->log));
}
static void prepare(int seed,int warm,int count){
    for(int mode=0;mode<4;mode++){
        const NativeApi *control=native106();
        assert(control->contextBytes==sizeof(LLContext));
        for(int v=0;v<3;v++){
            if(!v&&mode>=2)continue;
            const NativeApi *core=v==0?native97():v==1?native105():control;
            assert(core->contextBytes==(v?sizeof(LLContext):offsetof(LLContext,shore)));
            assert(core->worldBytes==sizeof(World)&&core->historyBytes==sizeof(LLHistory));
            memset(&work,0,sizeof work);
            core->start(&work.ctx,&work.log,seed,mode);
            copy=work;
            core->history(&work.ctx,&work.log,warm);
            core->raw(&copy.ctx,warm);
            assert(!memcmp(&copy.ctx,&work.ctx,sizeof copy.ctx));
            if(v==(mode>=2))from[mode]=work;
            else equal(&work,&from[mode]);
            core->history(&work.ctx,&work.log,count);
            core->raw(&copy.ctx,count);
            assert(!memcmp(&copy.ctx,&work.ctx,sizeof copy.ctx));
            assert(core->valid(&work.ctx)&&work.log.tick==warm+count&&ll_rules(&work.ctx)==(unsigned)rules[mode]);
            // Compare all versions against the first available one, padding the 9.7 suffix with zeros.
            if(v==(mode>=2))to[mode]=work;
            else equal(&work,&to[mode]);
        }
    }
}
static void hashes(int seed,int round,int order,int mode){
    LLContext *w=&work.ctx;
    LLShoreHashes h;
    assert(ll_shore_hashes(w,&h)&&ll_valid(w)&&w->state.tick==END);
    printf("%d,%d,%d,%d,%d,%u,%u,%u,%u,%u,%u,%u,%u\n",seed,round,order,rules[mode],ll_tick(w),
        w->state.rng,ll_hash(w),ll_tide_hash(w),ll_social_hash(w),h.rules,h.body,h.lights,shore_hash(&work.log,sizeof work.log));
}
#ifndef PHASES
typedef struct {int version,mode;} Arm;
static const Arm cases[][2]={
    {{97,0},{106,0}},{{97,1},{106,1}},{{105,0},{106,0}},{{105,1},{106,1}},
    {{105,2},{106,2}},{{105,3},{106,3}},{{106,0},{106,2}},{{106,2},{106,3}}
};
static int compare(const void *a,const void *b){
    double left=*(const double*)a,right=*(const double*)b;
    return (left>right)-(left<right);
}
static void window(int seed,int round,int cell,int order,int arm){
    Arm a=cases[cell][arm];
    const NativeApi *core=a.version==97?native97():a.version==105?native105():native106();
    int batches=seed==91932?8:2,first=(round+cell)%2;
    double cost[2]={0},times[COUNT],copyUs=0,replayUs=0;
    for(int i=0;i<2*batches;i++){
        int history=(first+i)%2;
        work=from[a.mode];
        long long t=stamp();
        if(history)core->history(&work.ctx,&work.log,COUNT);
        else core->raw(&work.ctx,COUNT);
        cost[history]+=us*(stamp()-t)/COUNT/batches;
        assert(!memcmp(&work.ctx,&to[a.mode].ctx,sizeof work.ctx));
        if(history)equal(&work,&to[a.mode]);
    }
    work=from[a.mode];
    memset(&copy,0,sizeof copy);
    int frame=91,lo=MAX,hi=0,bodies=0,holds=0;
    for(int i=0;i<COUNT;i++){
        long long t=stamp();
        core->history(&work.ctx,&work.log,1);
        times[i]=(stamp()-t)*us;
        int n=work.ctx.state.n;
        bodies+=n;
        for(int j=0;j<n;j++)holds+=!!work.ctx.state.life[j].holding;
        if(i+1==frame*8/3){
            if(n<lo)lo=n;
            if(n>hi)hi=n;
            frame++;
        }
        if(work.log.tick==11520){
            t=stamp();
            memcpy(&copy.ctx,&work.ctx,core->contextBytes);
            copy.log=work.log;
            copyUs=us*(stamp()-t);
        }
        if(work.log.tick==11679){
            t=stamp();
            core->history(&copy.ctx,&copy.log,159);
            replayUs=us*(stamp()-t);
            equal(&copy,&work);
        }
    }
    assert(frame==811);
    equal(&work,&to[a.mode]);
    if(!round)return;
    qsort(times,COUNT,sizeof *times,compare);
    printf("%d,%d,%d,%d,%d,%.6f,%.6f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%d,%d,%d,",
        cell,arm,a.version,batches,first,cost[0],cost[1],copyUs,replayUs,times[COUNT/2],
        times[COUNT*95/100],times[COUNT*99/100],times[COUNT-1],lo,hi,bodies,holds);
    hashes(seed,round,order,a.mode);
}
#else
static void stages(int seed,int round,int order,int mode,int count){
    work=from[mode];
    gridTime=sensing=learning=contacts=haul=choices=0;
    long long t=stamp();
    ll_step(&work.ctx,count);
    double elapsed=us*(stamp()-t)/count;
    assert(!memcmp(&work.ctx,&to[mode].ctx,sizeof work.ctx)&&choices>0);
    if(!round)return;
    printf("%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%d,",elapsed,gridTime*us/count,sensing*us/count,
        learning*us/count,contacts*us/count,haul*us/count,choices);
    // No history sampled in this pass. Bind to the byte-matched control.
    work.log=to[mode].log;
    hashes(seed,round,order,mode);
}
#endif
int main(int argc,char **argv){
    if(argc!=2)return 2;
    if(!strcmp(argv[1],"check")){
        prepare(709,160,117);
        assert(ll_hash(&to[0].ctx)==15181611u&&ll_hash(&to[1].ctx)==1761443520u);
#ifdef PHASES
        for(int i=0;i<4;i++)stages(709,0,0,i,117);
#endif
        puts("PASS native controls at 160 and 277, all rules");
        return 0;
    }
    if(strcmp(argv[1],"measure"))return 2;
    long long frequency;
    assert(QueryPerformanceFrequency(&frequency)&&frequency>0);
#ifndef PHASES
    printf("cell,arm,version,batches,historyFirst,rawUs,historyUs,copyUs,replay159Us,p50Us,p95Us,p99Us,maxUs,min,max,bodies,holds,");
#else
    printf("totalUs,gridUs,senseUs,respondUs,contactsUs,materialsUs,decisions,");
#endif
    puts("seed,round,order,rule,tick,rng,world,tide,memory,rules,body,lights,history");
    for(int scene=0;scene<2;scene++){
        int seed=scene?91638:91932;
        us=0;
        prepare(seed,WARM,COUNT);
        for(int round=0;round<=8;round++){
            us=round?1000000./frequency:0;
#ifndef PHASES
            for(int cell=0;cell<8;cell++)for(int order=1;order<=2;order++)
                window(seed,round,cell,order,(round+order+scene)%2);
#else
            for(int order=1;order<=4;order++)
                stages(seed,round,order,(round+scene)%2?order-1:4-order,COUNT);
#endif
        }
    }
    return ferror(stdout)!=0;
}
