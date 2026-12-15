// Independent, read-only Working Shore encounter checks. Keep the measured
// state and an unobserved run one step apart to recover the exact fork.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../../LumenCore/LumenCore.c"
#include "Reference.h"

static LLContext sea,plain,withMove,withoutMove;
static LLShoreTick ticks[2],actual,counter;
typedef struct {
    int eater,meal,expiry,again;
    float food;
} Fate;
typedef struct {
    LLShoreScope scope;
    LLShoreHaul haul;
    LLShoreGrip grip;
    LLShoreEffect event;
    LLShoreMouth onMouth,offMouth;
    Fate on,off;
    unsigned world,tide,rng;
    LLShoreHashes hashes;
    int prior;
    double before,after,minimum,lower,closest;
} Case;
typedef struct { unsigned generation; int tick; } Prior;
static Prior recent[FOOD];

static int matches(LLShoreLight a,LLShoreLight b){
    return a.slot==b.slot&&a.born==b.born&&a.generation==b.generation;
}
static void step_record(LLContext *ctx,LLShoreTick *t){
    int next=ll_tick(ctx)+1;
    assert(ll_shore_step(ctx,t)&&t->scope.complete);
    assert(t->scope.version==LL_SHORE_ABI&&t->scope.rules==LL_RULE_WORKING_SHORE_V1);
    assert(t->scope.seed==ctx->seed&&t->scope.tick==next&&t->scope.epoch==ctx->state.epoch);
}
static LLReedSweep sweep_of(const LLShoreHaul *h,int tick){
    LLReedPose a={h->before.x,h->before.y,h->before.angle,h->reed.born,h->holder};
    LLReedPose b={h->after.x,h->after.y,h->after.angle,h->reed.born,h->holder};
    return (LLReedSweep){tick,h->reed.slot,h->release,h->half,h->width,a,b};
}
static LLShoreMouth mouth(const LLShoreTick *t,int holder){
    for(int i=0;i<t->mouths;i++)if(t->mouth[i].id==holder)return t->mouth[i];
    return (LLShoreMouth){0};
}
static void track(const LLContext *ctx,const LLShoreTick *t,LLShoreLight key,Fate *f,float x,float y){
    if(f->meal||f->expiry)return;
    int now=t->scope.tick,index=key.slot-1;
    const Light *p=ctx->state.lights+index;
    for(int i=0;i<t->meals;i++){
        const LLShoreMeal *m=t->meal+i;
        if(!matches(m->light,key))continue;
        assert(!p->type&&p->x==m->x&&p->y==m->y);
        if(!f->again)assert(m->x==x&&m->y==y);
        assert(p->birth==key.born&&ctx->shore.generation[index]==key.generation);
        f->meal=now;f->eater=m->eater;f->food=m->absorbed;
        return;
    }
    if(now==(key.born/HZ+87)*HZ){assert(!p->type);f->expiry=now;return;}
    assert(p->type==1&&p->birth==key.born&&ctx->shore.generation[index]==key.generation);
    for(int i=0;i<t->effects;i++)
        if(!f->again&&matches(t->effect[i].light,key))f->again=now;
    if(!f->again)assert(p->x==x&&p->y==y);
}
static Case compare(const LLShoreTick *pass,const LLShoreHaul *h,LLShoreEffect e){
    Case c={0};
    c.scope=pass->scope;c.haul=*h;c.event=e;
    assert(h->release==LL_SHORE_HELD&&h->holder==e.holder&&h->pair==e.pair);
    assert(h->reed.slot==e.reed.slot&&h->reed.born==e.reed.born&&h->revision==e.revision);
    assert(ll_shore_grip(&plain,e.holder,&c.grip)&&c.grip.activePair==h->pair);
    assert(c.grip.reed.slot==h->reed.slot&&c.grip.reed.born==h->reed.born);
    assert(ll_tick(&plain)==c.scope.tick&&plain.state.epoch==c.scope.epoch);
    assert(ll_valid(&plain)&&ll_shore_hashes(&plain,&c.hashes));
    c.world=ll_hash(&plain);c.tide=ll_tide_hash(&plain);c.rng=plain.state.rng;
    withMove=plain;withoutMove=plain;
    int index=e.light.slot-1;
    if(recent[index].generation==e.light.generation)c.prior=recent[index].tick;
    Light *p=withoutMove.state.lights+index;
    assert(p->type==1&&p->x==e.toX&&p->y==e.toY);
    assert(p->birth==e.light.born&&plain.shore.generation[index]==e.light.generation);
    // All other effects remain. No light read intervenes after the haul.
    p->x=e.fromX;p->y=e.fromY;
    for(int dt=1;dt<=LL_SHORE_OUTCOME_TICKS;dt++){
        step_record(&withMove,&actual);step_record(&withoutMove,&counter);
        assert(actual.scope.epoch==c.scope.epoch&&counter.scope.epoch==c.scope.epoch);
        assert(actual.scope.tick==c.scope.tick+dt&&counter.scope.tick==c.scope.tick+dt);
        if(dt==1){
            assert(!memcmp(&withMove,&sea,sizeof sea));
            c.onMouth=mouth(&actual,e.holder);c.offMouth=mouth(&counter,e.holder);
        }
        track(&withMove,&actual,e.light,&c.on,e.toX,e.toY);
        track(&withoutMove,&counter,e.light,&c.off,e.fromX,e.fromY);
    }
    assert(ll_valid(&withMove)&&ll_valid(&withoutMove));
    if(!e.contenders)assert(!memcmp(&withMove,&withoutMove,sizeof withMove));
    withoutMove=plain;ll_step(&withoutMove,LL_SHORE_OUTCOME_TICKS);
    assert(!memcmp(&withMove,&withoutMove,sizeof withMove));
    return c;
}
static void reference_contact(const LLShoreHaul *h,const LLShoreEffect *e,int tick){
    LLReedSweep r=sweep_of(h,tick);
    LLReedLight l={e->fromX,e->fromY,1,e->light.born,e->light.generation};
    double t,x,y;
    assert(reference_pair(&r,&l,&t,&x,&y));
    assert(fabs(t-e->fraction)<.00001&&hypot(x-e->toX,y-e->toY)<.0002);
    printf("  fraction=%.9g spine=(%.9g,%.9g) reference=%.9g (%.9g,%.9g)\n",
           e->fraction,e->contactX,e->contactY,t,x,y);
}
static void report(const char *label,const Case *c){
    const LLShoreHaul *h=&c->haul;
    const LLShoreEffect *e=&c->event;
    const LLShoreGrip *g=&c->grip;
    const LLShoreMouth *a=&c->offMouth;
    printf("%s seed=%u rules=%u era=%d tick=%d holder=%d birth=%d pair=%d reed=%d born=%d revision=%d "
           "light=%d birth=%d generation=%u contenders=%d priorPush=%d\n",
           label,c->scope.seed,c->scope.rules,c->scope.epoch,c->scope.tick,e->holder,g->birth,
           h->pair,h->reed.slot,h->reed.born,h->revision,e->light.slot,e->light.born,
           e->light.generation,e->contenders,c->prior);
    printf("  half=%.9g width=%.9g offset=%.9g before=(%.9g,%.9g,%.9g) after=(%.9g,%.9g,%.9g) "
           "hand=(%.9g,%.9g) loaded=(%.9g,%.9g)\n",h->half,h->width,h->grabOffset,
           h->before.x,h->before.y,h->before.angle,h->after.x,h->after.y,h->after.angle,
           g->handX,g->handY,g->loadedX,g->loadedY);
    printf("  light=(%.9g,%.9g)->(%.9g,%.9g) nextOff=(%.9g,%.9g) nextOn=(%.9g,%.9g) "
           "distance=%.9g->%.9g reach=%.9g\n",e->fromX,e->fromY,e->toX,e->toY,
           a->x,a->y,c->onMouth.x,c->onMouth.y,sqrt(d2(a->x,a->y,e->fromX,e->fromY)),
           sqrt(d2(a->x,a->y,e->toX,e->toY)),a->radius);
    if(e->contenders)reference_contact(h,e,c->scope.tick);
    else printf("  clearance before=%.9g after=%.9g sampled=%.9g lower=%.9g closestFraction=%.9g\n",
                 c->before,c->after,c->minimum,c->lower,c->closest);
    printf("  T+96 on eater=%d tick=%d absorbed=%.9g expired=%d again=%d "
           "off eater=%d tick=%d absorbed=%.9g expired=%d again=%d\n",
           c->on.eater,c->on.meal,c->on.food,c->on.expiry,c->on.again,
           c->off.eater,c->off.meal,c->off.food,c->off.expiry,c->off.again);
    printf("  at T world=%u tide=%u rng=%u rules=%u body=%u lights=%u\n",
           c->world,c->tide,c->rng,c->hashes.rules,c->hashes.body,c->hashes.lights);
    fflush(stdout);
}
static int reach_gain(const Case *c){
    const LLShoreMouth *a=&c->offMouth;
    const LLShoreEffect *e=&c->event;
    return a->id==e->holder&&c->on.meal==c->scope.tick+1&&c->on.eater==e->holder&&
           c->on.food>0&&!c->on.again&&!c->off.again&&e->contenders==1&&
           d2(a->x,a->y,e->fromX,e->fromY)>=sq(a->radius)&&
           d2(a->x,a->y,e->toX,e->toY)<sq(a->radius);
}
static const LLShoreHaul *held(const LLShoreTick *t,int piece){
    for(int i=0;i<t->hauls;i++)
        if(t->haul[i].reed.slot==piece&&t->haul[i].release==LL_SHORE_HELD)return t->haul+i;
    return NULL;
}
static double gap_at(const LLReedSweep *r,const LLReedLight *l,double t,double turn){
    double along,closing;
    return reference_distance(r,l,t,turn,&along,&closing);
}
// No point of the spine can travel farther than the centre translation
// plus half-length times absolute turn. Even the point nearest to the
// light between two samples is covered by this half-interval bound.
static double clearance(const LLReedSweep *r,const LLReedLight *l,double *at,double *lower){
    enum { SAMPLES=4096 };
    double angle=(double)r->after.angle-r->before.angle,turn=atan2(sin(angle),cos(angle));
    double speed=hypot((double)r->after.x-r->before.x,(double)r->after.y-r->before.y)
                 +r->half*fabs(turn);
    double best=1e9;
    for(int i=0;i<=SAMPLES;i++){
        double t=(double)i/SAMPLES,gap=gap_at(r,l,t,turn);
        if(gap<best){best=gap;*at=t;}
    }
    *lower=best-speed/(2*SAMPLES);
    return best;
}
static int find_miss(const LLShoreTick *pass,const LLShoreTick *next,int piece,int light){
    if(pass->blocked||pass->unresolved)return 0;
    for(int j=0;j<pass->hauls;j++){
        const LLShoreHaul *h=pass->haul+j;
        if(h->release!=LL_SHORE_HELD||(piece&&h->reed.slot!=piece))continue;
        const LLShoreHaul *later=held(next,h->reed.slot);
        if(!later||later->holder!=h->holder||later->reed.born!=h->reed.born)continue;
        int tick=pass->scope.tick;
        LLReedSweep r=sweep_of(h,tick);
        double angle=(double)r.after.angle-r.before.angle,turn=atan2(sin(angle),cos(angle));
        double speed=hypot((double)r.after.x-r.before.x,(double)r.after.y-r.before.y);
        if(speed<1)continue;
        double bound=speed+h->half+.5*h->width+1;
        for(int i=0;i<FOOD;i++){
            if(light&&light!=i+1)continue;
            const Light *p=plain.state.lights+i;
            if(p->type!=1||p->birth>tick-16||
               (recent[i].generation==plain.shore.generation[i]&&recent[i].tick>tick-16)||
               fabs((double)p->x-r.before.x)>bound||fabs((double)p->y-r.before.y)>bound)continue;
            LLReedLight l={p->x,p->y,1,p->birth,plain.shore.generation[i]};
            double mid=gap_at(&r,&l,.5,turn);
            if(mid<=.05||mid>1)continue;
            double first=gap_at(&r,&l,0,turn),last=gap_at(&r,&l,1,turn);
            if(mid>=first||mid>=last)continue; // Approach, pass, recede.
            int clear=1;
            for(int k=0;k<pass->hauls;k++)if(pass->haul[k].release==LL_SHORE_HELD){
                LLReedSweep other=sweep_of(pass->haul+k,tick);
                double at,lower;
                clearance(&other,&l,&at,&lower);
                if(lower<=0){clear=0;break;}
            }
            if(!clear)continue;
            double t,x,y;
            assert(!reference_pair(&r,&l,&t,&x,&y));
            // An observation only. No native effect or inferred contact.
            LLShoreEffect e={{i+1,l.birth,l.generation},h->reed,h->revision,h->holder,h->pair,
                             0,0,0,0,l.x,l.y,l.x,l.y};
            Case c=compare(pass,h,e);
            if(c.on.again||c.on.meal||c.on.expiry||!c.offMouth.id)continue;
            c.before=first;c.after=last;
            c.minimum=clearance(&r,&l,&c.closest,&c.lower);
            assert(c.lower>0&&c.minimum<1&&c.closest>0&&c.closest<1);
            report("miss",&c);
            return 1;
        }
    }
    return 0;
}
enum { CONTROL,DEVELOPMENT,REPEAT };
static int found[3],extra[3],miss;
static void meals(int group,const LLShoreTick *pass,const LLShoreTick *next){
    if(group==CONTROL&&pass->scope.tick!=10869)return;
    for(int j=0;j<pass->effects;j++){
        LLShoreEffect e=pass->effect[j];
        if(e.contenders!=1)continue;
        if(group==CONTROL&&!matches(e.light,(LLShoreLight){270,10568,4}))continue;
        for(int k=0;k<next->meals;k++){
            const LLShoreMeal *m=next->meal+k;
            if(!matches(m->light,e.light)||m->eater!=e.holder||m->absorbed<=0)continue;
            const LLShoreHaul *h=held(pass,e.reed.slot);
            assert(h);
            Case c=compare(pass,h,e);
            if(!reach_gain(&c))continue;
            if(group==CONTROL){
                assert(e.holder==107&&e.reed.slot==27&&c.off.eater==107&&
                       c.off.meal==10872&&c.on.food==c.off.food);
            }
            // A clean earlier meal is sufficient for a reach example.
            // Also look for a holder who did not eat this light on the
            // other path in the window. Neither says anything about learning.
            int different=c.off.eater!=e.holder;
            if(!found[group]||(different&&!extra[group]))report("gain",&c);
            found[group]=1;
            if(different)extra[group]=1;
        }
    }
}
static void search(unsigned seed,int group){
    assert(ll_init_rules(&plain,seed,LL_RULE_WORKING_SHORE_V1));
    assert(ll_init_rules(&sea,seed,LL_RULE_WORKING_SHORE_V1));
    memset(recent,0,sizeof recent);
    for(int t=1;t<=28800-LL_SHORE_OUTCOME_TICKS+1;t++){
        LLShoreTick *now=ticks+(t%2),*pass=ticks+((t-1)%2);
        step_record(&sea,now);
        if(t>1){
            meals(group,pass,now);
            for(int i=0;i<pass->effects;i++){
                LLShoreLight key=pass->effect[i].light;
                recent[key.slot-1]=(Prior){key.generation,t-1};
            }
            if(!miss&&pass->hauls)miss=find_miss(pass,now,0,0);
        }
        ll_step(&plain,1);
        if(!(t%160))assert(!memcmp(&plain,&sea,sizeof sea));
        if(group==CONTROL&&t==10870)assert(found[CONTROL]);
        if(miss&&(group==CONTROL?found[group]:extra[group]))break;
    }
    assert(!memcmp(&plain,&sea,sizeof sea)&&ll_valid(&plain));
    printf("PASS %u observed and plain identical through %d\n",seed,ll_tick(&plain));
    fflush(stdout);
}
// A focused replay can start from the printed keys. Show actual preceding
// pushes on this instance, including any earlier entry into the capsule.
static void replay_case(unsigned seed,int tick,int piece,int light){
    assert(tick>16&&tick<=28800-LL_SHORE_OUTCOME_TICKS&&piece>=1&&piece<=MAT_MAX);
    assert(light>=1&&light<=FOOD);
    assert(ll_init_rules(&plain,seed,LL_RULE_WORKING_SHORE_V1));
    assert(ll_init_rules(&sea,seed,LL_RULE_WORKING_SHORE_V1));
    ll_step(&plain,tick);
    int i=light-1;
    const Light *p=plain.state.lights+i;
    LLShoreLight key={light,p->birth,plain.shore.generation[i]};
    assert(p->type==1&&key.generation);
    memset(recent,0,sizeof recent);
    LLShoreTick *pass=ticks;
    for(int t=1;t<tick;t++){
        step_record(&sea,pass);
        for(int j=0;j<pass->effects;j++){
            const LLShoreEffect *e=pass->effect+j;
            if(!matches(e->light,key))continue;
            recent[i]=(Prior){key.generation,t};
            const LLShoreHaul *h=held(pass,e->reed.slot);
            assert(h);
            printf("prior seed=%u tick=%d holder=%d reed=%d born=%d light=%d birth=%d generation=%u "
                   "(%.9g,%.9g)->(%.9g,%.9g)\n",seed,t,h->holder,h->reed.slot,h->reed.born,
                   light,key.born,key.generation,e->fromX,e->fromY,e->toX,e->toY);
            reference_contact(h,e,t);
        }
    }
    Light before=sea.state.lights[i];
    assert(before.type==1&&before.birth==key.born&&sea.shore.generation[i]==key.generation);
    step_record(&sea,pass);
    assert(!memcmp(&plain,&sea,sizeof plain));
    step_record(&sea,ticks+1);
    const LLShoreHaul *h=held(pass,piece);
    assert(h);
    for(int j=0;j<pass->effects;j++){
        LLShoreEffect e=pass->effect[j];
        if(!matches(e.light,key))continue;
        assert(e.fromX==before.x&&e.fromY==before.y);
        Case c=compare(pass,h,e);
        assert(reach_gain(&c));
        report("gain",&c);
        return;
    }
    assert(p->x==before.x&&p->y==before.y);
    assert(find_miss(pass,ticks+1,piece,light));
}
int main(int argc,char **argv){
    if(argc>1){
        assert((argc-1)%4==0);
        for(int i=1;i<argc;i+=4)
            replay_case((unsigned)strtoul(argv[i],NULL,10),atoi(argv[i+1]),atoi(argv[i+2]),atoi(argv[i+3]));
        return ferror(stdout)!=0;
    }
    search(709,CONTROL);
    for(unsigned seed=71001;seed<=71004&&(!extra[DEVELOPMENT]||!miss);seed++)search(seed,DEVELOPMENT);
    for(unsigned seed=71025;seed<=71028&&(!extra[REPEAT]||!miss);seed++)search(seed,REPEAT);
    assert(found[CONTROL]&&found[DEVELOPMENT]&&found[REPEAT]&&miss);
    return ferror(stdout)!=0;
}
