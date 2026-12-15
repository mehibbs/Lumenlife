// Native tests and seed survey for The Hungry Tide. Controlled encounters
// below are separate from the unmodified wild worlds in the CSV.
#include <stdio.h>
#include <stdlib.h>
#include "../LumenCore/LumenCore.c"

#define CHECK(ok) do { if(!(ok)){fprintf(stderr,"Wild check failed at line %d: %s\n",__LINE__,#ok);exit(2);} } while(0)

static LLContext run,copy,reference;
static LLPicture picture;
static LLHistory notes,mirror;
static LL6Trial trial;

static LLBeat last(void){
    Tide *t=&activeContext->tide;
    CHECK(t->count);
    return t->beats[(t->head+LL_BEATS-1)%LL_BEATS];
}
static void identity(void){
    ll_init_wild(&run,306);ll_init_shore(&reference,306);
    CHECK(ll_hash(&run)==ll_hash(&reference));
    CHECK(ll_tide_hash(&reference)==0&&ll_tide_hash(&run)!=0);
    ll_step(&reference,245);ll_view(&reference,&picture);
    int found=0,child=0,mutual=0;
    for(int i=0;i<picture.numBeats;i++){
        LLBeat e=picture.beats[i];
        if(e.kind==LL_FEED&&e.a==6&&(e.tick==237||e.tick==244))found++;
        if(e.kind==LL_BUD&&e.a==32&&e.b==6&&e.tick==244&&e.value==46)child++;
        if(e.kind==LL_GIVE&&e.tick==245&&((e.a==32&&e.b==6)||(e.a==6&&e.b==32)))mutual++;
    }
    CHECK(!picture.wild&&found==2&&child==1&&mutual==2);
    ll_step(&reference,3500-245);
    CHECK(ll_hash(&reference)==2260479629u);
    ll_view(&run,&picture);
    CHECK(picture.wild&&picture.numBeats==0&&picture.numRemains==0);
    Mote *a=s.life,*b=s.life+1;
    TideBody *v=tide_body(a),*w=tide_body(b);
    CHECK(memcmp(v->genes,w->genes,sizeof v->genes));
    spawn(s.life+s.n,a,a->clan);
    Mote *kid=s.life+s.n++;
    CHECK(last().kind==LL_BUD&&last().a==kid->id&&last().b==a->id);
    for(int i=0;i<TIDE_GENES;i++){
        CHECK(fabsf(tide_body(kid)->genes[i]-v->genes[i])<.281f);
    }
    a->motor[2]=kid->motor[2]=1;
    float reserve=a->energy;
    s.tick=4*HZ-1;meet(a,kid);meet(kid,a);
    CHECK(kid->energy==46&&a->energy==reserve&&s.raids==0);
    s.tick++;meet(kid,a);CHECK(kid->energy>46&&a->energy<reserve&&s.raids==1);
    CHECK(last().kind==LL_TAKE&&last().a==kid->id&&last().b==a->id);
    // A copied or reset world cannot inherit previous occupants' ledgers.
    ll_init_wild(&run,306);ll_init_wild(&copy,306);
    CHECK(!memcmp(&copy,&run,sizeof copy));
    copy.tide.bodies[0].genes[TIDE_VEIL]=1;
    CHECK(ll_hash(&copy)==ll_hash(&run)&&ll_tide_hash(&copy)!=ll_tide_hash(&run));
    ll_init_shore(&copy,306);
    CHECK(ll_tide_hash(&copy)==0);
    CHECK(copy.tide.count==0&&!copy.tide.bodies[0].genes[0]);
}

