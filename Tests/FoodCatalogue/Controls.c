// Serial, short comparisons. The old beat ring includes a consumed light
// even when the animal could keep none of its energy.
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "LumenCore.c"
#ifdef NDEBUG
#error These fixtures require assertions
#endif

__declspec(dllimport) int reference_begin(void *ctx,unsigned bytes,unsigned seed,unsigned rules);
__declspec(dllimport) void reference_step(void *ctx);

static LLContext plain,observed;
static LLShoreTick frame;
static FILE *trace;

static void closes(const Account *a,int stock){
    assert(a->arrivals==stock+a->removed[EATEN]+a->removed[BLIGHTED]+a->removed[EXPIRED]);
    assert(fabs(a->offered-a->absorbed-a->saturation)<.000001*(1+a->removed[EATEN]));
    assert(fabs(a->ceiling-a->offered-a->unconverted)<.000001*(1+a->removed[EATEN]));
}

static void inventory(void){
    if(!audit.run){
        static const FoodWatch empty={0};
        assert(!memcmp(&audit,&empty,sizeof audit));
        return;
    }
    int stock[3]={0},held[LL_FOOD_CAP]={0};
    for(int i=0;i<FOOD;i++){
        int type=s.lights[i].type;
        stock[type]++;
        if(activeContext->shore.rules)assert(audit.generation[i]==activeContext->shore.generation[i]);
        if(type==1){
            const LLFoodItem *p=live_item(i);
            assert(p->tag.era<=(unsigned)s.epoch&&p->born<=(unsigned)s.tick);
            held[source_account(p->tag.source)-audit.bySource]++;
        }else assert(!audit.tag[i].era&&!audit.origin[i].world.version);
    }
    for(int i=0;i<MAX;i++){
        assert(audit.actor[i]==(i<s.n?s.life[i].id:0));
        assert(audit.marker[i]>=-8&&audit.marker[i]<=8);
        if(i>=s.n||!audit.mark)assert(!audit.marker[i]);
    }
    for(int k=1;k<=2;k++){
        assert(audit.attempts[k]>=audit.allocated[k]);
        assert(audit.allocated[k]==stock[k]+audit.removed[k][EATEN]+
               audit.removed[k][BLIGHTED]+audit.removed[k][EXPIRED]);
    }
    for(int i=0;i<audit.book.table.sources;i++)closes(audit.bySource+i,held[i]);
    closes(&audit.all,stock[1]);
}

static void report(const char *arm,unsigned source,const Account *a){
    int stock=a->arrivals-a->removed[EXPIRED]-a->removed[BLIGHTED]-a->removed[EATEN];
    int componentA=source?audit.incomingA[a-audit.bySource]:audit.totalA;
    int componentB=a->arrivals*LL_FOOD_ONE-componentA;
    assert(componentA>=0&&componentB>=0);
    // Failed placements do not have a source. Only whole-supply rows can
    // include attempts, failures and the unchanged paired-light input.
    fprintf(trace,"%s,%u,%u,%d,%u,",arm,audit.book.world.seed,audit.book.world.rules,s.tick,source);
    if(!source)fprintf(trace,"%d,%d,%d,",audit.attempts[1],audit.attempts[1]-audit.allocated[1],audit.allocated[2]);
    else fprintf(trace,",,,");
    fprintf(trace,"%d,%.3f,%.3f,%d,%d,%d,%d,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f\n",
        a->arrivals,componentA/1000.,componentB/1000.,a->removed[EXPIRED],a->removed[BLIGHTED],a->removed[EATEN],stock,
        a->gross,a->base,a->ceiling,a->offered,a->absorbed,a->saturation,a->unconverted,a->debit);
}
static void budget(const char *arm){
    inventory();
    report(arm,0,&audit.all);
    for(int j=0;j<audit.book.table.sources;j++)
        report(arm,audit.book.table.source[j].id,audit.bySource+j);
}

