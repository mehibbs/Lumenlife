// Read completed ticks of the original Working Shore. No rule or learner
// switches, extra draws or player actions. Each output belongs to one seed.
#include <assert.h>
#include <stdio.h>
#include "../../LumenCore/LumenCore.c"
#ifdef NDEBUG
#error This study requires assertions
#endif
static LLContext sea;
static LLShoreTick tick;
static FILE *chances,*hauls,*moves,*meals,*states,*deaths;
typedef struct {
    int id,birth,held,walking,think;
    float x,y,radius,grip,power;
} Actor;
static Actor actor[MAX];
static int count,epoch,degree[MAT_MAX],lightBand[FOOD];
static Light lights0[FOOD];
static unsigned generation[FOOD];
static int nMoves,nMeals,nHeld,nChances,nBlocked,nUnresolved,exposure;
static int band(float x,float y){
    float h=elevation(x,y)-coast();
    return h< -24?1:h<=0?2:h<=8?3:h<=32?4:5;
}
static float gap(const Actor *a,const Light *p){
    return root(d2(a->x,a->y,p->x,p->y))-a->radius;
}
static void chance(const Actor *a,int piece,int i){
    const LLFrond *p=piece?s.materials.pieces+piece-1:NULL;
    const Light *q=lights0+i;
    assert(q->type==1&&generation[i]);
    fprintf(chances,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%u,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
        epoch,s.tick,a->id,a->birth,piece,p?p->born:0,!!a->held,a->held?p->grabTick:0,
        i+1,q->birth,generation[i],lightBand[i],a->walking,a->x,a->y,q->x,q->y,a->radius,gap(a,q),a->grip);
    nChances++;
}
static void before(void){
    epoch=s.epoch;count=s.n;exposure+=count;
    memcpy(lights0,s.lights,sizeof lights0);
    memcpy(generation,sea.shore.generation,sizeof generation);
    int single[FOOD],n=0;
    for(int i=0;i<FOOD;i++)if(lights0[i].type==1){
        single[n++]=i;
        lightBand[i]=band(lights0[i].x,lights0[i].y);
    }
    for(int i=0;i<s.materials.count;i++)degree[i]=mat_degree(s.materials.pieces+i);
    for(int j=0;j<count;j++){
        Mote *a=s.life+j;
        Actor *b=actor+j;
        *b=(Actor){a->id,a->birth,a->holding,a->walking,a->think,a->x,a->y,rBody(a)+7,a->grip,a->power};
        if(!s.materials.count)continue;
        float x,y;mat_hand(a,&x,&y);
        float pickup=6.f+9.f*a->reach;
        int available=0;
        for(int k=0;k<s.materials.count;k++){
            const LLFrond *p=s.materials.pieces+k;
            if(a->holding){
                if(k+1!=a->holding)continue;
                assert(p->owner==a->id);
            }else if(p->owner||d2(x,y,p->x,p->y)>sq(pickup+p->half)||
                     mat_separation(x,y,p)>=sq(pickup))continue;
            available++;
            for(int u=0;u<n;u++){
                const Light *q=lights0+single[u];
                const float reach=14+.5f*p->width;
                if(d2(q->x,q->y,p->x,p->y)<=sq(reach+p->half)&&mat_separation(q->x,q->y,p)<=sq(reach))
                    chance(b,k+1,single[u]);
            }
        }
        // Keep close, empty-handed approaches separate from shaft opportunities.
        if(!available)for(int u=0;u<n;u++){
            const Light *q=lights0+single[u];
            if(d2(a->x,a->y,q->x,q->y)<=sq(b->radius+14))chance(b,0,single[u]);
        }
    }
}
static const Actor *prior_actor(int id){
    for(int i=0;i<count;i++)if(actor[i].id==id)return actor+i;
    return NULL;
}
static Mote *current(int id){
    for(int i=0;i<s.n;i++)if(s.life[i].id==id)return s.life+i;
    return NULL;
}
static int prior_light(LLShoreLight key){
    const int i=key.slot-1;
    return i>=0&&i<FOOD&&lights0[i].type==1&&key.born==lights0[i].birth&&generation[i]==key.generation;
}
static void after(int oldHead){
    assert(tick.scope.complete&&tick.scope.tick==s.tick&&tick.scope.rules==100&&tick.scope.epoch==s.epoch);
    nMoves+=tick.effects;nBlocked+=tick.blocked;nUnresolved+=tick.unresolved;nMeals+=tick.meals;
    for(int i=0;i<tick.meals;i++){
        const LLShoreMeal *m=tick.meal+i;
        fprintf(meals,"%d,%d,%d,%d,%u,%d,%.9g,%.9g,%.9g\n",s.epoch,s.tick,m->light.slot,m->light.born,
            m->light.generation,m->eater,m->x,m->y,m->absorbed);
    }
    assert(sea.tide.beats[sea.tide.head].tick!=s.tick);
    for(int i=oldHead;i!=sea.tide.head;i=(i+1)%LL_BEATS){
        const LLBeat *b=sea.tide.beats+i;
        if(b->kind==LL_LOSS)fprintf(deaths,"%d,%d,%d\n",s.epoch,s.tick,b->a);
    }
    for(int k=0;k<tick.hauls;k++){
        const LLShoreHaul *h=tick.haul+k;
        int j=h->reed.slot-1;
        const LLFrond *p=s.materials.pieces+j;
        const Actor *a=prior_actor(h->holder);
        const Mote *b=current(h->holder);
        assert(h->pair==1&&p->born==h->reed.born&&p->grabTick<=s.tick);
        int known=!!b||(a&&a->think>s.tick);
        float pressure=b?b->grip:known?a->grip:0;
        float power=b?b->power:a?a->power:0;
        int links=h->reed.born==s.tick?0:degree[j];
        float grip=.011f*sq(mx(0,pressure))/HZ;
        float carry=(.028f+.022f*links)/(HZ*(.66f+.58f*power));
        if(h->release==LL_SHORE_HELD){assert(b&&b->holding==j+1&&p->owner==h->holder);nHeld++;}
        else assert(!p->owner);
        fprintf(hauls,"%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
            s.epoch,s.tick,h->holder,j+1,h->reed.born,p->grabTick,h->release,known,
            pressure,grip,carry,h->before.x,h->before.y,h->before.angle,h->after.x,h->after.y,h->after.angle);
    }
    for(int k=0;k<tick.effects;k++){
        const LLShoreEffect *e=tick.effect+k;
        const Actor *a=prior_actor(e->holder);
        const LLFrond *p=s.materials.pieces+e->reed.slot-1;
        int valid=a&&epoch==s.epoch&&prior_light(e->light);
        const int i=e->light.slot-1;
        const Light *q=lights0+i;
        if(valid)assert(q->x==e->fromX&&q->y==e->fromY);
        assert(e->pair==1&&p->owner==e->holder&&p->born==e->reed.born);
        fprintf(moves,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%u,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
            s.epoch,s.tick,e->holder,a?a->birth:0,e->reed.slot,e->reed.born,p->grabTick,
            e->revision,i+1,e->light.born,e->light.generation,valid,valid?lightBand[i]:0,
            a?a->walking:0,e->contenders,a?a->x:0,a?a->y:0,e->fromX,e->fromY,e->toX,e->toY,
            a?a->radius:0,valid?gap(a,q):0);
    }
}
static FILE *table(unsigned seed,const char *name,const char *labels){
    char path[64];FILE *f=NULL;
    assert(sprintf_s(path,sizeof path,"%u-%s.csv",seed,name)>0);
    assert(!fopen_s(&f,path,"w")&&f);
    fprintf(f,"%s\n",labels);
    return f;
}
static void observe(unsigned seed){
    assert(ll_init_rules(&sea,seed,LL_RULE_WORKING_SHORE_V1));
    nMoves=nHeld=nMeals=nChances=nBlocked=nUnresolved=exposure=0;
    states=table(seed,"States","seed,tick,hash,tideHash,socialHash,ruleHash,bodyHash,lightHash,rng,bodyTicks,held,singles,moves,blocked,unresolved,chances");
    chances=table(seed,"Chances","epoch,start,holder,actorBirth,reed,born,held,grab,light,birth,generation,band,walking,hx,hy,x,y,radius,gap,pressure");
    hauls=table(seed,"Hauls","epoch,tick,holder,reed,born,grab,release,known,pressure,grip,carry,x0,y0,a0,x1,y1,a1");
    meals=table(seed,"Meals","epoch,tick,light,birth,generation,eater,x,y,absorbed");
    moves=table(seed,"Moves","epoch,tick,holder,actorBirth,reed,born,grab,revision,light,birth,generation,valid,band,walking,contenders,hx,hy,x0,y0,x1,y1,radius,gap");
    deaths=table(seed,"Deaths","epoch,tick,actor");
    for(int t=1;t<=28800;t++){
        before();
        int head=sea.tide.head;
        assert(ll_shore_step(&sea,&tick));
        after(head);
        if(t==1920||t==9600||t==11520||t==28800){
            LLShoreHashes h;
            assert(ll_valid(&sea)&&ll_shore_hashes(&sea,&h));
            fprintf(states,"%u,%d,%u,%u,%u,%u,%u,%u,%u,%d,%d,%d,%d,%d,%d,%d\n",
                seed,t,ll_hash(&sea),ll_tide_hash(&sea),ll_social_hash(&sea),h.rules,h.body,h.lights,s.rng,
                exposure,nHeld,nMeals,nMoves,nBlocked,nUnresolved,nChances);
        }
    }
    FILE *files[]={states,chances,hauls,meals,moves,deaths};
    for(int k=0;k<6;k++)assert(!ferror(files[k])&&!fclose(files[k]));
    printf("PASS rule 100 sea %u, %d moves, %d meals, %d opportunities\n",seed,nMoves,nMeals,nChances);
    fflush(stdout);
}
int main(int argc,char **argv){
    assert(argc==2);
    if(!strcmp(argv[1],"Fixtures")){
        lights0[0]=(Light){10,10,1,0};generation[0]=1;
        assert(prior_light((LLShoreLight){1,0,1}));
        assert(!prior_light((LLShoreLight){1,0,2})&&!prior_light((LLShoreLight){2,0,1}));
        lights0[0].type=2;assert(!prior_light((LLShoreLight){1,0,1}));
        puts("PASS same-slot replacement and pearl exclusion");return 0;
    }
    assert(!strcmp(argv[1],"Pilot"));
    observe(709);
    for(unsigned seed=71001;seed<=71004;seed++)observe(seed);
    return 0;
}
