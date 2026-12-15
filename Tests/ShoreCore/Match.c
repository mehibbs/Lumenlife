// Test-only interception of the solver's return inside shore_end. The real
// solver still arbitrates every contender on both copies. Withhold just one
// winner before the native write loop, then check the study's post-tick undo.
#include "../../LumenCore/Core/reed_contact.h"
static int checked_contacts(const LLReedSweep *,int,const LLReedScene *,LLReedMove *,int,LLReedStats *);
#define reed_contacts checked_contacts
#define main study_main
#include "Compare.c"
#undef main
#undef reed_contacts

enum { CONTACT=10869, HOLDER=107, REED=27, LIGHT=270 };
static LLContext frozen,replay,undone;
static LLReedMove winners[FOOD];
static int countMoves,omitted;

static int checked_contacts(const LLReedSweep *sweeps,int count,const LLReedScene *scene,
                            LLReedMove *moves,int capacity,LLReedStats *stats){
    int n=reed_contacts(sweeps,count,scene,moves,capacity,stats);
    if(scene->tick!=CONTACT||!shoreRecord)return n;
    assert(n>0&&n<=FOOD);
    const LLContext *ctx=scene->user;
    if(ctx==&live){
        frozen=live;
        countMoves=n;
        memcpy(winners,moves,n*sizeof *moves);
        return n;
    }
    assert(ctx==&branch&&ctx->state.rng==frozen.state.rng&&!memcmp(ctx,&frozen,sizeof frozen));
    assert(n==countMoves&&!memcmp(winners,moves,n*sizeof *moves));
    int kept=0;
    for(int k=0;k<n;k++){
        const LLReedMove *m=moves+k;
        if(m->light==LIGHT&&m->birth==10568&&m->generation==4&&
           m->piece==REED&&m->born==3890&&m->holder==HOLDER)omitted++;
        else moves[kept++]=*m;
    }
    assert(omitted==1);
    return kept;
}

static void endpoint(LLContext *c,int tick,uint world,uint tide,uint lights,uint rng){
    LLShoreHashes h;
    assert(ll_tick(c)==tick&&ll_valid(c)&&ll_rules(c)==LL_RULE_WORKING_SHORE_V1);
    assert(ll_hash(c)==world&&ll_tide_hash(c)==tide&&!ll_social_hash(c)&&c->state.rng==rng);
    assert(ll_shore_hashes(c,&h)&&h.rules==89986737u&&h.body==2795842660u&&h.lights==lights);
}

static void releases(void){
    for(int cause=LL_SHORE_RELEASE_GRIP;cause<=LL_SHORE_RELEASE_DISABLED;cause++){
        branch=live;
        int i=0,last=branch.state.n-1;
        while(i<=last&&branch.state.life[i].id!=HOLDER)i++;
        assert(i<last);
        Mote *a=branch.state.life+i;
        LLFrond *p=branch.state.materials.pieces+REED-1;
        assert(a->holding==REED&&p->owner==HOLDER&&a->think>CONTACT+1);
        int survivor=branch.state.life[last].id;
        if(cause==LL_SHORE_RELEASE_STRAIN)p->x+=100;
        if(cause==LL_SHORE_RELEASE_GRIP)a->grip=-1;
        if(cause==LL_SHORE_RELEASE_DEATH){
            a->ageLimit=0;
            branch.shore.pair[last]=2;
        }
        if(cause==LL_SHORE_RELEASE_DISABLED)branch.state.materials.controls|=MAT_NO_GRIP;
        assert(ll_shore_step(&branch,&next)&&next.scope.complete&&ll_valid(&branch));
        int found=0;
        for(int k=0;k<next.hauls;k++){
            const LLShoreHaul *h=next.haul+k;
            if(h->reed.slot!=REED)continue;
            assert(h->holder==HOLDER&&h->pair==1&&h->reed.born==3890&&h->release==cause);
            assert(!memcmp(&h->before,&h->after,sizeof h->before));
            found++;
        }
        assert(found==1&&!p->owner);
        for(int k=0;k<next.effects;k++)assert(next.effect[k].reed.slot!=REED);
        LLShoreGrip grip;
        if(cause==LL_SHORE_RELEASE_DEATH){
            assert(!ll_shore_grip(&branch,HOLDER,&grip)&&!grip.id);
            assert(a->id==survivor&&branch.shore.pair[i]==2&&!branch.shore.pair[last]);
            assert(ll_shore_grip(&branch,survivor,&grip)&&grip.boundPair==2);
        }else assert(ll_shore_grip(&branch,HOLDER,&grip)&&!grip.activePair&&!grip.reed.slot);
        if(cause==LL_SHORE_RELEASE_DISABLED){
            assert(!mat_degree(p));
            p->wear=1;
            ll_step(&branch,1);
            assert(p->born==CONTACT+2&&!p->owner&&!p->revision&&!p->grabTick&&ll_valid(&branch));
        }
    }
    puts("PASS grip, strain, death and disabled releases, no released sweeps, regrowth, alternate binding survives death swap");
}

static void check_meal(const LLShoreTick *record,const LLShoreEffect *e,const Outcome *expected){
    int found=0;
    for(int i=0;i<record->meals;i++){
        const LLShoreMeal *m=record->meal+i;
        if(!same(m->light,e->light))continue;
        assert(m->eater==expected->eater&&m->absorbed==expected->absorbed);
        found++;
    }
    assert(found==(record->scope.tick==expected->meal));
    for(int i=0;i<record->effects;i++)assert(!same(record->effect[i].light,e->light));
}

