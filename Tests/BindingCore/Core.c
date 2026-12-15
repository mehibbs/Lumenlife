// Fixed single-movement fixtures, independent of the study ledgers.
#include <assert.h>
#include <stdio.h>
#include "../../LumenCore/LumenCore.c"
static LLContext sea,plain,control,bypass;
static LLRenewalTick recordTick,off;

static Mote *setup(uint rules){
    assert(ll_init_rules(&sea,709,rules));
    s.tick=8192;s.firstLand=3300;s.n=1;s.deaths=s.serial-1;
    memset(s.life,0,sizeof s.life);
    memset(s.lights,0,sizeof s.lights);
    memset(sea.tide.bodies,0,sizeof sea.tide.bodies);
    memset(sea.shore.generation,0,sizeof sea.shore.generation);
    memset(sea.shore.pair+1,0,MAX-1);
    memset(sea.shore.bias+1,0,(MAX-1)*sizeof(float));
    if(shore_rule(rules))sea.shore.pair[0]=1;
    memset(topo,coast(),sizeof topo);
    Mote *a=s.life;
    a->id=1;a->gen=1;a->x=400;a->y=500;a->birth=4000;
    a->energy=50;a->ageLimit=20000;a->think=20000;
    a->gene[0]=a->gene[2]=a->gene[5]=a->power=a->reach=.5f;
    s.materials.count=2;
    for(int i=0;i<2;i++){
        LLFrond *p=s.materials.pieces+i;
        p->x=p->settledX=480+40*i;p->y=p->settledY=500;
        p->half=20;p->width=8;p->wet=1;p->born=4100+i;
        p->maker=2+i;p->revision=1;p->placed=5000;
    }
    return a;
}
static void observe(void){
    plain=sea;
    ll_step(&plain,1);
    assert(ll_renewal_step(&sea,&recordTick)&&recordTick.scope.complete);
    assert(!memcmp(&sea,&plain,sizeof sea)&&ll_valid(&sea));
    assert(recordTick.links==recordTick.joins+recordTick.breaks);
}
static void simultaneous(uint rules){
    Mote *a=setup(rules);
    LLFrond *p=s.materials.pieces;
    p->x-=20;mat_grab(a,1,0);p->x+=20;
    p->wear=.6f;p[1].wear=.25f;p->broken=8000;
    a->energy=0;a->ageLimit=0;a->grip=-1;
    s.materials.controls=MAT_NO_GRIP;
    observe();
    assert(!s.n&&recordTick.releases==1&&recordTick.joins==1&&!recordTick.breaks);
    LLRelease *r=recordTick.release;
    assert(r->flags==(LL_RELEASE_MOTOR|LL_RELEASE_STRAIN|LL_RELEASE_STARVED|
                      LL_RELEASE_AGE|LL_RELEASE_CONTROLS|LL_RELEASE_REJOIN));
    assert(r->mover==1&&r->birth==4000&&r->heldSince==8192&&r->pair==1);
    assert(r->initial.x==460&&r->end.x==480&&r->center2==400&&!r->tip2);
    assert(r->priorMaker==2&&r->oldRevision==1&&r->newRevision==2&&r->strain2>r->limit2);
    assert(r->reed.slot==1&&r->reed.born==4100&&!r->firstLink&&r->joins==1);
    LLRenewalLink *l=recordTick.link;
    assert(l->kind==LL_RENEWAL_JOIN&&l->repair&&l->mover==1&&l->birth==4000);
    assert(l->reed.slot==1&&l->reed.born==4100&&l->revision==2);
    assert(l->peer.slot==2&&l->peer.born==4101&&l->peerRevision==1);
    assert(l->wearBefore==.6f&&l->wearAfter==.6f*.79f);
    assert(l->peerWearBefore==.25f&&l->peerWearAfter==.25f*.79f);
}
static void broken(void){
    Mote *a=setup(LL_RULE_WILD);
    LLFrond *p=s.materials.pieces;
    p->x-=10;mat_grab(a,1,0);p->x+=10;p->wear=1;
    observe();
    assert(recordTick.releases==1&&recordTick.release[0].flags==LL_RELEASE_STRAIN);
    assert(recordTick.release[0].joins==1&&recordTick.release[0].breaks==1);
    assert(recordTick.links==2&&recordTick.link[0].kind==LL_RENEWAL_JOIN);
    assert(recordTick.link[1].kind==LL_RENEWAL_BREAK&&!recordTick.link[1].mover);
    assert(!s.materials.links&&!p->joined&&p->broken==s.tick);
}
static void guest(void){
    Mote *a=setup(LL_RULE_SOCIAL);
    a->x=480;
    LLFrond *p=s.materials.pieces;
    p[1].x=480;p[1].y=515;
    LLExposure *v=s.materials.visits;
    v->actor=1;v->piece=1;v->revision=1;v->energy=.0559f;v->tick=s.tick;
    for(int i=0;i<2;i++){
        observe();
        assert(recordTick.shades==1&&!recordTick.releases);
        const LLRenewalShade *g=recordTick.shade;
        assert(g->user==1&&g->birth==4000&&g->maker==2&&g->guest&&g->qualified==!i);
        assert(g->reed.slot==1&&g->reed.born==4100&&g->revision==1);
        assert(g->raw>g->increment&&g->increment==a->assist&&g->accumulated==v->energy);
    }
    assert(p->shared==1&&p->uses==1);
}
static LLFrond *rotate(float angle){
    Mote *a=setup(LL_RULE_RENEWAL);
    a->x=450;a->grip=-1;
    LLFrond *p=s.materials.pieces;
    p->angle=angle;p->wear=.3f;p[1].wear=.4f;
    mat_grab(a,1,0);
    p->angle=0;
    return p;
}
static void compare_translation(void){
    control=bypass=sea;
    control.shore.rules=LL_RULE_WORKING_SHORE_V1;
    ll_step(&control,1);
    assert(ll_renewal_bypass_step(&bypass,&off)&&off.scope.complete);
    bypass.shore.rules=LL_RULE_WORKING_SHORE_V1;
    assert(!memcmp(&bypass,&control,sizeof control));
    observe();
    assert(recordTick.releases==1&&off.releases==1);
    assert(recordTick.release[0].tipEligible==off.release[0].tipEligible&&!off.release[0].tipBound);
    assert(sea.state.rng==control.state.rng);
}
static void no_binding(void){
    compare_translation();
    const LLRelease *r=recordTick.release;
    assert(!r->tipEligible&&!r->tipBound&&!r->joins&&r->newRevision==r->oldRevision);
    assert(!s.materials.placements&&!s.materials.repairs);
    control.shore.rules=LL_RULE_RENEWAL;
    assert(!memcmp(&sea,&control,sizeof sea));
}
static void tip_cases(void){
    LLFrond *p=rotate(.5f*PI);
    p->wet=p[1].wet=.25f; // inclusive wetness threshold
    compare_translation();
    const LLRelease *r=recordTick.release;
    assert(r->flags==LL_RELEASE_MOTOR&&!r->center2&&fabsf(r->tip2-800)<.001f);
    assert(r->newRevision==2&&r->tipEligible==1&&r->tipBound==1&&r->joins==1);
    assert(!off.joins&&!off.release[0].tipBound&&off.release[0].tipEligible==1);
    assert(p->maker==1&&p->previousWorker==2&&s.materials.placements==1&&s.materials.links==1);
    assert(!s.materials.repairs&&p->wear==.3f&&p[1].wear==.4f);
    // Rotate apart and back on the same two instances. The old joint can
    // break, but neither a fresh credit nor a wear refund can be farmed.
    mat_grab(s.life,1,0);p->angle=.5f*PI;
    observe();
    assert(recordTick.breaks==1&&!recordTick.joins&&!s.materials.links);
    mat_grab(s.life,1,0);p->angle=0;
    observe();
    assert(!recordTick.joins&&!s.materials.repairs&&s.materials.placements==1);
    assert(p->revision==2&&p->wear==.3f&&p[1].wear==.4f);

    p=rotate(.5f*PI);
    s.materials.count=5;
    for(int i=2;i<5;i++){p[i]=p[1];p[i].born+=i;p[i].y+=i;}
    compare_translation();
    assert(recordTick.joins==3&&recordTick.release[0].tipBound==3&&s.materials.placements==1);
    assert(off.release[0].tipEligible==3);
    for(int i=0;i<3;i++)assert(recordTick.link[i].peer.slot==i+2&&!recordTick.link[i].repair);
    // Translation keeps the ordinary placement and repair arithmetic.
    p=rotate(.5f*PI);p->liftX-=10;p->broken=8000;
    compare_translation();
    assert(recordTick.joins==1&&recordTick.link[0].repair&&!recordTick.release[0].tipEligible);
    control.shore.rules=LL_RULE_RENEWAL;
    assert(!memcmp(&sea,&control,sizeof sea));
    puts("PASS fixed-centre turn, exact translation bypass, one placement for three joins, rocking and native repair");
}
static void exclusions(void){
    LLFrond *p=rotate(PI);p->liftX-=9;p[1].x=526;
    no_binding();
    assert(!recordTick.release[0].tip2&&recordTick.release[0].center2==81);
    p=rotate(.4f);p[1].x=528;no_binding();
    assert(recordTick.release[0].tip2<100);
    p=rotate(.5f*PI);p[1].x=505;no_binding(); // already touching at lift
    p=rotate(.5f*PI);p->wet=.249f;p[1].wet=.25f;no_binding();
    p=rotate(.5f*PI);p[1].broken=8000;no_binding();
    p=rotate(.5f*PI);p[1].grabTick=s.tick;no_binding();
    p=rotate(.5f*PI);p[1].wear=1;p[1].broken=7000;no_binding();
    p=rotate(.5f*PI);
    s.materials.count=5;s.materials.links=s.materials.joins=3;
    for(int i=2;i<5;i++){
        p[i]=p[1];p[i].x=555;
        memset(p[i].links,0,sizeof p[i].links);
        p[i].links[0]=2;p[1].links[i-2]=i+1;
    }
    no_binding();
    puts("PASS end-for-end flip, short turn, old contact, dry joint, previous break, intervening handling and occupied sockets");
}
int main(void){
    simultaneous(LL_RULE_WILD);simultaneous(LL_RULE_SOCIAL);
    simultaneous(LL_RULE_WORKING_SHORE_V1);simultaneous(LL_RULE_WORKING_SHORE_V2);
    broken();guest();
    puts("PASS simultaneous release flags, endpoint identities, both wear changes, same-tick join and break, guest increments and byte parity");
    tip_cases();
    exclusions();
    return 0;
}
