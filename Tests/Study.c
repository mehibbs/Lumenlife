// Civilisation 5.0. This binary is a read-only laboratory, absent from gameplay.
// Keep the simulation's strict FP options. All branches fork the same world at
// the last tick before reeds appear. The experimental controls are in that copy.
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../LumenCore/LumenCore.c"

#define CHECK(x) do{if(!(x)){fprintf(stderr,"Study failed at line %d: %s\n",__LINE__,#x);exit(1);}}while(0)

enum { DURATION=12*60*HZ };
typedef struct { const char *name; int hand,physics; } Arm;
static const Arm arms[]={
    {"normal",0,0},
    {"frozen",HAND_FROZEN,0},
    {"no_retention",HAND_NO_RETENTION,0},
    {"no_imitation",HAND_NO_IMITATION,0},
    {"td_only",HAND_NO_IMITATION|HAND_NO_RETENTION,0},
    {"no_grip",0,MAT_NO_GRIP},
    {"wild_only",0,MAT_WILD_COVER}
};

static LLContext *allocate_world(void){
    LLContext *w=calloc(1,ll_size());CHECK(w);return w;
}
static Mote *person(LLContext *w,int id){
    for(int j=0;j<w->state.n;j++)if(w->state.life[j].id==id)return w->state.life+j;
    return NULL;
}

// A local probe, never used for the population experiment. Fix the body,
// recurrent activations, demonstration availability, sensors and noise draw.
// Flip the TD signal, then repeat with the hand weights frozen.
static void verify_hand(const Mote *a){
    Mote pos=*a,neg=*a,frozen=*a;
    unsigned stream=s.rng;
    pos.probs[4]=frozen.probs[4]=.5f;neg.probs[4]=-.5f;
    palm_decide(&pos,0);palm_decide(&neg,0);
    s.handControl=HAND_FROZEN;palm_decide(&frozen,0);s.handControl=0;
    CHECK(memcmp(frozen.palm.policy,a->palm.policy,sizeof a->palm.policy)==0);
    CHECK(pos.palm.decisions==neg.palm.decisions&&pos.palm.decisions==frozen.palm.decisions);
    CHECK(memcmp(pos.palm.local,neg.palm.local,sizeof pos.palm.local)==0);
    CHECK(memcmp(pos.palm.elig,frozen.palm.elig,sizeof pos.palm.elig)==0);
    double movement=0.;
    for(int j=0;j<PALM_AXES;j++)for(int i=0;i<PALM_INPUTS;i++){
        double observed=pos.palm.policy[j][i]-neg.palm.policy[j][i];
        double expected=(.014f+.054f*a->gene[3])*a->palm.elig[j][i];
        CHECK(fabs(observed-expected)<1e-6);
        movement+=fabs(observed);
    }
    CHECK(movement>1e-5&&pos.grip!=neg.grip);

    // Hold newborn identity and physical mutations fixed, so the difference
    // is exactly the retained learned component after clipping.
    Mote keep={0},drop={0};
    keep.id=drop.id=s.serial+1;
    palm_inherit(&keep,a);
    s.handControl=HAND_NO_RETENTION;palm_inherit(&drop,a);s.handControl=0;
    CHECK(keep.reach==drop.reach&&keep.power==drop.power);
    CHECK(keep.originReach==a->reach&&keep.originPower==a->power);
    CHECK(keep.reach!=a->reach||keep.power!=a->power);
    CHECK(keep.palm.retained>0&&drop.palm.retained==0);
    CHECK(keep.palm.decisions==0&&keep.palm.distance==0);
    CHECK(memcmp(keep.palm.policy,keep.palm.origin,sizeof keep.palm.policy)==0);
    double retained=0.;
    for(int j=0;j<PALM_AXES;j++)for(int i=0;i<PALM_INPUTS;i++){
        double diff=keep.palm.policy[j][i]-drop.palm.policy[j][i];
        retained+=fabs(diff);
        CHECK(fabs(diff-.6f*(a->palm.policy[j][i]-a->palm.origin[j][i]))<1e-6);
    }
    CHECK(fabs(retained-keep.palm.retained)<1e-5&&s.rng==stream);
    printf("PASS identical sensors and draws. TD probe grip %+0.6f vs %+0.6f. Child L1 retained %.6f.\n",
           pos.grip,neg.grip,retained);
}

