#pragma once
#include "Attribution.h"

typedef struct {
    LLFlowTick flow;
    LLShoreTick shore;
} ScreenSample;
typedef struct {
    int type;
    unsigned generation;
    float x,y;
} ScreenInput;

static void screen_check_sample(const LLContext *ctx,const ScreenSample *sample){
    const LLFlowTick *f=&sample->flow;
    const LLShoreScope *a=&f->scope,*b=&sample->shore.scope;
    assert(a->complete&&b->complete&&a->version==LL_FLOW_ABI&&b->version==LL_SHORE_ABI);
    assert(a->tick==ctx->state.tick&&a->epoch==ctx->state.epoch);
    assert(a->seed==ctx->seed&&a->rules==ll_rules(ctx));
    assert(a->tick==b->tick&&a->epoch==b->epoch&&a->seed==b->seed&&a->rules==b->rules);
    assert(f->count>=0&&f->count<=LL_FLOW_LIGHTS&&f->contacts<=f->count);
}
static const LLFlowPath *screen_path(const LLFlowTick *flow,int slot){
    for(int i=0;i<flow->count;i++){
        const LLFlowPath *m=flow->move+i;
        if(m->light.slot==slot)return m;
        if(m->light.slot>slot)break;
    }
    return NULL;
}

// In a wild step without nudges all allocations precede sensing. Read the
// original site even if the light moved or disappeared before the end
// of its first tick. The first scheduled decay cannot remove a newborn.
static ScreenInput screen_input(const LLContext *ctx,const ScreenSample *sample,int i){
    const Light *p=ctx->state.lights+i;
    assert(p->birth==ctx->state.tick&&p->birth>0);
    ScreenInput input={p->type,ctx->shore.generation[i],p->x,p->y};
    assert(input.generation);
    const LLFlowPath *m=screen_path(&sample->flow,i+1);
    if(m){
        assert(m->light.born==p->birth&&m->light.generation==input.generation);
        input.type=1;input.x=m->x0;input.y=m->y0;
    }else{
        const LLShoreTick *tick=&sample->shore;
        for(int j=0;j<tick->effects;j++){
            const LLShoreEffect *e=tick->effect+j;
            if(e->light.slot==i+1){
                assert(e->light.born==p->birth&&e->light.generation==input.generation);
                input.x=e->fromX;input.y=e->fromY;
            }
        }
        if(!input.type){
            // Only singles have a typed meal receipt. A pearl can be
            // shared on arrival and retains its undisturbed XY.
            input.type=2;
            for(int j=0;j<tick->meals;j++){
                const LLShoreLight *key=&tick->meal[j].light;
                if(key->slot==i+1){
                    assert(key->born==p->birth&&key->generation==input.generation);
                    input.type=1;
                }
            }
        }
    }
    return input;
}
static int screen_supply_matches(const LLContext *a,const ScreenSample *sa,
                                 const LLContext *b,const ScreenSample *sb){
    int tick=a->state.tick;
    assert(tick==b->state.tick&&tick>0);
    for(int i=0;i<FOOD;i++){
        int left=a->state.lights[i].birth==tick,right=b->state.lights[i].birth==tick;
        if(left!=right)return 0;
        if(left){
            if(a->shore.generation[i]!=b->shore.generation[i])return 0;
            ScreenInput x=screen_input(a,sa,i),y=screen_input(b,sb,i);
            if(x.type!=y.type||x.x!=y.x||x.y!=y.y)return 0;
        }
    }
    return 1;
}
