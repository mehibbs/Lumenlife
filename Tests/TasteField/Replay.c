#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "Records.h"
#define LL_LAB 1
#include <LumenCore/LumenCore.c>

static LLContext world,restored;
static LLPicture picture;
static LLTasteFrame frame;
static LLTasteTick tick;
static LLShoreTick shore;
static FILE *stops,*story,*contacts;
static void mismatch(const char *file,int line,const char *what){
    fprintf(stderr,"Sea %u tick %d failure %s line %d: %s\n",
        world.seed,world.state.tick,file,line,what);
    exit(2);
}
#define CHECK(x) do{if(!(x))mismatch(__FILE__,__LINE__,#x);}while(0)
#include "Stream.h"

static int equal_total(double a,double b){
    return isfinite(a)&&fabs(a-b)<1e-9;
}
static void compare_stop(const Expected *p){
    CHECK(world.seed==p->seed&&s.tick==p->tick&&ll_valid(&world));
    CHECK(ll_rules(&world)==112&&ll_hash(&world)==p->world);
    CHECK(ll_tide_hash(&world)==p->tide&&ll_social_hash(&world)==p->social&&s.rng==p->rng);
    LLShoreHashes shoreHashes;
    CHECK(ll_shore_hashes(&world,&shoreHashes));
    CHECK(shoreHashes.lights==p->lights&&shoreHashes.body==p->body);
    unsigned rules=112;
    CHECK(shoreHashes.rules==shore_hash(&rules,sizeof rules));
    unsigned blueprint,taste;
    CHECK(ll_blueprint_hash(&world,&blueprint)&&ll_taste_hash(&world,&taste));
    BlueprintState growth=world.blueprint;
    CHECK(growth.rules==112&&blueprint==shore_hash(&growth,sizeof growth));
    growth.rules=110;
    CHECK(shore_hash(&growth,sizeof growth)==p->blueprint);
    CHECK(s.n==p->population&&s.epoch==p->era&&s.births==p->births&&s.deaths==p->deaths);
    CHECK(s.materials.grips==p->grips&&trace.moves==p->moves&&lab.decisions==p->decisions);
    CHECK(trace.bodyTicks==p->bodyTicks&&p->zero==trace.zero);
    CHECK(trace.flecks==p->fleckSupply&&trace.grains==p->grainSupply&&trace.pearls==p->pearls);
    CHECK(trace.ateFleck==p->fleckContacts&&trace.ateGrain==p->grainContacts);
    double stored=0;
    for(int i=0;i<s.n;i++)stored+=s.life[i].energy;
    CHECK(equal_total(stored,p->stored)&&equal_total(trace.credit,p->singles));
    CHECK(equal_total(lab.solo+lab.paired,p->food)&&equal_total(lab.paired,p->pairs));
    CHECK(equal_total(lab.cost,p->movement)&&equal_total(lab.light,p->signal));
    CHECK(equal_total(trace.allGrip,p->grip)&&equal_total(trace.allLoad,p->load));
    CHECK(equal_total(lab.given,p->gifts)&&equal_total(lab.taken,p->taken)&&equal_total(lab.drain,p->drain));
    CHECK(trace.lives==p->lives&&trace.items==p->arrivals&&trace.meals==p->meals);
    CHECK(digest_matches(trace.admission,trace.lives*sizeof(Admission),p->lifeHash));
    CHECK(digest_matches(trace.supply,trace.items*sizeof(Allocation),p->foodHash));
    CHECK(digest_matches(trace.paid,trace.meals*sizeof(Receipt),p->mealHash));
    fprintf(stops,"%u,112,%d,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9f,%.9f,%.9f,%.9f,%.9f\n",
        world.seed,s.tick,p->world,p->tide,p->social,shoreHashes.rules,shoreHashes.body,shoreHashes.lights,
        blueprint,p->blueprint,taste,s.rng,s.n,s.births,s.deaths,trace.lives,trace.items,
        trace.flecks,trace.grains,trace.pearls,trace.meals,trace.ateFleck,trace.ateGrain,trace.zero,
        trace.moves,trace.instant,lab.decisions,trace.credit,lab.solo+lab.paired,lab.cost,lab.light,stored);
    CHECK(!fflush(stops));
    printf("Verified %u tick %d, %d admissions, %d allocations, %d ordered contacts\n",
        world.seed,s.tick,trace.lives,trace.items,trace.meals);
    fflush(stdout);
}

