#pragma once
#include <assert.h>
#include <stdio.h>
#include "../../LumenCore/LumenCore.c"
#include "../../LumenCore/Core/shore_flow.h"

_Static_assert(FOOD==REED_LIGHTS&&W==1800&&H==1170&&HZ==16,"Drift scale and expiry");
_Static_assert(sizeof(LLFlowBatch)<=32768,"Temporary observation budget");
enum { PEAK=8192 };
static LLContext sea;
static LLFlowBatch batch;

// Construct a still-life fixture in native storage. No sampled wild sea.
static void ramp(int gx,int gy,int h){
    for(int j=0;j<GH;j++)for(int i=0;i<GW;i++){
        int value=coast()+h+gx*(i-60)+gy*(j-60);
        topo[i+GW*j]=(byte)(value<0?0:value>255?255:value);
    }
}
static void arrange_rule(unsigned rules){
    assert(ll_init_rules(&sea,0x5343524eu,rules));
    s.tick=PEAK;s.firstLand=3300;
    memset(s.lights,0,sizeof s.lights);
    memset(sea.shore.generation,0,sizeof sea.shore.generation);
    ramp(0,10,-12);
}
static void arrange(void){arrange_rule(LL_RULE_WORKING_SHORE_V1);}
static void single(int slot,float x,float y){
    s.lights[slot-1]=(Light){x,y,1,s.tick};
    activeContext->shore.generation[slot-1]++;
}
static LLFrond *reed(float x,float y,float angle){
    assert(s.materials.count<MAT_MAX);
    LLFrond *p=s.materials.pieces+s.materials.count++;
    p->born=PEAK-512;
    p->originX=p->x=x;p->originY=p->y=y;p->originAngle=p->angle=angle;
    p->wet=1;p->width=8;p->half=20;
    return p;
}
static LLFlowMask mask_for(const LLFlowMove *m){
    assert(m->piece);
    return (LLFlowMask){m->light,m->birth,m->generation,m->piece,m->born,m->revision,m->grabTick};
}
static LLReedScene scene_at(LLContext *ctx){
    activeContext=ctx;
    return (LLReedScene){s.tick,NULL,NULL,ctx,shore_light,shore_height};
}
static void apply(const LLReedScene *scene,const LLFlowBatch *result){
    assert(activeContext==scene->user&&s.tick==scene->tick);
    int last=0;
    for(int i=0;i<result->stats.count;i++){
        const LLFlowMove *m=result->move+i;
        assert(m->light>last&&flow_current(scene,m));
        last=m->light;
        assert(hypot((double)m->x1-m->x0,(double)m->y1-m->y0)<=3./16);
        assert(flow_allowed(scene,m)&&reed_band(shore_height(scene->user,m->x1,m->y1))==2);
    }
    for(int i=0;i<result->stats.count;i++){
        const LLFlowMove *m=result->move+i;
        Light *l=s.lights+m->light-1;
        l->x=m->x1;l->y=m->y1;
    }
}
