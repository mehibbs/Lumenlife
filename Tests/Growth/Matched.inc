// Search every free, above-threshold attempt in this one recording,
// including misses. Each arm starts again from the original turn. Report
// the first gain and loss separately and check each by a full tick replay.
enum { ARMS=10 };
static const int steps[ARMS]={0,0,-4,-3,-2,-1,1,2,3,4};
static const char *mode(int arm){
    return arm==0?"recorded":arm==1?"parent":"model";
}
static Mote *actor(int id){
    for(int i=0;i<s.n;i++)if(s.life[i].id==id)return s.life+i;
    return NULL;
}
static void select_arm(const Mote *a,int arm){
    change.id=a->id;
    change.reach=arm==1?a->originReach:0.f;
    change.d=steps[arm]/32.f;
}
typedef struct { int tick,id,piece; } Example;
typedef struct {
    int both,neither,switches,gain,loss;
    Example first[2];
} Counts;
static Counts counts[ARMS];
static int founderPresses,founderGrabs;

static void screen(Mote *a){
    assert(!change.active);
    int original=0;
    for(int arm=0;arm<ARMS;arm++){
        if(arm==1&&!a->parent){
            ++founderPresses;
            founderGrabs+=!!original;
            continue;
        }
        select_arm(a,arm);
        change.active=1;
        float dx,dy;
        int piece=mat_nearest(a,hand(a).pickupRadius,&dx,&dy)+1;
        change.active=0;
        if(!arm)original=piece;
        Counts *c=counts+arm;
        if(!piece&&!original)c->neither++;
        else if(piece==original)c->both++;
        else if(piece&&original)c->switches++;
        else {
            if(piece)c->gain++;
            else c->loss++;
            Example *e=c->first+!piece;
            if(!e->tick)*e=(Example){s.tick,a->id,piece?piece:original};
        }
    }
}

static void get_prior(void){
    assert(activeContext==&sea);
    if(prior.state.tick!=s.tick-1)growth_reference(&sea,sizeof sea,s.tick,&prior);
}

typedef struct {
    int selected,haul,owner,pressed,centrePass;
    float reach,gap,offset,grip,carry,pressure;
    LLGrowthTip tip;
} Trial;

// Arm zero freezes the post-turn context. Each later arm must match all of
// it, including other owners, the motor outputs and the random stream.
static Trial replay_arm(int id,int piece,int arm){
    activeContext=&prior;
    Mote *a=actor(id);
    assert(a&&!a->holding);
    select_arm(a,arm);
    change.capture=!arm;
    change.active=0;
    copy=prior;
    LLShoreTick record;
    assert(ll_shore_step(&copy,&record)&&record.scope.complete&&change.active);
    change.active=0;
    if(!arm)assert(!memcmp(&copy,&sea,sizeof copy));
    activeContext=&frozen;
    a=actor(id);
    assert(a&&!a->holding&&piece>=1&&piece<=s.materials.count);
    const LLFrond *p=s.materials.pieces+piece-1;
    Trial result={0};
    result.owner=p->owner;
    result.pressure=a->grip;
    result.pressed=a->grip>.15f;
    result.reach=change.reach?change.reach:a->reach;
    result.tip=develop(a,result.reach,change.d);
    Hit shaft=project(result.tip,piece);
    result.gap=sqrtf(shaft.distance2)-result.tip.pickupRadius;
    result.offset=shaft.offset;
    result.centrePass=d2(result.tip.targetX,result.tip.targetY,p->x,p->y)<=sq(p->half+result.tip.pickupRadius);
    Hit win={0};
    if(result.pressed)win=all_shafts(id,result.tip,result.tip.pickupRadius,NULL);
    result.selected=win.piece;
    const LLShoreEffort *effort=checked_effort(&record,a,win.piece);
    result.grip=effort->grip;
    result.carry=effort->carry;
    for(int j=0;j<record.hauls;j++){
        const LLShoreHaul *h=record.haul+j;
        if(h->holder!=id)continue;
        assert(!result.haul&&win.piece==h->reed.slot&&win.offset==h->grabOffset);
        if(win.piece==piece){
            assert(h->before.x==p->x&&h->before.y==p->y&&h->before.angle==p->angle);
            assert(h->reed.born==p->born&&h->pair==1);
        }
        result.haul=h->release;
    }
    assert(!!result.haul==!!win.piece);
    activeContext=&sea;
    return result;
}

static void check_examples(FILE *out){
    for(int arm=1;arm<ARMS;arm++)for(int loss=0;loss<=1;loss++){
        Example *e=counts[arm].first+loss;
        if(e->tick!=s.tick)continue;
        get_prior();
        Trial base=replay_arm(e->id,e->piece,0);
        Trial alt=replay_arm(e->id,e->piece,arm);
        const LLFrond *p=frozen.state.materials.pieces+e->piece-1;
        assert(!base.owner&&!alt.owner&&base.pressed&&alt.pressed);
        assert(base.selected==(loss?e->piece:0)&&alt.selected==(loss?0:e->piece));
        assert(base.grip==alt.grip&&base.grip>0);
        assert((loss?base.carry:alt.carry)>0&&(loss?alt.carry:base.carry)==0);
        fprintf(out,"%s,%.9g,%s,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%d\n",
            mode(arm),change.d,loss?"loss":"gain",e->tick,e->id,e->piece,p->born,p->revision,
            base.reach,alt.reach,base.gap,alt.gap,base.grip,base.carry,alt.carry,base.haul,alt.haul);
    }
}
static void totals(void){
    FILE *out=NULL;
    assert(!fopen_s(&out,"Attempts.csv","w"));
    fputs("mode,d,attempts,same,neither,otherReed,gain,loss\n",out);
    int n=counts[0].both+counts[0].neither;
    assert(n==7349&&counts[0].both==116&&counts[0].both==s.materials.grips);
    assert(centreStops==1);
    const int gains[ARMS]={0,7,9,7,5,2,1,5,8,8};
    const int losses[ARMS]={0,8,8,8,5,4,3,6,8,9};
    for(int arm=0;arm<ARMS;arm++){
        Counts *c=counts+arm;
        int eligible=arm==1?n-founderPresses:n;
        assert(c->both+c->neither+c->switches+c->gain+c->loss==eligible);
        assert(c->both+c->switches+c->loss==counts[0].both-(arm==1?founderGrabs:0));
        assert(c->gain==gains[arm]&&c->loss==losses[arm]&&c->switches==(steps[arm]<0));
        fprintf(out,"%s,%.9g,%d,%d,%d,%d,%d,%d\n",mode(arm),steps[arm]/32.f,eligible,
            c->both,c->neither,c->switches,c->gain,c->loss);
    }
    assert(!ferror(out)&&!fclose(out));
    printf("PASS %d free attempts, %d original grabs, nine shape settings and parent reach\n",n,counts[0].both);
}
