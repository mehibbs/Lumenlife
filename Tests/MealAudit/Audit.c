// Observe the existing interpreter. The separate reference module runs
// ll_history_step without these probes. Neither includes a food helper.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef NDEBUG
#error The audit requires assertions
#endif
static void audit_attempt(int type);
static void audit_supply(void);
static void audit_cost(int actor,float cost);
static void audit_start(int offset);
static void audit_exchange(int actor,int other,float quantity,int gift);
static void audit_mouth(int actor,int cell);
static void audit_light(int index,int actor,int partnerSlot);
static void audit_finish(void);
#include <LumenCore.c>

__declspec(dllimport) int reference_open(void *,unsigned,unsigned,LLHistory *);
__declspec(dllimport) void reference_step(void *,LLHistory *);

enum { LAST_TICK=9600, PEOPLE=256, GIFT_CREDIT=5 };
static LLContext observed,reference;
static LLHistory history;
static LLShoreTick shore;
static LLShoreMeal expectedMeals[FOOD];
static FILE *arrivals,*pushes,*receipts,*people,*stops,*pools;
static unsigned seed;

typedef struct {
    int type,era,born,expires;
    unsigned generation;
    float x,y;
} Item;
typedef struct { int admitted,death,epoch,parent,birth; } Life;
static Item pool[FOOD];
static Life family[PEOPLE+1];
static int attempts[3],accepted[3],serial,deaths;
static double totalMotion,totalSignal;
static float movement[MAX],signalCost[MAX],energy[MAX],reward[MAX];
static int order,ordinal,contactStart,visits,firstBeat;

static FILE *table(const char *name,const char *head){
    FILE *file=NULL;
    assert(!fopen_s(&file,name,"wb")&&file);
    assert(fprintf(file,"%s\n",head)>0);
    return file;
}

static void audit_attempt(int type){
    assert(type==1||type==2);
    attempts[type]++;
}

// Scan after allocations and expiry, before anyone can move or eat. Even
// a light consumed on its creation tick has a complete origin this way.
static void audit_supply(void){
    for(int i=0;i<FOOD;i++){
        Item *old=pool+i;
        const Light *p=s.lights+i;
        unsigned generation=observed.shore.generation[i];
        if(generation!=old->generation){
            assert(!old->type&&generation==old->generation+1&&p->type&&p->birth==s.tick);
            int expires=16*(s.tick/16+(p->type==1?87:113));
            *old=(Item){p->type,s.epoch,p->birth,expires,generation,p->x,p->y};
            accepted[p->type]++;
            fprintf(arrivals,"%u,%d,%d,%d,%d,%u,%d,%.9g,%.9g\n",seed,s.epoch,s.tick,
                p->type,i+1,generation,expires,p->x,p->y);
        }
        if(old->type&&old->expires==s.tick)old->type=0;
        assert(old->type==p->type&&old->born==p->birth&&old->x==p->x&&old->y==p->y);
    }
    // All attempts succeed in the three frozen histories.
    assert(accepted[1]==attempts[1]&&accepted[2]==attempts[2]);
    for(int i=0;i<s.n;i++)energy[i]=s.life[i].energy;
}

static void audit_cost(int actor,float cost){
    movement[actor]=cost;
    signalCost[actor]=(.18f/16)*sq(s.life[actor].calls[3]);
    totalMotion+=cost;
    totalSignal+=signalCost[actor];
    energy[actor]-=signalCost[actor];
    assert(energy[actor]==s.life[actor].energy);
    energy[actor]-=cost;
}

// Predict the contact sequence from all available items, independent of
// native lightHead/lightNext. A smaller cell wins, then a higher slot.
static int queue[FOOD],queued,consumed;
static int atMouth,nearby,reachable,beforeNearby,beforeReachable;
static float mouthX,mouthY,mouthRadius,vision;
static int cell_of(float x,float y){
    return (int)(x/120.f)+15*(int)(y/120.f);
}
static int rank_of(int i){
    return FOOD*cell_of(pool[i].x,pool[i].y)-i;
}
static int within(const Mote *a,const Item *p,float radius){
    float dx=a->x-p->x,dy=a->y-p->y;
    return dx*dx+dy*dy<radius*radius;
}
static int has_partner(int actor,const Item *p){
    for(int i=0;i<s.n;i++)if(i!=actor&&energy[i]>0&&within(s.life+i,p,24+rBody(s.life+i)))return 1;
    return 0;
}

