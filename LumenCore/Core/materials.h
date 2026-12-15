#ifndef LL_MATERIALS_H
#define LL_MATERIALS_H
/* TEST:material-declarations */
// Reed rafts. The motor supplies grip pressure only. Translation, rotation,
// friction, accidental loss, entanglement and shade follow local geometry.
// No target direction, site preference or building command enters a brain.
//
// Transient spatial bins are rebuilt before every tick, like the food grid.
// All durable values, even measuring instruments, are in the world snapshot.
_Static_assert(MAT_VISITORS>=MAX,"One material visit record per living actor");
static int matHead[CELLS],matNext[MAT_MAX];
static float mat_unit(float v){return limit(v,0,1);}
static float mat_random(uint *k){*k=hash(*k+0x9e3779b9u);return (*k>>8)*(1.f/16777216.f);}
static int mat_degree(const LLFrond *p){return !!p->links[0]+!!p->links[1]+!!p->links[2];}
static float mat_axis(float dx,float dy,float angle){return dx*cs(angle)+dy*sn(angle);}
static float mat_dist2(float dx,float dy,float angle,float halfLength){
    float c=cs(angle),v=sn(angle),along=limit(dx*c+dy*v,-halfLength,halfLength);
    return sq(dx-c*along)+sq(dy-v*along);
}
static float mat_separation(float x,float y,const LLFrond *p){
    return mat_dist2(x-p->x,y-p->y,p->angle,p->half);
}
static int mat_touch(const LLFrond *p,const LLFrond *q,float radius){
    if(d2(p->x,p->y,q->x,q->y)>sq(p->half+q->half+radius))return 0;
    float dx=q->x-p->x,dy=q->y-p->y;
    float cx=cs(p->angle),cy=sn(p->angle),vx=cs(q->angle),vy=sn(q->angle);
    float det=__builtin_fabsf(cx*vy-cy*vx);
    if(det>.0001f && __builtin_fabsf(dx*vy-dy*vx)<p->half*det &&
                       __builtin_fabsf(dx*cy-dy*cx)<q->half*det)return 1;
    float r2=radius*radius;
    for(int k=-1;k<=1;k+=2)
        if(mat_separation(p->x+k*cx*p->half,p->y+k*cy*p->half,q)<=r2 ||
           mat_separation(q->x+k*vx*q->half,q->y+k*vy*q->half,p)<=r2)return 1;
    return 0;
}

static void mat_grow(LLFrond *p,int index){
    // Debris beds depend only on geography and the era of deposition.
    // One reed per loosely jittered bank site. Do not look for a creature.
    uint rng=activeContext->seed^(0x73b480c9u+7817u*index+hash((uint)s.tick));
    float x=0,y=0,best=-1;
    for(int k=0;k<14;k++){
        float u=40+mat_random(&rng)*(W-80);
        float v=40+mat_random(&rng)*(H-80);
        float height=elevation(u,v)-coast();
        float bank=1.f/(1.f+.00075f*sq(height-5.f));
        float value=bank*(.36f+.64f*mat_random(&rng));
        if(height>0.f)value+=.24f*mat_random(&rng);
        if(value>best){x=u;y=v;best=value;}
    }
    /* TEST:before-regrowth */
    *p=(LLFrond){0};
    p->originX=p->priorX=p->x=x;
    p->originY=p->priorY=p->y=y;
    p->originAngle=p->priorAngle=p->angle=TAU*mat_random(&rng)-PI;
    p->width=6.f+4.f*mat_random(&rng);
    p->half=14.f+13.f*mat_random(&rng);
    p->wet=.62f+.38f*mat_random(&rng);
    p->born=s.tick;
    /* TEST:after-regrowth */
}
static void materials_begin(void){
    LLMaterials *m=&s.materials;
    if(!frontier() || s.tick<s.firstLand+40*HZ)return;
    if(!m->count){
        m->count=MAT_MAX;
        for(int i=0;i<m->count;i++)mat_grow(m->pieces+i,i);
    }
    memset(matHead,-1,sizeof matHead);
    for(int i=0;i<m->count;i++){
        LLFrond *p=m->pieces+i;
        if(p->wear>=1.f&&!p->owner&&!mat_degree(p))mat_grow(p,i);
        int cell=grid(p->x,p->y);
        matNext[i]=matHead[cell];matHead[cell]=i;
        if((s.tick+i)%HZ==0){
            // Drying is slower under woven canopies. Tidal water restores
            // moisture. No worker identity enters the hydraulic calculation.
            float high=elevation(p->x,p->y)-coast();
            int n=mat_degree(p);
            float damp=mat_unit(1.f-high*.032f);
            float humid=mat_unit(.26f+.72f*damp+.12f*n+.12f*night);
            p->wet=mat_unit(p->wet+(humid-p->wet)*(humid>p->wet?.18f:.018f));
            /* TEST:before-weather-wear */
            p->wear=mat_unit(p->wear+(.00049f+.00054f*(1-p->wet))/(1+.67f*n));
        }
    }
}

