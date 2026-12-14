// Compiled with a scratch copy of the LightMeals pilot. Its unmodified
// reference DLL and every fixed-input trial still run on all three seas.
static void note_admission(int actor);
static void note_decision(int actor,float vision,int nearest,int occluded);
static void note_mouth(int actor,float reach);
static void note_single(int actor,int index,float amount);
static void note_pair(int index,int first,int other,float left,float right);
static void note_remains(int actor,int peer,float amount);
static void note_gift(int actor,int peer,float amount);
static void note_drain(int actor,int peer,float removed,float credited);
static void note_tick(void);

#define main replay_pilot
#include "Observed.c"
#undef main

// The sixth stop follows an old light to a replacement founder's first
// contact on its admission tick, before a second meal on the same tick.
typedef struct {
    unsigned seed;
    int actor,tick,ordinal,slot,born;
    unsigned generation;
} Subject;
static const Subject targets[]={
    {71038,32,1002,1,162,872,2},
    {71038,32,1193,1,69,0,1},
    {71038,29,979,1,150,122,1},
    {71038,50,4894,1,295,4014,4},
    {71001,62,6412,2,46,5313,2},
    {71013,59,7864,1,93,6577,5}
};
enum { TARGETS=sizeof targets/sizeof targets[0], MAX_ADMITTED=512 };
static int recorded[TARGETS];
static FILE *ledger,*decisions,*mouths,*nearby,*bites,*tracks,*pushes,*moves,*pins;

typedef struct {
    int entered,era,atMouth;
    float gathered,recycled,stolen;
} Account;
static Account account[MAX_ADMITTED];
static int date,order;

static int followed(int actor){
    for(int k=0;k<TARGETS;k++){
        const Subject *target=targets+k;
        if(world.seed==target->seed&&actor==target->actor&&s.tick<=target->tick)return 1;
    }
    return 0;
}

static void note_admission(int actor){
    const Mote *a=s.life+actor;
    if(a->id==1){
        memset(account,0,sizeof account);
        date=order=0;
    }
    assert(a->id>0&&a->id<MAX_ADMITTED&&!account[a->id].era);
    account[a->id].era=s.epoch;
    account[a->id].entered=s.tick;
}

// One row per native event, in actual order. A pair has two recipients.
// For a transfer, keep the amount removed separate from the credit.
static void payment(const char *kind,int actor,int peer,int index,float removed,float credit,float other){
    assert(!copying&&activeContext==&world&&account[actor].era==s.epoch);
    if(date!=s.tick){
        date=s.tick;
        order=0;
    }
    ++order;
    fprintf(ledger,"%u,%d,%d,%d,%s,%d,%d,%d,%d,%u,%.9g,%.9g,%.9g\n",
        world.seed,s.epoch,s.tick,order,kind,actor,peer,index+1,index<0?0:s.lights[index].birth,
        index<0?0:world.shore.generation[index],removed,credit,other);
}
static void note_pair(int index,int first,int other,float left,float right){
    assert(s.lights[index].type==2&&first!=other);
    account[first].gathered+=left;
    account[other].gathered+=right;
    payment("pair",first,other,index,0,left,right);
}
static void note_remains(int actor,int peer,float amount){
    account[actor].recycled+=amount;
    payment("remains",actor,peer,-1,0,amount,0);
}
static void note_gift(int actor,int peer,float amount){
    payment("gift",actor,peer,-1,amount,0,amount);
}
static void note_drain(int actor,int peer,float removed,float credited){
    account[actor].stolen+=credited;
    payment("drain",actor,peer,-1,removed,credited,0);
}

// Decisions precede movement. Capture the real nearest candidate and
// replacement by remains. No projected composition is sent to the brain.
static void note_decision(int actor,float vision,int nearest,int occluded){
    const Mote *a=s.life+actor;
    if(!followed(a->id))return;
    for(int i=0;i<FOOD;i++){
        const Light *light=s.lights+i;
        if(light->type!=1||d2(a->x,a->y,light->x,light->y)>=sq(vision))continue;
        const LLFoodItem *item=current(i);
        fprintf(decisions,"%u,%d,%d,%d,%u,%u,%u,%u,%d,%d\n",world.seed,s.epoch,s.tick,a->id,
            item->slot,item->born,item->generation,item->tag.profile,i==nearest,occluded);
    }
    if(nearest<0)fprintf(decisions,"%u,%d,%d,%d,0,0,0,0,0,%d\n",world.seed,s.epoch,s.tick,a->id,occluded);
}

