// Construct a long placement and a different holder's later short move.
// Both use actual native releases. No wild trajectories or test-only hooks.
#include "Scene.h"
#include "Trace.h"

static LLContext forkState;
static LLShoreTick recordTick;
static ScreenRelease history[MAT_MAX];
static ScreenPair pair;

static void begin_sample(void){
    recordTick=(LLShoreTick){0};
    recordTick.scope=(LLShoreScope){LL_SHORE_ABI,ll_rules(&sea),sea.seed,s.epoch,s.tick,1};
    shoreRecord=&recordTick;
}
static void release_after_shift(int slot,float dx){
    Mote *a=s.life+slot;
    s.tick++;mat_grab(a,1,0);
    s.materials.pieces[0].x+=dx;
    s.tick++;a->grip=-1;
    begin_sample();
    materials_end();
    shoreRecord=NULL;
    assert(recordTick.hauls==1&&recordTick.haul[0].release==LL_SHORE_RELEASE_GRIP);
    screen_releases(history,&sea,&recordTick);
}
static void provenance(void){
    arrange();
    s.tick=PEAK-12;
    s.n=3;memset(sea.shore.pair+3,0,MAX-3);
    for(int i=0;i<s.n;i++){
        s.life[i].birth=PEAK-700;s.life[i].ageLimit=180*HZ;
        s.life[i].x=200+100.f*i;s.life[i].y=600;
    }
    LLFrond *p=reed(609.125f,600,0);
    release_after_shift(0,12);
    ScreenRelease placed=history[0];
    release_after_shift(1,3);
    assert(p->maker==1&&p->revision==1&&p->x!=p->settledX);
    s.tick=PEAK-1;single(17,600,600);
    assert(ll_valid(&sea));
    forkState=sea;
    s.tick++;
    LLReedScene scene=scene_at(&sea);
    assert(shore_flow(&scene,p,1,FLOW_ALL,NULL,&batch)&&batch.stats.contacts==1);
    const LLFlowMove *m=batch.move;
    assert(m->kind==FLOW_HANDLED&&m->x1!=m->freeX);
    pair=(ScreenPair){sea.seed,ll_rules(&sea),s.epoch,m->tick,m->expires,mask_for(m),
                      {p->x,p->y,p->angle}};
    assert(!screen_mover(&pair,&placed)&&screen_mover(&pair,history)==2);
    ScreenRelease wrong=history[0];
    wrong.epoch++;assert(!screen_mover(&pair,&wrong));
    wrong=history[0];wrong.loose.x++;assert(!screen_mover(&pair,&wrong));
    wrong=history[0];wrong.lift=wrong.loose;assert(!screen_mover(&pair,&wrong));
    wrong=history[0];wrong.tick=PEAK;assert(!screen_mover(&pair,&wrong));
    puts("PASS last mover differs from prior maker, missing or mismatched release withheld");
}
static void stopped(int reason){
    ScreenWindow window={0};
    ScreenIntake intake={0};
    int t=s.tick+1;
    assert(!screen_mask(&pair,&sea,&intake,&window)&&window.reason==reason&&window.stop==t);
    sea=forkState;
    assert(!screen_mask(&pair,&sea,&intake,&window)&&!window.masked&&window.stop==t);
}
static void duration(void){
    sea=forkState;
    ScreenWindow window={0};
    ScreenIntake intake={0};
    LLFrond *p=s.materials.pieces;
    for(int i=0;i<96;i++){
        assert(screen_mask(&pair,&sea,&intake,&window));
        s.tick++;
        LLReedScene scene=scene_at(&sea);
        assert(shore_flow(&scene,p,1,FLOW_ALL,&pair.key,&batch)&&!batch.stats.contacts);
        apply(&scene,&batch);
    }
    assert(s.tick==PEAK+95&&window.masked==96&&s.lights[16].x>604.125f);
    assert(!screen_mask(&pair,&sea,&intake,&window)&&window.reason==SCREEN_HORIZON);
    assert(window.stop==PEAK+96);
    sea=forkState;
    p->owner=3;stopped(SCREEN_REGRIP);
    p->grabTick++;stopped(SCREEN_REGRIP);
    p->born++;stopped(SCREEN_MATERIAL);
    p->revision++;stopped(SCREEN_MATERIAL);
    p->x++;stopped(SCREEN_MATERIAL);
    p->wear=1;stopped(SCREEN_MATERIAL);
    sea.shore.generation[16]++;stopped(SCREEN_LIGHT);
    s.epoch++;stopped(SCREEN_ERA);
    s.tick++;stopped(SCREEN_GAP);
    pair.expires=PEAK;
    stopped(SCREEN_EXPIRY);
    pair.expires=(pair.key.birth/HZ+87)*HZ;
    puts("PASS 96 eligible steps, exclusive stop tick and no restart after any early termination");
}
static void visit(int visitor,float energy){
    sea=forkState;
    ScreenWindow window={0};
    ScreenIntake intake={0};
    assert(screen_mask(&pair,&sea,&intake,&window));
    s.tick++;
    LLReedScene scene=scene_at(&sea);
    assert(shore_flow(&scene,s.materials.pieces,1,FLOW_ALL,&pair.key,&batch));
    apply(&scene,&batch);
    Mote *a=s.life+visitor-1;
    a->x=600;a->energy=energy;
    begin_sample();
    senseGrid();contact(a);
    shoreRecord=NULL;
    screen_intake(&intake,&pair,&sea,&recordTick);
    assert(intake.tick==PEAK&&intake.eater==visitor);
    assert(screen_guest(&intake,screen_mover(&pair,history))==(visitor!=2&&energy<122));
    assert(!screen_mask(&pair,&sea,&intake,&window)&&window.reason==SCREEN_EATEN);
    assert(window.masked==1&&window.stop==PEAK+1);
}
static void interruption(void){
    sea=forkState;
    s.tick++;begin_sample();shoreRecord=NULL;
    ScreenIntake intake={0};
    recordTick.effects=1;
    recordTick.effect[0].light=(LLShoreLight){17,pair.key.birth,pair.key.generation};
    screen_intake(&intake,&pair,&sea,&recordTick);
    assert(intake.sweep==PEAK&&!intake.tick);
    s.tick++;begin_sample();
    s.life[2].x=600;s.life[2].energy=40;
    senseGrid();contact(s.life+2);shoreRecord=NULL;
    screen_intake(&intake,&pair,&sea,&recordTick);
    assert(intake.sweep==PEAK&&intake.tick==PEAK+1&&intake.absorbed>0);
    intake=(ScreenIntake){0};
    recordTick.meal[0].light.generation++;
    screen_intake(&intake,&pair,&sea,&recordTick);
    assert(intake.lost==s.tick&&!intake.tick);
    sea=forkState;
    s.tick++;begin_sample();shoreRecord=NULL;
    recordTick.scope.complete=0;
    intake=(ScreenIntake){0};
    screen_intake(&intake,&pair,&sea,&recordTick);
    ScreenWindow window={1};
    assert(intake.lost==PEAK&&!screen_mask(&pair,&sea,&intake,&window));
    assert(window.reason==SCREEN_GAP&&window.stop==PEAK+1);
    puts("PASS own meal, guest, cap, foreign sweep, mismatched generation and post-feed mask stop");
}
static void incoming(void){
    static ScreenSample a,b;
    arrange_rule(LL_RULE_FLOW_CURRENT);
    s.tick=PEAK-1;s.n=0;s.wipe=PEAK+30;
    memset(sea.shore.pair,0,sizeof sea.shore.pair);
    s.rain=.99f;
    single(17,599.95f,600);
    assert(ll_valid(&sea));
    forkState=sea;
    assert(ll_flow_step(&sea,&a.flow,&a.shore));
    screen_check_sample(&sea,&a);
    assert(ll_flow_step(&forkState,&b.flow,&b.shore));
    screen_check_sample(&forkState,&b);
    assert(!memcmp(&sea,&forkState,sizeof sea));
    assert(screen_supply_matches(&sea,&a,&forkState,&b));
    int fresh=0;
    for(int i=0;i<FOOD;i++)if(sea.state.lights[i].birth==PEAK){
        fresh++;
        forkState.shore.generation[i]++;
        assert(!screen_supply_matches(&sea,&a,&forkState,&b));
        forkState.shore.generation[i]--;
    }
    assert(fresh==1);
    // Reconstruct the arrival of a single consumed after drift. Vary
    // just the incoming position while preserving the same final site.
    LLFlowPath *path=a.flow.move;
    assert(path->light.slot==17&&path->x0==599.95f&&path->x1>600);
    sea.state.lights[16].birth=path->light.born=PEAK;
    sea.state.lights[16].type=0;
    a.shore.meals=1;a.shore.meal[0].light=path->light;
    ScreenInput input=screen_input(&sea,&a,16);
    assert(input.type==1&&input.x==599.95f&&input.y==600);
    forkState=sea;b=a;
    b.flow.move[0].x0+=.125f;
    assert(!screen_supply_matches(&sea,&a,&forkState,&b));
    a.flow.count=0;
    assert(screen_input(&sea,&a,16).type==1);
    a.shore.meals=0;
    assert(screen_input(&sea,&a,16).type==2);
    a.shore.effects=1;
    a.shore.effect[0].light=path->light;
    a.shore.effect[0].fromX=600;a.shore.effect[0].fromY=601;
    sea.state.lights[16].type=1;
    input=screen_input(&sea,&a,16);
    assert(input.type==1&&input.x==600&&input.y==601);
    puts("PASS native current records, incoming supply mismatch, immediate meal, pearl and sweep");
}
int main(void){
    provenance();
    duration();
    visit(2,40);visit(3,40);visit(3,122);
    interruption();
    incoming();
    return 0;
}