#ifdef LL_DESKTOP
#include "shore_body.h"
#include "shore_load.h"
_Static_assert(SHORE_BODY_PAIRS==4&&LL_SHORE_PAIRS==4,"Pair projection capacity");
static float mat_bias(const Mote *a){
    const ShoreState *state=&activeContext->shore;
    return state->rules==LL_RULE_WORKING_SHORE_V2?state->bias[a-s.life]:0.f;
}
static int mat_body(Mote *a,ShoreLoadBody *out){
    ShoreBodyMap front;
    return shore_body_map(a,SHORE_FRONT_PAIR,&front)&&
           shore_load_build(a,&front,mat_bias(a),tide_juvenile(a),out);
}
// Use the same fourteen-unit baseline as locomotion. Both signed grades
// rise uphill, along the heading and along its positive perpendicular.
static int mat_balance_at(Mote *a,const ShoreLoadBody *body,float dry,ShoreLoadPose *out){
    int key=a->holding?activeContext->shore.pair[slot(a)]:0;
    const LLFrond *reed=a->holding?s.materials.pieces+a->holding-1:NULL;
    float rise=0,cross=0;
    if(dry>0){
        float dx=7*body->fx,dy=7*body->fy;
        rise=(elevation(a->x+dx,a->y+dy)-elevation(a->x-dx,a->y-dy))/14;
        cross=(elevation(a->x-dy,a->y+dx)-elevation(a->x+dy,a->y-dx))/14;
    }
    return shore_load_pose(body,key,reed,dry,rise,cross,out);
}
static int mat_balance(Mote *a,const ShoreLoadBody *body,ShoreLoadPose *out){
    return mat_balance_at(a,body,dryArea(a),out);
}
// All pairs compete at their actual hand targets. A reed centre can lie
// up to a half length beyond the visible or reachable part of the shaft.
static ShoreLoadContact mat_contact(const ShoreLoadBody *body,int sensing){
    ShoreLoadContact best={0};
    for(int i=0;i<body->pairs;i++){
        const ShoreLoadPair *hand=body->pair+i;
        float range=28.f+(sensing?92.f:hand->pickupRadius); // 27 plus rounding margin
        int lo=grid(hand->targetX-range,hand->targetY-range);
        int hi=grid(hand->targetX+range,hand->targetY+range);
        for(int cy=lo/15;cy<=hi/15;cy++)for(int cx=lo%15;cx<=hi%15;cx++)
            for(int j=matHead[cy*15+cx];j>=0;j=matNext[j])
                shore_load_contact(body,i+1,s.materials.pieces+j,j+1,&best);
    }
    return best;
}
#endif
/* TEST:hand-definition */
static void mat_hand(const Mote *a,float *hx,float *hy){
#ifdef LL_DESKTOP
    if(activeContext->shore.rules){
        int key=activeContext->shore.pair[a-s.life];
        if(shore_v2(activeContext->shore.rules)){
            ShoreLoadBody loaded;
            if(mat_body((Mote*)a,&loaded)&&key>=1&&key<=loaded.pairs){
                *hx=loaded.pair[key-1].targetX;*hy=loaded.pair[key-1].targetY;
            }else *hx=*hy=0;
            return;
        }
        ShoreBodyMap body;
        if(shore_body_map(a,key,&body)){
            *hx=body.targetX;*hy=body.targetY;return;
        }
    }
#endif
    float arm=rBody((Mote*)a)*(1.06f+.52f*a->reach);
    *hx=a->x+arm*cs(a->angle);*hy=a->y+arm*sn(a->angle);
}
/* TEST:hand-defined */
// The comparison reader must visit exactly these cells, in this order,
// including the strict boundary and the first candidate on a distance tie.
static int mat_nearest_at(const Mote *a,float x,float y,float radius,float *dx,float *dy){
    int z=grid(x,y),which=-1;
    float best=sq(radius);
    for(int cy=(int)mx(0,z/15-1);cy<=mn(9,z/15+1);cy++)
    for(int cx=(int)mx(0,z%15-1);cx<=mn(14,z%15+1);cx++)
    for(int i=matHead[cy*15+cx];i>=0;i=matNext[i]){
        LLFrond *p=s.materials.pieces+i;
        if(p->owner&&p->owner!=a->id)continue;
        if(d2(x,y,p->x,p->y)>sq(radius+p->half))continue;
        float rx=p->x-x,ry=p->y-y;
        float c=cs(p->angle),v=sn(p->angle);
        float s1=limit(-rx*c-ry*v,-p->half,p->half);
        rx+=s1*c;ry+=s1*v;
        float d=sq(rx)+sq(ry);
        if(d<best){which=i;best=d;*dx=rx;*dy=ry;}
    }
    return which;
}
/* TEST:nearest-definition */
static int mat_nearest(Mote *a,float radius,float *dx,float *dy){
    float x,y;mat_hand(a,&x,&y);
    return mat_nearest_at(a,x,y,radius,dx,dy);
}
/* TEST:nearest-defined */
static float mat_pickup_radius(const Mote *a){
#ifdef LL_DESKTOP
    if(blueprint_d(a)!=0){
        ShoreBodyMap map;
        return shore_body_map(a,SHORE_FRONT_PAIR,&map)?map.pickupRadius:0;
    }
#endif
    return 6.f+9.f*a->reach;
}