// After separation and before this actor's first light. A previous
// mouth may already have eaten one of the candidates from sensing.
static void note_mouth(int actor,float reach){
    const Mote *a=s.life+actor;
    if(!followed(a->id))return;
    assert(account[a->id].atMouth<s.tick);
    account[a->id].atMouth=s.tick;
    int flecks=0,grains=0,localFlecks=0,localGrains=0;
    float range=132+165*a->gene[1];
    for(int i=0;i<FOOD;i++){
        const Light *light=s.lights+i;
        if(light->type!=1)continue;
        float distance2=d2(a->x,a->y,light->x,light->y);
        if(distance2>=sq(range))continue;
        int fleck=current(i)->tag.profile==FLECK;
        if(fleck)localFlecks++;
        else localGrains++;
        if(distance2>=sq(reach))continue;
        if(fleck)flecks++;
        else grains++;
    }
    fprintf(mouths,"%u,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%d,%d,%d,%d\n",
        world.seed,s.epoch,s.tick,a->id,a->x,a->y,a->angle,reach,flecks,grains,localFlecks,localGrains);
}

// The selected item is still present here. Credit just ran, and no other
// contact, removal or sweep can intervene before this snapshot.
static void note_single(int actor,int index,float amount){
    Mote *a=s.life+actor;
    account[a->id].gathered+=amount;
    payment("solo",a->id,0,index,0,amount,0);
    for(int k=0;k<TARGETS;k++){
        const Subject *target=targets+k;
        if(world.seed!=target->seed||s.tick!=target->tick||meals+1!=target->ordinal)continue;
        const LLFoodItem *item=current(index);
        assert(a->id==target->actor&&target->slot==index+1&&target->born==(int)item->born);
        assert(target->generation==item->generation&&!recorded[k]);
        recorded[k]++;
        assert(account[a->id].atMouth==s.tick);
        assert(frame.mouths>0);
        const LLShoreMouth *mouth=frame.mouth+frame.mouths-1;
        assert(mouth->id==a->id&&a->x==mouth->x&&a->y==mouth->y&&mouth->radius==rBody(a)+7);
        const TideBody *body=tide_body(a);
        fprintf(bites,"%d,%u,%d,%d,%d,%d,%d,%d,%d,%d,%u,%u,%u,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
            k,world.seed,s.epoch,s.tick,meals+1,order,a->id,a->birth,account[a->id].entered,a->parent,
            item->slot,item->born,item->generation,a->x,a->y,a->angle,mouth->radius,132+165*a->gene[1],
            a->energy,body->gathered,body->recycled,body->stolen);
        for(int i=0;i<FOOD;i++){
            const Light *light=s.lights+i;
            if(light->type!=1)continue;
            const LLFoodItem *other=current(i);
            const float distance2=d2(a->x,a->y,light->x,light->y);
            fprintf(nearby,"%d,%u,%u,%u,%u,%u,%u,%.9g,%.9g,%.9g,%d\n",k,other->tag.era,
                other->slot,other->born,other->generation,other->tag.source,other->tag.profile,
                light->x,light->y,distance2,distance2<sq(mouth->radius));
        }
    }
}

static void pin(int k){
    LLShoreHashes h;
    unsigned growth;
    assert(ll_valid(&world)&&ll_shore_hashes(&world,&h)&&ll_blueprint_hash(&world,&growth));
    fprintf(pins,"%d,%u,%u,%d,%d,%u,%u,%u,%u,%u,%u,%u,%u\n",
        k,world.seed,ll_rules(&world),s.epoch,s.tick,ll_hash(&world),ll_tide_hash(&world),
        ll_social_hash(&world),h.rules,h.body,h.lights,growth,s.rng);
}

static void note_push(int k,const LLShoreEffect *effect){
    int matched=0;
    for(int n=0;n<frame.hauls;n++){
        const LLShoreHaul *haul=frame.haul+n;
        if(haul->reed.slot!=effect->reed.slot)continue;
        assert(haul->holder==effect->holder&&haul->release==LL_SHORE_HELD&&haul->pair==effect->pair);
        assert(haul->reed.born==effect->reed.born&&haul->revision==effect->revision);
        float dx=haul->half*cs(haul->after.angle);
        float dy=haul->half*sn(haul->after.angle);
        fprintf(pushes,"%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,"
            "%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
            k,s.epoch,s.tick,effect->holder,effect->pair,effect->reed.slot,effect->reed.born,effect->revision,
            effect->fromX,effect->fromY,effect->toX,effect->toY,effect->fraction,effect->contactX,effect->contactY,
            haul->before.x,haul->before.y,haul->before.angle,haul->after.x,haul->after.y,haul->after.angle,haul->half,haul->width,
            haul->after.x-dx,haul->after.y-dy,haul->after.x+dx,haul->after.y+dy);
        matched++;
    }
    assert(matched==1);
}

