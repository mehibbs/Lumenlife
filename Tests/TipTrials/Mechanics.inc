enum { HELD,FREE,FIXED,RESERVED };
typedef struct {
    int units,reach,pressure,tips,spread,mode;
} Form;
typedef struct {
    LLTipAnchor anchor;
    int held,second,release,pass;
    double grip,carry,shares,distance,error;
} Outcome;

static LLTipPose develop(LLBlueprintBody b,Form form){
    static const float reach[]={0,.03f,.5f,.97f};
    b.d=form.units/32.f;
    if(form.reach)b.reach=reach[form.reach];
    LLTipPose pose;
    assert(ll_tip_pose(&b,form.tips,1,form.tips==1?0:2,form.spread,&pose));
    return pose;
}
static LLTipAnchor select_shaft(const Input *r,const LLFrond *pieces,int n,Form form){
    LLTipPose pose=develop(r->start.actual.body,form);
    LLTipAnchor hit;
    assert(r->start.grip>.15f&&ll_tip_primary(&pose,pieces,n,&hit));
    if(!r->side&&!form.spread&&!form.reach){
        const LLBlueprintTest *native=r->single+form.units+4;
        assert(hit.slot==native->winner);
        assert(pose.tip[0].x==native->body.targetX&&pose.tip[0].y==native->body.targetY);
        assert(pose.tip[0].pickupRadius==native->body.pickupRadius);
        if(hit.slot==r->start.shaft.reed.slot)assert(hit.offset==native->offset);
    }
    return hit;
}

static LLTipStep pull(const LLTipPose *pose,const LLFrond *p,const LLTipAnchor *anchor,
                      float grip,int died,int mode){
    LLTipStep step;
    int stop=died?LL_SHORE_RELEASE_DEATH:0;
    assert(ll_tip_solve(pose,p,anchor,grip,stop,mode,&step));
    assert(ll_tip_shaft_valid(&step.after)&&step.after.born==anchor->born);
    assert(step.primaryShare>=0&&step.secondaryShare>=0&&step.primaryShare+step.secondaryShare<=1);
    assert(step.after.owner==(step.release==LL_SHORE_HELD?pose->id:0));
    assert(step.after.grabOffset==anchor->offset&&step.after.grabTick==anchor->grabTick);
    LLShoreEffort bill=charge(pose->id,anchor->slot,grip,mat_degree(p),pose->power);
    assert(step.grip==bill.grip&&step.carry==bill.carry&&step.effort==bill.grip+bill.carry);
    if(pose->spread&&mode==LL_TIP_ACTIVE){
        // Compare at this exact pose, even after the two runs have diverged.
        LLTipStep equal,half;
        assert(ll_tip_solve(pose,p,anchor,grip,stop,LL_TIP_EQUAL,&equal));
        assert(ll_tip_solve(pose,p,anchor,grip,stop,LL_TIP_MUTED,&half));
        assert(step.forceX==equal.forceX&&step.forceY==equal.forceY);
        assert(step.after.x==equal.after.x&&step.after.y==equal.after.y);
        assert(step.effort==equal.effort&&step.effort==half.effort);
        assert(step.primaryShare==half.primaryShare&&step.primaryShare+step.secondaryShare==equal.primaryShare);
        assert(!equal.secondaryShare&&!half.secondaryShare);
        if(!step.secondary.key)assert(step.moment==half.moment&&step.moment==equal.moment);
    }
    return step;
}
static void accumulate(Outcome *o,const LLTipStep *step){
    o->release=step->release;
    o->grip+=step->grip;o->carry+=step->carry;
    o->shares+=step->primaryShare+step->secondaryShare;
    if(step->release==LL_SHORE_HELD){
        o->held++;
        o->second+=step->secondaryShare>0;
    }
}
static void score_motion(Outcome *o,const LLFrond *start,const LLFrond *end,double radius){
    double dx=(double)end->x-start->x,dy=(double)end->y-start->y;
    o->distance=sqrt(dx*dx+dy*dy)/radius;
    o->error=fabs(diff(end->angle-start->angle));
    o->pass=o->held==TICKS&&dx*dx+dy*dy>=radius*radius;
    assert(isfinite(o->distance)&&isfinite(o->error)&&o->error<=PI);
    assert(o->second<=o->held&&o->shares<=o->held);
}
static int parent_form(const Input *r,Form form){
    return !form.reach&&!form.pressure&&!form.spread&&form.units==r->start.actual.body.d*32;
}
static void match_parent(const Frame *f,const LLTipStep *step){
    const LLFrond *p=&f->shaft,*q=&step->after;
    assert(q->owner==p->owner&&q->grabTick==p->grabTick&&q->grabOffset==p->grabOffset);
    assert(q->x==p->x&&q->y==p->y&&q->angle==p->angle&&q->torque==p->torque);
    assert(q->slipX==p->slipX&&q->slipY==p->slipY&&q->wear==p->wear);
    assert(f->paid.grip==step->grip&&f->paid.carry==step->carry);
}

#include "Clip.inc"

static Outcome held_motion(const Input *r,const LLFrond *pieces,int n,Form form,int show){
    Outcome o={0};
    o.anchor=select_shaft(r,pieces,n,form);
    int target=r->start.shaft.reed.slot;
    const LLFrond *start=pieces+target-1;
    LLFrond p=*start;
    if(show){
        LLTipPose pose=develop(r->start.actual.body,form);
        assert(o.anchor.slot==target);
        show_frame(&r->start.actual.body,&pose,start,&p,&o,NULL,r->start.actual.body.radius);
    }
    for(int i=0;i<r->frames;i++){
        const Frame *f=r->path+i;
        float pressure=form.pressure==1?.16f:form.pressure==2?1.f:f->pressure;
        if(!i){
            if(o.anchor.slot!=target){
                int links=o.anchor.slot?mat_degree(pieces+o.anchor.slot-1):0;
                LLShoreEffort bill=charge(f->body.id,o.anchor.slot,pressure,links,f->body.power);
                o.grip=bill.grip;o.carry=bill.carry;
                break;
            }
            LLTipPose before=develop(r->start.actual.body,form);
            assert(ll_tip_grab(&before,&p,&o.anchor,pressure));
        }else{
            // Prescribe external loads, not the parent's translation, turn
            // or accumulated wear from straining. Links act by degree only.
            for(int j=0;j<MAT_LINKS;j++)p.links[j]=j<f->links?j+2:0;
            p.wet=f->wet;
            if(!r->side)p.wear=mat_unit(p.wear+(f->wear-r->path[i-1].shaft.wear));
        }
        LLTipPose pose=develop(f->body,form);
        LLTipStep step=pull(&pose,&p,&o.anchor,pressure,f->died,form.mode);
        if(!r->side&&parent_form(r,form))match_parent(f,&step);
        accumulate(&o,&step);
        p=step.after;
        if(show)show_frame(&f->body,&pose,start,&p,&o,&step,r->start.actual.body.radius);
        if(step.release!=LL_SHORE_HELD){
            if(show)for(int j=i+1;j<r->frames;j++){
                const LLBlueprintBody *b=&r->path[j].body;
                LLTipPose afterRelease=develop(*b,form);
                show_frame(b,&afterRelease,start,&p,&o,NULL,r->start.actual.body.radius);
            }
            break;
        }
    }
    score_motion(&o,start,&p,r->start.actual.body.radius);
    return o;
}