static void materials_sense(Mote *a,float *f){
    for(int j=0;j<8;j++)f[j]=0;
    if(!s.materials.count)return;
    float dx=0,dy=0,pickup=mat_pickup_radius(a);
    int i;
#ifdef LL_DESKTOP
    if(shore_v2(activeContext->shore.rules)){
        ShoreLoadBody body;
        if(!mat_body(a,&body))return;
        byte *key=activeContext->shore.pair+slot(a);
        ShoreLoadContact best={0};
        if(a->holding)shore_load_contact(&body,*key,s.materials.pieces+a->holding-1,a->holding,&best);
        else best=mat_contact(&body,1);
        *key=(byte)shore_load_binding(&body,a->holding?*key:0,&best);
        i=best.piece-1;
        if(i>=0){dx=best.dx;dy=best.dy;pickup=body.pair[best.pair-1].pickupRadius;}
    }else
#endif
    i=mat_nearest(a,92.f,&dx,&dy);
#ifdef LL_DESKTOP
    if(blueprintProbe&&blueprintProbe->out->id==a->id){
        blueprintProbe->out->sensedThisTick=1;
        blueprintProbe->out->sensed=i+1;
    }
#endif
    if(i>=0){
        LLFrond *p=s.materials.pieces+i;
        float d=root(dx*dx+dy*dy)+.0001f;
        f[0]=mat_unit(1-d/92.f);
        f[1]=f[0]*mat_axis(dx,dy,a->angle)/d;
        f[2]=f[0]*mat_axis(dy,-dx,a->angle)/d;
        f[3]=p->wet*f[0];f[4]=mat_degree(p)/3.f;
        /* TEST:pickup-sense */
        f[6]=mat_unit(1-d/pickup);
    }
    if(a->holding>0&&a->holding<=s.materials.count){
        LLFrond *p=s.materials.pieces+a->holding-1;
        f[5]=1.f;
        f[7]=mat_unit(.1f*root(sq(p->slipX)+sq(p->slipY))+.23f*mat_degree(p));
    }
}
static void mat_grab(Mote *a,int piece,float offset){
    LLMaterials *m=&s.materials;
    LLFrond *p=m->pieces+piece-1;
    /* TEST:before-grab */
    p->grabOffset=offset;
    a->holding=piece;p->owner=a->id;p->grabTick=s.tick;
#ifdef LL_DESKTOP
    if(blueprintProbe&&blueprintProbe->out->id==a->id)blueprintProbe->out->picked=piece;
#endif
    p->liftX=p->x;p->liftY=p->y;p->liftAngle=p->angle;
    p->moving=0;
    ++m->grips;if(!m->firstCarry)m->firstCarry=s.tick;
}
static float materials_drag(Mote *a){
    /* TEST:before-drag */
    LLMaterials *m=&s.materials;
#ifdef LL_DESKTOP
    if(blueprintProbe&&blueprintProbe->out->id==a->id)blueprint_measure(a);
#endif
    if(!m->count||m->controls&MAT_NO_GRIP)return 1;
    /* TEST:grip-enabled */
#ifdef LL_DESKTOP
    if(shore_v2(activeContext->shore.rules)){
        if(!a->holding&&a->grip<=.15f)return 1.f;
        ShoreLoadBody body;
        if(!mat_body(a,&body))return 1.f;
        if(!a->holding){
            // The turn since sensing can change the closest reachable pair.
            ShoreLoadContact best=mat_contact(&body,0);
            if(!best.reachable)return 1.f;
            activeContext->shore.pair[slot(a)]=(byte)shore_load_binding(&body,0,&best);
            mat_grab(a,best.piece,best.offset);
        }
        // Includes native material drag once. Keep the existing cost ledger.
        ShoreLoadPose pose;
        return mat_balance(a,&body,&pose)?pose.propulsion:1.f;
    }
#endif
    if(/* TEST:pickup-guard */ !a->holding&&a->grip>.15f){
        float dx=0,dy=0;
        int i=mat_nearest(a,mat_pickup_radius(a),&dx,&dy);
        if(i>=0 /* TEST:pickup-choice */){
            LLFrond *p=m->pieces+i;
            float x,y;mat_hand(a,&x,&y);
            mat_grab(a,i+1,limit(mat_axis(x-p->x,y-p->y,p->angle),-p->half,p->half));
        }
    }
    if(!a->holding)return 1.f;
    LLFrond *p=m->pieces+a->holding-1;
    float load=(p->half*p->width/170.f+.74f*mat_degree(p))/(.57f+.92f*a->power);
    return 1.f/(1+.135f*load);
}

