// Constructed encounters only. Inject one post-haul effect on native copies,
// then continue all paths with ordinary wild steps for six seconds.
#include <assert.h>
#include <stdio.h>
#include "../../LumenCore/Core/reed_contact.h"
#include "../../LumenCore/LumenCore.c"

_Static_assert(FOOD==REED_LIGHTS&&CELLS==REED_CELLS&&W==1800&&H==1170&&HZ==16,
               "Check grid and light expiry against the native step");
enum { HAUL=4814, SLOT=31, HOLDER=1, OTHER=2, MISS=3, CAPPED=4 };
static LLContext start,on,replay,off,ordinary;
static unsigned generation[FOOD];

static LLReedLight read_slot(const void *data,int i){
    const LLContext *world=data;
    const Light *p=world->state.lights+i;
    return (LLReedLight){p->x,p->y,p->type,p->birth,generation[i]};
}
static float height(const void *data,float x,float y){
    assert(activeContext==data);
    return elevation(x,y)-coast();
}
static LLReedPose pose(const LLFrond *p){
    return (LLReedPose){p->x,p->y,p->angle,p->born,p->owner};
}
static int current(const LLContext *c,const LLReedMove *m){
    LLReedLight p=read_slot(c,m->light-1);
    return m->tick==c->state.tick&&p.type==1&&p.birth==m->birth&&
           p.generation==m->generation&&p.x==m->x0&&p.y==m->y0;
}

// Flat shallows, one already-loaded reed and one single approaching expiry.
// The first two steps finish an existing motor interval. No steering or
// feeding intervention is made while following the subsequent trajectories.
static void arrange(int kind){
    ll_init_wild(&start,306);
    s.tick=HAUL-1;s.firstLand=3500;s.n=kind==OTHER?2:1;
    memset(topo,coast()-6,sizeof topo);
    memset(s.lights,0,sizeof s.lights);
    memset(generation,0,sizeof generation);
    s.lights[SLOT]=(Light){225.25f,kind==MISS?363.8f:360,1,HAUL-86*HZ};
    generation[SLOT]=1;
    for(int i=0;i<s.n;i++){
        Mote *a=s.life+i;
        int right=kind==OTHER&&!i;
        a->x=right?244:206;a->y=360;a->angle=right?PI:0;
        a->birth=HAUL-150*HZ;a->ageLimit=180*HZ;a->breed=HAUL+12*HZ;
        a->energy=kind==CAPPED?121.9f:50;
        a->gene[0]=.25f;a->gene[2]=.4f;a->power=.9f;a->reach=.5f;
        a->motor[1]=-1;a->think=HAUL+2;
        a->holding=i?0:1;a->grip=i?-.4f:.8f;
        a->stance=0;a->walking=0;
    }
    s.materials.count=1;
    LLFrond *p=s.materials.pieces;
    p->born=HAUL-500;p->grabTick=HAUL-2;p->owner=s.life[0].id;
    p->liftX=p->x=250;p->liftY=p->y=360;
    p->width=8;p->half=20;p->wet=1;p->grabOffset=-20;
    if(kind==OTHER)p->slipX=-8;
    assert(ll_valid(&start));
}

// In this fixture the reed is held on entry. No pre-haul phase changes its
// pose, and no birth or death step can move it. Take the real loaded result
// of materials_end(), including a release, before the next sensing grid.
static int haul(LLContext *world,LLReedMove *m,LLReedStats *stats){
    *world=start;
    const LLFrond *p=world->state.materials.pieces;
    LLReedPose before=pose(p);
    ll_step(world,1);
    LLReedSweep r={s.tick,1,p->owner?REED_HELD:0,p->half,p->width,before,pose(p)};
    LLReedScene scene={s.tick,lightHead,lightNext,world,read_slot,height};
    return reed_contacts(&r,1,&scene,m,1,stats);
}

