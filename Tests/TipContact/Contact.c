#include "../../Bridge/Core/tip_contact.h"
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

int main(void){
    duplication();
    ablation();
    return 0;
}
