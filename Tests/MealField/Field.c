// Active lab counters on free rule 110 trajectories. Every simulation
// decision, contact and removal is made in the generated research bridge.
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#define LL_LAB 1
#include <LumenCore/LumenCore.c>
#include <Tests/BlueprintField/Field.h>
__declspec(dllimport) int meal_reference_init(void *,size_t,unsigned);
__declspec(dllimport) int meal_reference_step(void *,LLShoreTick *);
__declspec(dllimport) int meal_reference_lab(const void *,size_t);

static int diagnosisArm,diagnosisTick;
static unsigned diagnosisSea;
static void fail_field(const char *where,int line,const char *what){
    fprintf(stderr,"Seed %u arm %d tick %d in %s line %d, failed %s\n",
            diagnosisSea,diagnosisArm,diagnosisTick,where,line,what);
    exit(2);
}
#define REQUIRE(test) do{if(!(test))fail_field(__FILE__,__LINE__,#test);}while(0)
#include "Ledger.h"
#include "Intake.h"
#include "Exposure.h"

static Record samples[3];
static LLContext plain;
static LLShoreTick nativeReceipt;
static FILE *stopsFile,*budgetFile,*exposureFile,*divergence;

static FILE *trace(unsigned seed,const char *name,const char *columns){
    char filename[64];
    REQUIRE(snprintf(filename,sizeof filename,"%s%u.csv",name,seed)>0);
    return table(filename,columns);
}

static void export_lives(const Record *r){
    FILE *out=trace(r->seed,"Lives","id,era,entry,birth,death,parent,root,origin,units,links,decisions,"
        "any,both,sawA,sawB,contactsA,contactsB,paidA,paidB,gained,lost,incomeA,incomeB");
    for(int id=1;id<=s.serial;id++){
        const Individual *a=&r->lives[id];
        fprintf(out,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9f,%.9f\n",
            id,a->era,a->entry,a->birth,a->death,a->parent,a->root,a->origin,a->units,a->links,
            a->decisions,a->any,a->both,a->visible[0],a->visible[1],a->contacts[0],a->contacts[1],
            a->paid[0],a->paid[1],a->gained,a->lost,a->income[0],a->income[1]);
    }
    finish(out);
}
static void export_items(const Record *r){
    FILE *out=trace(r->seed,"Items","number,type,era,slot,born,generation,source,profile,originX,originY,"
        "expires,exit,fate,actor,pushes,x,y");
    for(int i=1;i<=r->totals.arrivals;i++){
        const Placed *p=r->items+i;
        const LLFoodItem *item=&p->identity;
        fprintf(out,"%d,%d,%u,%u,%u,%u,%u,%u,%.9g,%.9g,%d,%d,%d,%d,%d,%.9g,%.9g\n",
            i,p->type,item->tag.era,item->slot,item->born,item->generation,
            item->tag.source,item->tag.profile,item->originX,item->originY,
            p->expires,p->exitTick,p->fate,p->actor,p->pushes,p->x,p->y);
    }
    finish(out);
}

static void export_budgets(const Record *r){
    const Totals *t=&r->totals;
    for(int k=0;k<KINDS;k++){
        const Budget *b=r->budgets+k;
        int source=k==0?17:k==1?439:0;
        int profile=k==0?37:k==1?811:0;
        int partA=k==0?900:k==1?100:0;
        fprintf(budgetFile,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,",
            r->seed,r->arm,s.tick,source,profile,partA,b->arrivals,b->expired,b->eaten,
            b->arrivals-b->expired-b->eaten,b->pushes,b->moved,b->ateMoved,b->expiredMoved,b->earlierEra);
        fprintf(budgetFile,"%d,%d,%d,%d,%d,%d,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f\n",
            b->positive,b->negative,b->same,b->zero,b->capped,b->masked,b->gross,b->base,b->ceiling,
            b->ordinary,b->offered,b->absorbed,b->saturation,b->unused,b->debit,b->neutral);
    }
    fprintf(exposureFile,"%u,%d,%d,%d,%d,%d,%d,%d",r->seed,r->arm,s.tick,
        t->totalDecisions,t->absent,t->both,t->outsideBoth,t->remains);
    for(int k=0;k<PROFILES;k++){
        const Exposure *e=&r->contacts[k];
        fprintf(exposureFile,",%d,%d,%d,%d,%d,%d,%d",e->available,e->outside,e->entered,
            e->decisions,e->nearest,e->overridden,e->sensed);
    }
    fputc('\n',exposureFile);
}