static void tradeoffs(void){
    ll_init_wild(&run,307);
    Mote *a=s.life,*b=s.life+1;
    TideBody *v=tide_body(a),*w=tide_body(b);
    memset(v,0,sizeof *v);memset(w,0,sizeof *w);
    a->birth=b->birth=-60*HZ;night=0;
    Light food={420,100,1,0};
    float plain=tide_nutrition(a,&food,10),draw=tide_draw(a,b,8),rest=tide_cost(a);
    v->genes[TIDE_FANG]=1;
    CHECK(tide_cost(a)>rest&&tide_nutrition(a,&food,10)<plain&&tide_draw(a,b,8)>draw);
    draw=tide_draw(a,b,8);
    float speed=tide_swim(b,1);
    w->genes[TIDE_PLATE]=1;
    CHECK(tide_swim(b,1)<speed&&tide_draw(a,b,8)<draw);
    v->genes[TIDE_BURST]=1;
    float fast=tide_swim(a,1.6f),hard=tide_cost(a);
    for(int i=0;i<6*HZ;i++)tide_swim(a,1.6f);
    CHECK(tide_swim(a,1.6f)<fast&&tide_cost(a)<hard);
    for(int i=0;i<6*HZ;i++)tide_swim(a,.75f);
    CHECK(tide_swim(a,1.6f)==fast);
    b->vx=b->vy=b->calls[3]=b->flash=0;
    w->genes[TIDE_VEIL]=1;
    CHECK(tide_visible(b,sq(44),165));
    night=1;CHECK(!tide_visible(b,sq(110),165));
    b->calls[3]=1;CHECK(tide_visible(b,sq(110),165));
    night=0;
    // Only a follow-through on a moving subject passes the observer.
    a->x=100;a->y=b->y=300;a->vx=40;a->vy=a->angle=0;
    b->x=180;b->vx=10;
    for(int k=0;k<4;k++){
        tide_course(a,b);s.tick+=6;a->x+=16;b->x+=4;
    }
    CHECK(v->pursuits==0);
    a->motor[2]=1;b->energy=2;
    meet(a,b);
    CHECK(last().kind==LL_PURSUIT&&v->pursuits==1&&b->energy==0);
    CHECK(last().value==v->stolen&&last().value>0&&last().value<=2);
    tide_death(b);
    CHECK(last().kind==LL_LOSS&&last().a==b->id&&last().b==a->id);
    CHECK(run.tide.falls==1);
    memset(s.fertility,0,sizeof s.fertility);
    a->x=b->x;a->y=b->y;
    CHECK(tide_scent(a,sq(30))!=NULL);
    v->genes[TIDE_ROT]=1;
    float mass=run.tide.fall[0].mass;
    tide_scavenge(a,rBody(a));
    CHECK(run.tide.falls==0&&last().kind==LL_SCAVENGE&&last().b==b->id);
    CHECK(v->scavenges==1&&v->recycled==last().value&&last().value>0&&last().value<mass);
    CHECK(habitat_sample(a->x,a->y,0)>0);
    tide_scavenge(a,rBody(a));
    CHECK(v->scavenges==1);
    // A lost target and a stationary contact both interrupt pursuit.
    a->cool=b->guard=0;b->energy=60;
    a->x=b->x-12;tide_course(a,b);tide_course(a,NULL);meet(a,b);
    CHECK(last().kind==LL_TAKE&&v->pursuits==1);
    a->cool=b->guard=0;
    a->x=100;b->x=180;b->vx=0;
    for(int k=0;k<4;k++){tide_course(a,b);s.tick+=6;a->x+=12;}
    meet(a,b);CHECK(last().kind==LL_TAKE&&v->pursuits==1);
    memset(s.fertility,0,sizeof s.fertility);tide_death(b);
    for(int k=1;k<=52;k++){
        s.tick+=HZ;tide_decay();
        if(k==26)CHECK(run.tide.falls==1&&run.tide.fall[0].body.fresh==.5f);
    }
    CHECK(run.tide.falls==0&&habitat_sample(b->x,b->y,0)>0);
    for(int k=0;k<LL_REMAINS+1;k++){s.tick++;tide_death(b);}
    CHECK(run.tide.falls==LL_REMAINS);
}

static void exchange(void){
    ll_init_wild(&run,107);
    s.n=2;night=0;
    Mote *a=s.life,*b=s.life+1;
    a->motor[2]=b->motor[2]=0;
    a->x=100;b->x=124;a->y=b->y=150;
    a->energy=119;b->energy=60;
    memset(s.lights,0,sizeof s.lights);
    s.lights[0]=(Light){112,150,2,s.tick};
    senseGrid();contact(a);
    CHECK(last().kind==LL_SHARE&&last().a==a->id&&last().b==b->id);
    CHECK(last().value==3&&tide_body(a)->gathered==3);
    CHECK(fabsf(tide_body(b)->gathered-(b->energy-60))<.00001f);
    CHECK(a->joins==1&&b->joins==1&&s.joins==1);
    CHECK(a->meals==0&&b->meals==0);
    CHECK(s.lights[0].type==0&&last().x==112&&last().y==150);
    int id=b->id;
    TideBody kept=*tide_body(b);
    // Force an energy loss in the first slot. The survivor, including its
    // credited energy and inherited traits, must move with its identity.
    a->energy=-1;b->think=s.tick+6;
    ll_step(&run,1);ll_view(&run,&picture);
    CHECK(picture.count==1&&picture.actors[0].id==id);
    CHECK(!memcmp(kept.genes,tide_body(s.life)->genes,sizeof kept.genes));
    CHECK(picture.actors[0].gathered==kept.gathered);
    CHECK(picture.numRemains==1&&picture.remains[0].id!=id);
}

