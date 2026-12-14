// Fixed single-movement fixtures, independent of the study ledgers.
#include <assert.h>
#include <stdio.h>
#include "../../Bridge/LumenCore.c"
static LLContext sea,plain;
static LLRenewalTick recordTick;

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
int main(void){
    simultaneous(LL_RULE_WILD);simultaneous(LL_RULE_SOCIAL);
    simultaneous(LL_RULE_WORKING_SHORE_V1);simultaneous(LL_RULE_WORKING_SHORE_V2);
    broken();guest();
    puts("PASS simultaneous release flags, endpoint identities, both wear changes, same-tick join and break, guest increments and byte parity");
    return 0;
}
