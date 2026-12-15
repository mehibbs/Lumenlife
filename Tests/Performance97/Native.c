// Build twice, once unmodified for timings, once with phase markers in a
// scratch copy. Both must agree with the independently linked endpoints.
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
__declspec(dllimport) int __stdcall QueryPerformanceCounter(long long *);
__declspec(dllimport) int __stdcall QueryPerformanceFrequency(long long *);
static double us;
static long long stamp(void){
    long long t;
    QueryPerformanceCounter(&t);
    return t;
}
#ifdef PHASES
static long long sensing,learning,contacts,gridTime;
static int choices;
#endif
#include "LumenCore/LumenCore.c"

enum { WARM=9600, COUNT=2160, END=WARM+COUNT, PASSES=8 };
typedef struct { LLContext ctx; LLHistory log; } Snapshot;
static Snapshot start[2], work, replay, expected[2];
static double times[COUNT];

static int compare(const void *left,const void *right){
    double a=*(const double*)left,b=*(const double*)right;
    return (a>b)-(a<b);
}
static void equal(const Snapshot *one,const Snapshot *two){
    assert(!memcmp(&one->ctx,&two->ctx,sizeof(LLContext)));
    assert(!memcmp(&one->log,&two->log,sizeof(LLHistory)));
}
static void prepare(int seed,int social){
    Snapshot *p=&start[social];
    memset(p,0,sizeof *p);
    if(social)ll_init_social(&p->ctx,seed);
    else ll_init_wild(&p->ctx,seed);
    ll_history_init(&p->ctx,&p->log);
    ll_history_step(&p->ctx,&p->log,WARM);
    expected[social]=*p;
    ll_history_step(&expected[social].ctx,&expected[social].log,COUNT);
    assert(ll_tick(&expected[social].ctx)==END && ll_valid(&expected[social].ctx));
}
static void run(int seed,int social,int round,int order){
    const Snapshot *initial=&start[social],*final=&expected[social];
    LLContext *w=&work.ctx;
#ifndef PHASES
    // Repeat the short quiet trajectory to avoid reading a speed
    // difference from a single ~20 ms timed batch. Copies are untimed.
    int batches=seed==91932?8:2;
    double cost[2]={0};
    for(int i=0;i<2*batches;i++){
        int observe=(i+round+social)%2;
        work=*initial;
        long long t=stamp();
        if(observe)ll_history_step(w,&work.log,COUNT);
        else ll_step(w,COUNT);
        cost[observe]+=us*(stamp()-t)/COUNT/batches;
        assert(!memcmp(w,&final->ctx,sizeof *w));
        if(observe)equal(&work,final);
    }
    // Collect single-tick tails in a separate pass. Exercise a 159-tick
    // rewind from a real checkpoint, leaving the live context untouched.
    work=*initial;
    Snapshot *checkpoint=&replay;
    int lo=MAX,hi=0, frame=91;
    double copy=0;
    for(int i=0;i<COUNT;i++){
        long long t=stamp();
        ll_history_step(w,&work.log,1);
        times[i]=us*(stamp()-t);
        if(i+1==frame*8/3){
            if(w->state.n<lo)lo=w->state.n;
            if(w->state.n>hi)hi=w->state.n;
            frame++;
        }
        if(w->state.tick==END-240){
            t=stamp();
            *checkpoint=work;
            copy=us*(stamp()-t);
        }
        if(w->state.tick==END-81){
            t=stamp();
            ll_history_step(&checkpoint->ctx,&checkpoint->log,159);
            double elapsed=us*(stamp()-t);
            equal(&work,checkpoint);
            if(round)printf("%d,%d,%d,%d,%.4f,%.4f,%.3f,%.3f,",seed,social,round,order,
                            cost[0],cost[1],copy,elapsed);
        }
    }
    equal(&work,final);
    if(!round)return;
    qsort(times,COUNT,sizeof(double),compare);
    printf("%.3f,%.3f,%.3f,%d,%d,",times[COUNT/2],times[COUNT*95/100],times[COUNT*99/100],lo,hi);
#else
    work=*initial;
    sensing=learning=contacts=gridTime=choices=0;
    long long t=stamp();
    ll_step(w,COUNT);
    double total=us*(stamp()-t)/COUNT;
    assert(!memcmp(w,&final->ctx,sizeof *w));
    if(!round)return;
    printf("%d,%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%d,",seed,social,round,order,
           total,gridTime*us/COUNT,sensing*us/COUNT,learning*us/COUNT,contacts*us/COUNT,choices);
#endif
    printf("%d,%u,%u,%u,%u\n",ll_tick(w),w->state.rng,ll_hash(w),ll_tide_hash(w),ll_social_hash(w));
}
// One ascending list of reached ticks per ruleset and sea, including
// non-fixed endpoints from the game's elapsed-time clock.
static void verify(int argc,char **argv){
    int seed=atoi(argv[1]),social=atoi(argv[2]);
    LLContext *ctx=&work.ctx;
    assert(seed>0 && (social==0||social==1));
    if(social)ll_init_social(ctx,seed);
    else ll_init_wild(ctx,seed);
    for(int i=3;i<argc;i++){
        int target=atoi(argv[i]);
        assert(target>=ll_tick(ctx)&&target<=120000);
        ll_step(ctx,target-ll_tick(ctx));
        assert(ll_valid(ctx)&&ll_tick(ctx)==target);
        printf("%d,%d,%d,%u,%u,%u,%u\n",seed,social,target,ctx->state.rng,
               ll_hash(ctx),ll_tide_hash(ctx),ll_social_hash(ctx));
    }
}
int main(int argc,char **argv){
    if(argc>3){verify(argc,argv);return 0;}
    assert(argc==1);
    long long hz;
    assert(QueryPerformanceFrequency(&hz));
    us=1000000./hz;
    // Round zero warms both paths. Reverse order each measured round.
#ifdef PHASES
    printf("seed,social,round,order,totalUs,gridUs,senseUs,respondUs,contactsUs,decisions,");
#else
    printf("seed,social,round,order,rawUs,historyUs,copyUs,replay159Us,p50Us,p95Us,p99Us,min,max,");
#endif
    puts("tick,rng,world,tide,memory");
    const int seeds[]={91932,91638};
    for(int i=0;i<2;i++){
        for(int j=0;j<2;j++)prepare(seeds[i],j);
        for(int round=0;round<=PASSES;round++)for(int order=1;order<=2;order++)
            run(seeds[i],(round+order+i)%2,round,order);
    }
    return 0;
}
