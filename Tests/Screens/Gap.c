// Constructed comparison. Fixed mouths at the endpoint, prescribed inputs
// and frozen material over six seconds. This is not a wild trajectory.
#include "Reference.h"
#include "Opening.h"

enum { TARGET=17, GAP_START=PEAK-49, WINDOW=96, MASK_EPISODE=-1 };
static const float gate=679.5f;
static LLContext initial,heldBack,checkpoint,control;
static LLShoreTick seen;
typedef struct {
    int first,pass,passed,distinct,contacts,peak;
    float finalX;
} Passage;

static void mouths(int count){
    s.n=count;
    memset(sea.shore.pair+count,0,MAX-count);
    for(int i=0;i<count;i++){
        Mote *a=s.life+i;
        a->birth=s.tick-60*HZ;a->ageLimit=180*HZ;a->breed=PEAK+500;
        a->gene[2]=.4f;a->x=i==0?200:i==1?655:701;a->y=600;
        a->energy=i==1?121.75f:45;
        assert(a->id==i+1&&rBody(a)+7==18);
    }
}
static void prepare(int close,int count){
    arrange();
    s.tick=GAP_START-4;
    mouths(3);
    // At 45 degrees the first tip ends at y=595.14. The other starts
    // at y=605. Both have radius 4. A point at y=600 can pass between.
    LLFrond *p=reed(675-20*cosf(PI*.25f),581,PI*.25f);
    reed(675,625,PI*.5f);
    if(close){
        // Prescribe the two poses. Use native release to register the
        // placement. The mover is away from the later feeding positions.
        mat_grab(s.life,1,0);
        s.tick=GAP_START-1;p->x=675;p->angle=PI*.5f;
        mat_release(s.life,p);
        assert(p->revision==1&&p->maker==1&&p->placed==GAP_START-1);
    }
    s.tick=GAP_START;
    for(int i=0;i<count;i++)single(TARGET+i,669.5f-2*i,600);
    for(int i=0;i<HAB_COUNT;i++)s.fertility[i]=1;
    assert(ll_valid(&sea));
    initial=sea;
}
static int stock_count(int type){
    int n=0;
    for(int i=0;i<FOOD;i++)n+=s.lights[i].type==type;
    return n;
}

static Passage passage(int mode,int maskTick,int count,int resume){
    sea=resume?checkpoint:initial;
    activeContext=&sea;
    const LLFrond *p=s.materials.pieces;
    LLFlowMask omit={TARGET,GAP_START,1,1,p->born,p->revision,p->grabTick};
    Passage result={0};
    ScreenOpening opening={0};
    int touched[3]={0};
    for(int t=s.tick-GAP_START+1;t<=WINDOW;t++){
        s.tick++;
        // Identical input schedule. The extra lights are far from the gate.
        if(t==12)spawnLight(2,1200,600);
        if(t==24)spawnLight(1,1500,600);
        LLReedScene scene=scene_at(&sea);
        const LLFlowMask *mask=maskTick==MASK_EPISODE||maskTick==t?&omit:NULL;
        unsigned rng=s.rng;
        assert(shore_flow(&scene,p,2,mode,mask,&batch));
        if(mode==FLOW_ALL&&!resume)reference(&scene,mask,&batch);
        int waiting=0;
        for(int i=0;i<batch.stats.count;i++){
            const LLFlowMove *m=batch.move+i;
            if(m->light==TARGET)screen_opening(&opening,p,2,1,m->x0,m->y0,m->x1,m->y1);
            if(!m->piece)continue;
            int at=m->light-TARGET;
            assert(at>=0&&at<count&&m->piece==1&&m->kind==FLOW_PLACED);
            assert(m->contenders==1&&!m->limit&&(!mask||at!=0));
            assert(m->birth==GAP_START&&m->generation==1&&m->expires>GAP_START+WINDOW);
            if(!at&&!result.first)result.first=t;
            if(!touched[at]){touched[at]=1;result.distinct++;}
            result.contacts++;waiting++;
        }
        if(waiting>result.peak)result.peak=waiting;
        apply(&scene,&batch);
        assert(s.rng==rng&&stock_count(1)==count+(t>=24)&&stock_count(2)==(t>=12));
        assert(!memcmp(s.fertility,initial.state.fertility,sizeof s.fertility));
        assert(!memcmp(&s.materials,&initial.state.materials,sizeof s.materials));
        Light *l=s.lights+TARGET-1;
        if(!result.pass&&l->x>=gate)result.pass=t;
        for(int j=0;j<count;j++){
            assert(l[j].type==1&&l[j].birth==GAP_START&&l[j].y==600);
            assert(sea.shore.generation[TARGET-1+j]==1);
        }
        if(t==32&&mode==FLOW_ALL&&!maskTick&&result.first)checkpoint=sea;
    }
    result.finalX=s.lights[TARGET-1].x;
    if(!p->revision){
        assert(opening.neighbour==2&&opening.width>1.85&&opening.width<1.86);
        assert(opening.clearance>.85&&opening.clearance<.86);
    }else assert(!opening.tick);
    for(int i=0;i<count;i++)result.passed+=s.lights[TARGET-1+i].x>=gate;
    assert(ll_valid(&sea));
    return result;
}

