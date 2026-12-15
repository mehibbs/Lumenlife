#include "../../LumenCore/Core/tip_contact.h"
#include <assert.h>
#include <stdio.h>
#ifdef NDEBUG
#error Enable assertions
#endif

static LLBlueprintBody body(void){
    LLBlueprintBody b;
    memset(&b,0,sizeof b);
    b.id=37;
    b.scope.tick=4000;
    b.x=200;
    b.y=300;
    b.fy=1;
    b.radius=8;
    b.stage=1;
    b.hipForward=.5f;
    b.power=b.reach=.5f;
    return b;
}

static LLFrond shaft(float x,float y){
    LLFrond p;
    memset(&p,0,sizeof p);
    p.x=x;
    p.y=y;
    p.half=20;
    p.width=8;
    p.wet=.7f;
    p.born=3852;
    return p;
}

static LLTipAnchor bind_tip(const LLTipPose *pose,LLFrond *p){
    LLTipAnchor a;
    assert(ll_tip_primary(pose,p,1,&a)&&a.key);
    assert(!ll_tip_grab(pose,p,&a,.15f)&&!p->owner);
    assert(ll_tip_grab(pose,p,&a,.8f)&&p->owner==pose->id);
    assert(!ll_tip_grab(pose,p,&a,.8f));
    return a;
}

static void close_value(double x,double y){
    assert(fabs(x-y)<=1e-6*fmax(1.,fmax(fabs(x),fabs(y))));
}

static void budget(void){
    LLBlueprintBody b=body();
    LLTipPose pose;
    assert(!ll_tip_pose(&b,0,1,0,0,&pose)&&!pose.count);
    assert(!ll_tip_pose(&b,3,1,2,0,&pose));
    assert(!ll_tip_pose(&b,1,0,0,0,&pose));
    assert(!ll_tip_pose(&b,1,1,0,1,&pose));
    assert(!ll_tip_pose(&b,1,1,2,0,&pose));
    assert(!ll_tip_pose(&b,2,1,0,1,&pose));
    assert(!ll_tip_pose(&b,2,1,1,1,&pose));
    assert(!ll_tip_pose(&b,2,-1,2,4,&pose));
    assert(!ll_tip_pose(&b,2,1,2,-5,&pose));
    assert(!ll_tip_pose(&b,2,1,2,5,&pose));
    int cases=0;
    for(int age=0;age<=2;age++)for(int units=-4;units<=4;units++)
    for(int reach=0;reach<=2;reach++)for(int span=-4;span<=4;span++){
        b.stage=.5f*age;
        b.radius=16.4f*(.65f+.35f*b.stage);
        b.reach=reach==0?.03f:reach==1?.5f:.97f;
        b.d=units/32.f;
        assert(ll_tip_pose(&b,2,37,12,span,&pose));
        const LLTipPad *a=pose.tip,*c=pose.tip+1;
        assert(a->key==37&&c->key==12&&a->area>0&&c->area>0&&a->area+c->area==1);
        double length=b.radius*(1.06+.52*b.reach-b.hipForward);
        double scale=1.+b.d*b.stage;
        double width=6.+9.*b.reach;
        close_value(a->x,b.x-span*b.radius/8.);
        close_value(c->x,b.x+span*b.radius/8.);
        close_value(a->y,b.y+b.radius*b.hipForward+length*scale);
        assert(a->y==c->y&&a->pickupRadius==c->pickupRadius);
        // Pool the two silent copies once. Each separate pad pays for
        // its own squared radius out of the same material.
        double area=(double)a->pickupRadius*a->pickupRadius*(span?2:1);
        close_value(area*length*scale,width*width*length);
        cases++;
    }
    printf("PASS %d shape budgets, signed spreads, invalid counts and keys\n",cases);
}