// Preserve the original completed-life feeding screen and duration.
static int feeding_overlap(const Record *r){
    static int changes[LAST_TICK+1][2];
    memset(changes,0,sizeof changes);
    for(int id=1;id<=s.serial;id++){
        const Individual *a=r->lives+id;
        double income=a->stolen+lab.byId[id];
        if(a->death<=a->entry+960||income<30)continue;
        int group;
        if(a->paidPursuits>=2&&a->stolen>=income*.5)group=0;
        else if(a->pursued>=2&&!a->followed&&a->stolen<=income*.1)group=1;
        else continue;
        changes[a->entry+960][group]++;
        changes[a->death][group]--;
    }
    int overlap=0,counts[2]={0};
    for(int tick=1;tick<=s.tick;tick++){
        counts[0]+=changes[tick][0];
        counts[1]+=changes[tick][1];
        overlap+=counts[0]>=3&&counts[1]>=3;
    }
    REQUIRE(!counts[0]&&!counts[1]);
    return overlap;
}
static int ascending_float(const void *x,const void *y){
    return (*(const float*)x>*(const float*)y)-(*(const float*)x<*(const float*)y);
}
static void save_stop(Record *r){
    const Totals *t=&r->totals;
    check_stock(r);
    REQUIRE(t->totalDecisions==lab.decisions&&t->movement==lab.cost&&t->signal==lab.light);
    REQUIRE(fabs(t->solitary+t->scavenged-lab.solo)<.00001);
    REQUIRE(t->contacts==r->budgets[0].eaten+r->budgets[1].eaten);
    REQUIRE(t->costs==t->bodyTicks+30*(s.epoch-1));
    int roots[31]={0};
    float energy[MAX]={0};
    double stored=0;
    int lines=0,survivors=0,squares=0;
    for(int i=0;i<s.n;i++){
        const Mote *a=s.life+i;
        int founder=r->lives[a->id].root;
        if(founder<=30){
            survivors++;
            roots[founder]++;
        }
        energy[i]=a->energy;
        stored+=a->energy;
    }
    for(int i=1;i<=30;i++){
        squares+=roots[i]*roots[i];
        lines+=roots[i]!=0;
    }
    qsort(energy,s.n,sizeof(float),ascending_float);
    int last=s.n?s.n-1:0;
    int singles=r->budgets[0].arrivals+r->budgets[1].arrivals;
    int pearls=r->budgets[PEARL].arrivals;
    unsigned int blueprint;
    REQUIRE(ll_blueprint_hash(&r->world,&blueprint));
    hashes(stopsFile,&r->world);
    fprintf(stopsFile,",%d,%u,%u,%d,%d,%d,%d,%d,%.9g,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,",
        r->arm,blueprint,meal_hash(&r->state),t->bodyTicks,t->firstEmpty,t->emptyTicks,t->longest,
        lines,squares?(double)survivors*survivors/squares:0,t->turnTicks,feeding_overlap(r),
        s.gifts,s.materials.firstSite,s.materials.shared,lab.decisions,t->held,t->maxHeld,t->carrier,
        r->lives[t->carrier].held);
    fprintf(stopsFile,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,",
        singles+t->rejected[1],t->rejected[1],pearls+t->rejected[2],t->rejected[2],t->contacts,t->zero,
        r->budgets[0].pushes+r->budgets[1].pushes,t->changed,t->reflected,t->nonzero,t->chains);
    fprintf(stopsFile,"%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9g,%.9g,%.9g\n",
        lab.solo+lab.paired,t->solitary,lab.paired,t->scavenged,lab.given,lab.taken,lab.drain,
        lab.cost+lab.light,lab.cost,lab.light,t->allGrip,t->allLoad,stored,energy[last/10],
        energy[last/2],energy[9*last/10]);
    export_budgets(r);
    REQUIRE(!fflush(stopsFile)&&!fflush(budgetFile)&&!fflush(exposureFile));
    printf("Sea %u arm %d tick %d births %d singles %d pushes %d\n",
           r->seed,r->arm,s.tick,s.births,t->contacts,r->budgets[0].pushes+r->budgets[1].pushes);
    fflush(stdout);
}