// The upstream visitor has 0.25 energy of room. Count actual absorption
// separately from consumption, including lights left for nobody.
typedef struct { float up,down; } Allocation;
static Allocation feed(const char *arm,int count,int upstream,int downstream){
    float expected[HAB_COUNT],old[HAB_COUNT];
    memcpy(old,s.fertility,sizeof old);
    int eater[3]={0},reachable=0;
    float raw[3]={0};
    for(int i=0;i<s.n;i++){
        Mote *visitor=s.life+i;
        for(int j=count-1;j>=0;j--){
            Light *l=s.lights+TARGET-1+j;
            if(d2(l->x,l->y,visitor->x,visitor->y)>=sq(rBody(visitor)+7))continue;
            assert(!eater[j]&&i!=0);
            eater[j]=visitor->id;reachable++;
            habitat_used(l->x,l->y,1);
            raw[i]+=tide_nutrition(visitor,l,10);
        }
    }
    memcpy(expected,s.fertility,sizeof expected);
    memcpy(s.fertility,old,sizeof old);
    seen=(LLShoreTick){0};shoreRecord=&seen;
    senseGrid();
    for(int i=0;i<s.n;i++)contact(s.life+i);
    materials_end();
    shoreRecord=NULL;
    assert(seen.mouths==3&&seen.meals==reachable&&!seen.effects&&stock_count(2)==1);
    assert(stock_count(1)==1+count-reachable&&ll_valid(&sea));
    assert(!memcmp(expected,s.fertility,sizeof expected));
    float absorbed[3]={0};
    int unique=0,empty=0;
    for(int i=0;i<seen.meals;i++){
        const LLShoreMeal *meal=seen.meal+i;
        int j=meal->light.slot-TARGET;
        assert(j>=0&&j<count&&meal->light.born==GAP_START&&meal->light.generation==1);
        assert(meal->eater==eater[j]&&meal->eater!=s.materials.pieces[0].maker);
        assert(!(unique&(1<<j)));unique|=1<<j;
        absorbed[meal->eater-1]+=meal->absorbed;empty+=meal->absorbed==0;
    }
    assert(s.life[1].meals==upstream&&s.life[2].meals==downstream);
    assert(absorbed[1]==mn(.25f,raw[1])&&absorbed[2]==raw[2]);
    assert(empty==(upstream?upstream-1:0));
    for(int i=0;i<s.n;i++)assert(sea.tide.bodies[i].gathered==absorbed[i]);
    printf("  %s meals up/down %d/%d, absorbed %.4f/%.4f, zero-value %d, remaining %d\n",
           arm,upstream,downstream,absorbed[1],absorbed[2],empty,count-reachable);
    return (Allocation){absorbed[1],absorbed[2]};
}
static void compare(int count){
    prepare(0,count);
    Passage open=passage(FLOW_ALL,0,count,0);
    assert(!open.contacts&&open.passed==count);
    prepare(1,count);
    Passage still=passage(FLOW_STILL,0,count,0);
    assert(!still.pass&&still.finalX==669.5f&&!still.contacts);
    Passage current=passage(FLOW_CURRENT,0,count,0);
    control=sea;
    Passage natural=passage(FLOW_UNWORKED,0,count,0);
    assert(!memcmp(&sea,&control,sizeof sea)&&!memcmp(&current,&natural,sizeof current));
    assert(!memcmp(&open,&current,sizeof open));
    Passage closed=passage(FLOW_ALL,0,count,0);
    heldBack=sea;
    assert(!closed.passed&&closed.first>0&&closed.peak==count&&closed.distinct==count);
    assert(fabs(closed.finalX-671)<.001);
    passage(FLOW_ALL,0,count,1);
    assert(!memcmp(&sea,&heldBack,sizeof sea));
    Passage once=passage(FLOW_ALL,closed.first,count,0);
    assert(!once.pass&&once.first==closed.first+1&&once.contacts==closed.contacts-1);
    Passage masked=passage(FLOW_ALL,MASK_EPISODE,count,0);
    assert(masked.pass==current.pass&&masked.finalX==current.finalX&&masked.passed==1);
    assert(masked.distinct==count-1&&masked.peak==count-1);
    // Undo only the target's XY and require equal bytes, including all
    // other slots, placement, links, supply, RNG, mouths and energy.
    s.lights[TARGET-1].x=closed.finalX;
    assert(!memcmp(&sea,&heldBack,sizeof sea));
    s.lights[TARGET-1].x=masked.finalX;
    if(count==1)assert(!memcmp(&sea,&control,sizeof sea));
    printf("PASS %d incoming, first obstruction +%d, masked pass +%d, x %.4f vs %.4f at +96, "
           "%d contacts, %d distinct, peak %d, masked peak %d\n",
           count,closed.first,masked.pass,closed.finalX,masked.finalX,
           closed.contacts,closed.distinct,closed.peak,masked.peak);
    // The masked leader reaches the downstream mouth. Its two followers
    // remain held. With current alone they pass but fall short of feeding.
    Allocation pair=feed("pair off",count,count-1,1);
    sea=control;
    Allocation freeStep=feed("current",count,0,1);
    control=sea;
    sea=heldBack;
    Allocation all=feed("all",count,count,0);
    assert(all.up==.25f&&freeStep.down>all.up&&pair.down==freeStep.down);
    assert(pair.up==(count==1?0:all.up));
    assert(memcmp(s.fertility,control.state.fertility,sizeof s.fertility));
    printf("PASS first contact off still retained, total change vs current %.4f, vs pair off %.4f\n",
           all.up-freeStep.down,all.up-pair.up-pair.down);
}

