// Compare against the original selector, movement debit and haul. The
// helper never steps the world. Only this fixture drives the reference.
#include <assert.h>
#include <stdio.h>
#include "../../LumenCore/LumenCore.c"
#include "../../LumenCore/Core/tip_contact.h"
#ifdef NDEBUG
#error Enable assertions
#endif

static LLContext world,before;
static LLShoreTick bill;

static LLBlueprintBody current(Mote *a){
    ShoreBodyMap map;
    LLBlueprintBody b;
    assert(shore_body_map(a,1,&map)&&blueprint_pose(a,&map,NULL,&b));
    return b;
}

static LLTipPose form(const LLBlueprintBody *b,int count){
    LLTipPose pose;
    assert(ll_tip_pose(b,count,12,count==2?37:0,0,&pose));
    for(int i=0;i<count;i++){
        const LLTipPad *pad=pose.tip+i;
        assert(pad->x==b->targetX&&pad->y==b->targetY&&pad->pickupRadius==b->pickupRadius);
    }
    return pose;
}

// Populate a free central shaft with a known link degree. Background
// shafts stay outside the pickup area. No link creation or ageing here.
static void sample(int pairs,int age,int units,int links,int scenario){
    Mote *a=s.life;
    s.tick=4001;
    s.firstLand=3000;
    s.n=1;
    a->x=600;
    a->y=420;
    a->energy=64;
    a->grip=.72f;
    a->holding=0;
    a->angle=(scenario-3)*.51f;
    a->gene[0]=(pairs-2)*.5f;
    a->gene[2]=a->gene[5]=.2f+.3f*(pairs-2);
    a->birth=s.tick-maturity(a)*age/2;
    a->power=pairs==2?.03f:pairs==4?.97f:.5f;
    a->reach=age==0?.03f:age==1?.5f:.97f;
    world.blueprint.gene[0].units=(signed char)units;
    LLBlueprintBody b=current(a);
    assert(b.pairs==pairs&&b.d==units/32.f);
    LLMaterials *m=&s.materials;
    memset(m,0,sizeof *m);
    m->controls=MAT_NO_COVER;
    m->count=1+links;
    LLFrond *p=m->pieces;
    p->born=3800;
    p->half=links==3?27:14;
    p->width=links==3?10:6;
    p->angle=scenario?(scenario-4)*.74f:0.f;
    p->x=b.targetX;
    p->y=b.targetY;
    if(scenario){
        p->x+=cs(p->angle)*8.f-sn(p->angle)*2.f;
        p->y+=sn(p->angle)*8.f+cs(p->angle)*2.f;
    }
    p->wet=age*.5f;
    p->wear=.5f;
    for(int j=1;j<=links;j++){
        p[j]=*p;
        p[j].x+=200;
        memset(p[j].links,0,sizeof p[j].links);
        p[j].links[0]=1;
        p->links[j-1]=j+1;
    }
    materials_begin();
    LLFrond original[]={*p,*p};
    LLTipAnchor anchor[2];
    for(int i=0;i<2;i++){
        LLTipPose pose=form(&b,i+1);
        assert(ll_tip_primary(&pose,p,m->count,anchor+i)&&anchor[i].slot==1&&anchor[i].key==12);
        assert(ll_tip_grab(&pose,original+i,anchor+i,a->grip));
    }
    assert(materials_drag(a)<1&&a->holding==1);
    for(int i=0;i<2;i++)assert(!memcmp(original+i,p,sizeof *p));
    int stop=0;
    if(scenario==3)a->grip=nextafterf(-.14f,-1.f);
    if(scenario==4){a->energy=0;stop=LL_SHORE_RELEASE_DEATH;}
    if(scenario==5){m->controls|=MAT_NO_GRIP;stop=LL_SHORE_RELEASE_DISABLED;}
    if(scenario==6)a->grip=-.14f;
    float drag=materials_drag(a);
    bill.efforts=0;
    shoreRecord=&bill;
    float effort=materials_cost(a,0);
    shoreRecord=NULL;
    assert(bill.efforts==1);
    // The native hand may have moved between pickup and haul.
    a->x+=scenario==2?60.f:1.5f;
    a->y+=.25f;
    b=current(a);
    p->torque=.12f;
    p->slipX=.55f;
    p->slipY=-1.f;
    LLFrond incoming=*p;
    mat_haul(a);
    for(int i=0;i<2;i++){
        LLTipPose pose=form(&b,i+1);
        LLTipStep step;
        assert(ll_tip_solve(&pose,&incoming,anchor+i,a->grip,stop,LL_TIP_ACTIVE,&step));
        assert(step.drag==drag&&step.effort==effort);
        assert(step.grip==bill.effort[0].grip&&step.carry==bill.effort[0].carry);
        assert(step.release==(scenario==2?LL_SHORE_RELEASE_STRAIN:scenario==3?LL_SHORE_RELEASE_GRIP:
            stop?stop:LL_SHORE_HELD));
        assert((step.release==LL_SHORE_HELD)==!!a->holding);
        assert(!memcmp(&step.after,p,sizeof *p));
    }
}