static void parity(FILE *out,unsigned rules,int ticks,const char *arm,const LLFoodCatalogue *table,int mark){
    static unsigned run=0;
    const unsigned seed=71001;
    start_watch(seed,rules,table,++run,mark);
    assert(reference_begin(&plain,sizeof plain,seed,rules));
    assert(ll_init_rules(&observed,seed,rules)&&!memcmp(&observed,&plain,sizeof plain));
    if(table)assert(audit.allocated[1]==51&&audit.allocated[2]==7);
    inventory();
    double total=0;
    int singles=0,zero=0;
    for(int tick=1;tick<=ticks;tick++){
        audit.count=0;
        int head=plain.tide.head;
        reference_step(&plain);
        if(observed.shore.rules){
            assert(ll_shore_step(&observed,&frame)&&frame.scope.complete&&frame.scope.tick==tick);
        }else ll_step(&observed,1);
        assert(plain.state.tick==tick&&plain.state.rng==s.rng);
        assert(!memcmp(&observed,&plain,sizeof plain));
        inventory();
        assert(plain.tide.beats[plain.tide.head].tick!=tick); // no unobserved lap
        int found=0;
        for(int j=head;j!=plain.tide.head;j=(j+1)%LL_BEATS){
            const LLBeat *b=plain.tide.beats+j;
            assert(b->tick==tick);
            if(b->kind!=LL_FEED)continue;
            assert(b->value>=0);
            if(table){
                assert(found<audit.count);
                const LLFoodMeal *m=audit.meal+found;
                assert(m->contact.tick==tick&&m->contact.actor==b->a&&m->contact.era==s.epoch);
                assert(m->x==b->x&&m->y==b->y&&m->energy.absorbed==b->value);
            }
            if(observed.shore.rules){
                assert(found<frame.meals);
                const LLShoreMeal *m=frame.meal+found;
                assert(m->eater==b->a&&m->absorbed==b->value&&m->x==b->x&&m->y==b->y);
                if(table){
                    const LLFoodItem *p=&audit.meal[found].item;
                    assert(p->slot==m->light.slot&&p->born==m->light.born&&p->generation==m->light.generation);
                }
            }
            found++;singles++;zero+=b->value==0;total+=b->value;
        }
        if(observed.shore.rules)assert(found==frame.meals);
        if(table)assert(found==audit.count);
    }
    LLShoreHashes h;
    assert(ll_valid(&observed)&&ll_rules(&observed)==rules&&ll_shore_hashes(&observed,&h));
    if(table){
        assert(audit.all.absorbed==total&&audit.zero==zero&&audit.all.removed[EATEN]==singles);
        assert(audit.mutations==(mark?s.births:0));
        if(wild_sea())assert(audit.decisions&&audit.hidden);
        budget(arm);
    }
    if(out)fprintf(out,"%u,%u,%d,%u,%u,%u,%u,%u,%u,%u,%d,%d,%.9f\n",
        seed,rules,ticks,ll_hash(&observed),ll_tide_hash(&observed),ll_social_hash(&observed),
        h.rules,h.body,h.lights,s.rng,singles,zero,total);
    printf("PASS %s sea %u rule %u through tick %d, %d paid singles, %d zero, %.9f absorbed\n",
        arm,seed,rules,ticks,singles-zero,zero,total);
}

#include "Cases.h"

int main(void){
    FILE *out=NULL;
    assert(!fopen_s(&out,"Historical.csv","w"));
    assert(!fopen_s(&trace,"Budget.csv","w"));
    fprintf(trace,"arm,seed,rules,tick,source,attempts,failed,pearls,arrived,incomingA,incomingB,expired,blighted,consumed,stock,"
        "gross,base,ceiling,offered,absorbed,saturation,unconverted,habitatDebit\n");
    fprintf(out,"seed,rules,tick,hash,tideHash,socialHash,ruleHash,bodyHash,lightHash,rng,singles,zeroMeals,singleEnergy\n");
    const unsigned rules[]={1,2,3,4,100,101};
    for(int j=0;j<6;j++)parity(out,rules[j],1920,"third",&three,0);
    assert(!fclose(out));
    LLFoodCatalogue identical=mixed,reversed=mixed;
    identical.profile[0].partA=identical.profile[1].partA=500;
    reversed.profile[0].partA=100;reversed.profile[1].partA=900;
    parity(NULL,100,1920,"disabled",NULL,0);
    parity(NULL,100,1920,"single",&single,0);
    Account fixed=audit.all;
    unsigned schedule=audit.schedule;
    parity(NULL,100,1920,"hidden",&identical,0);
    assert(!memcmp(&fixed,&audit.all,sizeof fixed)&&audit.schedule==schedule);
    assert(audit.totalA==fixed.arrivals*500);
    unsigned labels=audit.labels;
    parity(NULL,100,1920,"balanced",&mixed,0);
    assert(!memcmp(&fixed,&audit.all,sizeof fixed)&&audit.schedule==schedule&&audit.labels==labels);
    unsigned catalogue=audit.book.world.catalogue;
    int initialA=audit.totalA;
    parity(NULL,100,1920,"marker",&mixed,1);
    assert(audit.mutations>0&&!memcmp(&fixed,&audit.all,sizeof fixed)&&audit.schedule==schedule&&audit.labels==labels);
    assert(audit.book.world.catalogue==catalogue&&audit.totalA==initialA);
    parity(NULL,100,1920,"reversed",&reversed,0);
    assert(!memcmp(&fixed,&audit.all,sizeof fixed)&&audit.schedule==schedule&&audit.labels==labels);
    assert(audit.book.world.catalogue!=catalogue&&initialA!=audit.totalA&&initialA+audit.totalA==fixed.arrivals*1000);
    printf("PASS schedule %u, labels %u, A/B arrival fractions total %.3f/%.3f lights and reverse\n",
        schedule,labels,initialA/1000.,audit.totalA/1000.);
    supply_cases();
    contact_cases();
    sweep_case();
    archive_case();
    assert(!fclose(trace));
    return 0;
}
