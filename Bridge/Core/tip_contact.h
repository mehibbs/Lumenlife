#ifndef LL_TIP_CONTACT_H
#define LL_TIP_CONTACT_H

// Value-only experiment on copies. Keep one run's post-turn pickup and
// post-movement pull distinct. A caller supplies the current shaft from
// pieces[anchor.slot-1] and discards the anchor on release.
#include <string.h>
#include "growth.h"
#include "material_types.h"
#include "../../Source/ThirdParty/Lumen/LumeBlueprint.h"

typedef struct {
    int key;
    float x,y,area,pickupRadius;
} LLTipPad;
typedef struct {
    int id,tick,count,spread;
    float power;
    LLTipPad tip[2];
} LLTipPose;
typedef struct {
    int slot,born,revision,holder,grabTick,key;
    float offset,distance2;
} LLTipAnchor;

// Develop from the inputs, so changing reach, d or position never reuses
// stale targets. Spread is signed half-separation in eighths of a radius.
// The first key moves along (-fy,fx) for positive spread. A silent copy
// pools both areas at one site, with one pickup envelope and one spring.
static inline int ll_tip_pose(const LLBlueprintBody *body,int count,int key0,int key1,
                              int spread,LLTipPose *out){
    if(!out)return 0;
    memset(out,0,sizeof *out);
    if(!body||body->id<1||body->scope.tick<0||body->scope.tick>2000000000||
       !(body->power>=.03f&&body->power<=.97f&&body->x>=0&&body->x<=1800&&
         body->y>=0&&body->y<=1170&&body->radius<=16.4f)||
       key0<=0||spread< -4||spread>4||
       !(count==1?key1==0&&!spread:count==2&&key1>0&&key1!=key0))return 0;
    LLGrowthTip centre;
    if(!ll_growth_tip(body->x,body->y,body->fx,body->fy,body->radius,body->hipForward,
                      body->reach,body->stage,body->d,&centre))return 0;
    out->id=body->id;
    out->tick=body->scope.tick;
    out->power=body->power;
    out->count=count;
    out->spread=spread;
    for(int i=0;i<count;i++){
        LLTipPad *pad=out->tip+i;
        pad->key=i?key1:key0;
        pad->area=count==1?1.f:.5f;
        pad->x=centre.targetX;
        pad->y=centre.targetY;
        pad->pickupRadius=centre.pickupRadius;
        if(spread){
            float side=body->radius*(i?-spread:spread)*.125f;
            pad->x-=side*body->fy;
            pad->y+=side*body->fx;
            pad->pickupRadius*=sqrtf(pad->area);
        }
    }
    return 1;
}

// Same single-precision direction and endpoint order as the native engine.
static inline float ll_tip_wrap(float a){
    if(a>3.14159265f)a-=6.28318531f;
    if(a< -3.14159265f)a+=6.28318531f;
    return a;
}
static inline float ll_tip_sin(float a){
    float x=ll_tip_wrap(a);
    float y=1.27323954f*x-.405284735f*x*fabsf(x);
    return y*(.775f+.225f*fabsf(y));
}
static inline float ll_tip_clamp(float x,float lo,float hi){
    return x>lo?(x<hi?x:hi):lo;
}
static inline int ll_tip_shaft_valid(const LLFrond *p){
    return p&&p->born>=0&&p->revision>=0&&p->owner>=0&&
        p->half>=14&&p->half<=27&&p->width>=6&&p->width<=10&&
        p->x>=0&&p->x<=1800&&p->y>=0&&p->y<=1170&&fabsf(p->angle)<=3.14159265f&&
        p->wet>=0&&p->wet<=1&&p->wear>=0&&p->wear<=1&&
        isfinite(p->slipX)&&isfinite(p->slipY)&&fabsf(p->torque)<=.175f;
}
static inline int ll_tip_pose_valid(const LLTipPose *pose){
    if(!pose||pose->id<=0||pose->tick<0||pose->tick>2000000000||
       !(pose->power>=.03f&&pose->power<=.97f)||pose->count<1||pose->count>2||
       pose->spread< -4||pose->spread>4||(pose->count==1&&pose->spread))return 0;
    for(int i=0;i<pose->count;i++){
        const LLTipPad *pad=pose->tip+i;
        if(pad->key<=0||pad->area!=(pose->count==1?1.f:.5f)||
           !isfinite(pad->x)||!isfinite(pad->y)||
           !(pad->pickupRadius>0.f&&isfinite(pad->pickupRadius)))return 0;
    }
    return pose->count==1||pose->tip[0].key!=pose->tip[1].key;
}
static inline int ll_tip_touch(const LLTipPad *pad,const LLFrond *p,float *offset,float *distance2){
    // Use mat_grab's hand-minus-centre order for the stored axial offset.
    // Negating the search delta instead changes the sign of an exact zero.
    float dx=pad->x-p->x,dy=pad->y-p->y,bound=pad->pickupRadius+p->half;
    if(dx*dx+dy*dy>bound*bound)return 0;
    float u=ll_tip_sin(p->angle+1.5707963f),v=ll_tip_sin(p->angle);
    *offset=ll_tip_clamp(dx*u+dy*v,-p->half,p->half);
    dx-=*offset*u;
    dy-=*offset*v;
    *distance2=dx*dx+dy*dy;
    return *distance2<pad->pickupRadius*pad->pickupRadius;
}

