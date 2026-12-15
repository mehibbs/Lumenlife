// Read the wild integrator directly. No role, label or target enters a field world.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef NDEBUG
#error This experiment requires assertions
#endif
#define LL_LAB 1
#include "../LumenCore/LumenCore.c"

static LLContext world, pool;
typedef struct {
    int id,parent,gen,epoch,start,end,drains,attacked,chases,hit,paid,children;
    float fang,plate,veil,burst,rot;
    double intake,following;
} Life;
static Life lives[MAX_IDS];
typedef struct { int contact,drain,pursuit; double credited; } Score;
static FILE *out(const char *kind,unsigned seed){
    char file[96]; FILE *fp=NULL;
    sprintf_s(file,sizeof file,"%s-%u.csv",kind,seed);
    assert(!fopen_s(&fp,file,"w")&&fp);
    return fp;
}
static void observe(Mote *a,int start){
    Life *p=&lives[a->id];
    assert(!p->id);
    float *g=tide_body(a)->genes;
    *p=(Life){a->id,a->parent,a->gen,s.epoch,start,0,0,0,0,0,0,0,g[0],g[1],g[2],g[3],g[4]};
    if(a->parent){
        assert(lives[a->parent].epoch==p->epoch);
        lives[a->parent].children++;
    }
}

