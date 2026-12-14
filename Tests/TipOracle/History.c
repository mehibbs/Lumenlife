// Test-only post-turn, pre-haul and post-haul observations. See Run.ps1.
// All calculations occur off the native context. No simulation inputs change.
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include "tip_line.h"
#pragma warning(push)
#pragma warning(disable:4244)
#include "Observed.h"
#pragma warning(pop)

static int who;
static void fail_check(int line,const char *source,const char *condition){
    fprintf(stderr,"Seed %u tick %d actor %d, %s line %d, failed %s\n",
        activeContext?activeContext->seed:0,activeContext?s.tick:0,who,source,line,condition);
    exit(2);
}
#define CHECK(x) do{if(!(x))fail_check(__LINE__,__FILE__,#x);}while(0)
static int close_value(double a,double b){
    return isfinite(a)&&isfinite(b)&&fabs(a-b)<=1e-6*fmax(1,fmax(fabs(a),fabs(b)));
}
#define SAME(a,b) CHECK(close_value((a),(b)))
#include "Geometry.h"
#include "Pull.h"

typedef struct {
    int era,entry,birth,parent,origin,units,last,death;
} Life;
typedef struct {
    int attempts,hits,dual,gains,losses,switches,only,uniqueShaft;
} Comparison;
typedef struct {
    int serial,nonzero,mutated,reflected,deaths;
    int freeHands,attempts,grips,retained,held,releases,allNine,anySingle;
    double gripCost,carryCost;
    Comparison spread[5];
} Counts;
typedef struct {
    int id,piece,newGrip,born,revision,grabTick,release;
    float pressure,load,along;
} Expected;
static LLContext world,copy;
static LLShoreTick receipt;
static Life lives[4096];
static Counts tally;
static Expected paid[MAX];
static int checking,visits,serials[MAX],population;
static Motion predicted;
static FILE *audit,*spreadTable;

static uint32_t mix32(uint32_t x){
    x=(x^(x>>16))*0x7feb352du;
    x=(x^(x>>15))*0x846ca68bu;
    return x^(x>>16);
}
#include "Family.h"
static void admissions(void){
    while(tally.serial<s.serial){
        int id=++tally.serial;
        who=id;
        CHECK(id<(int)(sizeof lives/sizeof lives[0]));
        LLBlueprintBirth gene;
        CHECK(ll_blueprint_birth(&world,id,&gene));
        CHECK(gene.version==110001&&gene.rules==110&&gene.seed==world.seed&&
              gene.epoch==s.epoch&&gene.id==id&&gene.birth<=s.tick);
        CHECK(gene.parent>=0&&gene.parent<id);
        Life *p=lives+gene.parent,*child=lives+id;
        uint32_t key=0;
        int delta=0;
        if(gene.parent){
            CHECK(p->era==s.epoch&&p->entry<s.tick&&!p->death&&gene.birth==s.tick);
            key=mix32(world.seed^0x47525701u);
            key=mix32(key^s.epoch);
            key=mix32(key^gene.parent);
            key=mix32(mix32(key^id));
            delta=((key&15)==1)-((key&15)==0);
        }
        int n=p->units+delta;
        if(abs(n)>4){n=p->units-delta;tally.reflected++;}
        int origin=(!gene.parent||delta)?id:p->origin;
        CHECK(gene.mutationKey==key&&gene.inherited==p->units&&gene.delta==delta&&
              gene.units==n&&gene.applied==n&&gene.origin==origin&&gene.parentOrigin==p->origin&&
              gene.operation==(!gene.parent?1:delta?3:2));
        *child=(Life){s.epoch,s.tick,gene.birth,gene.parent,origin,n};
        for(int j=0;j<2;j++)arms[j].expected[id]=project_bud(id,j);
        tally.nonzero+=n!=0;tally.mutated+=delta!=0;
    }
}
static void finish_population(void){
    admissions();
    for(int j=0;j<s.n;j++){
        const Mote *a=s.life+j;
        Life *row=lives+a->id;
        who=a->id;
        CHECK(!row->death&&row->era==s.epoch&&row->birth==a->birth&&row->parent==a->parent);
        CHECK(world.blueprint.gene[j].id==a->id&&world.blueprint.gene[j].units==row->units);
        row->last=s.tick;
    }
    for(int j=0;j<population;j++){
        Life *row=lives+serials[j];
        if(row->last!=s.tick){
            CHECK(!row->death&&row->last==s.tick-1);
            row->death=s.tick;tally.deaths++;
        }
    }
    population=s.n;
    for(int j=0;j<s.n;j++)serials[j]=s.life[j].id;
    CHECK(tally.serial==s.serial&&tally.deaths==s.deaths&&s.serial==s.deaths+s.n);
    reconcile_arms();
}