static void duplication(void){
    LLBlueprintBody b=body();
    LLTipPose one,copy,loss;
    assert(ll_tip_pose(&b,1,12,0,0,&one));
    assert(ll_tip_pose(&b,2,12,37,0,&copy));
    assert(ll_tip_pose(&b,1,37,0,0,&loss));
    assert(copy.tip[0].area==.5f&&copy.tip[1].area==.5f&&loss.tip[0].area==1);
    assert(!memcmp(&one.tip[0].x,&copy.tip[0].x,2*sizeof(float)));
    assert(one.tip[0].pickupRadius==copy.tip[1].pickupRadius);
    LLTipStep reference;
    const LLTipPose *forms[]={&one,&copy,&loss};
    for(int i=0;i<3;i++){
        LLFrond p=shaft(b.x+5,one.tip[0].y-9);
        LLTipAnchor a=bind_tip(forms[i],&p);
        assert(a.key==(i==2?37:12)&&fabsf(a.offset+5)<5e-6f);
        LLTipStep r;
        assert(ll_tip_solve(forms[i],&p,&a,.8f,0,LL_TIP_ACTIVE,&r));
        assert(r.release==LL_SHORE_HELD&&!r.secondary.key&&r.primaryShare==1&&r.moment<0);
        if(i==0)reference=r;
        else assert(!memcmp(&reference,&r,sizeof r));
    }
    puts("PASS silent duplication, pooled pickup, loss and restored full force");
}

static void edges(void){
    LLBlueprintBody b=body();
    b.fx=1;b.fy=0;
    LLTipPose split,one;
    assert(ll_tip_pose(&b,2,12,37,4,&split)&&ll_tip_pose(&b,1,12,0,0,&one));
    LLTipAnchor a;
    for(int side=-1;side<=1;side+=2){
        LLFrond gain=shaft(one.tip[0].x,b.y+11*side);
        assert(ll_tip_primary(&one,&gain,1,&a)&&!a.key);
        assert(ll_tip_primary(&split,&gain,1,&a)&&a.key==(side>0?12:37));
        LLFrond loss=shaft(one.tip[0].x+29*side,b.y);
        assert(ll_tip_primary(&split,&loss,1,&a)&&!a.key);
        assert(ll_tip_primary(&one,&loss,1,&a)&&a.offset==-side*loss.half);
    }
    // Exact tangent on a primary and on the moving secondary. Choose the
    // body radius so the gap is exactly representable in float at both sites.
    float r=split.tip[0].pickupRadius;
    b.radius=2*r;b.y=0;
    assert(ll_tip_pose(&b,2,12,37,4,&split)&&split.tip[0].y==r);
    LLFrond p=shaft(split.tip[0].x,2*r);
    assert(ll_tip_primary(&split,&p,1,&a)&&!a.key);
    p.y=nextafterf(2*r,0);
    assert(ll_tip_primary(&split,&p,1,&a)&&a.key==12);
    p.y=nextafterf(2*r,100.f);
    assert(ll_tip_primary(&split,&p,1,&a)&&!a.key);
    b.y=2*r;
    assert(ll_tip_pose(&b,2,12,37,4,&split)&&split.tip[1].y==r);
    p.y=split.tip[0].y;
    a=bind_tip(&split,&p);
    LLTipAnchor other;
    p.y=2*r;
    assert(ll_tip_secondary(&split,&p,&a,&other)&&!other.key);
    p.y=nextafterf(2*r,0);
    assert(ll_tip_secondary(&split,&p,&a,&other)&&other.key==37);
    p.y=nextafterf(2*r,100.f);
    assert(ll_tip_secondary(&split,&p,&a,&other)&&!other.key);
    puts("PASS paired reach gain and loss on both sides, strict tangencies and adjacent floats");
}