// A short, isolated open-water test. Only the moving target follows a
// fixed path. The focal animal uses the game's actual senses, noisy policy,
// locomotion, metabolism, contact decision and pursuit detector.
static Score challenge(const Mote *source,const TideBody *body,uint key,int lane,int inherited,int still){
    activeContext=&pool;
    s.n=2;s.tick=1200;s.rng=key;s.logN=0;night=0;
    pool.tide.wild=1;pool.tide.head=pool.tide.count=0;
    Mote *a=s.life,*b=a+1;
    memset(a,0,2*sizeof *a);
    memset(pool.tide.bodies,0,2*sizeof(TideBody));
    memcpy(a->gene,source->gene,sizeof a->gene);
    memcpy(a->calls,source->calls,3*sizeof(float));
    memcpy(a->brain,inherited?source->base:source->brain,sizeof a->brain);
    memcpy(a->hidden,inherited?source->bornHidden:source->hidden,sizeof a->hidden);
    memcpy(a->base,source->base,sizeof a->base);
    memcpy(a->bornHidden,source->bornHidden,sizeof a->bornHidden);
    memcpy(tide_body(a)->genes,body->genes,sizeof body->genes);
    a->id=1;a->x=640;a->y=580;a->energy=60;a->vx=28;
    a->angle=(lane&1?1.f:-1.f)*(.06f+.14f*((lane>>1)%4));
    a->light=b->light=-1;
    b->id=2;b->clan=1;b->energy=75;b->x=a->x+72;b->y=a->y;
    b->vx=(lane&8)?20.f:12.f;b->vy=(lane&1)?-4.f:4.f;
    if(still)b->vx=b->vy=0;
    for(int i=0;i<G;i++)b->gene[i]=.5f;
    for(int i=0;i<TIDE_GENES;i++)tide_body(b)->genes[i]=.5f;
    Score result={0};
    for(int j=0;j<6*HZ;j++){
        s.tick++;senseGrid();signals_step(a);move(a);
        b->x+=b->vx/HZ;b->y+=b->vy/HZ;
        if(d2(a->x,a->y,b->x,b->y)<sq(rBody(a)+rBody(b)+9)){
            result.contact=1;
            meet(a,b);
            // First exchange only. A gift consumes the rest of this attempt.
            if(a->gifts||a->raids)break;
        }
    }
    result.drain=a->raids;result.pursuit=tide_body(a)->pursuits;
    result.credited=tide_body(a)->stolen;
    assert(result.pursuit<=result.drain&&result.drain<=result.contact);
    return result;
}
static void probe(FILE *fp,uint seed,int time,int frozen){
    assert(activeContext==&world);
    int slots[MAX],n=0;
    for(int i=0;i<s.n;i++)if(time-lives[s.life[i].id].start>=60*HZ)slots[n++]=i;
    uint draw=hash(seed^(uint)time);
    int old=lab.freeze;float oldNight=night;
    lab.freeze=1;
    for(int i=0;i<4&&n;i++){
        draw=hash(draw+12345u);int at=draw%n,k=slots[at];slots[at]=slots[--n];
        const Mote *a=&world.state.life[k];const TideBody *body=&world.tide.bodies[k];
        Score total[2]={0},stationary[2]={0};
        int won=0,lost=0;
        for(int j=0;j<16;j++){
            uint key=hash(draw+(uint)(j/2)*0x9e3779b9u);
            Score pair[2];
            for(int b=0;b<2;b++){
                Score q=pair[b]=challenge(a,body,key,j,b,0);
                total[b].contact+=q.contact;total[b].drain+=q.drain;
                total[b].pursuit+=q.pursuit;total[b].credited+=q.credited;
                Score r=challenge(a,body,key,j,b,1);
                assert(!r.pursuit);
                stationary[b].contact+=r.contact;stationary[b].drain+=r.drain;
            }
            won+=pair[0].pursuit>pair[1].pursuit;lost+=pair[0].pursuit<pair[1].pursuit;
        }
        if(frozen)assert(!won&&!lost&&total[0].credited==total[1].credited&&
            total[0].contact==total[1].contact&&total[0].drain==total[1].drain&&
            stationary[0].contact==stationary[1].contact&&stationary[0].drain==stationary[1].drain);
        fprintf(fp,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.8f,%d,%d,%d,%.8f,%d,%d,%d,%d,%d,%d\n",
            seed,frozen,time,a->id,a->gen,body->pursuits,16,total[0].contact,total[0].drain,
            total[0].pursuit,total[0].credited,total[1].contact,total[1].drain,total[1].pursuit,
            total[1].credited,won,lost,stationary[0].contact,stationary[1].contact,
            stationary[0].drain,stationary[1].drain);
    }
    lab.freeze=old;night=oldNight;activeContext=&world;
}
static void run(uint seed,int minutes,int frozen,FILE *field,FILE *life,FILE *links,FILE *test){
    configure(frozen?"frozen":"active");
    ll_init_wild(&world,seed);
    memset(lives,0,sizeof lives);
    for(int i=0;i<s.n;i++)observe(s.life+i,0);
    int ticks=minutes*60*HZ,prior=s.serial;
    long long exposure=0;
    int pursuits=0,paid=0,final=0,ordinary=0,extinct=0;
    double energy=0;
    for(int t=1;t<=ticks;t++){
        exposure+=s.n;int head=world.tide.head;
        assert(s.serial+MAX<MAX_IDS);
        ll_step(&world,1);
        if(s.serial!=prior){
            for(int i=0;i<s.n;i++)if(s.life[i].id>prior)observe(s.life+i,t);
            prior=s.serial;
        }
        if(!s.n&&!extinct)extinct=t;
        for(int i=head;i!=world.tide.head;i=(i+1)%LL_BEATS){
            LLBeat e=world.tide.beats[i];
            Life *a=&lives[e.a],*b=&lives[e.b];
            assert(a->id&&e.tick==t);
            if(e.kind==LL_TAKE||e.kind==LL_PURSUIT){
                assert(b->id&&a->epoch==b->epoch);
                a->drains++;b->attacked++;a->intake+=e.value;
                if(e.kind==LL_PURSUIT){
                    pursuits++;a->chases++;b->hit++;
                    if(e.value>0){paid++;a->paid++;}
                    energy+=e.value;a->following+=e.value;
                }else ordinary++;
                fprintf(links,"%d,%d,%d,%d,%d,%.8f\n",frozen,t,e.a,e.b,e.kind==LL_PURSUIT,e.value);
            }else if(e.kind==LL_LOSS){
                a->end=t;final+=e.b!=0;
            }
        }
        if(t%(5*60*HZ)==0){
            assert(ll_valid(&world));
            probe(test,seed,t,frozen);
        }
        if(t%(30*60*HZ)==0||t==ticks){
            assert(ordinary+pursuits==s.raids);
            fprintf(field,"%u,%d,%d,%d,%d,%d,%d,%d,%lld,%d,%d,%d,%.8f,%d,%d,%u,%u\n",
                seed,frozen,t,s.epoch,s.n,s.record,s.births,s.deaths,exposure,s.raids,pursuits,paid,
                energy,final,extinct,ll_hash(&world),ll_tide_hash(&world));
        }
    }
    assert(ll_valid(&world)&&ordinary+pursuits==s.raids);
    for(int i=1;i<=s.serial;i++){
        const Life *p=lives+i;assert(p->id==i);
        fprintf(life,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.8f,%.8f,%.8f,%.5f,%.5f,%.5f,%.5f,%.5f\n",
            frozen,i,p->parent,p->gen,p->epoch,p->start,p->end,p->children,p->drains,p->attacked,
            p->chases,p->hit,p->paid,p->intake,p->following,lab.byId[i],p->fang,p->plate,p->veil,p->burst,p->rot);
    }
}
int main(int argc,char **argv){
    if(argc==1){
        configure("active");ll_init_wild(&world,306);
        for(int i=1;i<=11520;i++){
            ll_step(&world,1);
            if(i%4800==0){
                FILE *sink=NULL;assert(!fopen_s(&sink,"NUL","w"));
                probe(sink,306,i,0);fclose(sink);
            }
        }
        assert(ll_hash(&world)==1311350874u&&ll_tide_hash(&world)==1385113424u);
        puts("PASS wild seed 306, including two isolated test sessions");
        return 0;
    }
    assert(argc==3);
    unsigned seed=(unsigned)strtoul(argv[1],NULL,10);
    int minutes=atoi(argv[2]);assert(minutes>=30&&minutes<=1440&&minutes%30==0);
    FILE *f=out("field",seed),*p=out("life",seed),*r=out("links",seed),*q=out("test",seed);
    fprintf(f,"seed,frozen,tick,epoch,population,generation,births,deaths,bodyTicks,drains,pursuits,paid,pursuitEnergy,finalDrains,firstEmpty,hash,tideHash\n");
    fprintf(p,"frozen,id,parent,generation,epoch,start,end,children,drains,attacked,pursuits,hit,paid,stolen,pursuitEnergy,otherFood,fang,plate,veil,burst,rot\n");
    fprintf(r,"frozen,tick,a,b,pursuit,energy\n");
    fprintf(q,"seed,frozen,tick,id,generation,priorPursuits,trials,contact,drain,pursuit,energy,birthContact,birthDrain,birthPursuit,birthEnergy,won,lost,stillContact,stillBirthContact,stillDrain,stillBirthDrain\n");
    for(int b=0;b<2;b++)run(seed,minutes,b,f,p,r,q);
    assert(!fclose(f));assert(!fclose(p));assert(!fclose(r));assert(!fclose(q));
    return 0;
}