static void compare_pickup(Comparison *c,const Nearby *list,const Pads *single,int any,
                           Hit actual,const Pads *split,Hit choice){
    c->attempts++;
    c->gains+=choice.slot&&!actual.slot;
    c->losses+=!choice.slot&&actual.slot;
    c->switches+=choice.slot&&actual.slot&&choice.slot!=actual.slot;
    if(!choice.slot)return;
    c->hits++;
    const LLFrond *r=list->pieces+choice.slot-1;
    Hit other=second_hit(split,r,choice);
    c->dual+=other.slot!=0;
    c->only+=!any;
    int matched=0;
    for(int j=0;j<9;j++)matched|=measure(single+j,0,r,choice.slot).slot!=0;
    c->uniqueShaft+=!matched;
    CHECK(!matched||any);
}
static Hit attempts(const LLBlueprintBody *b,int units){
    Nearby list;
    collect(&list,s.materials.pieces,s.materials.count,b->x,b->y);
    Pads singles[9];
    Hit actual={0};
    int any=0,n=0;
    for(int j=0;j<9;j++){
        LLBlueprintBody scan=*b;
        grow(&scan,j-4);
        singles[j]=pads(&scan,1,0,0);
        Hit one=first_hit(singles+j,&list);
        if(j==units+4)actual=one;
        any|=one.slot!=0;n+=one.slot!=0;
    }
    tally.allNine+=n==9;tally.anySingle+=any;tally.attempts++;
    for(int step=1;step<=4;step++){
        Pads split=pads(b,1,2,step);
        Hit choice=first_hit(&split,&list);
        compare_pickup(&tally.spread[step],&list,singles,any,actual,&split,choice);
    }
    if(world.seed==71038&&who==47&&s.tick==3857)CHECK(actual.slot==157);
    if(world.seed==71038&&who==52&&s.tick==4699)CHECK(!actual.slot);
    return actual;
}
static void observe_turn(const Mote *a){
    if(!checking)return;
    if(s.serial!=tally.serial)admissions(); // replacement founders can act at entry
    who=a->id;
    CHECK(visits==a-s.life&&visits<MAX&&!s.materials.controls);
    Life *p=lives+who;
    CHECK(p->era==s.epoch&&!p->death&&(!p->parent||p->entry<s.tick));
    Expected *e=paid+visits++;
    *e=(Expected){who,a->holding,0,0,0,0,0,pressure_cost(a->grip)};
    if(!a->holding){
        tally.freeHands++;
        if(a->grip>.15f){
            LLBlueprintBody body=body_from(a,p->units);
            Hit actual=attempts(&body,p->units);
            e->piece=actual.slot;
            e->newGrip=actual.slot!=0;
            e->along=actual.along;
            tally.grips+=e->newGrip;
        }
    }
    if(e->piece){
        const LLFrond *r=s.materials.pieces+e->piece-1;
        CHECK(e->newGrip?!r->owner:r->owner==who);
        e->born=r->born;e->revision=r->revision;
        e->grabTick=e->newGrip?s.tick:r->grabTick;
        if(!e->newGrip)e->along=r->grabOffset;
        e->load=load_cost(a->power,r);
    }
}

static void before_pull(const Mote *a){
    if(!checking)return;
    who=a->id;
    Expected *e=paid+(a-s.life);
    CHECK(e->id==who&&e->piece==a->holding&&e->piece);
    const LLFrond *r=s.materials.pieces+e->piece-1;
    CHECK(r->owner==who&&r->born==e->born&&r->revision==e->revision&&
          r->grabTick==e->grabTick&&r->grabOffset==e->along);
    LLBlueprintBody b=body_from(a,lives[who].units);
    Pads one=pads(&b,1,0,0);
    Hit anchor={e->piece,0,1,0,0,e->along};
    int stop=a->energy<=0||s.tick-a->birth>=a->ageLimit;
    predicted=pull(&b,r,&one,anchor,(Hit){0},a->grip,stop,1,0);
    e->release=predicted.release?predicted.release:LL_SHORE_HELD;
}
static void after_pull(const Mote *a){
    if(!checking)return;
    Expected *e=paid+(a-s.life);
    const LLFrond *r=s.materials.pieces+e->piece-1;
    CHECK(a->holding==(predicted.release?0:e->piece)&&r->owner==(predicted.release?0:who));
    CHECK(r->x==predicted.x&&r->y==predicted.y&&r->angle==predicted.angle&&
          r->slipX==predicted.vx&&r->slipY==predicted.vy&&r->torque==predicted.spin);
    // A release can repair a broken link and reduce wear during placement.
    if(!predicted.release)CHECK(r->wear==predicted.wear);
    CHECK(r->wear>=0&&r->wear<=1&&fabsf(r->torque)<=.175f);
    if(world.seed==71038&&who==47&&e->grabTick==3857){
        CHECK(e->piece==157&&e->born==3852&&!e->revision);
        CHECK(s.tick<3894?!predicted.release:predicted.release==LL_SHORE_RELEASE_GRIP);
    }
}

