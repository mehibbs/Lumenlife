#ifndef LL_SHORE_BODY_H
#define LL_SHORE_BODY_H
#include "growth.h"
// Internal to the native core, after brain.h and mat_degree. Use a live
// Mote from the active context. These are derived views, never checkpoint data.
enum { SHORE_BODY_VERSION=1, SHORE_BODY_PAIRS=4, SHORE_FRONT_PAIR=1 };

// Body-local coordinates in radii. Forward follows the heading in radians.
// The two hips are (forward, +/-side), with +side along (-sin, cos).
// Pair keys run from 1 at the front to pairs at the rear within one life.
typedef struct { float forward,side; } ShoreBodyHip;
typedef struct {
    int version,pairs,gripPair;
    ShoreBodyHip hip[SHORE_BODY_PAIRS];  // index = key - 1
    float radius,pickupRadius,targetX,targetY;  // native XY and lengths
} ShoreBodyMap;

static float blueprint_d(const Mote *a){
    if(activeContext->shore.rules!=LL_RULE_BLUEPRINT&&activeContext->shore.rules!=LL_RULE_TASTE)return 0;
    return blueprint_applied(activeContext,(int)(a-s.life))*(1.f/LL_BLUEPRINT_DENOMINATOR);
}
static float blueprint_stage(const Mote *a){
    return mn(1.f,(float)(s.tick-a->birth)/maturity((Mote*)a));
}
static int blueprint_tip(const Mote *a,const ShoreBodyMap *map,float reach,float d,LLGrowthTip *tip){
    return ll_growth_tip(a->x,a->y,cs(a->angle),sn(a->angle),map->radius,map->hip[0].forward,
                         reach,blueprint_stage(a),d,tip);
}

static int shore_body_map(const Mote *a,int pair,ShoreBodyMap *out){
    if(!out)return 0;
    memset(out,0,sizeof *out);
    if(!activeContext||!a||a->id<=0||s.tick<0||s.tick>2000000000||
       a->birth>s.tick||a->birth< -24*HZ||
       !(a->gene[0]>=0&&a->gene[0]<=1&&a->gene[2]>=0&&a->gene[2]<=1&&
         a->gene[5]>=0&&a->gene[5]<=1&&a->reach>=.03f&&a->reach<=.97f&&
         a->power>=.03f&&a->power<=.97f&&a->x>=0&&a->x<=W&&a->y>=0&&a->y<=H&&
         a->angle>=-PI&&a->angle<=PI))return 0;
    int count=legs((Mote*)a);
    if(count<2||count>SHORE_BODY_PAIRS||pair<1||pair>count)return 0;
    out->version=SHORE_BODY_VERSION;
    out->pairs=count;
    out->gripPair=pair;
    for(int i=0;i<count;i++){
        float station=1.f-2.f*i/(count-1);
        out->hip[i].forward=(.49f+.105f*a->gene[0])*station;
        out->hip[i].side=.53f+.07f*(1-station*station);
    }
    out->radius=rBody((Mote*)a);
    float d=blueprint_d(a);
    if(d!=0&&pair==SHORE_FRONT_PAIR){
        LLGrowthTip tip;
        if(!blueprint_tip(a,out,a->reach,d,&tip))return 0;
        out->targetX=tip.targetX;out->targetY=tip.targetY;
        out->pickupRadius=tip.pickupRadius;
        return 1;
    }
    out->pickupRadius=6.f+9.f*a->reach;
    // Keep mat_hand's evaluation order for the ordinary front grasp. Rebinding
    // moves the single target with the hips, preserving extension from them.
    float arm=out->radius*(1.06f+.52f*a->reach);
    if(pair!=SHORE_FRONT_PAIR)arm+=out->radius*(out->hip[pair-1].forward-out->hip[0].forward);
    out->targetX=a->x+arm*cs(a->angle);
    out->targetY=a->y+arm*sn(a->angle);
    return 1;
}

// palm.local[0..7] and palm axis 0 (grip) belong to map.gripPair. In order
// they sense proximity, forward, side, wetness, links, holding, reach and
// resistance. Inputs 8..11 are bias, energy, reach and power, then memory.
// Axes 1 and 2 adjust whole-body turn and pace. No independent leg motors.
typedef struct {
    ShoreBodyMap map;
    int decisionTick;     // zero until the first hand decision
    float local[8],grip;
    int activePair,piece,born,revision,grabTick;  // zero when unheld
    float offset,x,y,slipX,slipY,load;
} ShoreBodyPose;
_Static_assert(PALM_AXES==3&&PALM_INPUTS==22 /* TEST:shore-extra-inputs */ &&
               sizeof(((LLPalm*)0)->local)==sizeof(((ShoreBodyPose*)0)->local),
               "Check the body bindings when the hand policy changes");

// Read a completed tick. The sensors retain the last decision even after a
// release. A valid free hand has a target but no point of purchase.
static int shore_body_pose(const Mote *a,int pair,ShoreBodyPose *out){
    if(!out)return 0;
    memset(out,0,sizeof *out);
    if(!activeContext||!a||a->palm.decisions<0||!(a->grip>=-1&&a->grip<=1))return 0;
    if(a->palm.decisions&&(a->think<=6||a->think-6>s.tick||
       !bounded(a->palm.local,8,1.01f)))return 0;
    const LLMaterials *m=&s.materials;
    if(m->count<0||m->count>MAT_MAX||a->holding<0||a->holding>m->count)return 0;
    const LLFrond *p=a->holding?m->pieces+a->holding-1:0;
    if(p&&(p->owner!=a->id||p->revision<0||p->born<0||p->born>p->grabTick||
           p->grabTick<a->birth||p->grabTick>s.tick||
           !(p->half>=14&&p->half<=27&&p->width>=6&&p->width<=10&&
             p->grabOffset>=-p->half&&p->grabOffset<=p->half&&
             p->x>=0&&p->x<=W&&p->y>=0&&p->y<=H&&p->angle>=-PI&&p->angle<=PI&&
             isfinite(p->slipX)&&isfinite(p->slipY))))return 0;
    if(!shore_body_map(a,pair,&out->map))return 0;
    if(a->palm.decisions){
        out->decisionTick=a->think-6;
        memcpy(out->local,a->palm.local,sizeof out->local);
    }
    out->grip=a->grip;
    if(!p)return 1;
    out->activePair=out->map.gripPair;
    out->piece=a->holding;
    out->born=p->born;
    out->revision=p->revision;
    out->grabTick=p->grabTick;
    // Both palms track the shaft. Slip is the native haul accumulator per
    // tick. The point below already includes the motion of this tick.
    out->offset=p->grabOffset;
    out->x=p->x+p->grabOffset*cs(p->angle);
    out->y=p->y+p->grabOffset*sn(p->angle);
    out->slipX=p->slipX;
    out->slipY=p->slipY;
    // Current load. A link may have broken since materials_drag ran.
    out->load=(p->half*p->width/170.f+.74f*mat_degree(p))/(.57f+.92f*a->power);
    return 1;
}
#endif
