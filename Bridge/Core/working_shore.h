#ifndef LL_WORKING_SHORE_H
#define LL_WORKING_SHORE_H
#include "reed_contact.h"

_Static_assert(MAX==256&&FOOD==320&&MAT_MAX==192&&REED_LIGHTS==FOOD&&REED_CELLS==CELLS,
               "Keep the tick record large enough for a full sea");
_Static_assert(REED_HELD==1&&LL_SHORE_HELD==1,"Sweep eligibility");

static int shore_valid(void){
    const ShoreState *state=&activeContext->shore;
    if(!state->rules)return shore_disabled(state);
    if(state->rules!=LL_RULE_WORKING_SHORE_V1||activeContext->livingShore!=1||
       activeContext->tide.wild!=1||activeContext->social.enabled)return 0;
    for(int i=0;i<MAX;i++){
        if(i>=s.n){if(state->pair[i])return 0;continue;}
        ShoreBodyMap map;
        if(!shore_body_map(s.life+i,state->pair[i],&map))return 0;
    }
    for(int i=0;i<FOOD;i++){
        const Light *p=s.lights+i;
        if(p->type&&(!state->generation[i]||p->type<1||p->type>2||p->birth<0||p->birth>s.tick||
           !(p->x>=0&&p->x<=W&&p->y>=0&&p->y<=H)))return 0;
    }
    return 1;
}
static LLReedLight shore_light(const void *user,int index){
    const LLContext *ctx=user;
    const Light *p=ctx->state.lights+index;
    return (LLReedLight){p->x,p->y,p->type,p->birth,ctx->shore.generation[index]};
}
static float shore_height(const void *user,float x,float y){
    (void)user;
    return elevation(x,y)-coast();
}
static LLReedPose shore_pose(const LLFrond *p){
    return (LLReedPose){p->x,p->y,p->angle,p->born,p->owner};
}
// Keep the production haul and link operations in their original order.
// The light lists from sensing remain usable here. Feeding marks a slot
// empty and no new supply enters between sensing and this query.
static void shore_end(void){
    LLReedSweep sweeps[MAT_MAX];
    int actor[MAT_MAX],count=0;
    for(int i=0;i<s.n;i++){
        int piece=s.life[i].holding;
        if(piece<=0||piece>s.materials.count)continue;
        const LLFrond *p=s.materials.pieces+piece-1;
        if(p->owner!=s.life[i].id)continue;
        actor[count]=i;
        sweeps[count++]=(LLReedSweep){s.tick,piece,LL_SHORE_HELD,p->half,p->width,shore_pose(p)};
    }
    mat_finish();
    if(!count)return;
    int pair[MAT_MAX];
    for(int k=0;k<count;k++){
        LLReedSweep *r=sweeps+k;
        const LLFrond *p=s.materials.pieces+r->piece-1;
        const Mote *a=s.life+actor[k];
        r->after=shore_pose(p);
        pair[r->piece-1]=activeContext->shore.pair[actor[k]];
        if(p->owner!=a->id){
            if(a->energy<=0||s.tick-a->birth>=a->ageLimit)r->release=LL_SHORE_RELEASE_DEATH;
            else if(s.materials.controls&MAT_NO_GRIP)r->release=LL_SHORE_RELEASE_DISABLED;
            else r->release=a->grip<-.14f?LL_SHORE_RELEASE_GRIP:LL_SHORE_RELEASE_STRAIN;
        }
        if(shoreRecord)shoreRecord->haul[shoreRecord->hauls++]=(LLShoreHaul){
            {r->piece,r->before.born},p->revision,a->id,pair[r->piece-1],r->release,
            p->half,p->width,p->grabOffset,{r->before.x,r->before.y,r->before.angle},
            {p->x,p->y,p->angle}};
    }
    LLReedScene scene={s.tick,lightHead,lightNext,activeContext,shore_light,shore_height};
    LLReedMove moves[FOOD];
    LLReedStats stats;
    int n=reed_contacts(sweeps,count,&scene,moves,FOOD,&stats);
    if(shoreRecord){
        shoreRecord->blocked=stats.blocked;
        shoreRecord->unresolved=stats.unresolved;
        if(n<0)shoreRecord->scope.complete=0;
    }
    // Nothing has mutated the frozen pool. Only position changes, once per
    // winning slot. Hunger, energy and fertility wait for ordinary feeding.
    for(int i=0;i<n;i++){
        const LLReedMove *m=moves+i;
        Light *p=s.lights+m->light-1;
        p->x=m->x1;p->y=m->y1;
        if(shoreRecord)shoreRecord->effect[shoreRecord->effects++]=(LLShoreEffect){
            {m->light,m->birth,m->generation},{m->piece,m->born},
            s.materials.pieces[m->piece-1].revision,m->holder,pair[m->piece-1],m->contenders,
            (float)m->time,m->contactX,m->contactY,m->x0,m->y0,m->x1,m->y1};
    }
}
#endif