int main(void){
    assert(ll_init_rules(&live,709,LL_RULE_WORKING_SHORE_V1));
    branch=live;
    for(int t=1;t<CONTACT;t++){
        assert(ll_shore_step(&live,&pass)&&pass.scope.tick==t&&pass.scope.complete);
        ll_step(&branch,1);
    }
    endpoint(&live,CONTACT-1,2593897339u,2545395603u,4040846583u,4072187158u);
    assert(!memcmp(&live,&branch,sizeof live));
    replay=branch;
    assert(ll_shore_step(&live,&pass)&&pass.scope.complete&&pass.effects==1);
    assert(ll_shore_step(&branch,&next)&&next.scope.complete&&!next.effects&&omitted==1);
    assert(pass.scope.tick==CONTACT&&pass.scope.epoch==1&&pass.scope.seed==709&&pass.scope.version==LL_SHORE_ABI);
    assert(pass.mouths==next.mouths&&!memcmp(pass.mouth,next.mouth,pass.mouths*sizeof *pass.mouth));
    assert(pass.meals==next.meals&&!memcmp(pass.meal,next.meal,pass.meals*sizeof *pass.meal));
    assert(pass.hauls==next.hauls&&!memcmp(pass.haul,next.haul,pass.hauls*sizeof *pass.haul));
    assert(pass.efforts==next.efforts&&!memcmp(pass.effort,next.effort,pass.efforts*sizeof *pass.effort));
    int charges=0;
    for(int k=0;k<pass.efforts;k++){
        const LLShoreEffort *cost=pass.effort+k;
        assert(cost->grip>=0&&cost->carry>=0);
        if(!cost->piece)assert(!cost->pair&&!cost->carry);
        if(cost->id!=HOLDER)continue;
        assert(cost->piece==REED&&cost->pair==1&&cost->grip>0&&cost->carry>0);
        charges++;
    }
    assert(charges==1);
    const LLShoreEffect e=pass.effect[0];
    assert(e.holder==HOLDER&&e.reed.slot==REED&&e.reed.born==3890&&!e.revision&&e.pair==1);
    assert(e.light.slot==LIGHT&&e.light.born==10568&&e.light.generation==4&&e.contenders==1);
    endpoint(&live,CONTACT,631505320u,1346826539u,4040846583u,2065960835u);
    endpoint(&branch,CONTACT,3441524712u,1346826539u,4040846583u,2065960835u);
    ll_step(&replay,1);
    assert(!memcmp(&replay,&live,sizeof live));
    undone=live;
    assert(ll_shore_undo(&undone,&e,CONTACT)&&!memcmp(&undone,&branch,sizeof branch));
    puts("PASS 709 tick 10869, identical pre-write state, RNG and winners, suppressing light 270 equals XY undo");

    frozen=branch;
    releases();
    branch=live;
    assert(ll_nudge(&branch,3,e.toX,e.toY)&&!ll_shore_undo(&branch,&e,CONTACT));
    assert(!branch.state.lights[LIGHT-1].type&&ll_valid(&branch));
    Outcome off=follow(&e,1),on=follow(&e,0);
    assert(off.holderSeen&&on.holderSeen&&off.original==on.original&&off.moved==on.moved&&off.radius==on.radius);
    assert(off.original==370.415466f&&off.moved==298.496185f&&off.radius==310.566406f);
    assert(off.original>=off.radius&&off.moved<off.radius);
    assert(!on.interrupted&&!off.interrupted&&!on.expired&&!off.expired);
    assert(on.eater==HOLDER&&off.eater==HOLDER&&on.meal==10870&&off.meal==10872);
    assert(on.absorbed==13.5803442f&&on.absorbed==off.absorbed);
    assert(!memcmp(&replay,&live,sizeof live));

    // Continue the actual suppression and the post-step undo independently.
    // Keep recording on only one copy of each trajectory for the full window.
    branch=frozen;
    for(int dt=1;dt<=LL_SHORE_OUTCOME_TICKS;dt++){
        assert(ll_shore_step(&live,&pass)&&pass.scope.complete);
        assert(ll_shore_step(&branch,&next)&&next.scope.complete);
        check_meal(&pass,&e,&on);
        check_meal(&next,&e,&off);
        if(dt==1){
            const LLShoreMouth *mouth=next.mouth+32;
            assert(next.mouths==33&&mouth->id==HOLDER&&mouth->x==279.705444f&&mouth->y==612.145813f);
            assert(sq(mouth->radius)==off.radius);
            endpoint(&live,10870,2251449370u,771391469u,4040846583u,777785496u);
            endpoint(&branch,10870,4099457388u,702365235u,4040846583u,777785496u);
        }
        if(dt==3){
            endpoint(&live,10872,3063101018u,3002424798u,1234986854u,2792255372u);
            endpoint(&branch,10872,642380800u,252676397u,1234986854u,2792255372u);
        }
    }
    ll_step(&replay,LL_SHORE_OUTCOME_TICKS);
    ll_step(&undone,LL_SHORE_OUTCOME_TICKS);
    assert(!memcmp(&live,&replay,sizeof live)&&!memcmp(&branch,&undone,sizeof branch));
    endpoint(&live,10965,736825797u,265231226u,2911300670u,4071155251u);
    endpoint(&branch,10965,1178216744u,543904719u,2911300670u,4071155251u);
    printf("PASS fixed mouth squared distances %.9g -> %.9g, threshold %.9g. Holder %d ate at %d vs %d, %.9g both. Exact 96-tick replays.\n",
        off.original,off.moved,off.radius,HOLDER,on.meal,off.meal,on.absorbed);
    return 0;
}