static void audit_start(int offset){
    contactStart=offset;
    visits=queued=consumed=ordinal=order=0;
    firstBeat=observed.tide.head;
    for(int i=0;i<s.n;i++){
        assert(energy[i]==s.life[i].energy);
        reward[i]=s.life[i].reward;
    }
}

static int next_actor(void){
    while(visits<s.n){
        int actor=(contactStart+visits++)%s.n;
        if(energy[actor]>0)return actor;
    }
    return -1;
}

static void audit_mouth(int actor,int cell){
    assert(consumed==queued&&actor==next_actor());
    const Mote *a=s.life+actor;
    atMouth=actor;
    mouthX=a->x;
    mouthY=a->y;
    mouthRadius=rBody(s.life+actor)+7;
    vision=132+165*a->gene[1];
    consumed=queued=nearby=reachable=0;
    for(int i=0;i<FOOD;i++){
        const Item *p=pool+i;
        if(!p->type)continue;
        if(p->type==1){
            nearby+=within(a,p,vision);
            if(!within(a,p,mouthRadius))continue;
            reachable++;
        }else if(!within(a,p,rBody(s.life+actor)+21)||!has_partner(actor,p))continue;
        int z=cell_of(p->x,p->y);
        assert(abs(z%15-cell%15)<=1&&abs(z/15-cell/15)<=1);
        int j=queued++;
        while(j&&rank_of(i)<rank_of(queue[j-1])){
            queue[j]=queue[j-1];
            --j;
        }
        queue[j]=i;
    }
}

// Verify one bilinear habitat debit at the feeding site. Only four cells
// may change. The last cell can be exhausted before the nominal charge.
static float chargedGrid[HAB_COUNT],debit;
static int lightIndex,primary,partnerIndex,credits;
static void audit_light(int index,int actor,int partnerSlot){
    assert(actor==atMouth&&consumed<queued&&queue[consumed++]==index&&!credits);
    Item *p=pool+index;
    assert(p->type==(partnerSlot<0?1:2)&&p->expires>s.tick);
    if(partnerSlot>=0){
        assert(partnerSlot!=actor&&energy[partnerSlot]>0);
        assert(within(s.life+partnerSlot,p,24+rBody(s.life+partnerSlot)));
    }
    lightIndex=index;
    primary=actor;
    partnerIndex=partnerSlot;
    credits=p->type;
    // Recount directly from the current native pool after any earlier
    // bites by this same actor. The entry snapshot remains unchanged.
    if(p->type==1){
        beforeNearby=beforeReachable=0;
        for(int i=0;i<FOOD;i++)if(s.lights[i].type==1){
            float distance=d2(mouthX,mouthY,s.lights[i].x,s.lights[i].y);
            beforeNearby+=distance<sq(vision);
            beforeReachable+=distance<sq(mouthRadius);
        }
        assert(beforeReachable>0&&beforeReachable<=reachable);
    }
    memcpy(chargedGrid,s.fertility,sizeof chargedGrid);
    float u=limit(p->x*(12.f/1800.f)-.5f,0,11);
    float v=limit(p->y*(8.f/1170.f)-.5f,0,7);
    int x=(int)mn(10,u),y=(int)mn(6,v);
    u-=x;
    v-=y;
    debit=0;
    for(int j=0;j<4;j++){
        int k=x+12*y+(j&1)+12*(j>>1);
        float fraction=(j&1?u:1-u)*(j&2?v:1-v);
        float cost=fraction*(p->type==1?.12f:.28f);
        chargedGrid[k]=mx(0,chargedGrid[k]-cost);
        debit+=s.fertility[k]-chargedGrid[k];
    }
}

static void beat(int kind,int id,int peer,float value){
    const LLBeat *b=&observed.tide.beats[firstBeat];
    assert(firstBeat!=observed.tide.head&&b->tick==s.tick&&b->a==id&&b->b==peer&&b->value==value);
    assert(b->kind==kind||(kind==LL_TAKE&&b->kind==LL_PURSUIT));
    firstBeat=(firstBeat+1)%LL_BEATS;
}