static void compare_without_stamp(const LLContext *w,const LLContext *quiet){
    const LLMaterials *m=&w->state.materials;
    LLMaterials tmp=quiet->state.materials,*q=&tmp;
    q->firstSite=m->firstSite;
    q->sitePiece=m->sitePiece;q->siteMaker=m->siteMaker;q->siteUser=m->siteUser;
    q->siteCount=m->siteCount;q->siteMakers=m->siteMakers;q->siteUsers=m->siteUsers;
    q->siteAge=m->siteAge;q->siteX=m->siteX;q->siteY=m->siteY;q->siteSaved=m->siteSaved;
    q->siteGen=m->siteGen;q->siteOldest=m->siteOldest;q->siteFirst=m->siteFirst;q->siteLast=m->siteLast;
    CHECK(!memcmp(w,quiet,offsetof(World,materials)));
    CHECK(!memcmp(m,q,sizeof *m));
    CHECK(w->state.handControl==quiet->state.handControl);
}

static void check_encounter(void){
    LLContext *w=allocate_world(),*wild=allocate_world(),*quiet=allocate_world();
    ll_init_shore(w,306);ll_step(w,8115);
    const LLFrond *prior=w->state.materials.pieces+166;
    CHECK(prior->maker==51&&prior->foreignUser==65&&prior->foreignTick==8115);
    ll_step(w,8751-8115);
    const LLFrond *reed=w->state.materials.pieces+40;
    CHECK(reed->joined==8751&&reed->maker==65&&mat_degree(reed)==2);
    ll_step(w,8940-8751);
    CHECK(reed->placed==8769&&reed->maker==65&&reed->gen==6);
    CHECK(!w->state.materials.firstSite&&person(w,73));
    CHECK(person(w,73)->gen==7);
    verify_hand(person(w,73));
    memcpy(wild,w,sizeof *w);memcpy(quiet,w,sizeof *w);
    wild->state.materials.controls=MAT_WILD_COVER;
    // Suppress only the observer's first-site detection. The visible bodies,
    // rewards, policy weights and physical materials must still agree.
    quiet->state.materials.firstSite=8940;
    ll_step(w,1);ll_step(wild,1);ll_step(quiet,1);
    CHECK(ll_valid(w)&&ll_valid(wild));
    LLMaterials *m=&w->state.materials;
    CHECK(m->firstSite==8941&&m->sitePiece==41&&m->siteUser==73&&m->siteMaker==65);
    CHECK(ll_hash(w)==1333769794u);
    Mote *a=person(w,73),*b=person(wild,73);
    CHECK(a&&b&&a->x==b->x&&a->y==b->y&&a->angle==b->angle&&a->holding==b->holding);
    CHECK(memcmp(a->motor,b->motor,sizeof a->motor)==0);
    CHECK(memcmp(&a->palm,&b->palm,sizeof a->palm)==0);
    for(int j=0;j<m->count;j++){
        const LLFrond *x=m->pieces+j,*y=wild->state.materials.pieces+j;
        CHECK(x->x==y->x&&x->y==y->y&&x->angle==y->angle&&x->owner==y->owner);
        CHECK(memcmp(x->links,y->links,sizeof x->links)==0);
    }
    CHECK(m->pieces[40].useTick==8941&&a->assist>0&&b->assist==0&&a->energy>b->energy);
    CHECK(a->reward>b->reward&&fabs((a->energy-b->energy)-(a->reward-b->reward))<1e-5);
    CHECK(!wild->state.materials.firstSite);
    printf("PASS seed 306, tick 8940 -> 8941, actor 73. Energy %.9f vs %.9f, difference %.9f; incremental credit %.9f; reward difference %.9f.\n",
           a->energy,b->energy,a->energy-b->energy,a->assist,a->reward-b->reward);
    // The fork keeps its sentinel throughout the following minute. Ignore
    // only the site stamps when comparing the two simulation states.
    compare_without_stamp(w,quiet);
    for(int j=0;j<60;j++){
        ll_step(w,HZ);ll_step(quiet,HZ);
        compare_without_stamp(w,quiet);
    }
    puts("PASS suppressing the site detector had no effect on life or physics.");
    free(w);free(wild);free(quiet);
}

