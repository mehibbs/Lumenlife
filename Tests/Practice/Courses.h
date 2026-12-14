// One adult in flat shallows. Only learned weights cross a course boundary.
// All locations are native XY. Each start has its own light and reed.
enum { START_TICK=6400, WINDOW=6*HZ, CHOICES=WINDOW/6, DRAWS=WINDOW+3*MOT*CHOICES };
enum { INWARD, OUTWARD, DIRECT, DISTRACTION };
static const char *routeName[]={"inward","outward","direct","edge"};
typedef struct { int route,side,rotated,block; } Lane;
typedef float Hand[PALM_AXES][PALM_INPUTS];
typedef struct {
    float hidden[HID][F],brain[MOT][F],value[F];
    Hand hand;
} Weights;
static LLContext founders,world;
static LLShoreTick frame;
static int courseTicks;

static Weights weights(const Mote *a){
    Weights w;
    memcpy(w.hidden,a->hidden,sizeof w.hidden);
    memcpy(w.brain,a->brain,sizeof w.brain);
    memcpy(w.value,a->value,sizeof w.value);
    memcpy(w.hand,a->palm.policy,sizeof w.hand);
    return w;
}
static void apply_weights(Mote *a,const Weights *w){
    memcpy(a->hidden,w->hidden,sizeof w->hidden);
    memcpy(a->brain,w->brain,sizeof w->brain);
    memcpy(a->value,w->value,sizeof w->value);
    memcpy(a->palm.policy,w->hand,sizeof w->hand);
}
static int same_weights(const Weights *w,const Mote *a){
    Weights current=weights(a);
    return !memcmp(&current,w,sizeof current);
}
static void prepare(void){
    configure("active");
    assert(ll_init_rules(&founders,306,LL_RULE_WORKING_SHORE_V1));
    assert(ll_valid(&founders));
    // Retain the native controller and tidal traits. Use the common physical
    // dimensions from the constructed encounter in Tests/Tools/Practice.c.
    for(int i=0;i<s.n;i++){
        Mote *a=s.life+i;
        assert(a->id==i+1&&!a->parent&&!a->palm.decisions);
        a->gene[0]=.25f;a->gene[2]=.4f;
        a->power=a->originPower=.9f;a->reach=a->originReach=.5f;
        a->energy=60;a->birth=START_TICK-80*HZ;a->ageLimit=180*HZ;
        a->breed=START_TICK+WINDOW+1;a->think=START_TICK+1;
        a->x=900;a->y=585;a->angle=0;
        a->walking=a->groundBorn=0;a->stance=0;
    }
}
static uint draw_start(int block){
    return founders.state.rng+(uint)block*DRAWS*0x9e3779b9u;
}
static void place(int id,const Weights *w,Lane lane){
    assert(id>=1&&id<=founders.state.n&&(lane.side==1||lane.side==-1));
    memset(&world,0,sizeof world);
    activeContext=&world;
    world.seed=founders.seed;world.livingShore=world.tide.wild=1;
    world.shore.rules=LL_RULE_WORKING_SHORE_V1;world.shore.pair[0]=1;
    world.tide.bodies[0]=founders.tide.bodies[id-1];
    s.n=s.epoch=1;s.serial=founders.state.serial;s.tick=START_TICK;s.firstLand=3500;
    memset(topo,coast()-6,sizeof topo);habitat_init();
    s.rng=draw_start(lane.block);
    Mote *a=s.life;
    *a=founders.state.life[id-1];apply_weights(a,w);
    a->palm.decisions=lane.block*CHOICES;
    s.materials.count=1;
    LLFrond *p=s.materials.pieces;
    p->born=s.tick-500;p->half=27;p->width=8;p->wet=1;
    if(lane.route==DISTRACTION){
        // Unrelated activity. No food and no material within sensory range.
        p->x=900;p->y=585;
        a->x=65;a->angle=PI;
    }else{
        // At the crossing the straight swimmer's feeding radius is 18.
        // Put the light a quarter unit outside or inside the tangent. Reverse
        // the spring along the reed normal. Start outside its half-width.
        float angle=(lane.rotated?80.f:75.f)*PI/180;
        float u=cosf(angle),v=sinf(angle),sign=lane.route==OUTWARD?-1.f:1.f;
        float arm=rBody(a)*(1.06f+.52f*a->reach);
        float rx=arm+sign*8.5f*v,ry=sign*8.5f*u;
        float ly=18.f+sign*.25f,lx=arm+(sign*4.25f-u*ly)/v;
        if(lane.route==DIRECT){lx=14;ly=-13;}
        // Rotate the whole frame a quarter turn as well as changing the
        // shaft angle relative to the animal. Mirror about the approach.
        float c=lane.rotated?0.f:1.f,d=lane.rotated?1.f:0.f;
        a->angle=lane.rotated?PI*.5f:0;
        p->angle=diff(a->angle-lane.side*angle);
        p->x=a->x+c*rx-d*lane.side*ry;p->y=a->y+d*rx+c*lane.side*ry;
        s.lights[0]=(Light){a->x+c*lx-d*lane.side*ly,a->y+d*lx+c*lane.side*ly,1,s.tick};
        world.shore.generation[0]=1;
        float x,y;mat_hand(a,&x,&y);
        assert(mat_separation(x,y,p)<sq(6+9*a->reach));
        assert(mat_separation(s.lights->x,s.lights->y,p)>sq(.5f*p->width));
        assert(d2(a->x,a->y,s.lights->x,s.lights->y)>sq(rBody(a)+7));
    }
    p->originX=p->priorX=p->x;p->originY=p->priorY=p->y;
    p->originAngle=p->priorAngle=p->angle;
    assert(ll_valid(&world));
}
static void advance_course(LLContext *ctx,LLShoreTick *out){
    // Withhold replenishment only. lab.switching would also change nutrition.
    assert(ll_rules(ctx)==100&&ctx->seed==306);
    courseTicks++;
    ctx->state.rain=0;
    if(!out){ll_step(ctx,1);return;}
    int tick=ctx->state.tick+1,id=ctx->state.life[0].id;
    assert(ll_shore_step(ctx,out)&&out->scope.complete);
    assert(out->scope.version==LL_SHORE_ABI&&out->scope.epoch==1&&out->scope.tick==tick);
    assert(out->scope.rules==LL_RULE_WORKING_SHORE_V1&&out->scope.seed==founders.seed);
    assert(s.n==1&&s.life->id==id&&!s.births&&!s.deaths&&!s.lessons);
    assert(out->mouths==1&&out->mouth->id==id&&out->hauls<=1&&!out->blocked&&!out->unresolved);
    assert(out->meals+out->effects<=1);
    if(out->hauls){
        const LLShoreHaul *h=out->haul;
        assert(h->holder==id&&h->reed.slot==1&&h->reed.born==START_TICK-500&&h->pair==1);
    }
    if(out->meals||out->effects){
        LLShoreLight key=out->meals?out->meal->light:out->effect->light;
        assert(key.slot==1&&key.born==START_TICK&&key.generation==1);
        if(out->meals)assert(out->meal->eater==id&&!s.lights->type);
        if(out->effects)assert(out->hauls&&out->effect->holder==id&&out->effect->contenders==1);
    }
}
