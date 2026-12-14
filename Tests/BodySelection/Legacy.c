// Short control for the admission reader. No allocation, injected traits or
// experimental learning switches. Keep only observed ages and mature poses.
#include <assert.h>
#include <stdio.h>
#include "../../Bridge/LumenCore.c"
#ifdef NDEBUG
#error Assertions required
#endif

static LLContext sea;
static LLHistory history;
static LLLifeWatch watch;
typedef struct {
    int entry,birth,epoch,parent,gen,pairs,death,band,maturityTick,matureBand,held;
    float reach,power,entryRadius,matureRadius;
} Admission;
static Admission records[1024];
static int serial;

static int band(const Mote *a){
    float h=elevation(a->x,a->y)-coast();
    return h< -24?1:h<=0?2:h<=8?3:h<=32?4:5;
}
static int life(void *user,int tick,int id,const LLEntry *e){
    (void)user;
    assert(tick==s.tick&&id>0&&id<1024);
    Admission *r=records+id;
    if(!e){
        assert(id<=serial&&!r->death&&tick>r->entry);
        r->death=tick;
        return 1;
    }
    assert(id==serial+1);
    serial=id;
    for(int i=0;i<s.n;i++){
        Mote *a=s.life+i;
        if(a->id!=id)continue;
        assert(a->parent==e->parent&&a->birth==e->birth&&a->gen==e->gen);
        assert(e->epoch==s.epoch&&e->pairs==legs(a)&&!memcmp(a->gene,e->gene,sizeof e->gene));
        if(a->parent){
            assert(a->parent>0&&a->parent<id&&tick==a->birth);
            const Admission *p=records+a->parent;
            assert(p->epoch==s.epoch&&!p->death&&p->gen+1==e->gen);
            assert(a->originReach==p->reach&&a->originPower==p->power);
        }
        *r=(Admission){tick,e->birth,e->epoch,e->parent,e->gen,e->pairs,0,band(a),
            e->birth+maturity(a),0,0,a->reach,a->power,rBody(a),0};
        return 1;
    }
    return 0;
}
static void observe(void){
    assert(serial==s.serial&&history.count==s.n);
    for(int i=0;i<s.n;i++){
        Mote *a=s.life+i;
        Admission *r=records+a->id;
        assert(!r->death&&history.people[i].id==a->id&&r->epoch==s.epoch);
        assert(r->birth==a->birth&&r->reach==a->reach&&r->power==a->power);
        if(s.tick!=r->maturityTick)continue;
        assert(!r->matureBand);
        r->matureBand=band(a);r->held=a->holding>0;r->matureRadius=rBody(a);
    }
}
static void run(unsigned rules,FILE *people,FILE *states){
    serial=0;
    assert(ll_init_rules(&sea,71001,rules)&&ll_lives_init(&sea,&history,&watch,life,NULL));
    observe();
    int exposure=0;
    for(int t=1;t<=9600;t++){
        exposure+=s.n;
        assert(ll_lives_step(&sea,&history,1,&watch,life,NULL));
        observe();
        if(t==1920||t==9600){
            LLShoreHashes h;
            assert(ll_valid(&sea)&&ll_rules(&sea)==rules&&ll_shore_hashes(&sea,&h));
            fprintf(states,"71001,%u,%d,%u,%u,%u,%u,%u,%u,%u,%d,%d,%d,%d\n",
                rules,t,ll_hash(&sea),ll_tide_hash(&sea),ll_social_hash(&sea),h.rules,h.body,h.lights,
                s.rng,s.n,s.births,s.deaths,exposure);
        }
    }
    for(int id=1;id<=serial;id++){
        const Admission *p=records+id;
        fprintf(people,"71001,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g\n",
            rules,id,p->entry,p->birth,p->epoch,p->parent,p->gen,p->pairs,p->death,p->band,p->maturityTick,
            p->matureBand,p->held,p->reach,p->power,p->entryRadius,p->matureRadius);
    }
}
int main(void){
    FILE *people=NULL,*states=NULL;
    assert(!fopen_s(&people,"Admissions.csv","w")&&!fopen_s(&states,"States.csv","w"));
    fputs("seed,rules,id,entry,birth,epoch,parent,gen,pairs,death,band,maturityTick,matureBand,held,reach,power,entryRadius,matureRadius\n",people);
    fputs("seed,rules,tick,hash,tideHash,socialHash,ruleHash,bodyHash,lightHash,rng,population,births,deaths,bodyTicks\n",states);
    run(LL_RULE_WILD,people,states);
    run(LL_RULE_WORKING_SHORE_V1,people,states);
    assert(!ferror(people)&&!fclose(people)&&!ferror(states)&&!fclose(states));
    return 0;
}