// A transfer records its raw debit separately. Gifts bypass gain. Drains
// pass a converted amount to gain and can still be limited by the cap.
static float raw;
static int drained;
static int pendingBeat;
static LLBeat expected;
static void check_beat(void){
    if(pendingBeat)beat(expected.kind,expected.a,expected.b,expected.value);
    pendingBeat=0;
}
static void expect_beat(int kind,int actor,int peer,float value){
    assert(!pendingBeat);
    expected=(LLBeat){s.tick,kind,actor,peer,0,0,value};
    pendingBeat=1;
}
static void receipt(int actor,int peer,int kind,int slotNumber,float before,float gross,float base,
                    float offer,float absorbed,float outgoing,float charge){
    const Mote *a=s.life+actor;
    const float *genes=observed.tide.bodies[actor].genes;
    fprintf(receipts,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%u,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,"
        "%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%d,%d,%d\n",
        seed,s.tick,++order,s.epoch,kind,a->id,peer,slotNumber,slotNumber?pool[slotNumber-1].born:0,
        slotNumber?pool[slotNumber-1].generation:0,kind==1?ordinal:0,before,gross,base,offer,absorbed,
        outgoing,charge,genes[TIDE_FANG],genes[TIDE_ROT],movement[actor],signalCost[actor],
        kind==1?mouthX:0,kind==1?mouthY:0,kind==1?mouthRadius:0,kind==1?vision:0,
        kind==1?nearby:0,kind==1?reachable:0,kind==1?beforeNearby:0,kind==1?beforeReachable:0);
}
static void audit_exchange(int actor,int other,float quantity,int gift){
    check_beat();
    int payer=gift?actor:other;
    assert(!raw&&quantity>0&&quantity<=energy[payer]);
    energy[payer]-=quantity;
    reward[payer]-=quantity;
    if(gift){
        receipt(other,s.life[actor].id,GIFT_CREDIT,0,energy[other],0,0,quantity,quantity,quantity,0);
        energy[other]+=quantity;
        reward[other]+=quantity;
        expect_beat(LL_GIVE,s.life[actor].id,s.life[other].id,quantity);
    }else{
        raw=quantity;
        drained=s.life[other].id;
    }
}

static float gain(Mote *a,float amount,int kind,int partnerId){
    check_beat();
    int actor=slot(a);
    float before=energy[actor],gross=0,base=0,charge=0;
    int number=0;
    TideBody *body=tide_body(a);
    float fang=body->genes[TIDE_FANG],rot=body->genes[TIDE_ROT];
    assert(before==a->energy&&reward[actor]==a->reward);
    if(kind==LL6_SOLO||kind==LL6_PAIR){
        Item *p=pool+lightIndex;
        assert(p->type==kind&&credits>0&&!memcmp(chargedGrid,s.fertility,sizeof chargedGrid));
        assert(actor==(credits==kind?primary:partnerIndex));
        int peer=credits==kind?partnerIndex:primary;
        assert(partnerId==(peer<0?0:s.life[peer].id));
        float height=elevation(p->x,p->y)-coast();
        gross=kind==LL6_PAIR?13:height>0?(frontier()?15:13):10;
        float factor=height>32?.94f:height>8?1.09f:height>=-24?1.16f:1+.24f*night;
        base=gross*factor;
        assert(amount==base*(1.21f-.31f*fang-.083f*rot));
        if(credits==kind)charge=debit;
        number=lightIndex+1;
        if(kind==LL6_SOLO)ordinal++;
    }else if(kind==LL6_DRAIN){
        assert(raw>0&&partnerId==drained&&amount==raw*(.50f+.47f*fang));
    }else{
        assert(kind==LL6_REMAINS);
        int i=0;
        while(i<observed.tide.falls&&observed.tide.fall[i].body.id!=partnerId)i++;
        assert(i<observed.tide.falls);
        gross=observed.tide.fall[i].mass;
        assert(amount==gross*(.22f+.73f*rot));
    }
    float *counter=kind==LL6_DRAIN?&body->stolen:kind==LL6_REMAINS?&body->recycled:&body->gathered;
    float previous=*counter,show=a->show;
    int demo=a->demo;
    float credit=mx(0,mn(122-before,amount));
    float value=recorded_gain(a,amount,kind,partnerId);
    assert(value==credit&&*counter==previous+credit);
    if(credit>0){
        energy[actor]=mn(122,before+credit);
        reward[actor]+=credit;
        assert(a->demo==s.tick+32&&a->show==credit&&!memcmp(a->motor,a->shown,sizeof a->shown));
    }else assert(a->demo==demo&&a->show==show);
    assert(a->energy==energy[actor]&&a->reward==reward[actor]);
    receipt(actor,partnerId,kind,number,before,gross,base,amount,value,raw,charge);
    if(kind==LL6_DRAIN){
        expect_beat(LL_TAKE,a->id,partnerId,value);
        raw=0;
    }else if(kind==LL6_REMAINS){
        if(value>0)expect_beat(LL_SCAVENGE,a->id,partnerId,value);
    }else{
        if(kind==LL6_SOLO){
            expect_beat(LL_FEED,a->id,0,value);
            const Item *item=pool+lightIndex;
            expectedMeals[ordinal-1]=(LLShoreMeal){{number,item->born,item->generation},a->id,item->x,item->y,value};
        }
        if(kind==LL6_PAIR&&credits==2)expected=(LLBeat){s.tick,LL_SHARE,a->id,partnerId,0,0,value};
        if(kind==LL6_PAIR&&credits==1)pendingBeat=1;
        if(!--credits)pool[lightIndex].type=0;
    }
    return value;
}