static void verify_tick(void){
    CHECK(receipt.scope.complete&&receipt.scope.rules==110&&receipt.scope.tick==s.tick&&
          receipt.scope.seed==world.seed&&receipt.scope.epoch==s.epoch);
    CHECK(receipt.efforts==visits);
    int at=0;
    for(int j=0;j<visits;j++){
        Expected *e=paid+j;
        who=e->id;
        LLShoreEffort *cost=receipt.effort+j;
        CHECK(cost->id==who&&cost->piece==e->piece&&cost->grip==e->pressure&&cost->carry==e->load);
        tally.gripCost+=cost->grip;tally.carryCost+=cost->carry;
        if(!e->piece)continue;
        CHECK(at<receipt.hauls);
        LLShoreHaul *h=receipt.haul+at++;
        CHECK(cost->pair==1&&h->pair==1&&h->holder==who&&h->reed.slot==e->piece&&
              h->reed.born==e->born&&h->grabOffset==e->along&&h->release==e->release);
        tally.retained+=e->newGrip&&h->release==LL_SHORE_HELD;
        tally.held+=h->release==LL_SHORE_HELD;
        tally.releases+=h->release!=LL_SHORE_HELD;
    }
    CHECK(at==receipt.hauls&&s.materials.grips==tally.grips);
    finish_population();
}

static void checkpoint(void){
    check_arms();
    LLShoreHashes h;
    unsigned int blueprint;
    CHECK(ll_shore_hashes(&world,&h)&&ll_blueprint_hash(&world,&blueprint)&&ll_valid(&world));
    fprintf(audit,"%u,110,%d,%u,%u,%u,%u,%u,%u,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,"
                  "%d,%d,%d,%d,%d,%d,%d,%d,%.9f,%.9f\n",
        world.seed,s.tick,ll_hash(&world),ll_tide_hash(&world),ll_social_hash(&world),h.rules,h.body,h.lights,
        blueprint,s.rng,s.epoch,s.n,s.births,s.deaths,tally.serial,tally.nonzero,tally.mutated,tally.reflected,
        tally.freeHands,tally.attempts,tally.grips,tally.retained,tally.held,tally.releases,tally.anySingle,
        tally.allNine,tally.gripCost,tally.carryCost);
    for(int i=1;i<=4;i++){
        Comparison *c=tally.spread+i;
        fprintf(spreadTable,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",world.seed,s.tick,i,
            c->attempts,c->hits,c->dual,c->gains,c->losses,c->switches,c->only,c->uniqueShaft);
    }
    CHECK(!fflush(audit)&&!fflush(spreadTable));
    printf("Sea %u tick %d, %d buds, %d attempts, %d grips, %d retained, %d held ticks\n",
           world.seed,s.tick,s.births,tally.attempts,tally.grips,tally.retained,tally.held);
}

static void replay(unsigned seed,int horizon){
    tally=(Counts){0};population=0;
    memset(lives,0,sizeof lives);
    CHECK(ll_init_rules(&world,seed,110)&&ll_rules(&world)==110);
    open_arms();
    finish_population();
    for(int t=1;t<=horizon;t++){
        // A second read on disposable copies of the two known encounters.
        int id=seed==71038?(t==3857||t==3894?47:t==4699?52:0):0;
        if(id)memcpy(&copy,&world,sizeof world);
        visits=0;checking=1;
        CHECK(ll_shore_step(&world,&receipt));
        checking=0;
        verify_tick();
        if(id){
            LLBlueprintPickup actual;
            CHECK(ll_blueprint_step(&copy,id,id==47?157:111,NULL,&actual,NULL));
            CHECK(actual.scope.complete&&actual.observed&&actual.picked==(t==3857?157:0));
            CHECK(!memcmp(&copy,&world,sizeof world));
        }
        if(t==1920||t==9600||t==11520||t==28800)checkpoint();
    }
    write_family();
}

int main(int argc,char **argv){
    int pilot=argc==2&&!strcmp(argv[1],"Pilot");
    CHECK(pilot||argc==1);
    audit=fopen("Audit.csv","wb");
    spreadTable=fopen("Spread.csv","wb");
    family=fopen("Family.csv","wb");
    CHECK(audit&&spreadTable&&family);
    fputs("seed,era,id,parent,birth,entry,death,root,units,key0,from0,key1,from1,proposal,accepted,"
          "lost,inherited,step,spread,duplicate,links,silent,topologyKey,spreadKey\n",family);
    fputs("seed,rules,tick,hash,tideHash,socialHash,ruleHash,bodyHash,lightHash,blueprintHash,rng,"
          "epoch,population,births,deaths,serial,nonzero,mutated,reflected,freeHands,attempts,grips,"
          "retained,held,releases,anySingle,allNine,allGrip,allLoad\n",audit);
    fputs("seed,tick,spread,attempts,hits,dual,gains,losses,switches,only,uniqueShaft\n",spreadTable);
    replay(71001,9600);
    replay(71038,9600);
    if(pilot)replay(71013,28800);
    CHECK(!fclose(audit)&&!fclose(spreadTable)&&!fclose(family));
    return 0;
}
