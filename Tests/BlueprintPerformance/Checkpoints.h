#pragma once
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Bridge/LumenCore.c"
#include "../Performance100/NativeApi.h"
#ifdef NDEBUG
#error The replay controls require assertions.
#endif

__declspec(dllimport) const NativeApi *prior106(void);
__declspec(dllimport) const NativeApi *candidate110(void);
typedef struct {LLContext ctx;LLHistory log;} Snapshot;
enum { PRIOR=2833280, WARM=9600, COUNT=2160, END=WARM+COUNT, REPLAY=159, RING=32 };
static const unsigned seeds[]={91932,91638};
_Static_assert(offsetof(LLContext,blueprint)==PRIOR&&sizeof(LLContext)==2837384,"Check native layouts");
_Static_assert(sizeof(World)==2607084&&sizeof(LLHistory)==53660,"Check save and history formats");

static void start(const NativeApi *api,Snapshot *p,unsigned seed,int rule){
    memset(p,0,sizeof *p);
    assert(api->contextBytes==(api==prior106()?PRIOR:sizeof(LLContext)));
    assert(api->worldBytes==sizeof(World)&&api->historyBytes==sizeof p->log);
    api->start(&p->ctx,&p->log,seed,rule);
    assert(api->valid(&p->ctx)&&ll_rules(&p->ctx)==(unsigned)rule&&!p->log.tick);
}
static void same(const Snapshot *a,const Snapshot *b){
    // Also compare the required zero suffix after the shorter 10.6 prefix.
    assert(!memcmp(a,b,sizeof *a));
}
static int held(const LLContext *c){
    int n=0;
    for(int i=0;i<c->state.n;i++)n+=c->state.life[i].holding>0;
    return n;
}
static unsigned checksum(const void *data,size_t bytes){
    const unsigned char *p=data;
    unsigned h=2166136261u;
    while(bytes--)h=(h^*p++)*16777619u;
    return h;
}
// The independent reader and the DLLs share no active context or globals.
static void hashes(const Snapshot *p){
    const LLContext *c=&p->ctx;
    LLShoreHashes h;
    unsigned blueprint;
    assert(ll_shore_hashes(c,&h)&&ll_blueprint_hash(c,&blueprint)&&p->log.tick==ll_tick(c));
    assert(blueprint==(blueprint_rule(c->shore.rules)?checksum(&c->blueprint,sizeof c->blueprint):0));
    printf("%u,%u,%u,%u,%u,%u,%u,%u",ll_hash(c),ll_tide_hash(c),ll_social_hash(c),
        h.rules,h.body,h.lights,blueprint,checksum(&p->log,sizeof p->log));
}
