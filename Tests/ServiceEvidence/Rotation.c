// Independent, fabricated release comparisons. The guest cost samples
// are fixed positions and a prescribed base debit, never a free traveller.
#include <assert.h>
#include <stdio.h>
#include "../../LumenCore/LumenCore.c"
#ifdef NDEBUG
#error Assertions required
#endif
static LLContext initial,joined,ignored,ordinary,previous,probe;
static LLRenewalTick withJoint,withoutJoint;
static void course(float turn){
    assert(ll_init_rules(&initial,709,LL_RULE_RENEWAL));
    s.tick=8192;s.firstLand=3200;s.n=1;s.deaths=s.serial-1;
    memset(s.life,0,sizeof s.life);memset(s.lights,0,sizeof s.lights);
    memset(initial.tide.bodies,0,sizeof initial.tide.bodies);
    memset(initial.shore.generation,0,sizeof initial.shore.generation);
    memset(initial.shore.pair,0,sizeof initial.shore.pair);initial.shore.pair[0]=1;
    memset(topo,coast(),sizeof topo);
    Mote *a=s.life;
    a->id=a->gen=1;a->birth=4000;a->ageLimit=20000;a->think=20000;
    a->x=870;a->y=600;a->energy=60;a->grip=-1;
    a->gene[0]=a->gene[2]=a->gene[5]=a->power=a->reach=.5f;
    LLMaterials *m=&s.materials;
    m->count=4;m->links=m->joins=2;
    for(int i=0;i<4;i++){
        LLFrond *p=m->pieces+i;
        p->x=p->priorX=p->settledX=i?900.f+(i-1)*41.f:900.f;
        p->y=p->priorY=p->settledY=i?626.f:600.f;
        p->half=20;p->width=8;p->wet=1;p->wear=.25f;p->born=4100+i;
        p->maker=i+3;p->revision=1;p->placed=5000;
        if(i)p->joined=6100;
    }
    m->pieces[1].links[0]=3;m->pieces[2].links[0]=2;
    m->pieces[2].links[1]=4;m->pieces[3].links[0]=3;
    mat_grab(a,1,0);m->pieces[0].angle=turn;
    assert(ll_valid(&initial));
}
static void release_step(int eligible){
    joined=ignored=ordinary=previous=initial;
    previous.state.materials.pieces[0].angle=0;
    ordinary.shore.rules=LL_RULE_WORKING_SHORE_V1;
    ll_step(&ordinary,1);
    assert(ll_renewal_bypass_step(&ignored,&withoutJoint)&&withoutJoint.scope.complete);
    ignored.shore.rules=LL_RULE_WORKING_SHORE_V1;
    assert(!memcmp(&ignored,&ordinary,sizeof ordinary));
    assert(ll_renewal_step(&joined,&withJoint)&&withJoint.scope.complete);
    ll_step(&previous,1);
    assert(ll_valid(&joined)&&ll_valid(&ordinary)&&ll_valid(&previous));
    assert(withJoint.releases==1&&withoutJoint.releases==1);
    const LLRelease *r=withJoint.release;
    assert(!r->center2&&r->tipEligible==eligible&&r->tipBound==eligible);
    assert(withoutJoint.release[0].tipEligible==eligible&&!withoutJoint.release[0].tipBound);
    assert(!withoutJoint.joins&&withJoint.joins==eligible);
    assert(joined.state.rng==ordinary.state.rng&&joined.state.rng==previous.state.rng);
    assert(!memcmp(joined.state.life,ordinary.state.life,sizeof(Mote)));
    if(eligible){
        const LLRenewalLink *l=withJoint.link;
        assert(r->tip2>=100&&r->flags==LL_RELEASE_MOTOR&&r->newRevision==2);
        assert(l->reed.slot==1&&l->peer.slot==2&&!l->repair&&l->wearBefore==l->wearAfter);
        assert(l->peerWearBefore==l->peerWearAfter&&joined.state.materials.links==3);
        assert(previous.state.materials.links==2&&ordinary.state.materials.links==2);
        assert(!joined.state.materials.repairs&&joined.state.materials.placements==1);
    }else{
        ordinary.shore.rules=LL_RULE_RENEWAL;
        assert(!memcmp(&joined,&ordinary,sizeof joined));
    }
}
typedef struct { double raw,credit;int qualified; } Discount;
static Discount fare(const LLContext *after,int side,int disable){
    probe=*after;activeContext=&probe;
    Mote *a=s.life+1;
    s.n++;s.deaths--;a->id=2;a->gen=1;a->birth=4000;
    Discount out={0};
    for(int i=0;i<16;i++){
        s.tick++;night=darkness();materials_begin();
        a->x=900+side*10.f;a->y=577.f+i*.25f;
        // Temporarily exclude only the added shaft from this guest's
        // shading loop. No movement, links, weather or decisions advance.
        LLFrond *p=s.materials.pieces;
        if(disable)p->owner=1;
        const float base=.04f,charged=materials_cost(a,base);
        p->owner=0;
        out.raw+=base-charged;
        const LLExposure *v=s.materials.visits+1;
        if(a->assist&&v->piece==1){
            out.credit+=a->assist;
            if(v->visitTick==s.tick)out.qualified++;
        }
    }
    return out;
}
int main(void){
    FILE *out=NULL;assert(!fopen_s(&out,"Rotation.csv","w")&&out);
    fputs("turn,side,eligible,joins,raw,prior,unbound,disabled,increment,qualified,netPose,netJoin,hash,tide\n",out);
    double totals[2]={0};
    for(int i=0;i<2;i++){
        int sign=i?1:-1;
        course(sign*PI/3.f);release_step(1);
        for(int side=-1;side<=1;side+=2){
            Discount a=fare(&joined,side,0),b=fare(&previous,side,0);
            Discount c=fare(&ordinary,side,0),d=fare(&joined,side,1);
            assert(!b.qualified&&!c.qualified&&!d.qualified&&a.qualified<=1);
            assert(a.raw>=d.raw&&a.raw>=c.raw);
            totals[i]+=a.raw-b.raw;
            fprintf(out,"%d,%d,1,1,%.10g,%.10g,%.10g,%.10g,%.10g,%d,%.10g,%.10g,%u,%u\n",
                sign,side,a.raw,b.raw,c.raw,d.raw,a.credit,a.qualified,a.raw-b.raw,a.raw-c.raw,
                ll_hash(&joined),ll_tide_hash(&joined));
        }
    }
    // A direction cannot count as superior just because a guest sample
    // was chosen beside the end of the newly rotated shaft.
    assert(fabs(totals[0]-totals[1])<.001);
    course(0);release_step(0);
    course(PI/3.f);s.materials.pieces[1].broken=6000;release_step(0);
    course(PI/3.f);s.materials.pieces[1].grabTick=8100;release_step(0);
    course(PI/3.f);s.materials.pieces[0].wet=s.materials.pieces[1].wet=.2f;release_step(0);
    course(PI/3.f);s.materials.pieces[0].liftAngle=PI/3.f;release_step(0);
    assert(!ferror(out)&&!fclose(out));
    printf("PASS mirrored one-contact releases, pose-only rule 100 parity, prior pose, effect off, blocked history, net %.7f/%.7f\n",
        totals[0],totals[1]);
    return 0;
}