// The duplicate advances without the receipt observer. Restore the lab
// counters before resuming the main trace. No input enters either copy.
static void restore_case(void){
    static unsigned char saved[sizeof lab];
    if(s.tick==1001){
        CHECK(s.serial==34);
        memcpy(&restored,&world,ll_size());
    }else if(s.tick>1001&&s.tick<=2833){
        memcpy(saved,&lab,sizeof lab);
        ll_step(&restored,1);
        memcpy(&lab,saved,sizeof lab);
        activeContext=&world;
        CHECK(!memcmp(&world,&restored,ll_size()));
        if(s.tick<1075)CHECK(s.serial==34);
        if(s.tick==1075)CHECK(s.serial==35&&trace.admission[34].entry==1075);
    }
}
static void record_actor(int id){
    int i=0;
    while(i<frame.count&&frame.actors[i].id!=id)i++;
    CHECK(i<frame.count);
    const LLTasteActor *a=frame.actors+i;
    const LLActor *v=picture.actors+i;
    unsigned taste;
    CHECK(ll_taste_hash(&world,&taste));
    fprintf(story,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%u,%u,%u\n",
        world.seed,s.tick,s.epoch,s.serial,s.births,frame.numFood,id,v->parent,a->birth,
        a->units,a->parentUnits,a->flecks,a->grains,a->fleckEnergy,a->grainEnergy,v->energy,ll_hash(&world),taste,s.rng);
}
static void observe_story(void){
    restore_case();
    switch(s.tick){
        case 0: case 1: record_actor(29);break;
        case 696: case 1001: case 1002: case 1003: case 1074:
        case 1188: case 1192: case 1193: case 1194: record_actor(32);break;
        case 1075: record_actor(35);break;
        case 1401: record_actor(40);break;
        case 2833: record_actor(48);break;
    }
    for(int i=0;i<tick.meals;i++){
        const LLTasteMeal *m=tick.meal+i;
        if(m->id!=32)continue;
        const LLTasteFood *f=&m->food;
        fprintf(contacts,"%u,%d,%d,%d,%d,%d,%d,%u,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
            world.seed,s.tick,i+1,m->id,m->birth,f->slot,f->born,f->generation,f->era,f->source,f->profile,
            f->partA,m->units,m->x,m->y,m->before,m->ordinary,m->offered,m->absorbed,m->after);
    }
}

static void replay(unsigned seed,int n){
    memset(&trace,0,sizeof trace);
    memset(&tick,0,sizeof tick);
    memset(&shore,0,sizeof shore);
    configure("active");
    CHECK(ll_size()==sizeof world);
    CHECK(ll_init_rules(&world,seed,LL_RULE_TASTE));
    int at=4*(seed-71001);
    for(int now=0;now<=n;now++){
        activeContext=&world;
        if(now){
            trace.bodyTicks+=s.n;
            CHECK(ll_taste_step(&world,&tick,&shore));
            CHECK(s.tick==now);
            meal_order();
        }
        CHECK(ll_taste_frame(&world,&frame));
        CHECK(frame.version==112001&&frame.rules==112&&frame.seed==seed);
        CHECK(frame.tick==now&&frame.epoch==s.epoch);
        ll_view(&world,&picture);
        CHECK(picture.seed==seed&&picture.tick==now&&picture.epoch==s.epoch);
        read_actors();
        read_items();
        if(seed==71038)observe_story();
        if(now==reference[at].tick)compare_stop(reference+at++);
    }
    CHECK(at==4*(int)(seed-71001)+(n==9600?2:4));
}

int main(int argc,char **argv){
    int pilot=argc==2&&!strcmp(argv[1],"Pilot");
    CHECK(pilot||(argc==2&&!strcmp(argv[1],"Survey")));
    stops=fopen("Stops.csv","wb");
    story=fopen("Family.csv","wb");
    contacts=fopen("Meals.csv","wb");
    CHECK(stops&&story&&contacts);
    fputs("seed,rules,tick,hash,tideHash,socialHash,ruleHash,bodyHash,lightHash,blueprintHash,"
          "referenceGrowth,tasteHash,rng,population,births,deaths,serial,arrivals,flecks,grains,"
          "pearls,singles,ateFleck,ateGrain,zeroMeals,moves,instant,decisions,singleEnergy,food,"
          "movement,signalCost,energy\n",stops);
    fputs("seed,tick,era,serial,births,food,id,parent,birth,units,parentUnits,flecks,grains,"
          "fleckEnergy,grainEnergy,energy,hash,tasteHash,rng\n",story);
    fputs("seed,tick,ordinal,id,birth,slot,born,generation,era,source,profile,partA,units,"
          "x,y,before,ordinary,offered,absorbed,after\n",contacts);
    if(pilot){
        replay(71001,9600);
        replay(71038,9600);
        replay(71013,9600);
    }else{
        for(unsigned seed=71001;seed<=71048;seed++)replay(seed,28800);
    }
    CHECK(!fclose(stops)&&!fclose(story)&&!fclose(contacts));
    return 0;
}
