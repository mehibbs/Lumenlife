// Development-only 2 x 2 diagnostic. Cross the two initial frond beds within
// a seed. Keep the receiving sea's own clock, coast, animals and draw stream.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#undef IN
#undef near
#undef far
#endif
#include "LumenCore.c"
#ifdef NDEBUG
#error Keep assertions enabled
#endif

enum { STOP=12*60*HZ };
static LLContext before[2],work,control;
static LLMaterials bed[2];
static unsigned layout[2];
static void prepare(unsigned seed,int arm){
    LLContext *c=before+arm;
    if(arm)ll_init_social(c,seed);else ll_init_wild(c,seed);
    while(!s.firstLand&&s.tick<STOP)ll_step(c,1);
    assert(s.firstLand&&s.firstLand+40*HZ<=STOP);
    ll_step(c,s.firstLand+40*HZ-1-s.tick);
    assert(!s.materials.count&&ll_valid(c));

    // Evaluate the native geography function alone at the deposition tick.
    // Recipient-specific wetting and wear still happen in materials_begin().
    work=*c;
    activeContext=&work;
    unsigned fp=ll_fp_begin();
    s.tick++;
    bed[arm].count=MAT_MAX;
    layout[arm]=2166136261u;
    for(int i=0;i<MAT_MAX;i++){
        LLFrond *p=bed[arm].pieces+i;
        mat_grow(p,i);
        const float origin[]={p->originX,p->originY,p->originAngle,p->half,p->width};
        const byte *b=(const byte *)origin;
        for(size_t j=0;j<sizeof origin;j++)layout[arm]=(layout[arm]^b[j])*16777619u;
    }
    ll_fp_end(fp);
    assert(s.rng==c->state.rng);
}
static void compare(unsigned seed,int arm,int donor){
    work=before[arm];
    int deposit=work.state.tick+1;
    work.state.materials=bed[donor];
    for(int i=0;i<MAT_MAX;i++)work.state.materials.pieces[i].born=deposit;
    ll_step(&work,1);
    assert(s.tick==deposit&&s.materials.count==MAT_MAX);
    if(arm==donor){
        control=before[arm];
        ll_step(&control,1);
        assert(!memcmp(&control,&work,sizeof work));
    }
    ll_step(&work,STOP-deposit);
    assert(ll_valid(&work)&&ll_is_social(&work)==arm&&s.tick==STOP);
    const LLMaterials *m=&s.materials;
    printf("%u,%d,%d,%d,%u,%u,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
        seed,arm,donor,deposit,layout[donor],ll_hash(&work),ll_tide_hash(&work),ll_social_hash(&work),
        s.epoch,s.n,s.births,s.deaths,m->firstCarry,m->firstMove,m->firstBuild,m->firstShared,
        m->firstSite,m->grips,m->placements,m->joins,m->shared,m->returns);
}
int main(int argc,char **argv){
#ifdef _WIN32
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
#endif
    assert(argc==2);
    unsigned seed=(unsigned)strtoul(argv[1],NULL,10);
    assert(seed>=71001&&seed<=71048);
    prepare(seed,0);prepare(seed,1);
    assert(!memcmp(before[0].terrain,before[1].terrain,sizeof before[0].terrain));
    puts("seed,social,donor,deposit,bed,hash,tideHash,socialHash,epoch,population,births,deaths,"
         "firstCarry,firstMove,firstBuild,firstShared,firstSite,grips,placements,joins,shared,returns");
    for(int arm=0;arm<2;arm++)for(int donor=0;donor<2;donor++)compare(seed,arm,donor);
    return 0;
}