static void competition(void){
    LLBlueprintBody b=body();
    LLTipPose pose;
    LLTipAnchor a,other;
    for(int across=0;across<2;across++){
        b.x=across?240.f:200.f;
        assert(ll_tip_pose(&b,2,12,37,4,&pose));
        LLFrond p[]={shaft(pose.tip[0].x,pose.tip[0].y),shaft(pose.tip[1].x,pose.tip[1].y)};
        p[0].angle=p[1].angle=1.5707963f;
        assert(ll_tip_primary(&pose,p,2,&a)&&a.slot==(across?1:2));
        assert(a.key==(across?12:37)&&!a.distance2);
        LLFrond *selected=p+a.slot-1;
        assert(ll_tip_grab(&pose,selected,&a,.8f));
        // The other tip exactly touches a different shaft. It bears no
        // load there and the same hand cannot take a second grip.
        assert(ll_tip_secondary(&pose,selected,&a,&other)&&!other.key);
        assert(ll_tip_primary(&pose,p,2,&other)&&!other.key&&!other.slot);
        LLTipStep step;
        assert(ll_tip_solve(&pose,selected,&a,.8f,0,LL_TIP_ACTIVE,&step));
        assert(!step.secondary.key&&step.primaryShare==.5f&&!step.secondaryShare);
        LLBlueprintBody rival=b;
        rival.id++;
        LLTipPose next;
        assert(ll_tip_pose(&rival,2,12,37,4,&next));
        assert(ll_tip_primary(&next,p,2,&other)&&other.slot==3-a.slot);
        assert(!ll_tip_secondary(&next,selected,&a,&other));
    }
    // Same shaft, equal distances, keys deliberately reversed.
    assert(ll_tip_pose(&b,2,37,12,4,&pose));
    LLFrond p=shaft(b.x,pose.tip[0].y);
    a=bind_tip(&pose,&p);
    assert(a.key==12&&a.offset>0);
    assert(ll_tip_pose(&b,2,12,37,-4,&pose));
    assert(ll_tip_secondary(&pose,&p,&a,&other)&&other.key==37&&other.offset<0);
    assert(ll_tip_primary(&pose,NULL,0,&other)&&!other.key);
    assert(!ll_tip_primary(&pose,&p,MAT_MAX+1,&other));
    puts("PASS nearest shaft, cell then slot then stable key, reordered tips, rival and one-object limit");
}

static void holding(void){
    LLBlueprintBody b=body();
    b.fx=1;b.fy=0;
    LLTipPose pose;
    assert(ll_tip_pose(&b,2,12,37,4,&pose));
    LLFrond p=shaft(pose.tip[0].x,b.y);
    LLTipAnchor a=bind_tip(&pose,&p);
    LLTipStep step,control;
    assert(a.key==12&&a.offset==0);
    // Move over the other pad. The original tip has left its pickup
    // envelope but the primary anchor holds to the larger strain limit.
    p.y=pose.tip[1].y;
    assert(ll_tip_solve(&pose,&p,&a,.5f,0,LL_TIP_ACTIVE,&step));
    assert(step.strain2==64&&step.release==LL_SHORE_HELD&&step.secondary.key==37&&step.forceY>0);
    assert(step.after.grabOffset==a.offset&&step.after.grabTick==a.grabTick);
    p.y=pose.tip[0].y+1;
    assert(ll_tip_solve(&pose,&p,&a,.5f,0,LL_TIP_ACTIVE,&step));
    assert(ll_tip_solve(&pose,&p,&a,.5f,0,LL_TIP_MUTED,&control));
    assert(!step.secondary.key&&!step.secondaryShare&&step.primaryShare==.5f&&step.forceY<0);
    assert(!memcmp(&step,&control,sizeof step));
    p.y=b.y;
    assert(ll_tip_solve(&pose,&p,&a,.5f,0,LL_TIP_ACTIVE,&step)&&step.secondary.key==37);

    // A release pays this tick's carry. It removes both forces and all
    // incoming slip, including when the other tip still touches.
    p.torque=.12f;p.slipX=2;p.slipY=1;
    assert(ll_tip_solve(&pose,&p,&a,-.14f,0,LL_TIP_ACTIVE,&step)&&step.release==LL_SHORE_HELD);
    assert(ll_tip_solve(&pose,&p,&a,nextafterf(-.14f,-1.f),0,LL_TIP_ACTIVE,&step));
    assert(step.release==LL_SHORE_RELEASE_GRIP&&step.carry>0&&!step.grip);
    assert(!step.after.owner&&!step.after.torque&&!step.after.slipX&&!step.after.slipY);
    assert(!step.primaryShare&&!step.secondaryShare&&!step.forceX&&!step.forceY&&!step.moment);
    assert(step.after.x==p.x&&step.after.y==p.y&&step.after.angle==p.angle&&step.after.wear==p.wear);
    assert(!ll_tip_solve(&pose,&step.after,&a,.8f,0,LL_TIP_ACTIVE,&control));
    // The same actor can bind again in a later tick. Never revive the
    // released anchor, even when the axial coordinate happens to match.
    b.scope.tick++;
    assert(ll_tip_pose(&b,2,12,37,4,&pose));
    p=step.after;
    LLTipAnchor fresh=bind_tip(&pose,&p);
    assert(!ll_tip_solve(&pose,&p,&a,.8f,0,LL_TIP_ACTIVE,&step)&&!step.release);
    assert(ll_tip_solve(&pose,&p,&fresh,.8f,0,LL_TIP_ACTIVE,&step));
    p.born++;
    assert(!ll_tip_solve(&pose,&p,&fresh,.8f,0,LL_TIP_ACTIVE,&step));
    p.born--;p.revision++;
    assert(!ll_tip_solve(&pose,&p,&fresh,.8f,0,LL_TIP_ACTIVE,&step));
    p.revision--;
    p.y=pose.tip[0].y+34.5f;
    assert(ll_tip_solve(&pose,&p,&fresh,.8f,0,LL_TIP_ACTIVE,&step)&&step.release==LL_SHORE_HELD);
    p.y=nextafterf(p.y,500.f);
    assert(ll_tip_solve(&pose,&p,&fresh,.8f,0,LL_TIP_ACTIVE,&step)&&step.release==LL_SHORE_RELEASE_STRAIN);
    assert(!step.after.owner&&!step.forceY&&!step.after.slipY&&step.carry>0);
    assert(!ll_tip_solve(&pose,&p,&fresh,2,0,LL_TIP_ACTIVE,&step));
    assert(!ll_tip_solve(&pose,&p,&fresh,.8f,0,LL_TIP_FULL+1,&step));
    pose.tip[0].area=1;
    assert(!ll_tip_solve(&pose,&p,&fresh,.8f,0,LL_TIP_ACTIVE,&step)&&!step.release);
    puts("PASS persistent primary, secondary separation and return, strict releases, slot reuse and bad state");
}