static void audit_finish(void){
    check_beat();
    assert(!raw&&!credits&&firstBeat==observed.tide.head&&consumed==queued&&next_actor()<0);
    assert(ordinal==shore.meals&&!memcmp(shore.meal,expectedMeals,ordinal*sizeof(LLShoreMeal)));
    for(int i=0;i<s.n;i++)assert(energy[i]==s.life[i].energy&&reward[i]==s.life[i].reward);
}

static void complete_pool(void){
    int lastSlot=0;
    for(int i=0;i<shore.effects;i++){
        const LLShoreEffect *move=shore.effect+i;
        int number=move->light.slot;
        assert(number>lastSlot&&number<=FOOD);
        lastSlot=number;
        Item *p=pool+number-1;
        assert(p->type==1&&p->born==move->light.born&&p->generation==move->light.generation);
        assert(p->x==move->fromX&&p->y==move->fromY&&move->pair==1);
        int matches=0;
        for(int j=0;j<shore.hauls;j++){
            const LLShoreHaul *haul=shore.haul+j;
            if(haul->reed.slot!=move->reed.slot)continue;
            assert(haul->reed.born==move->reed.born&&haul->holder==move->holder&&
                haul->revision==move->revision&&haul->release==LL_SHORE_HELD);
            matches++;
        }
        assert(matches==1);
        fprintf(pushes,"%u,%d,%d,%d,%u,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g\n",
            seed,s.tick,number,p->born,p->generation,move->holder,move->reed.slot,move->reed.born,
            move->revision,move->contenders,p->x,p->y,move->toX,move->toY);
        p->x=move->toX;
        p->y=move->toY;
    }
    for(int i=0;i<FOOD;i++){
        const Light *p=s.lights+i;
        const Item *entry=pool+i;
        assert(p->type==entry->type&&entry->generation==observed.shore.generation[i]);
        assert(p->birth==entry->born&&p->x==entry->x&&p->y==entry->y);
    }
}

static void census(void){
    if(serial==s.serial&&deaths==s.deaths)return;
    int living[PEOPLE+1]={0};
    assert(s.serial<=PEOPLE);
    for(int i=0;i<s.n;i++){
        const Mote *a=s.life+i;
        assert(a->id>0&&a->id<=s.serial&&!living[a->id]);
        living[a->id]=1;
        Life *entry=family+a->id;
        if(a->id>serial)*entry=(Life){s.tick,0,s.epoch,a->parent,a->birth};
        assert(!entry->death&&entry->epoch==s.epoch&&entry->parent==a->parent&&entry->birth==a->birth);
    }
    for(int id=1;id<=serial;id++)if(!living[id]&&!family[id].death){
        family[id].death=s.tick;
        ++deaths;
    }
    for(int id=serial+1;id<=s.serial;id++)assert(living[id]);
    assert(deaths==s.deaths);
    serial=s.serial;
}

static unsigned checksum(const void *data,size_t size){
    const unsigned char *p=data;
    unsigned result=2166136261u;
    for(size_t i=0;i<size;i++)result=(result^p[i])*16777619u;
    return result;
}

