#ifndef LL_WORKING_SHORE_H
#define LL_WORKING_SHORE_H
#include "reed_contact.h"

_Static_assert(MAX==256&&FOOD==320&&MAT_MAX==192&&REED_LIGHTS==FOOD&&REED_CELLS==CELLS,
               "Keep the tick record large enough for a full sea");
_Static_assert(REED_HELD==1&&LL_SHORE_HELD==1,"Sweep eligibility");

static int shore_light_valid(const LLContext *ctx,int index){
    const Light *p=ctx->state.lights+index;
    const uint generation=ctx->shore.generation[index];
    int tick=ctx->state.tick;
    if(tick<0||tick>2000000000||p->type<0||p->type>2||p->birth<0||p->birth>tick||
       !(p->x>=0&&p->x<=W&&p->y>=0&&p->y<=H))return 0;
    // Empty slots keep their last allocation counter. At most one ordinary
    // supply per slot per tick, plus three initial nudges and at most one
    // recharge per tick. Even this loose bound fits uint through tick 2e9.
    if(!generation)return !p->type&&!p->birth&&!p->x&&!p->y;
    if(generation>4u+2u*(uint)p->birth)return 0;
    // Decay runs only on the second boundary and uses a strict age test.
    return !p->type||tick/HZ-p->birth/HZ<=(p->type==2?112:86);
}
static int shore_valid(void){
    const ShoreState *state=&activeContext->shore;
    if(!state->rules)return shore_disabled(state);
    if(!shore_rule(state->rules)||activeContext->livingShore!=1||
       activeContext->tide.wild!=1||activeContext->social.enabled||
       s.epoch<1||s.epoch>s.tick+1||s.serial<s.n)return 0;
    // Fixed and v1 have no varying trait. Unoccupied slots in every mode
    // must be byte-zero, including the sign bit of floating-point zero.
    static const float zero[MAX]={0};
    int varying=state->rules==LL_RULE_WORKING_SHORE_V2||state->rules==LL_RULE_SHORE_MARKER;
    int used=varying?s.n:0;
    if(memcmp(state->bias+used,zero,(MAX-used)*sizeof(float)))return 0;
    for(int i=0;i<MAX;i++){
        if(i>=s.n){if(state->pair[i])return 0;continue;}
        if(!(state->bias[i]>=-1&&state->bias[i]<=1))return 0;
        const Mote *a=s.life+i;
        int key=state->pair[i];
        if(!key&&(a->holding||!shore_v2(state->rules)))return 0;
        ShoreBodyPose pose;
        if(a->id>s.serial||!shore_body_pose(a,key?key:SHORE_FRONT_PAIR,&pose))return 0;
        for(int j=0;j<i;j++)if(a->id==s.life[j].id)return 0;
    }
    for(int i=0;i<s.materials.count;i++){
        const LLFrond *p=s.materials.pieces+i;
        if(p->born<0||p->born>s.tick||p->revision<0||
           (p->grabTick&&(p->grabTick<p->born||p->grabTick>s.tick))||
           (p->revision?(p->placed<p->born||p->placed>s.tick):p->placed!=0)||
           !isfinite(p->slipX)||!isfinite(p->slipY)||!isfinite(p->torque))return 0;
    }
    for(int i=0;i<FOOD;i++)if(!shore_light_valid(activeContext,i))return 0;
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
    int actor[MAT_MAX],pair[MAT_MAX],count=0;
    for(int i=0;i<s.n;i++){
        int piece=s.life[i].holding;
        if(piece<=0||piece>s.materials.count)continue;
        const LLFrond *p=s.materials.pieces+piece-1;
        if(p->owner!=s.life[i].id)continue;
        actor[count]=i;
        // A release frees the binding. Preserve the incoming pair for the
        // observation even if the holder dies later in this tick.
        pair[piece-1]=activeContext->shore.pair[i];
        sweeps[count++]=(LLReedSweep){s.tick,piece,LL_SHORE_HELD,p->half,p->width,shore_pose(p)};
    }
    mat_finish();
    if(!count)return;
    for(int k=0;k<count;k++){
        LLReedSweep *r=sweeps+k;
        const LLFrond *p=s.materials.pieces+r->piece-1;
        const Mote *a=s.life+actor[k];
        r->after=shore_pose(p);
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
        /* TEST:light-pushed */
    }
}
#endif