static void ablation(void){
    LLBlueprintBody b=body();
    LLTipPose pose;
    assert(ll_tip_pose(&b,2,12,37,4,&pose));
    assert(pose.tip[0].x==196&&pose.tip[1].x==204);
    LLFrond p=shaft(200,pose.tip[0].y-4);
    LLTipAnchor a=bind_tip(&pose,&p),other;
    assert(a.key==12&&fabsf(a.offset+4)<4e-6f);
    assert(ll_tip_secondary(&pose,&p,&a,&other)&&other.key==37&&other.offset==-a.offset);
    LLTipStep active,equal,muted,full;
    assert(ll_tip_solve(&pose,&p,&a,.8f,0,LL_TIP_ACTIVE,&active));
    assert(ll_tip_solve(&pose,&p,&a,.8f,0,LL_TIP_EQUAL,&equal));
    assert(ll_tip_solve(&pose,&p,&a,.8f,0,LL_TIP_MUTED,&muted));
    assert(ll_tip_solve(&pose,&p,&a,.8f,0,LL_TIP_FULL,&full));
    assert(active.release==LL_SHORE_HELD&&active.secondary.key==37);
    assert(active.primaryShare==.5f&&active.secondaryShare==.5f);
    assert(equal.primaryShare==1&&!equal.secondaryShare);
    assert(active.forceY==equal.forceY&&active.forceX==equal.forceX);
    assert(active.after.y==equal.after.y&&active.after.x==equal.after.x);
    assert(active.moment==0&&equal.moment<0&&equal.moment==full.moment);
    assert(muted.primaryShare==.5f&&!muted.secondaryShare&&muted.forceY*2==active.forceY);
    assert(active.effort==equal.effort&&active.effort==muted.effort&&active.effort==full.effort);
    assert(active.effort==active.grip+active.carry&&active.grip>0&&active.carry>0);
    printf("PASS same force %.9g, active turn %.9g, primary turn %.9g, effort %.9g\n",
        active.forceY,active.after.torque,equal.after.torque,active.effort);
}

#include "Motion.inc"

int main(void){
    budget();
    duplication();
    edges();
    competition();
    holding();
    ablation();
    mirror();
    stationary();
    bounds();
    interleaved();
    return 0;
}