// Thermal load is part of ordinary movement cost. The largest local shaded
// fraction applies. A credit is only the positive, *incremental* cost saved
// over replacing that reed at its last position or using the runner up.
// No points are awarded to the owner. Prior reed hydration is held constant.
static float mat_shade(float separation2,float depth,float wet,int joints,float wear){
    return sq(mat_unit(1-separation2/sq(24.f+depth*.75f+4.f*joints)))*
        (.16f+.30f*wet+.064f*joints)*(1.f-.56f*wear);
}
// Death compacts the life array from the end. Resolve the previous visit
// by stable identity on a slot change, even when a replay begins mid-visit.
static void mat_visit(Mote *a){
    LLExposure *v=s.materials.visits+slot(a);
    if(v->actor!=a->id){
        *v=(LLExposure){0};v->actor=a->id;
        for(int j=slot(a)+1;j<MAX;j++){
            LLExposure *old=s.materials.visits+j;
            if(old->actor==a->id){*v=*old;*old=(LLExposure){0};break;}
        }
    }
    if(v->visited&&!v->away){
        LLFrond *p=s.materials.pieces+v->visited-1;
        if(d2(a->x,a->y,p->x,p->y)>sq(72.f))v->away=1;
    }
}
static void mat_credit(Mote *a,int i,float saving){
    LLMaterials *m=&s.materials;
    LLFrond *p=m->pieces+i;
    LLExposure *v=m->visits+slot(a);
    p->saved+=saving;m->saved+=saving;a->assist=saving;
    if(p->joined&&a->id!=p->maker)p->jointSaved+=saving;
    if(v->piece!=i+1||v->revision!=p->revision||s.tick-v->tick>HZ){
        v->piece=i+1;v->revision=p->revision;v->paid=0;v->energy=0;
    }
    /* TEST:before-visit-credit */
    v->tick=s.tick;v->energy+=saving;
    if(v->paid||v->energy<.056f)return;
    v->paid=1;
    if(!p->paid){
        p->paid=s.tick;m->useful++;
        if(!m->firstTool){m->firstTool=s.tick;m->toolPiece=i+1;}
    }
    if(!m->firstUse)m->firstUse=s.tick;
    if(v->visited==i+1&&v->away&&v->visitRevision==p->revision&&v->visitBorn==p->born&&
       s.tick-v->visitTick>6*HZ){p->returns++;m->returns++;}
    v->visited=i+1;v->visitRevision=p->revision;v->visitBorn=p->born;v->visitTick=s.tick;v->away=0;
    p->user=a->id;p->userGen=a->gen;p->uses++;p->useTick=s.tick;m->uses++;
    if(!p->toolTick)p->toolTick=s.tick;
    if(p->maker!=a->id){
        p->shared++;m->shared++;p->foreignTick=s.tick;p->foreignUser=a->id;p->foreignGen=a->gen;
        if(!m->firstShared){m->firstShared=s.tick;m->sharedPiece=i+1;}
    }
    m->lastPiece=i+1;m->lastActor=p->maker;m->lastUser=a->id;
}
#ifdef LL_DESKTOP
#include "renewal.h"
#endif
static float materials_cost(Mote *a,float cost){
    /* TEST:cost-declarations */
    LLMaterials *m=&s.materials;
    a->assist=0;
    if(!m->count)return cost;
    mat_visit(a);
    float grip=0.f,carry=0.f;
    if(!(m->controls&MAT_NO_GRIP)){
        grip=.011f*sq(mx(0.f,a->grip))/HZ;
        if(a->holding)carry=(.028f+.022f*mat_degree(m->pieces+a->holding-1))/
                             (HZ*(.66f+.58f*a->power));
    }
    const float effort=grip+carry;
#ifdef LL_DESKTOP
    if(shoreRecord)shoreRecord->effort[shoreRecord->efforts++]=(LLShoreEffort){
        a->id,a->holding,a->holding?activeContext->shore.pair[slot(a)]:0,grip,carry};
#endif
    /* TEST:material-effort */
    if(m->controls&MAT_NO_COVER)return cost+effort;
    int z=grid(a->x,a->y),best=-1;
    float high=0.f,other=0.f;
    for(int cy=(int)mx(0,z/15-1);cy<=mn(9,z/15+1);cy++)
    for(int cx=(int)mx(0,z%15-1);cx<=mn(14,z%15+1);cx++)
    for(int i=matHead[cy*15+cx];i>=0;i=matNext[i]){
        LLFrond *p=m->pieces+i;
        /* TEST:shade-candidate */
        if(p->owner||d2(p->x,p->y,a->x,a->y)>sq(72.f))continue;
        /* TEST:shade-filter */
        if((m->controls&MAT_WILD_COVER)&&p->revision)continue;
        float cover=mat_shade(mat_separation(a->x,a->y,p),p->width,p->wet,mat_degree(p),p->wear);
        if(cover>high){other=high;high=cover;best=i;}
        else if(cover>other)other=cover;
    }
    if(best>=0){
        LLFrond *p=m->pieces+best;
        /* TEST:shade-winner */
        if(p->maker&&p->placed&&s.tick>p->placed){
            float old=mat_dist2(a->x-p->priorX,a->y-p->priorY,p->priorAngle,p->half);
            float previous=mat_shade(old,p->width,p->wet,mat_degree(p),p->wear);
            // A later incidental bump must never earn a previous worker
            // a benefit beyond that of the documented placement.
            float settled=mat_dist2(a->x-p->settledX,a->y-p->settledY,p->settledAngle,p->half);
            float cap=mat_shade(settled,p->width,p->wet,mat_degree(p),p->wear);
            float saving=cost*(mn(high,cap)-mx(other,previous));
            if(saving>.00001f){
#ifdef LL_DESKTOP
                int uses=p->uses;
#endif
                mat_credit(a,best,saving);
#ifdef LL_DESKTOP
                if(renewalRecord)renewal_shade(a,best,cost-cost*(1-high),saving,p->uses!=uses);
#endif
            }
        }
    }
#ifdef LL_DESKTOP
    // Actual shade discount, independent of attribution to a past mover.
    if(footingRecord)footingRecord->actor[slot(a)].shade=cost-cost*(1-high);
#endif
    /* TEST:shade-resolved */
    return cost*(1-high)+effort;
}
static void mat_unlink(int a,int b){
    /* TEST:before-unlink */
    LLMaterials *m=&s.materials;
#ifdef LL_DESKTOP
    if(renewalRecord)renewal_link(a,b,NULL);
#endif
    for(int k=0;k<3;k++){
        if(m->pieces[a].links[k]==b+1)m->pieces[a].links[k]=0;
        if(m->pieces[b].links[k]==a+1)m->pieces[b].links[k]=0;
    }
    if(!mat_degree(m->pieces+a)){m->pieces[a].joined=0;m->pieces[a].jointSaved=0;}
    if(!mat_degree(m->pieces+b)){m->pieces[b].joined=0;m->pieces[b].jointSaved=0;}
    m->pieces[a].broken=m->pieces[b].broken=s.tick;
    m->links--;m->breaks++;
}
static void mat_place(int i,Mote *a){
    LLMaterials *m=&s.materials;
    LLFrond *p=m->pieces+i;
    p->previousWorker=p->maker;p->maker=a->id;p->gen=a->gen;
    p->priorX=p->liftX;p->priorY=p->liftY;p->priorAngle=p->liftAngle;
    p->settledX=p->x;p->settledY=p->y;p->settledAngle=p->angle;
    p->placed=s.tick;p->revision++;p->paid=0;p->foreignTick=0;p->jointSaved=0;
    m->placements++;m->lastPiece=i+1;m->lastActor=a->id;
}
static void mat_bind_mode(int index,Mote *a,int tipOnly);
static void mat_bind(int index,Mote *a){mat_bind_mode(index,a,0);}
static void mat_bind_mode(int index,Mote *a,int tipOnly){
    LLMaterials *m=&s.materials;
    LLFrond *p=m->pieces+index;
#ifdef LL_DESKTOP
    int opportunities=0;
#endif
    for(int j=0;j<m->count;j++){
        LLFrond *q=m->pieces+j;
        if(index==j||q->owner||p->wet+q->wet<.50f)continue;
        if(!mat_touch(p,q,(p->width+q->width)*.5f+2.f))continue;
        int l=-1,r=-1,bond=0;
        for(int k=0;k<3;k++){
            if(!p->links[k])l=k;
            if(!q->links[k])r=k;
            if(p->links[k]==j+1)bond=1;
        }
        if(l<0||r<0||bond)continue;
#ifdef LL_DESKTOP
        if(tipOnly){
            if(!mat_fresh_contact(p,q))continue;
            opportunities++;
            LLRelease *event=renewalRecord&&renewalRecord->releases?
                renewalRecord->release+renewalRecord->releases-1:NULL;
            if(event)event->tipEligible=opportunities;
            if(renewalBypass){
                // Count exactly as many additions as there are free sockets.
                if(opportunities>=MAT_LINKS-mat_degree(p))break;
                continue;
            }
            // Only the first actual new joint qualifies this placement.
            if(opportunities==1)mat_place(index,a);
            if(event)event->tipBound=opportunities;
        }
        LLRenewalLink *link=renewalRecord?renewal_link(index,j,a):NULL;
#endif
        p->links[l]=j+1;q->links[r]=index+1;
        if(!p->builder)p->builder=a->id;
        if(!q->builder)q->builder=a->id;
        if(!p->joined)p->joined=s.tick;
        if(!q->joined)q->joined=s.tick;
        ++m->joins;++m->links;
        /* TEST:link-added */
        if(!m->firstBuild){m->firstBuild=s.tick;m->buildPiece=index+1;}
        if((p->broken>p->fixed&&p->broken<s.tick)||(q->broken>q->fixed&&q->broken<s.tick)){
            p->fixed=q->fixed=s.tick;m->repairs++;
            /* TEST:before-repair-wear */
            p->wear*=.79f;q->wear*=.79f;
            /* TEST:after-repair-wear */
#ifdef LL_DESKTOP
            if(link){link->repair=1;link->wearAfter=p->wear;link->peerWearAfter=q->wear;}
#endif
            if(!m->firstRepair){m->firstRepair=s.tick;m->repairPiece=index+1;}
        }
        /* TEST:join-without-repair */
    }
}
static void mat_release(Mote *a,LLFrond *p){
    int i=a->holding-1;
    /* TEST:before-release */
    p->owner=0;a->holding=0;p->torque=p->slipX=p->slipY=0;
#ifdef LL_DESKTOP
    if(shore_v2(activeContext->shore.rules))activeContext->shore.pair[slot(a)]=0;
#endif
    if(d2(p->liftX,p->liftY,p->x,p->y)<sq(10.f)){
#ifdef LL_DESKTOP
        if(activeContext->shore.rules==LL_RULE_RENEWAL&&!p->broken&&mat_tip2(p)>=sq(LL_RENEWAL_TRAVEL))
            mat_bind_mode(i,a,1);
#endif
        return;
    }
    mat_place(i,a);
    mat_bind(i,a);
}
static void mat_haul(Mote *a){
    LLMaterials *m=&s.materials;
    LLFrond *p=m->pieces+a->holding-1;
    // The observer must also sample strain when another condition alone
    // would release the grip. Keep the ordinary early exit otherwise.
    int drop=a->grip<-.14f||a->energy<=0||s.tick-a->birth>=a->ageLimit||m->controls&MAT_NO_GRIP;
    if(drop
#ifdef LL_DESKTOP
       &&!renewalRecord
#endif
    ){
        mat_release(a,p);return;
    }
    float x,y;mat_hand(a,&x,&y);
    float u=cs(p->angle),v=sn(p->angle);
    float dx=x-p->x-p->grabOffset*u,dy=y-p->y-p->grabOffset*v;
    float strain=sq(dx)+sq(dy);
    float limit2=sq(22.f+25.f*a->power);
    if(drop||strain>limit2){
#ifdef LL_DESKTOP
        LLRelease *r=renewalRecord?renewal_release(a,p,strain,limit2):NULL;
#endif
        mat_release(a,p);
#ifdef LL_DESKTOP
        if(r){
            r->newRevision=p->revision;
            r->joins=renewalRecord->links-r->firstLink;
            for(int k=r->firstLink;k<renewalRecord->links;k++)
                if(renewalRecord->link[k].repair)r->flags|=LL_RELEASE_REJOIN;
        }
#endif
        return;
    }
    int n=mat_degree(p);
    float lever=p->grabOffset/p->half;
    float spring=(.16f+.21f*a->power)/(1.f+1.48f*n);
    p->torque=limit(.48f*p->torque+spring*lever*(u*dy-v*dx)/p->half,-.175f,.175f);
    p->angle=diff(p->angle+p->torque);
    p->slipX=.43f*p->slipX+spring*dx;p->slipY=.43f*p->slipY+spring*dy;
    p->x=limit(p->x+p->slipX,p->half,W-p->half);p->y=limit(p->y+p->slipY,p->half,H-p->half);
    p->wear=mat_unit(p->wear+.000018f*(1+strain*.011f));
    if(!p->moving&&d2(p->x,p->y,p->liftX,p->liftY)>=sq(10.f)){
        p->moving=1;p->moveTick=s.tick;m->moves++;
        if(!m->firstMove){m->firstMove=s.tick;m->movePiece=a->holding;}
    }
}