static void survey(uint seed,LLContext *base,LLContext *w){
    ll_init_shore(base,seed);
    while(!base->state.firstLand&&ll_tick(base)<DURATION)ll_step(base,1);
    int born=base->state.firstLand?base->state.firstLand+40*HZ:0;
    if(born&&born<=DURATION)ll_step(base,born-1-ll_tick(base));
    else ll_step(base,DURATION-ll_tick(base));
    CHECK(!base->state.materials.count&&ll_valid(base));
    unsigned forkHash=ll_hash(base);
    for(size_t j=0;j<sizeof arms/sizeof *arms;j++){
        const Arm *arm=arms+j;
        memcpy(w,base,sizeof *w);
        World *x=&w->state;
        LLMaterials *m=&x->materials;
        x->handControl=arm->hand;m->controls=arm->physics;
        int exposure=0;
        while(x->tick<DURATION){
            int before=x->n,serial=x->serial;
            ll_step(w,1);
            // An empty sea may repopulate before its movement pass. Count
            // those founders immediately and ordinary offspring next tick.
            if(m->count)exposure+=before?before:(x->serial-serial);
            if(x->tick%960==0)CHECK(ll_valid(w));
        }
        CHECK(ll_valid(w)&&x->tick==DURATION);
        CHECK(m->useful<=m->placements&&m->shared<=m->uses&&m->useful<=m->uses);
        if(arm->physics&MAT_NO_GRIP)CHECK(!m->grips&&!m->moves&&!m->placements&&!m->joins);
        if(arm->physics)CHECK(!m->saved&&!m->useful&&!m->uses&&!m->firstSite);
        double change=0.,retained=0.;
        for(int i=0;i<x->n;i++){
            const LLPalm *h=&x->life[i].palm;
            change+=h->distance;
            retained+=h->retained;
            if(arm->hand&HAND_FROZEN)CHECK(memcmp(h->policy,h->origin,sizeof h->policy)==0);
        }
        if(arm->hand&HAND_FROZEN)CHECK(change==0.);
        if(arm->hand&(HAND_FROZEN|HAND_NO_RETENTION))CHECK(retained==0.);
        printf("%u,%s,%d,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%d,%d,%d,%d,%d,%.9g,%.9g,%u\n",
            seed,arm->name,base->state.tick,forkHash,x->tick,x->firstLand,m->count?born:0,exposure,
            x->n,x->births,x->deaths,x->record,x->epoch,m->grips,m->moves,m->placements,m->useful,
            m->uses,m->shared,m->joins,m->links,m->breaks,m->repairs,m->returns,m->firstTool,m->saved,
            m->firstShared,m->firstSite,m->siteCount,m->siteMakers,m->siteUsers,change,retained,ll_hash(w));
    }
    fflush(stdout);
}

int main(int argc,char **argv){
    if(argc==1){check_encounter();return 0;}
    CHECK(argc==3);
    int start=atoi(argv[1]),count=atoi(argv[2]);
    CHECK(start>0&&start<1000000&&count>0&&count<=1000);
    LLContext *base=allocate_world(),*w=allocate_world();
    puts("seed,arm,fork_tick,fork_hash,end_tick,landing_tick,reed_tick,exposure_body_ticks,population,births,deaths,max_generation,epoch,grips,moves,placements,useful,uses,shared,joins,links,breaks,repairs,returns,first_tool_tick,saved,first_shared_tick,first_site_tick,site_members,site_makers,site_users,living_change_l1,living_retained_l1,end_hash");
    for(int k=0;k<count;k++)survey((uint)(start+k),base,w);
    free(base);free(w);
    return 0;
}
