#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <limits.h>
#include "../Bridge/LumenCore.c"
#define CHECK(x) do {if(!(x)){printf("FAIL at %s line %i for %s\n",__func__,__LINE__,#x);return 1;}}while(0)
static LLContext *world,*replay,*other;
static int local_physics(void){
    ll_init_shore(world,306);
    s.tick=41*HZ;s.firstLand=HZ;
    uint rng=s.rng;
    materials_begin();
    CHECK(s.materials.count==MAT_MAX&&rng==s.rng);
    LLMaterials *m=&s.materials;
    m->count=2;
    LLFrond *p=m->pieces,*q=m->pieces+1;
    p->x=p->y=220;p->angle=0;p->wet=1;p->half=20;p->width=8;
    q->x=q->y=220;q->angle=-PI*.5f;q->half=20;q->width=8;
    CHECK(mat_touch(p,q,0));
    q->x+=31;CHECK(!mat_touch(p,q,10));
    q->x+=400;
    s.tick++;materials_begin();
    s.n=2;
    Mote *a=s.life,*b=s.life+1;
    a->angle=0;a->reach=.5f;a->power=.65f;a->energy=80;a->grip=0;
    b->x=b->y=220;b->energy=70;b->grip=0;
    a->x=220-rBody(a)*(1.06f+.52f*a->reach);
    a->y=220;
    CHECK(materials_drag(a)==1&&a->holding==0);
    CHECK(materials_cost(b,.05f)<.048f&&b->assist==0&&m->saved==0);
    a->grip=.8f;
    CHECK(materials_drag(a)<1&&a->holding==1&&p->owner==a->id);
    CHECK(materials_cost(b,.05f)==.05f&&b->assist==0);
    for(int step=0;step<32;step++){
        a->x+=2;materials_end();s.tick++;materials_begin();
    }
    CHECK(m->moves==1&&m->useful==0&&m->placements==0);
    a->grip=-.7f;materials_end();
    CHECK(m->placements==1&&p->maker==a->id&&!a->holding&&!p->owner);
    CHECK(materials_cost(b,.05f)==.05f&&b->assist==0);
    b->x=p->x;b->y=p->y;
    for(int step=0;step<160;step++){
        s.tick++;materials_begin();CHECK(materials_cost(b,.05f)<.05f&&b->assist>0);
    }
    CHECK(m->uses==1&&m->shared==1&&m->useful==1&&m->returns==0);
    b->x+=80;
    for(int step=0;step<110;step++){s.tick++;materials_begin();CHECK(materials_cost(b,.05f)==.05f);}
    b->x=p->x;
    for(int step=0;step<10;step++){s.tick++;materials_begin();CHECK(materials_cost(b,.05f)<.05f);}
    CHECK(m->returns==1&&m->uses==2&&m->useful==1&&m->shared==2);
    *a=*b;s.n=1;
    for(int step=0;step<10;step++){s.tick++;materials_begin();CHECK(materials_cost(a,.05f)<.05f);}
    CHECK(m->uses==2&&m->returns==1);
    q->x=p->x;q->y=p->y;q->angle=0;
    mat_bind(0,a);
    CHECK(m->links==1&&m->firstBuild==s.tick&&materials_valid());
    q->links[2]=0;
    CHECK(!materials_valid());
    q->links[2]=1;
    CHECK(materials_valid());
    mat_unlink(0,1);
    CHECK(m->links==0&&m->breaks==1&&!p->joined&&!q->joined&&materials_valid());
    s.tick++;mat_bind(0,a);
    CHECK(m->repairs==1&&p->joined==s.tick&&q->joined==s.tick);
    a->holding=1;p->owner=INT_MAX;
    CHECK(!materials_valid());
    a->holding=0;materials_end();CHECK(!p->owner&&materials_valid());
    q->wear=1;s.tick++;materials_begin();materials_end();
    CHECK(m->links==0&&!p->joined&&!q->joined&&materials_valid());
    s.tick++;materials_begin();CHECK(!q->maker&&q->born==s.tick&&materials_valid());
    printf("PASS geometry, cold start, grip/release, paid dose, visit identity, legitimate absence, break/repair, orphan owner, regrowth\n");
    return 0;
}
static int benchmark(int seed,int minutes){
    ll_init_shore(world,seed);ll_init_shore(other,seed^0xd17fed);
    ll_step(world,0);
    int t=0,limit=minutes*60*HZ,begun=clock(),captured=0,replacements=0, maxHeld=0;
    int firstBorn[MAT_MAX]={0};
    while(t<limit){
        ll_step(world,1);t++;
        LLMaterials *m=&s.materials;
        if(t%HZ==0||(!captured&&m->firstSite)){
            CHECK(ll_valid(world));
            int held=0;
            for(int i=0;i<m->count;i++){
                LLFrond *p=m->pieces+i;
                if(firstBorn[i]&&p->born!=firstBorn[i])replacements++;
                firstBorn[i]=p->born;
                held+=!!p->owner;
            }
            if(maxHeld<held)maxHeld=held;
        }
        if(!captured&&m->firstMove&&m->firstShared){
            memcpy(replay,world,ll_size());captured=t;
        }
        if(captured>0&&m->firstSite&&s.tick>=m->firstSite+HZ){
            int remaining=t-captured;
            while(remaining>0){
                int n=remaining<113?remaining:113;
                ll_step(other,17);ll_step(replay,n);remaining-=n;
            }
            CHECK(ll_hash(world)==ll_hash(replay));
            CHECK(!memcmp(world,replay,ll_size()));
            printf("PASS interleaved replay seed %d at t=%d hash %08x resumed from %d\n",seed,t,ll_hash(world),captured);
            captured=-1;
        }
    }
    LLMaterials *m=&s.materials;
    CHECK(ll_valid(world));
    printf("PASS seed=%d minutes=%d world=%d elapsed=%.3f s peakHeld=%d replacements=%d grips=%d useful=%d uses=%d shared=%d returns=%d joints=%d broken=%d repairs=%d site=%d saved=%.3f\n",
        seed,minutes,(int)sizeof(World),(clock()-begun)/(float)CLOCKS_PER_SEC,maxHeld,replacements,
        m->grips,m->useful,m->uses,m->shared,m->returns,m->joins,m->breaks,m->repairs,m->firstSite,m->saved);
    return 0;
}
int main(int argc,char **argv){
    world=calloc(1,ll_size());replay=calloc(1,ll_size());other=calloc(1,ll_size());
    int failed=local_physics()||benchmark(argc>1?atoi(argv[1]):306,argc>2?atoi(argv[2]):120);
    free(world);free(replay);free(other);
    return failed;
}