typedef struct { int end,eater; float absorbed; } Outcome;
static void observe(const LLContext *c,Outcome *seen){
    if(seen->end)return;
    const Light *p=c->state.lights+SLOT;
    assert(p->birth==HAUL-86*HZ&&generation[SLOT]==1);
    if(p->type==1)return;
    assert(!p->type);
    seen->end=c->state.tick;
    for(int i=0;i<c->tide.count;i++){
        const LLBeat *e=c->tide.beats+i;
        if(e->kind!=LL_FEED||e->tick!=seen->end||e->x!=p->x||e->y!=p->y)continue;
        assert(!seen->eater);
        seen->eater=e->a;seen->absorbed=e->value;
    }
    if(!seen->eater)assert(seen->end==HAUL+2); // First whole-second expiry.
}
static void next_feed(const LLReedMove *m,int id,float absorbed){
    // Use the unaltered path's next feeding geometry for BOTH reach tests.
    start=off;activeContext=&start;
    Mote *a=s.life+id-1;
    const Mote *b=on.state.life+id-1;
    assert(a->id==id&&b->id==id&&a->x==b->x&&a->y==b->y);
    float radius=rBody(a)+7;
    assert(d2(m->x0,m->y0,a->x,a->y)>=sq(radius));
    assert(d2(m->x1,m->y1,a->x,a->y)<sq(radius));
    assert(b->meals==a->meals+1&&b->energy==a->energy+absorbed);
    assert(on.tide.bodies[id-1].gathered==absorbed);
    // This move crossed the x=225 fertility footprint boundary. Recover
    // the observed cost only at the actual feeding point.
    float original[HAB_COUNT];
    memcpy(original,s.fertility,sizeof original);
    habitat_used(m->x0,m->y0,1);
    assert(memcmp(s.fertility,on.state.fertility,sizeof original));
    memcpy(s.fertility,original,sizeof original);
    habitat_used(m->x1,m->y1,1);
    assert(!memcmp(s.fertility,on.state.fertility,sizeof original));
    printf("  fixed distance %.4f -> %.4f, reach %.4f\n",
           sqrt(d2(m->x0,m->y0,a->x,a->y)),sqrt(d2(m->x1,m->y1,a->x,a->y)),radius);
}
static void encounter(int kind,const char *name){
    arrange(kind);
    LLReedMove m={0},again={0},suppressed={0};
    LLReedStats stats;
    int count=haul(&on,&m,&stats);
    assert(count==(kind!=MISS)&&!stats.contested&&!stats.unresolved);
    assert(haul(&replay,&again,NULL)==count&&haul(&off,&suppressed,NULL)==count);
    ordinary=start;ll_step(&ordinary,1);
    assert(!memcmp(&m,&again,sizeof m)&&!memcmp(&m,&suppressed,sizeof m));
    assert(!memcmp(&on,&replay,sizeof on)&&!memcmp(&on,&off,sizeof on));
    assert(!memcmp(&ordinary,&off,sizeof off));
    const LLFrond *p=on.state.materials.pieces;
    const Light *from=off.state.lights+SLOT;
    assert(p->owner==1&&!on.state.life[0].meals&&from->type==1);
    printf("%s T=%d reed (250,360) -> (%.5f,%.5f) light (%.5f,%.5f) checks=%d\n",
           name,HAUL,p->x,p->y,from->x,from->y,stats.iterations);
    if(count){
        assert(m.light==SLOT+1&&m.holder==1&&m.piece==1&&m.expires==HAUL+2);
        assert(m.time>0&&m.along==-20&&current(&on,&m)&&current(&replay,&again));
        assert(m.x0>=225&&m.x1<225&&m.x1==m.x0-2);
        on.state.lights[SLOT].x=m.x1;on.state.lights[SLOT].y=m.y1;
        replay.state.lights[SLOT].x=again.x1;replay.state.lights[SLOT].y=again.y1;
        // Restoring XY alone must recover every byte including RNG, birth,
        // supply, energy and fertility. In particular there is no instant meal.
        Light *copy=replay.state.lights+SLOT;
        copy->x=m.x0;copy->y=m.y0;assert(!memcmp(&replay,&ordinary,sizeof replay));
        copy->x=m.x1;copy->y=m.y1;assert(!memcmp(&replay,&on,sizeof replay));
        printf("  fraction %.7f spine (%.5f,%.5f) -> light (%.5f,%.5f)\n",
               m.time,m.contactX,m.contactY,m.x1,m.y1);
    }else{
        double clearance=hypot(p->x-p->half-from->x,p->y-from->y)-.5*p->width;
        assert(clearance>0&&clearance<.15&&p->angle==0);
        printf("  closest clearance %.5f\n",clearance);
    }
    Outcome moved={0},kept={0};
    for(int i=1;i<=6*HZ;i++){
        ll_step(&on,1);ll_step(&off,1);ll_step(&replay,1);ll_step(&ordinary,1);
        assert(!memcmp(&on,&replay,sizeof on)&&!memcmp(&ordinary,&off,sizeof off));
        if(!count)assert(!memcmp(&on,&off,sizeof on));
        observe(&on,&moved);observe(&off,&kept);
        if(i==1&&count){
            int id=kind==OTHER?2:1;
            assert(moved.eater==id&&moved.absorbed>0&&!kept.end);
            next_feed(&m,id,moved.absorbed);
            if(kind==CAPPED)assert(moved.absorbed<1&&on.state.life[0].energy==122);
        }
    }
    assert(ll_valid(&on)&&ll_valid(&off)&&kept.end==HAUL+2&&!kept.eater);
    assert(moved.end==HAUL+(count?1:2));
    printf("PASS 96 ticks, eater %d, end %d, absorbed %.6f, off expired %d, hashes %u/%u\n",
           moved.eater,moved.end,moved.absorbed,kept.end,ll_hash(&on),ll_hash(&off));
}
static void exclusions(void){
    LLReedMove m;
    LLReedStats stats;
    arrange(HOLDER);
    start.state.life[0].x=208.5f;
    assert(!haul(&on,&m,&stats)&&!stats.pairs&&stats.moving==1);
    assert(s.life[0].meals==1&&!s.lights[SLOT].type);

    arrange(HOLDER);
    start.state.tick=HAUL+1;start.state.life[0].think=HAUL+3;
    assert(!haul(&on,&m,&stats)&&!stats.pairs&&stats.moving==1);
    assert(!s.life[0].meals&&!s.lights[SLOT].type);

    arrange(HOLDER);
    start.state.lights[SLOT].type=2;
    assert(!haul(&on,&m,&stats)&&!stats.pairs&&stats.moving==1);
    assert(!memcmp(s.lights,start.state.lights,sizeof s.lights));

    arrange(HOLDER);
    start.state.life[0].ageLimit=HAUL-start.state.life[0].birth;
    assert(!haul(&on,&m,&stats)&&!stats.moving);
    assert(!s.n&&!s.materials.pieces[0].owner&&on.tide.falls==1);
    assert(!memcmp(s.lights,start.state.lights,sizeof s.lights));
    puts("PASS already fed, scheduled expiry, pearl, death release and remains");
}
static void reuse(void){
    arrange(HOLDER);
    LLReedMove m;
    assert(haul(&on,&m,NULL)==1&&current(&on,&m));
    // Leave just one slot for a bloom. The standalone fixture supplies
    // the generation at each observed allocation, as required of the caller.
    for(int i=0;i<FOOD;i++)if(i!=SLOT)s.lights[i]=(Light){900,500,2,HAUL};
    assert(ll_nudge(&on,3,m.x0,m.y0)&&!current(&on,&m));
    assert(ll_nudge(&on,1,m.x0,m.y0));
    Light bloom=s.lights[SLOT];generation[SLOT]++;
    assert(bloom.type==1&&bloom.birth==HAUL&&!current(&on,&m));

    senseGrid();
    LLReedPose a={bloom.x-25,bloom.y,0,HAUL-10,1},b=a;b.x+=3;
    LLReedSweep sweep={HAUL,1,REED_HELD,20,8,a,b};
    LLReedScene scene={HAUL,lightHead,lightNext,&on,read_slot,height};
    assert(reed_contacts(&sweep,1,&scene,&m,1,NULL)==1&&current(&on,&m));
    assert(ll_nudge(&on,3,bloom.x,bloom.y)&&!s.lights[SLOT].type);
    spawnLight(1,bloom.x,bloom.y);generation[SLOT]++;
    assert(!memcmp(s.lights+SLOT,&bloom,sizeof bloom)&&!current(&on,&m));
    for(int i=0;i<FOOD;i++)if(i!=SLOT)assert(s.lights[i].type==2);
    puts("PASS blight, bloom, same-tick same-position slot reuse rejects stale generation");
}
int main(void){
    encounter(HOLDER,"holder");
    encounter(MISS,"near miss");
    encounter(OTHER,"other eater");
    encounter(CAPPED,"energy cap");
    exclusions();
    reuse();
    return 0;
}
