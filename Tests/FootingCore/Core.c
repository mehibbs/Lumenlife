// Constructed movement samples only. Hold motor and terrain inputs fixed
// to compare the new hook against the original native step.
#include <assert.h>
#include <stdio.h>
#include "../../LumenCore/LumenCore.c"

static LLContext sea,base,off,again;
static LLFootingTick full,masked;
static LLShoreTick shore;
static LLFlowTick current;
enum { FIRST=8193 };
static void near(float x,float y){assert(fabsf(x-y)<.00001f);}
static void setup(uint rules,int n){
    assert(ll_init_rules(&sea,709,rules));
    s.tick=FIRST-1;s.firstLand=3300;s.n=n;s.deaths=s.serial-n;
    memset(s.life,0,sizeof s.life);
    memset(s.lights,0,sizeof s.lights);
    memset(sea.tide.bodies,0,sizeof sea.tide.bodies);
    memset(sea.shore.generation,0,sizeof sea.shore.generation);
    memset(sea.shore.pair+n,0,MAX-n);
    memset(topo,coast(),sizeof topo);
    for(int i=0;i<n;i++){
        Mote *a=s.life+i;
        a->id=i+1;a->gen=1;a->x=900;a->y=600;a->birth=4000;
        a->energy=60;a->think=20000;a->ageLimit=20000;
        a->gene[0]=a->gene[2]=a->gene[5]=a->power=a->reach=.5f;
        a->motor[1]=.5f;
    }
    LLMaterials *m=&s.materials;
    m->count=2;m->links=m->joins=1;
    for(int i=0;i<2;i++){
        LLFrond *p=m->pieces+i;
        p->x=p->settledX=900+44*i;p->y=p->settledY=609;
        p->half=22;p->width=10;p->wet=1;p->born=4000;
        p->maker=30;p->revision=1;p->placed=p->joined=5000;p->links[0]=2-i;
    }
    // A separate shallow patch far from the travellers exercises flow.
    for(int y=59;y<=61;y++)for(int x=59;x<=61;x++)
        topo[y*GW+x]=(byte)(coast()-12+10*(y-60));
    s.lights[0]=(Light){600,600,1,s.tick};sea.shore.generation[0]=1;
    assert(ll_valid(&sea));
}
static LLFootingOmit first_actor(void){
    return (LLFootingOmit){{LL_FOOTING_ABI,sea.shore.rules,709,1,FIRST,1},1,4000};
}
static void parity(uint rules,uint old){
    setup(rules,1);
    LLFootingOmit omit=first_actor();
    base=off=again=sea;
    base.shore.rules=old;
    ll_step(&base,1);
    assert(ll_footing_masked_step(&off,&omit,&masked,NULL)&&masked.masked&&masked.scope.complete);
    off.shore.rules=old;
    assert(!memcmp(&off,&base,sizeof base));
    assert(ll_footing_step(&sea,&full,&shore)&&full.scope.complete&&shore.scope.complete);
    assert(full.scope.rules==rules&&full.scope.tick==FIRST&&full.scope.version==LL_FOOTING_ABI);
    assert(shore.scope.tick==FIRST&&shore.scope.rules==rules);
    assert(full.level==120&&full.count==1&&full.pieces==2&&!full.masked);
    const LLFootingActor *a=full.actor,*m=masked.actor;
    const LLFootingBearing *b=full.bearing;
    assert(a->id==1&&a->birth==4000&&a->x0==900&&a->y0==600&&a->pairs==3);
    assert(a->dry==.5f&&a->edge==.57f&&a->contact==.25f&&!a->slip);
    near(a->relief,.125f);
    near(a->speed,a->baseSpeed+a->baseSpeed*(a->edge/(1-a->edge))*a->relief);
    assert(a->speed>m->speed&&m->baseSpeed==a->baseSpeed&&!m->relief&&a->x1>m->x1);
    assert(m->contact==a->contact&&!memcmp(a->foot,m->foot,sizeof a->foot));
    assert(a->shadeKnown&&m->shadeKnown&&a->shade>0&&m->shade>0);
    assert(a->energy1==sea.state.life[0].energy&&a->x1==sea.state.life[0].x);
    near(a->energy0-a->energy1,a->cost);
    for(int i=0;i<6;i++){
        const LLFootingFoot *f=a->foot+i;
        assert(f->support>0&&f->load>0);
        assert(f->piece==(i%2?0:1)&&f->peer==(i%2?0:2));
        assert(i%2?f->y<600:f->y>600);
    }
    assert(b->reed.slot==1&&b->reed.born==4000&&b->revision==1&&b->peer==2&&b[1].peer==1);
    assert(b->links[0]==2&&b[1].links[0]==1&&b->maker==30&&b->joined==5000);
    assert(b->wear>0&&!b->wear0&&b->wear==sea.state.materials.pieces[0].wear);
    assert(!m->wear&&!masked.bearing[0].wear&&masked.bearing[0].demand==b->demand);
    assert(fabsf(a->wear-b->wear)<1.e-10f);
    assert((sea.state.lights[0].x>600)==(rules==LL_RULE_FOOTING_FLOW));
    if(rules==LL_RULE_FOOTING_FLOW){
        assert(ll_flow_step(&again,&current,NULL)&&current.scope.complete&&current.count==1);
    }else ll_step(&again,1);
    assert(!memcmp(&again,&sea,sizeof sea)&&ll_valid(&sea));
    printf("PASS %u masked matches %u, edge %.4f relief %.4f speed %.5f -> %.5f shade %.8f wear %.9g\n",
        rules,old,a->edge,a->relief,a->baseSpeed,a->speed,a->shade,b->wear);
}
static void crowd(void){
    setup(LL_RULE_FOOTING,4);
    LLFootingOmit omit=first_actor();
    off=again=sea;
    assert(ll_footing_step(&sea,&full,NULL)&&ll_footing_masked_step(&off,&omit,&masked,NULL));
    const LLFootingBearing *a=full.bearing,*b=masked.bearing;
    assert(a->demand==b->demand&&a->strength==b->strength&&a->strength<1);
    assert(b->wear<a->wear&&!masked.actor[0].wear&&!masked.actor[0].relief);
    for(int i=1;i<4;i++)assert(masked.actor[i].relief==full.actor[i].relief&&full.actor[i].slip>0);
    float wear=0;
    for(int i=0;i<4;i++)wear+=masked.actor[i].wear;
    assert(fabsf(wear-b->wear)<1.e-10f);
    again.state.materials.controls|=MAT_NO_COVER;
    assert(ll_footing_step(&again,&masked,NULL));
    for(int i=0;i<4;i++){
        assert(masked.actor[i].shadeKnown&&!masked.actor[i].shade);
        near(masked.actor[i].cost,full.actor[i].cost+full.actor[i].shade);
    }
    float expectedWear=off.state.materials.pieces[0].wear;
    setup(LL_RULE_FOOTING,3);
    ll_step(&sea,1);
    assert(expectedWear==sea.state.materials.pieces[0].wear);
    puts("PASS four simultaneous travellers, unchanged shared pressure, three wear debits and actual shade savings");
}
static void gaps(void){
    setup(LL_RULE_FOOTING,1);
    // A logical link with a one-unit gap can still shade but cannot support.
    s.materials.pieces[1].x+=11;
    assert(ll_footing_step(&sea,&full,NULL)&&full.actor[0].shade>0);
    assert(!full.actor[0].contact&&!full.actor[0].relief&&!full.bearing[0].wear);
    setup(LL_RULE_FOOTING,1);
    s.materials.pieces[0].wear=.999999f;
    assert(ll_footing_step(&sea,&full,NULL)&&full.bearing[0].wear>0);
    assert(full.bearing[0].wear==1-full.bearing[0].wear0&&full.bearing[0].peer==2);
    assert(!s.materials.links&&s.materials.breaks==1);
    setup(LL_RULE_FOOTING,1);
    Mote *a=s.life;
    LLFrond *p=s.materials.pieces+2;
    s.materials.count=3;
    mat_hand(a,&p->x,&p->y);
    p->born=6000;p->half=20;p->width=8;p->wet=1;
    mat_grab(a,3,0);a->grip=-1;
    assert(ll_footing_step(&sea,&full,&shore)&&shore.hauls==1);
    assert(full.actor[0].heldPair==1&&full.actor[0].held.slot==3&&full.actor[0].held.born==6000);
    assert(!full.actor[0].foot[0].support&&!full.actor[0].foot[1].support);
    near(full.actor[0].relief,1.f/12);
    assert(shore.haul[0].release==LL_SHORE_RELEASE_GRIP&&!a->holding);
    puts("PASS shaded gap, last wear fraction breaks a link, frozen carrier and held limb exclusion through release");
}
static void identity(void){
    setup(LL_RULE_FOOTING,2);
    LLFootingOmit omit=first_actor(),bad=omit;
    base=sea;
    bad.scope.seed++;
    assert(!ll_footing_masked_step(&sea,&bad,&masked,NULL));
    bad=omit;bad.scope.epoch++;
    assert(!ll_footing_masked_step(&sea,&bad,&masked,NULL));
    bad=omit;bad.scope.tick++;
    assert(!ll_footing_masked_step(&sea,&bad,&masked,NULL));
    bad=omit;bad.scope.rules=LL_RULE_FOOTING_FLOW;
    assert(!ll_footing_masked_step(&sea,&bad,&masked,NULL));
    assert(!masked.scope.complete&&!memcmp(&base,&sea,sizeof sea));
    // The serial alone is insufficient. A stale birth gets normal motion.
    bad=omit;bad.birth--;
    assert(ll_footing_masked_step(&sea,&bad,&masked,NULL)&&!masked.masked);
    ll_step(&base,1);
    assert(!memcmp(&base,&sea,sizeof sea));
    setup(LL_RULE_FOOTING,2);
    s.life[0].ageLimit=0;
    s.life[1].breed=0;s.life[1].energy=110;
    assert(ll_footing_masked_step(&sea,&omit,&masked,NULL)&&masked.masked&&masked.count==2);
    assert(masked.actor[0].id==1&&masked.actor[0].died&&masked.actor[1].id==2);
    assert(s.n==2&&s.life[0].id==31&&masked.actor[1].energy1==s.life[1].energy);
    assert(ll_footing_masked_step(&sea,&omit,&masked,NULL)&&!masked.masked&&masked.actor[0].id==31);
    setup(LL_RULE_FOOTING_FLOW,1);
    omit=first_actor();
    base=sea;base.shore.rules=LL_RULE_FLOW;
    for(int i=0;i<LL_FOOTING_TICKS;i++){
        assert(ll_footing_masked_step(&sea,&omit,&masked,&shore)&&masked.masked);
        assert(masked.scope.complete&&masked.scope.tick==FIRST+i&&shore.scope.tick==FIRST+i);
        assert(!masked.actor[0].relief&&!masked.actor[0].wear);
        ll_step(&base,1);
    }
    base.shore.rules=LL_RULE_FOOTING_FLOW;
    assert(!memcmp(&sea,&base,sizeof sea));
    assert(ll_footing_masked_step(&sea,&omit,&masked,NULL)&&!masked.masked);
    ll_step(&base,1);
    assert(!memcmp(&sea,&base,sizeof sea)&&ll_valid(&sea));
    puts("PASS scope rejection, exact birth, death and new bud, 128 masked ticks identical to flow, normal continuation");
}
static void endpoints(void){
    for(int wet=0;wet<2;wet++){
        setup(LL_RULE_FOOTING,1);
        memset(topo,wet?0:240,sizeof topo);
        base=sea;base.shore.rules=LL_RULE_WORKING_SHORE_V1;
        assert(ll_footing_step(&sea,&full,NULL)&&!full.actor[0].edge);
        assert(!full.actor[0].contact&&!full.actor[0].relief&&!full.actor[0].wear);
        ll_step(&base,1);
        base.shore.rules=LL_RULE_FOOTING;
        assert(!memcmp(&sea,&base,sizeof sea));
    }
    setup(LL_RULE_FOOTING,1);
    mat_unlink(0,1);
    base=sea;
    assert(ll_footing_step(&sea,&full,NULL)&&!full.actor[0].relief);
    ll_step(&base,1);
    assert(!memcmp(&sea,&base,sizeof sea));
    puts("PASS native open water, firm ground, disconnected observer and unobserved agreement");
}
int main(void){
    parity(LL_RULE_FOOTING,LL_RULE_WORKING_SHORE_V1);
    parity(LL_RULE_FOOTING_FLOW,LL_RULE_FLOW);
    crowd();
    gaps();
    identity();
    endpoints();
    printf("Footing sample %zu bytes temporary, no checkpoint growth\n",sizeof(FootingSample));
    return 0;
}