// Query a free hand. Success with key zero means no geometric contact.
// Scan the entire supplied set. On exact ties preserve native grid order
// (earlier row-major cell, then higher slot), then the smaller stable key.
static inline int ll_tip_primary(const LLTipPose *pose,const LLFrond *pieces,int count,LLTipAnchor *out){
    if(!out)return 0;
    memset(out,0,sizeof *out);
    if(!ll_tip_pose_valid(pose)||count<0||count>MAT_MAX||(!pieces&&count))return 0;
    LLTipAnchor best=*out;
    int order=0;
    for(int j=0;j<count;j++){
        const LLFrond *p=pieces+j;
        if(!ll_tip_shaft_valid(p)||p->born>pose->tick)return 0;
        if(p->owner==pose->id)return 1;
        if(p->owner)continue;
        for(int i=0;i<pose->count;i++){
            const LLTipPad *pad=pose->tip+i;
            float offset,d2;
            if(!ll_tip_touch(pad,p,&offset,&d2))continue;
            int z=(int)ll_tip_clamp(p->x/120.f,0,14)+15*(int)ll_tip_clamp(p->y/120.f,0,9);
            int rank=z*MAT_MAX+(MAT_MAX-1-j);
            if(best.key){
                if(d2>best.distance2)continue;
                if(d2==best.distance2&&(rank>order||(rank==order&&pad->key>best.key)))continue;
            }
            best.slot=j+1;
            best.born=p->born;
            best.revision=p->revision;
            best.holder=pose->id;
            best.grabTick=pose->tick;
            best.key=pad->key;
            best.offset=offset;
            best.distance2=d2;
            order=rank;
        }
    }
    *out=best;
    return 1;
}

static inline int ll_tip_index(const LLTipPose *pose,const LLFrond *p,const LLTipAnchor *a){
    if(!ll_tip_pose_valid(pose)||!a||!ll_tip_shaft_valid(p)||a->slot<1||a->slot>MAT_MAX||
       pose->id!=a->holder||pose->tick<a->grabTick||
       a->grabTick<p->born||p->born!=a->born||p->revision!=a->revision||
       a->key<=0||!(fabsf(a->offset)<=p->half))return -1;
    for(int i=0;i<pose->count;i++)if(pose->tip[i].key==a->key)return i;
    return -1;
}

// Only call for an enabled, free hand. Binds the selected disposable shaft.
static inline int ll_tip_grab(const LLTipPose *pose,LLFrond *p,const LLTipAnchor *a,float pressure){
    int i=ll_tip_index(pose,p,a);
    float offset,d2;
    if(i<0||p->owner||pose->tick!=a->grabTick||!(pressure>.15f&&pressure<=1.f)||
       !ll_tip_touch(pose->tip+i,p,&offset,&d2)||a->offset!=offset||a->distance2!=d2)return 0;
    p->owner=a->holder;
    p->grabTick=a->grabTick;
    p->grabOffset=a->offset;
    p->liftX=p->x;
    p->liftY=p->y;
    p->liftAngle=p->angle;
    p->moving=0;
    return 1;
}

// The primary never slides. The other tip gets a fresh nearest point on
// this same held shaft, or key zero on separation or a pooled contact.
static inline int ll_tip_secondary(const LLTipPose *pose,const LLFrond *p,
                                   const LLTipAnchor *a,LLTipAnchor *out){
    if(!out)return 0;
    memset(out,0,sizeof *out);
    int i=ll_tip_index(pose,p,a);
    if(i<0||p->owner!=a->holder||p->grabTick!=a->grabTick||p->grabOffset!=a->offset)return 0;
    if(pose->count==2&&pose->spread){
        const LLTipPad *other=pose->tip+(1-i);
        float offset,d2;
        if(ll_tip_touch(other,p,&offset,&d2)){
            *out=*a;
            out->key=other->key;
            out->offset=offset;
            out->distance2=d2;
        }
    }
    return 1;
}

enum {
    LL_TIP_ACTIVE=0, // Separate springs where both tips touch.
    LL_TIP_EQUAL=1,  // Same resultant vector, applied only at the primary.
    LL_TIP_MUTED=2,  // Remove the other spring, leave the primary's share.
    LL_TIP_FULL=3    // Entire spring at the primary, regardless of contact.
};
typedef struct {
    LLFrond after;
    LLTipAnchor secondary; // Geometry before integration, including in controls.
    int release;           // LL_SHORE_HELD or LL_SHORE_RELEASE_*
    float load,drag,grip,carry,effort,strain2;
    float primaryShare,secondaryShare,forceX,forceY,moment;
} LLTipStep;