// Exercise the existing grid, feeding and haul functions directly. Both
// lights drift left. One enters the mouth, the other is pushed into reach
// only after feeding. A held shaft must never also act as a screen.
static void ordered(int observe){
    LLReedScene scene=scene_at(&sea);
    assert(shore_flow(&scene,s.materials.pieces,1,FLOW_ALL,NULL,&batch));
    assert(batch.stats.count==2&&!batch.stats.reeds&&!batch.stats.contacts);
    apply(&scene,&batch);
    assert(s.lights[0].x==225.0625f&&s.lights[1].x==223.9375f);
    seen=(LLShoreTick){0};shoreRecord=observe?&seen:NULL;
    senseGrid();contact(s.life);
    assert(s.lights[0].type==1&&!s.lights[1].type&&s.life[0].meals==1);
    materials_end();
    shoreRecord=NULL;
    assert(s.lights[0].type==1&&s.lights[0].x<224&&s.life[0].meals==1);
    assert(ll_valid(&sea)&&fabs(s.lights[0].x-225.25)<=2.+3./16);
    if(!observe)return;
    assert(seen.meals==1&&seen.hauls==1&&seen.effects==1);
    const LLShoreEffect *e=seen.effect;
    assert(seen.meal[0].light.slot==2&&seen.meal[0].x==batch.move[1].x1);
    assert(e->light.slot==1&&e->light.born==PEAK&&e->light.generation==1);
    assert(e->fromX==batch.move[0].x1&&e->toX==s.lights[0].x);
}
static void sequence(void){
    arrange();mouths(1);ramp(0,-10,-12);
    Mote *a=s.life;
    a->x=206;a->angle=0;a->power=.9f;a->reach=.5f;a->grip=.8f;
    LLFrond *p=reed(250,600,0);
    s.tick--;mat_grab(a,1,-20);s.tick++;
    p->slipX=-2;
    single(1,225.25f,600);single(2,224.125f,600);
    initial=sea;
    ordered(1);control=sea;
    sea=initial;ordered(0);
    assert(!memcmp(&sea,&control,sizeof sea));
    s.tick++;
    LLReedScene scene=scene_at(&sea);
    assert(shore_flow(&scene,p,1,FLOW_ALL,NULL,&batch)&&batch.stats.count==1);
    apply(&scene,&batch);
    senseGrid();contact(a);materials_end();
    assert(a->meals==2&&!stock_count(1)&&ll_valid(&sea));
    puts("PASS drift, grid, native meal, held sweep and next feed, identical unobserved copy");
}
static void trapped_expiry(void){
    prepare(1,1);
    s.tick=PEAK-1;
    Light *l=s.lights+TARGET-1;
    l->x=671.125f;l->birth=PEAK-87*HZ+1;
    LLReedScene scene=scene_at(&sea);
    assert(shore_flow(&scene,s.materials.pieces,2,FLOW_ALL,NULL,&batch));
    assert(batch.stats.stalled==1&&batch.move[0].expires==PEAK);
    apply(&scene,&batch);
    assert(ll_shore_step(&sea,&seen)&&seen.scope.complete);
    assert(s.tick==PEAK&&!l->type&&!seen.meals&&ll_valid(&sea));
    puts("PASS expiry while held back, no meal or replacement credit");
}
int main(void){
    compare(1);
    compare(3);
    sequence();
    trapped_expiry();
    return 0;
}