static void replay(void){
    // Exercise all three paths with simultaneous world events, then compare
    // the whole native context (including presentation records and ecology).
    ll_init_wild(&run,306);ll_history_init(&run,&notes);
    ll_history_step(&run,&notes,3500);copy=run;mirror=notes;reference=run;
    LL6Key key={0};
    for(int t=3501;t<=5200;t++){
        int previous=notes.total;
        ll_history_step(&run,&notes,1);
        if(t<3532||key.tick)continue;
        for(int i=previous;i<notes.total;i++){
            LLMemory *e=notes.events+i%LL_HISTORY_CAP;
            if(e->type==LL_TAUGHT){
                key=(LL6Key){306,1,notes.epoch,t,e->a,e->b,i+1};break;
            }
        }
    }
    CHECK(key.tick&&ll6_start(&copy,&mirror,&trial,key,LL6_KEEP));
    while(mirror.tick<key.tick+128)CHECK(ll6_step(&copy,&mirror,&trial));
    CHECK(trial.matched==1);
    ll_history_step(&copy,&mirror,5200-mirror.tick);
    ll_step(&reference,1700);
    CHECK(!memcmp(&copy,&run,sizeof run)&&!memcmp(&copy,&reference,sizeof run));
    CHECK(!memcmp(&mirror,&notes,sizeof mirror));
    ll_view(&run,&picture);
    CHECK(picture.numBeats==LL_BEATS);
    for(int i=1;i<picture.numBeats;i++){
        CHECK(picture.beats[i-1].tick<=picture.beats[i].tick&&picture.beats[i].tick<=5200);
    }
    CHECK(ll_valid(&run));
    // Verify a full clock reconstruction, including an interleaved reset
    // through a different world, at a known later checkpoint.
    ll_init_shore(&reference,101);ll_step(&reference,720);
    ll_history_step(&run,&notes,11520-5200);
    ll_init_wild(&reference,306);ll_step(&reference,11520);
    CHECK(!memcmp(&reference,&run,sizeof run));
    CHECK(ll_hash(&run)==1311350874u&&ll_tide_hash(&run)==1385113424u);
}
static void survey(unsigned seed,int duration){
    ll_init_wild(&run,seed);ll_history_init(&run,&notes);
    int totals[9]={0},first[9]={0},direct=0,peak=0,ring=0,maxPursuits=0;
    for(int t=1;t<=duration;t++){
        int at=run.tide.head;
        ll_history_step(&run,&notes,1);
        CHECK(s.n==notes.count);
        if(s.n>peak)peak=s.n;
        if(run.tide.falls>ring)ring=run.tide.falls;
        for(int j=0;j<s.n;j++){
            Mote *a=s.life+j;
            CHECK(notes.people[j].id==a->id);
            TideBody *v=tide_body(a);
            if(v->pursuits>maxPursuits)maxPursuits=v->pursuits;
            if(tide_soft(a))CHECK(a->raids==0&&v->drainer==0&&a->injury==0);
        }
        for(int i=at;i!=run.tide.head;i=(i+1)%LL_BEATS){
            LLBeat e=run.tide.beats[i];
            CHECK(e.tick==t&&e.kind>0&&e.kind<9&&e.value>=0&&e.value<=122);
            totals[e.kind]++;
            if(!first[e.kind])first[e.kind]=t;
            if(e.kind==LL_LOSS&&e.b)direct++;
        }
        if(!(t%(HZ*20)))CHECK(ll_valid(&run));
    }
    CHECK(ll_valid(&run));
    CHECK(totals[LL_BUD]==s.births&&totals[LL_LOSS]==s.deaths);
    CHECK(totals[LL_SHARE]==s.joins&&totals[LL_GIVE]==s.gifts);
    CHECK(totals[LL_TAKE]+totals[LL_PURSUIT]==s.raids);
    printf("%u,%d,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",
           seed,s.tick,ll_hash(&run),ll_tide_hash(&run),s.epoch,s.n,peak,s.record,s.firstLand,
           s.births,s.deaths,totals[LL_FEED],s.joins,s.gifts,s.raids,totals[LL_PURSUIT],maxPursuits,
           direct,totals[LL_SCAVENGE],ring);
    for(int i=1;i<9;i++)printf(",%d",first[i]);
    puts("");fflush(stdout);
}
int main(int argc,char **argv){
    if(argc==1){
        identity();tradeoffs();exchange();replay();
        printf("PASS wild inheritance, newborn membrane, feeding costs, light, pursuit, death and recycling, legacy opening and byte-exact wild replay. Context %zu bytes.\n",sizeof run);
        return 0;
    }
    CHECK(argc==4);
    int minutes=atoi(argv[3]),count=atoi(argv[2]);
    unsigned first=(unsigned)strtoul(argv[1],0,10);
    CHECK(minutes>0&&minutes<=1440&&count>0&&count<=4096);
    puts("seed,tick,hash,tideHash,epoch,population,peak,generation,landing,births,deaths,meals,shared,gifts,drains,pursued,maxPursuedByOne,finalDrains,scavenges,peakRemains,firstMeal,firstPair,firstGift,firstDrain,firstBirth,firstDeath,firstScavenge,firstPursuit");
    for(int i=0;i<count;i++)survey(first+i,minutes*60*HZ);
    return 0;
}
