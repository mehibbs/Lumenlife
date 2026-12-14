// Plain runs, no research counters. Compare actual native bytes, including
// deaths and slot reuse, independently of the grip and family reductions.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../../Bridge/LumenCore.c"
#include "Field.h"

enum { WILD,REFERENCE,FIXED,INERT,ACTIVE,COUNT };
static const unsigned arm[COUNT]={3,100,10101,10102,101};
static LLContext sea[COUNT];
static LLShoreTick fixedLog,inertLog;

static int same_physics(const LLContext *left,const LLContext *right){
    return !memcmp(&left->state,&right->state,sizeof(World)) &&
           !memcmp(&left->tide,&right->tide,sizeof(Tide));
}
static int same_receipts(const LLShoreTick *a,const LLShoreTick *b){
    if(a->scope.seed!=b->scope.seed || a->scope.epoch!=b->scope.epoch ||
       a->scope.version!=LL_SHORE_ABI || b->scope.version!=LL_SHORE_ABI ||
       a->scope.tick!=b->scope.tick || !a->scope.complete || !b->scope.complete ||
       a->blocked!=b->blocked || a->unresolved!=b->unresolved)return 0;
#define SAME(count,values) (a->count==b->count && !memcmp(a->values,b->values,a->count*sizeof *a->values))
    return SAME(mouths,mouth) && SAME(meals,meal) && SAME(hauls,haul) &&
           SAME(effects,effect) && SAME(efforts,effort);
#undef SAME
}

// Rebuild the released allocation marker in serial order from the seed,
// founding era and parent. Never read the simulation's draw or mutation.
static unsigned mix32(unsigned x){
    x=(x^(x>>16))*0x7feb352du;
    x=(x^(x>>15))*0x846ca68bu;
    return x^(x>>16);
}
static float expected[COUNT][PEOPLE];
static int known[COUNT];
static void allocation(int i){
    LLContext *c=&sea[i];
    World *w=&c->state;
    assert(w->serial<PEOPLE);
    for(int id=known[i]+1;id<=w->serial;id++){
        int j=0;
        while(j<w->n && w->life[j].id!=id)j++;
        assert(j<w->n);
        const int parent=w->life[j].parent;
        assert(parent>=0 && parent<id);
        unsigned k=mix32(c->seed^0x8c6739d5u);
        k=mix32(k^w->epoch);
        k=mix32(mix32(k^parent)^id);
        float delta=(float)(2*(int)(k>>8)-16777215)/(parent?134217728.f:16777216.f);
        float value=expected[i][parent]+delta;
        if(value>1)value=2.f-value;
        if(value< -1)value=-2.f-value;
        expected[i][id]=i==FIXED?0:value;
    }
    known[i]=w->serial;
    for(int j=0;j<w->n;j++)
        assert(c->shore.bias[j]==expected[i][w->life[j].id]);
}

static void short_arms(FILE *out,FILE *divergence){
    const int seed=fixture[0][0],last=fixture[0][1];
    int physics[COUNT][COUNT]={0},draw[COUNT][COUNT]={0};
    for(int i=0;i<COUNT;i++)assert(ll_init_rules(&sea[i],seed,arm[i]));
    for(int t=0;t<=last;t++){
        for(int i=0;i<COUNT;i++){
            LLContext *c=&sea[i];
            if(t){
                if(i==FIXED || i==INERT){
                    LLShoreTick *receipt=i==FIXED?&fixedLog:&inertLog;
                    assert(ll_shore_step(c,receipt) && receipt->scope.rules==arm[i] && receipt->scope.tick==t);
                }else ll_step(c,1);
            }
            assert(c->state.tick==t && ll_rules(c)==arm[i]);
            if(i>=FIXED)allocation(i);
            if(pin(seed,t,last)){
                hashes(out,c);
                fputc('\n',out);
            }
        }
        for(int i=0;i<COUNT;i++)for(int j=i+1;j<COUNT;j++){
            if(!draw[i][j] && sea[i].state.rng!=sea[j].state.rng){
                assert(t>0);
                draw[i][j]=t;
            }
            if(!physics[i][j] && !same_physics(&sea[i],&sea[j])){
                assert(t>0);
                physics[i][j]=t;
            }
        }
        assert(!physics[FIXED][INERT] && !draw[FIXED][INERT]);
        const LLContext *a=&sea[FIXED],*b=&sea[INERT];
        assert(!memcmp(a->shore.generation,b->shore.generation,sizeof a->shore.generation));
        assert(!memcmp(a->shore.pair,b->shore.pair,sizeof a->shore.pair));
        assert(!memcmp(&a->social,&b->social,sizeof a->social));
        assert(!t || same_receipts(&fixedLog,&inertLog));
    }
    assert(memcmp(sea[FIXED].shore.bias,sea[INERT].shore.bias,sizeof sea[FIXED].shore.bias));
    assert(fixedLog.efforts>0);
    // Deliberately damage one output after the comparison.
    inertLog.effort[0].carry+=1;
    assert(!same_receipts(&fixedLog,&inertLog));
    sea[INERT].state.rng^=1;
    assert(!same_physics(&sea[FIXED],&sea[INERT]));
    for(int i=0;i<COUNT;i++)for(int j=i+1;j<COUNT;j++)
        fprintf(divergence,"%d,%u,%u,%d,%d,%d\n",seed,arm[i],arm[j],last,physics[i][j],draw[i][j]);
}

int main(void){
    FILE *out=table("Plain.csv",PIN_KEYS);
    FILE *divergence=table("Differences.csv","seed,control,candidate,end,firstSplit,firstDraw");
    short_arms(out,divergence);
    for(int f=1;f<3;f++){
        LLContext *c=sea+REFERENCE;
        int seed=fixture[f][0],last=fixture[f][1];
        assert(ll_init_rules(c,seed,100));
        for(int t=1;t<=last;t++){
            ll_step(c,1);
            if(pin(seed,t,last)){
                hashes(out,c);
                fputc('\n',out);
            }
        }
    }
    finish(out);
    finish(divergence);
    puts("PASS plain recording stops, short historical arms, marker parity every tick and injected leaks");
    return 0;
}