// One held haul at 16 Hz. Pass 0, LL_SHORE_RELEASE_DEATH or
// LL_SHORE_RELEASE_DISABLED for stop. Effort precedes possible release.
// The caller owns weather, wetting/drying, link updates and placement.
// As in rule 110, mass affects locomotion via drag, not the haul spring.
static inline int ll_tip_solve(const LLTipPose *pose,const LLFrond *p,const LLTipAnchor *a,
                               float pressure,int stop,int mode,LLTipStep *out){
    if(!out)return 0;
    LLTipStep step;
    memset(&step,0,sizeof step);
    if(!(pressure>=-1.f&&pressure<=1.f)||mode<LL_TIP_ACTIVE||mode>LL_TIP_FULL||
       (stop&&stop!=LL_SHORE_RELEASE_DEATH&&stop!=LL_SHORE_RELEASE_DISABLED)||
       !ll_tip_secondary(pose,p,a,&step.secondary)){
        *out=step;
        return 0;
    }
    LLFrond *q=&step.after;
    *q=*p;
    int n=!!p->links[0]+!!p->links[1]+!!p->links[2];
    float power=pose->power;
    if(stop==LL_SHORE_RELEASE_DISABLED)step.drag=1.f;
    else {
        float press=pressure>0?pressure:0.f;
        step.load=(p->half*p->width/170.f+.74f*n)/(.57f+.92f*power);
        step.drag=1.f/(1.f+.135f*step.load);
        step.grip=.011f*(press*press)/16.f;
        step.carry=(.028f+.022f*n)/(16.f*(.66f+.58f*power));
        step.effort=step.grip+step.carry;
    }
    int i=pose->tip[0].key==a->key?0:1;
    const LLTipPad *pad=pose->tip+i;
    float u=ll_tip_sin(p->angle+1.5707963f),v=ll_tip_sin(p->angle);
    float dx=pad->x-p->x-a->offset*u,dy=pad->y-p->y-a->offset*v;
    float bound=22.f+25.f*power;
    step.strain2=dx*dx+dy*dy;
    step.release=stop?stop:pressure<-.14f?LL_SHORE_RELEASE_GRIP:
        step.strain2>bound*bound?LL_SHORE_RELEASE_STRAIN:LL_SHORE_HELD;
    if(step.release!=LL_SHORE_HELD){
        q->owner=0;
        q->torque=q->slipX=q->slipY=0;
        *out=step;
        return 1;
    }

    // Resolve both pulls from the same incoming pose. Each half-area tip
    // gets half the stiffness even when its neighbour has lost contact.
    // Preserve the exact native lever and arithmetic order for one site.
    float spring=(.16f+.21f*power)/(1.f+1.48f*n);
    float lever=a->offset/p->half;
    step.primaryShare=pose->spread&&mode!=LL_TIP_FULL?pad->area:1.f;
    float first=spring*step.primaryShare;
    step.forceX=first*dx;
    step.forceY=first*dy;
    step.moment=first*lever*(u*dy-v*dx)/p->half;
    if(step.secondary.key&&(mode==LL_TIP_ACTIVE||mode==LL_TIP_EQUAL)){
        const LLTipPad *other=pose->tip+(1-i);
        float offset=step.secondary.offset;
        float rx=other->x-p->x-offset*u,ry=other->y-p->y-offset*v;
        float second=spring*other->area;
        step.forceX+=second*rx;
        step.forceY+=second*ry;
        if(mode==LL_TIP_ACTIVE){
            step.secondaryShare=other->area;
            lever=offset/p->half;
        }else step.primaryShare+=other->area;
        step.moment+=second*lever*(u*ry-v*rx)/p->half;
    }
    q->torque=ll_tip_clamp(.48f*p->torque+step.moment,-.175f,.175f);
    q->angle=ll_tip_wrap(p->angle+q->torque);
    q->slipX=.43f*p->slipX+step.forceX;
    q->slipY=.43f*p->slipY+step.forceY;
    q->x=ll_tip_clamp(p->x+q->slipX,p->half,1800.f-p->half);
    q->y=ll_tip_clamp(p->y+q->slipY,p->half,1170.f-p->half);
    q->wear=ll_tip_clamp(p->wear+.000018f*(1+step.strain2*.011f),0,1);
    float sx=q->x-q->liftX,sy=q->y-q->liftY;
    if(!q->moving&&sx*sx+sy*sy>=100.f){
        q->moving=1;
        q->moveTick=pose->tick;
    }
    *out=step;
    return 1;
}

#endif