static int checkpoint(void){
    if(!s.tick||s.tick==1920||s.tick==LAST_TICK)return 1;
    const int dates[][2]={
        {71001,5313},{71001,5984},{71001,6102},{71001,6412},
        {71038,122},{71038,696},{71038,872},{71038,979},{71038,1002},{71038,1193},
        {71038,3896},{71038,4014},{71038,4861},{71038,4890},{71038,4894},
        {71013,6577},{71013,6805},{71013,7816},{71013,7864},{71013,8122},
        {71013,9373},{71013,9503},{71013,9504}
    };
    for(unsigned i=0;i<sizeof dates/sizeof *dates;i++)
        if(seed==(unsigned)dates[i][0]&&abs(s.tick-dates[i][1])<=1)return 1;
    return 0;
}

static void mark(void){
    LLShoreHashes hashes;
    unsigned growth;
    assert(ll_valid(&observed)&&ll_shore_hashes(&observed,&hashes)&&ll_blueprint_hash(&observed,&growth));
    fprintf(stops,"%u,110,%d,%u,%u,%u,%u,%u,%u,%u,%d,%d,%d,%d,%d,%u,%u,%u,%.9f,%.9f\n",
        seed,s.tick,ll_hash(&observed),ll_tide_hash(&observed),ll_social_hash(&observed),
        hashes.rules,hashes.body,hashes.lights,s.rng,s.epoch,s.n,s.births,s.deaths,s.serial,
        growth,checksum(&history,sizeof history),checksum(&observed,sizeof observed),totalMotion,totalSignal);
}

static void run(unsigned input){
    seed=input;
    serial=deaths=0;
    totalMotion=totalSignal=0;
    memset(family,0,sizeof family);
    memset(pool,0,sizeof pool);
    memset(attempts,0,sizeof attempts);
    memset(accepted,0,sizeof accepted);
    assert(reference_open(&reference,sizeof reference,seed,&history));
    assert(ll_init_rules(&observed,seed,110));
    audit_supply();
    for(int tick=0;tick<=LAST_TICK;tick++){
        if(tick){
            reference_step(&reference,&history);
            assert(ll_shore_step(&observed,&shore)&&shore.scope.complete&&shore.scope.tick==tick);
            assert(shore.scope.rules==110&&shore.scope.seed==seed&&shore.scope.epoch==s.epoch);
            complete_pool();
        }
        assert(tick==s.tick&&history.tick==tick&&!memcmp(&reference,&observed,sizeof reference));
        census();
        if(checkpoint())mark();
    }
    for(int id=1;id<=serial;id++){
        const Life *life=family+id;
        fprintf(people,"%u,%d,%d,%d,%d,%d,%d\n",seed,life->epoch,id,life->parent,
            life->birth,life->admitted,life->death);
    }
    for(int i=0;i<FOOD;i++)if(pool[i].type)fprintf(pools,"%u,%d,%d,%u,%.9g,%.9g\n",
        seed,i+1,pool[i].born,pool[i].generation,pool[i].x,pool[i].y);
    printf("PASS %u through %d, %d lives, %d singles, %d pearls, every native byte and contact\n",
        seed,s.tick,serial,attempts[1],attempts[2]);
}

int main(void){
    arrivals=table("Arrivals.csv","seed,created,born,type,slot,generation,expires,x,y");
    pushes=table("Pushes.csv","seed,tick,slot,born,generation,holder,reed,reedBorn,revision,contenders,x0,y0,x1,y1");
    receipts=table("Receipts.csv","seed,tick,order,era,kind,actor,peer,slot,born,generation,ordinal,before,gross,base,"
        "ordinary,absorbed,raw,debit,fang,rot,movement,signal,mouthX,mouthY,radius,vision,nearby,reachable,"
        "beforeNearby,beforeReachable");
    people=table("Lives.csv","seed,era,actor,parent,birth,admitted,death");
    pools=table("Stock.csv","seed,slot,born,generation,x,y");
    stops=table("Stops.csv","seed,rules,tick,hash,tideHash,socialHash,ruleHash,bodyHash,lightHash,rng,epoch,population,"
        "births,deaths,serial,blueprintHash,historyHash,contextHash,movement,signalCost");
    run(71001);
    run(71038);
    run(71013);
    assert(!fclose(arrivals)&&!fclose(pushes)&&!fclose(receipts)&&!fclose(people)&&!fclose(pools)&&!fclose(stops));
    return 0;
}
