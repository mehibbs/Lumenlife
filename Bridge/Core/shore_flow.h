#ifndef LL_SHORE_FLOW_H
#define LL_SHORE_FLOW_H

#include "reed_contact.h"

// Query a frozen pool after supply and decay, BEFORE senseGrid. Only read,
// height, tick and user are used from the scene. No grid survives a drift.
// The caller owns the batch, checks its scope and commits only x1,y1, all
// together. Ordinary feeding and the later held sweep remain separate.
typedef struct {
    int tick,light,birth; // One-based slot. Birth tick zero is valid.
    unsigned generation;
    int expires;
    float x0,y0,freeX,freeY,x1,y1;
} LLFlowMove;
typedef struct {
    int count,singles,shallow,vetoed;
} LLFlowStats;
typedef struct {
    LLFlowStats stats;
    LLFlowMove move[REED_LIGHTS]; // Only [0,count) is defined, in slot order.
} LLFlowBatch;

// Recheck the original instance before applying a batch. The caller must
// also preserve run, rules, era and the same frozen terrain and material.
static int flow_current(const LLReedScene *scene,const LLFlowMove *m){
    if(!scene||!scene->read||!m||scene->tick!=m->tick||m->light<1||
       m->light>REED_LIGHTS||!m->generation||m->birth<0||m->birth>m->tick||
       m->tick>=m->expires)return 0;
    LLReedLight l=scene->read(scene->user,m->light-1);
    return l.type==1&&l.birth==m->birth&&l.generation==m->generation&&
           l.x==m->x0&&l.y==m->y0;
}
static int flow_allowed(const LLReedScene *scene,const LLFlowMove *m){
    LLReedMove path={0};
    path.x0=m->x0;path.y0=m->y0;path.x1=m->x1;path.y1=m->y1;
    return reed_allowed(scene,&path);
}

// Rotate the grade through a right angle. A unit slope reaches full
// speed, flat water has none. A 32-second triangular tide reverses the
// sign each half cycle. The same point has zero mean forcing over a
// cycle. Max 3 units/s, independent of a light's birthplace or a mouth.
static int shore_drift(const LLReedScene *scene,LLFlowBatch *out){
    LLFlowStats work={0};
    if(!out)return 0;
    out->stats=work;
    if(!scene||!scene->read||!scene->height||scene->tick<1||scene->tick>2000000000)return 0;
    const double speed=(fabs(scene->tick%512-256.)-128.)*(3./(16.*128.));
    for(int i=0;i<REED_LIGHTS;i++){
        LLReedLight l=scene->read(scene->user,i);
        if(!l.type||l.type==2)continue;
        if(l.type!=1||!l.generation||l.birth<0||l.birth>scene->tick||
           !(l.x>=0&&l.x<=1800&&l.y>=0&&l.y<=1170))return 0;
        int expires=(l.birth/16+87)*16;
        if(scene->tick>=expires)continue;
        work.singles++;
        float h=scene->height(scene->user,l.x,l.y);
        if(!isfinite(h))return 0;
        if(h< -24||h>=0)continue;
        work.shallow++;
        if(!speed)continue;
        double gx=(double)scene->height(scene->user,l.x+5,l.y)-scene->height(scene->user,l.x-5,l.y);
        double gy=(double)scene->height(scene->user,l.x,l.y+5)-scene->height(scene->user,l.x,l.y-5);
        if(!isfinite(gx)||!isfinite(gy))return 0;
        double scale=speed/fmax(10.,sqrt(gx*gx+gy*gy));
        float x=reed_shift(l.x,gy*scale),y=reed_shift(l.y,-gx*scale);
        if(l.x==x&&l.y==y)continue;
        LLFlowMove m={scene->tick,i+1,l.birth,l.generation,expires,l.x,l.y,x,y,x,y};
        // Preserve the feeding band across the whole swept box, including
        // intervening terrain seams. A blocked current never gets a push.
        if(!flow_allowed(scene,&m)){work.vetoed++;continue;}
        out->move[work.count++]=m;
    }
    out->stats=work;
    return 1;
}
#endif