static void read_population(Record *r,int head){
    Totals *t=&r->totals;
    REQUIRE(r->world.tide.beats[r->world.tide.head].tick!=s.tick);
    t->quiet=head==r->world.tide.head?t->quiet+1:0;
    if(t->quiet>t->longest)t->longest=t->quiet;
    for(int i=head;i!=r->world.tide.head;i=(i+1)%LL_BEATS){
        const LLBeat *beat=&r->world.tide.beats[i];
        REQUIRE(beat->tick==s.tick&&beat->a>0&&beat->a<=s.serial);
        Individual *a=r->lives+beat->a;
        if(beat->kind==LL_SCAVENGE)t->scavenged+=beat->value;
        if(beat->kind==LL_TAKE||beat->kind==LL_PURSUIT)a->stolen+=beat->value;
        if(beat->kind==LL_PURSUIT){
            REQUIRE(beat->b>0&&beat->b<=s.serial);
            a->followed++;
            a->paidPursuits+=beat->value>0;
            r->lives[beat->b].pursued++;
        }
    }
    if(!s.n){
        t->emptyTicks++;
        if(!t->firstEmpty)t->firstEmpty=s.tick;
    }
    int held=0;
    for(int j=0;j<s.n;j++){
        const Mote *m=s.life+j;
        Individual *a=live_actor(r,m->id,s.epoch,m->birth);
        const MealBirth *b=r->state.actor+j;
        REQUIRE(b->id==m->id&&b->parent==a->parent&&m->parent==a->parent);
        if(r->arm!=MEAL_BALANCED)REQUIRE(a->units==b->gene.units&&a->origin==b->origin);
        int turn=(m->motor[0]>.7f)-(m->motor[0]<-.7f);
        a->turn=turn*a->turn>0?a->turn+turn:turn;
        t->turnTicks+=abs(a->turn)>=96;
        if(m->holding){
            held++;
            a->held++;
            if(a->held>r->lives[t->carrier].held)t->carrier=m->id;
        }
    }
    t->held+=held;
    if(held>t->maxHeld)t->maxHeld=held;
    for(int j=0;j<r->shore.efforts;j++){
        t->allGrip+=r->shore.effort[j].grip;
        t->allLoad+=r->shore.effort[j].carry;
    }
}