// Called after the pilot has checked the complete world and applied the
// winning sweeps to its ledger. A contact uses its pre-removal light XY.
static void note_tick(void){
    // Used by the separate reader to rebuild all nearby light positions
    // at each bite. End-of-life positions can leak a later push.
    for(int j=0;j<frame.effects;j++){
        const LLShoreEffect *e=frame.effect+j;
        fprintf(moves,"%u,%d,%d,%d,%u,%.9g,%.9g,%.9g,%.9g\n",world.seed,s.tick,
            e->light.slot,e->light.born,e->light.generation,e->fromX,e->fromY,e->toX,e->toY);
    }
    for(int i=0;i<s.n;i++){
        const Mote *a=s.life+i;
        const TideBody *body=world.tide.bodies+i;
        const Account *t=account+a->id;
        assert(t->era==s.epoch&&t->gathered==body->gathered&&t->recycled==body->recycled&&t->stolen==body->stolen);
    }
    for(int k=0;k<TARGETS;k++){
        const Subject *target=targets+k;
        if(world.seed!=target->seed||s.tick<target->born||s.tick>target->tick)continue;
        int index=target->slot-1;
        const Light *light=s.lights+index;
        assert(light->birth==target->born&&world.shore.generation[index]==target->generation);
        assert(light->type==(s.tick==target->tick?0:1));
        if(s.tick==target->tick){
            assert(recorded[k]==1&&target->ordinal<=frame.meals);
            const LLShoreMeal *meal=frame.meal+target->ordinal-1;
            assert(meal->eater==target->actor&&meal->light.slot==target->slot);
            assert(meal->light.born==target->born&&meal->light.generation==target->generation);
            assert(meal->x==light->x&&meal->y==light->y);
        }
        for(int j=0;j<frame.effects;j++)if(frame.effect[j].light.slot==target->slot)note_push(k,frame.effect+j);
        if(s.tick==target->born||s.tick==target->tick-1||s.tick==target->tick)pin(k);
        Mote *eater=NULL;
        for(int i=0;i<s.n;i++)if(s.life[i].id==target->actor)eater=s.life+i;
        fprintf(tracks,"%d,%d,%.9g,%.9g,%d,%.9g,%.9g,%.9g,%.9g\n",
            k,s.tick,light->x,light->y,eater!=NULL,eater?eater->x:0,eater?eater->y:0,
            eater?eater->angle:0,eater?rBody(eater):0);
    }
}

int main(void){
    ledger=table("Ledger.csv","seed,era,tick,order,kind,actor,peer,slot,born,generation,removed,credit,other");
    decisions=table("Decisions.csv","seed,era,tick,actor,slot,born,generation,profile,nearest,occluded");
    mouths=table("Mouths.csv","seed,era,tick,actor,x,y,angle,reach,flecks,grains,localFlecks,localGrains");
    bites=table("Bites.csv","index,seed,era,tick,ordinal,order,actor,birth,entered,parent,slot,born,generation,"
        "x,y,angle,reach,vision,after,gathered,recycled,stolen");
    nearby=table("Nearby.csv","index,created,slot,born,generation,source,profile,x,y,distance2,within");
    tracks=table("Tracks.csv","index,tick,x,y,present,actorX,actorY,angle,radius");
    moves=table("Moves.csv","seed,tick,slot,born,generation,fromX,fromY,toX,toY");
    pushes=table("Pushes.csv","index,era,tick,holder,pair,reed,reedBorn,revision,fromX,fromY,toX,toY,fraction,contactX,contactY,"
        "beforeX,beforeY,beforeAngle,afterX,afterY,afterAngle,half,width,ax,ay,bx,by");
    pins=table("Pins.csv","index,seed,rules,era,tick,world,tide,social,ruleHash,body,lights,growth,rng");
    assert(!replay_pilot());
    for(int k=0;k<TARGETS;k++)assert(recorded[k]==1);
    finish(ledger);
    finish(decisions);
    finish(mouths);
    finish(bites);
    finish(nearby);
    finish(tracks);
    finish(pushes);
    finish(moves);
    finish(pins);
    puts("PASS six dated contacts including a replacement founder, native accounts agree every tick");
    return 0;
}