static int mat_distinct(int *ids,int n,int id){
    if(!id)return n;
    for(int i=0;i<n;i++)if(ids[i]==id)return n;
    ids[n]=id;return n+1;
}
static void mat_sites(void){
    LLMaterials *m=&s.materials;
    if(m->firstSite||m->links<2||m->shared<2)return;
    int queue[MAT_MAX],workers[MAT_MAX],users[MAT_MAX];
    byte seen[MAT_MAX]={0};
    for(int i=0;i<m->count;i++){
        if(seen[i]||!mat_degree(m->pieces+i))continue;
        int n=1,nw=0,nu=0,older=0,oldest=s.tick,most=0,youngest=0,worked=0,moving=0;
        int used=-1,first=s.tick,last=0;
        float x=0,y=0,paid=0;
        queue[0]=i;seen[i]=1;
        for(int k=0;k<n;k++){
            LLFrond *p=m->pieces+queue[k];
            x+=p->x;y+=p->y;
            if(p->owner)moving=1;
            if(p->joined<oldest)oldest=p->joined;
            if(p->foreignTick>=p->joined&&p->foreignTick&&p->maker&&p->jointSaved>=.056f){
                ++worked;
                nw=mat_distinct(workers,nw,p->maker);
                if(p->gen>youngest)youngest=p->gen;
                if(p->gen<older||!older)older=p->gen;
                nu=mat_distinct(users,nu,p->foreignUser);
                if(p->foreignGen>most)most=p->foreignGen;
                paid+=p->jointSaved;
                if(p->foreignTick<first)first=p->foreignTick;
                if(p->foreignTick>last){last=p->foreignTick;used=queue[k];}
            }
            for(int j=0;j<3;j++){
                int b=p->links[j]-1;
                if(b>=0&&!seen[b]){seen[b]=1;queue[n++]=b;}
            }
        }
        // This is a camera trigger, never a reward, spawn or actuator.
        if(n>=3&&!moving&&nw>=2&&nu>=2&&worked>=2&&last-first>=3*HZ &&
           s.tick-oldest>=10*HZ && (most>older || youngest>older)){
            const LLFrond *p=m->pieces+used;
            m->firstSite=s.tick;m->sitePiece=used+1;
            m->siteMaker=p->maker;m->siteUser=p->foreignUser;
            m->siteCount=n;m->siteMakers=nw;m->siteUsers=nu;m->siteAge=s.tick-oldest;
            m->siteGen=most;m->siteOldest=oldest;m->siteFirst=first;m->siteLast=last;
            m->siteX=x/n;m->siteY=y/n;m->siteSaved=paid;
            return;
        }
    }
}
static void mat_finish(void){
    LLMaterials *m=&s.materials;
    if(!m->count)return;
    byte handled[MAT_MAX]={0};
    for(int i=0;i<s.n;i++){
        Mote *a=s.life+i;
        if(!a->holding)continue;
        if(a->holding<1||a->holding>m->count||m->pieces[a->holding-1].owner!=a->id){a->holding=0;continue;}
        handled[a->holding-1]=1;
        /* TEST:before-haul */
        mat_haul(a);
        /* TEST:after-haul-reed */
    }
    for(int i=0;i<m->count;i++){
        LLFrond *p=m->pieces+i;
        if(p->owner&&!handled[i])p->owner=0;
        for(int k=0;k<3;k++){
            int j=p->links[k]-1;
            if(j<=i)continue;
            LLFrond *q=m->pieces+j;
            if(p->wear>=1||q->wear>=1||((handled[i]||handled[j])&&!mat_touch(p,q,(p->width+q->width)*.5f+5.f)))
                mat_unlink(i,j);
        }
    }
    mat_sites();
}
static int materials_valid(void){
    LLMaterials *m=&s.materials;
    if(m->count<0||m->count>MAT_MAX||s.n<0||s.n>MAX)return 0;
    if(m->controls<0||m->controls>7||m->links<0||m->links>m->count*MAT_LINKS/2||
       m->joins<m->links||m->joins-m->links!=m->breaks||!(m->saved>=0&&m->saved<1e12f))return 0;
    if(m->firstSite&&(m->sitePiece<1||m->sitePiece>m->count||m->siteCount<3||
        m->siteCount>m->count||m->siteMakers<2||m->siteUsers<2||m->siteSaved<=0))return 0;
    byte held[MAT_MAX]={0};
    for(int i=0;i<s.n;i++){
        const Mote *a=s.life+i;
        if(!a->holding)continue;
        if(a->holding<1||a->holding>m->count)return 0;
        int j=a->holding-1;
        if(held[j]||m->pieces[j].owner!=a->id)return 0;
        held[j]=1;
    }
    for(int i=0;i<MAT_VISITORS;i++){
        const LLExposure *v=m->visits+i;
        if(v->piece<0||v->piece>m->count||v->visited<0||v->visited>m->count)return 0;
    }
    int edges=0;
    for(int i=0;i<m->count;i++){
        const LLFrond *p=m->pieces+i;
        if(!(p->x>=0&&p->x<=W&&p->y>=0&&p->y<=H&&p->angle>=-PI&&p->angle<=PI&&
             p->wet>=0&&p->wet<=1&&p->wear>=0&&p->wear<=1&&p->saved>=0&&
             p->width>=6&&p->width<=10&&p->half>=14&&p->half<=27&&
             __builtin_fabsf(p->grabOffset)<=p->half&&held[i]==!!p->owner))return 0;
        for(int k=0;k<3;k++){
            if(!p->links[k])continue;
            if(p->links[k]<1||p->links[k]>m->count||p->links[k]==i+1)return 0;
            int j=p->links[k]-1;
            int reciprocal=0;
            for(int z=0;z<3;z++)reciprocal+=m->pieces[j].links[z]==i+1;
            if(reciprocal!=1)return 0;
            edges++;
        }
    }
    return edges==m->links*2;
}
#endif