// The lab is global to the translation unit. Swap every counter the
// previous tick could have touched, including new admissions.
static size_t live_bytes(int serial){
    REQUIRE(!lab.switching&&serial+MAX<MAX_IDS);
    return (unsigned char*)(lab.byId+serial+MAX+1)-(unsigned char*)&lab;
}
static void start_arm(Record *r,unsigned seed,int arm){
    memset(r,0,sizeof *r);
    r->seed=seed;
    r->arm=diagnosisArm=arm;
    if(arm==MEAL_ACTIVE)r->meals=trace(seed,"Meals","tick,ordinal,era,id,birth,number,pushes,units,"
        "x,y,before,fang,rot,gross,base,ordinary,neutral,offered,absorbed,saturation,unused,debit");
    configure("active");
    meal_listen(read_event,r);
    REQUIRE(meal_init(&r->world,&r->state,&r->tick,seed,arm,1));
    verify_records(r,0);
    REQUIRE(r->totals.serial==30&&r->totals.arrivals==58);
    memcpy(r->counters,&lab,sizeof lab);
}
static void step_arm(Record *r,int tick,int pilot){
    diagnosisArm=r->arm;
    activeContext=&r->world;
    size_t used=live_bytes(s.serial);
    if(pilot)memcpy(&lab,r->counters,used);
    meal_listen(read_event,r);
    memset(r->observed,0,sizeof r->observed);
    int head=r->world.tide.head;
    r->totals.bodyTicks+=s.n;
    REQUIRE(meal_step(&r->world,&r->state,&r->tick,&r->shore));
    verify_records(r,tick);
    read_population(r,head);
    if(checkpoint(tick))save_stop(r);
    if(pilot){
        memcpy(r->counters,&lab,used);
        if(r->arm!=MEAL_ACTIVE){
            REQUIRE(!memcmp(&plain,&r->world,sizeof plain));
            REQUIRE(same_receipts(&nativeReceipt,&r->shore)&&meal_reference_lab(&lab,live_bytes(s.serial)));
        }
    }
}
static void simulate(unsigned seed,int pilot){
    diagnosisSea=seed;
    diagnosisTick=0;
    int start=pilot?MEAL_BALANCED:MEAL_ACTIVE;
    if(pilot)REQUIRE(meal_reference_init(&plain,sizeof plain,seed));
    for(int j=start;j<=MEAL_ACTIVE;j++){
        start_arm(samples+j,seed,j);
        if(pilot)REQUIRE(!memcmp(&plain,&samples[j].world,sizeof plain));
    }
    Record *active=samples+MEAL_ACTIVE;
    int physical=0,random=0;
    for(int tick=1;tick<=(pilot?9600:LAST_TICK);tick++){
        diagnosisTick=tick;
        if(pilot)REQUIRE(meal_reference_step(&plain,&nativeReceipt));
        for(int j=start;j<=MEAL_ACTIVE;j++)step_arm(samples+j,tick,pilot);
        if(pilot){
            if(!physical&&!same_physics(&plain,&active->world))physical=tick;
            if(!random&&plain.state.rng!=active->world.state.rng)random=tick;
        }
    }
    if(pilot)fprintf(divergence,"%u,%d,%d\n",seed,physical,random);
    meal_listen(NULL,NULL);
    finish(active->meals);
    export_lives(active);
    export_items(active);
}

int main(int argc,char **argv){
    int pilot=argc==2&&!strcmp(argv[1],"Pilot");
    REQUIRE(pilot||(argc==2&&!strcmp(argv[1],"Survey")));
    printf("Record size %zu bytes, native context %zu, sidecar %zu, frame %zu\n",
           sizeof(Record),sizeof(LLContext),sizeof(MealState),sizeof(MealTick));
    stopsFile=table("Stops.csv",PIN_KEYS ",arm,blueprintHash,sideHash,bodyTicks,firstEmpty,emptyTicks,"
        "longestQuietTicks,lines,effective,turnTicks,overlapTicks,gifts,firstSite,shared,decisions,held,"
        "peakHeld,topCarrier,topHeld,attempts,rejected,pairAttempts,pairRejected,singles,zeroMeals,moves,"
        "mutated,reflected,nonzero,chains,food,singleEnergy,pairEnergy,remains,giftEnergy,taken,drain,"
        "cost,movement,signalCost,allGrip,allLoad,energy,energy10,energy50,energy90");
    budgetFile=table("Budget.csv","seed,arm,tick,source,profile,partA,arrivals,expired,eaten,stock,"
        "pushes,moved,ateMoved,expiredMoved,earlierEra,positive,negative,same,zero,capped,masked,"
        "gross,base,ceiling,ordinary,offered,absorbed,saturation,unused,debit,neutral");
    exposureFile=table("Exposure.csv","seed,arm,tick,decisions,absent,both,outsideBoth,remains,"
        "availableA,outsideA,enteredA,decisionsA,nearestA,overriddenA,sensedA,"
        "availableB,outsideB,enteredB,decisionsB,nearestB,overriddenB,sensedB");
    if(pilot){
        divergence=table("Divergence.csv","seed,physical,random");
        simulate(71001,1);
        simulate(71038,1);
        simulate(71013,1);
        finish(divergence);
    }else{
        for(unsigned seed=71001;seed<=71048;seed++)simulate(seed,0);
    }
    finish(stopsFile);
    finish(budgetFile);
    finish(exposureFile);
    return 0;
}