static void native_cases(void){
    assert(ll_init_rules(&world,71038,LL_RULE_BLUEPRINT));
    unsigned rng=s.rng;
    int n=0;
    for(int pairs=2;pairs<=4;pairs++)for(int age=0;age<=2;age++)
    for(int units=-4;units<=4;units++)for(int links=0;links<=3;links++)
    for(int scenario=0;scenario<7;scenario++){
        sample(pairs,age,units,links,scenario);
        n++;
    }
    assert(s.rng==rng);
    printf("PASS %d native grips x single and pooled, nine instructions, 2-4 pairs, 0-3 links, "
           "drag, wetness, effort and four release causes\n",n);
}

// Recorded v11.0 pickup. Regenerate weather on a scratch copy to obtain
// the actual incoming wear for each pull, including the two drying ticks.
static void recording(void){
    assert(ll_init_rules(&world,71038,LL_RULE_BLUEPRINT));
    ll_step(&world,3856);
    assert(world.state.rng==2750169653u);
    LLTipAnchor anchor[2];
    double total=0;
    for(int tick=3857;tick<=3894;tick++){
        before=world;
        activeContext=&before;
        s.tick++;
        night=darkness();
        materials_begin();
        LLBlueprintPickup pickup;
        assert(ll_blueprint_step(&world,47,157,NULL,&pickup,&bill)&&pickup.observed&&pickup.scope.complete);
        assert(pickup.scope.tick==tick&&pickup.picked==(tick==3857?157:0));
        LLBlueprintBody completed;
        assert(ll_blueprint_body(&world,47,&completed)&&completed.d==2.f/32);
        const LLShoreEffort *cost=NULL;
        const LLShoreHaul *haul=NULL;
        for(int i=0;i<bill.efforts;i++)if(bill.effort[i].id==47){assert(!cost);cost=bill.effort+i;}
        for(int i=0;i<bill.hauls;i++)if(bill.haul[i].holder==47){assert(!haul);haul=bill.haul+i;}
        assert(cost&&haul&&cost->piece==157&&haul->reed.slot==157);
        assert(haul->release==(tick==3894?LL_SHORE_RELEASE_GRIP:LL_SHORE_HELD));
        const LLFrond *actual=world.state.materials.pieces+156;
        const LLMaterials *prior=&before.state.materials;
        for(int i=0;i<2;i++){
            LLFrond shaft=prior->pieces[156];
            LLTipAnchor *a=anchor+i;
            if(tick==3857){
                LLTipPose entry=form(&pickup.actual.body,i+1);
                assert(ll_tip_primary(&entry,prior->pieces,prior->count,a)&&a->slot==157);
                assert(ll_tip_grab(&entry,&shaft,a,pickup.grip)&&a->offset==pickup.actual.offset);
            }
            LLTipPose pose=form(&completed,i+1);
            LLTipStep step;
            assert(ll_tip_solve(&pose,&shaft,a,pickup.grip,0,LL_TIP_ACTIVE,&step));
            assert(step.release==haul->release&&step.grip==cost->grip&&step.carry==cost->carry);
            assert(step.after.x==actual->x&&step.after.y==actual->y&&step.after.angle==actual->angle);
            assert(step.after.wear==actual->wear&&step.after.wet==actual->wet&&step.after.owner==actual->owner);
            assert(step.after.torque==actual->torque&&step.after.slipX==actual->slipX&&step.after.slipY==actual->slipY);
            if(tick<3894)assert(!memcmp(&step.after,actual,sizeof *actual));
        }
        total+=cost->grip+cost->carry;
        if(tick==3857)assert(ll_hash(&world)==980691589u);
    }
    assert(world.state.rng==1781833615u&&ll_hash(&world)==713265064u);
    printf("PASS 71038 rule 110 #47 reed 157, 37 held ticks then release, "
           "single and pooled, effort %.12g, hash %u\n",total,ll_hash(&world));
}

int main(void){
    native_cases();
    recording();
    return 0;
}
