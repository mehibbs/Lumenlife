// Use the historical life accounting and specialisation screen unchanged.
// No shore observer or replay branches in this pass. Verify every checkpoint
// against Production.c, which has no lab counters.
#define main historical_main
#include "../Social/Survey.c"
#undef main

static int carrying[MAX_IDS];
static int exposures,turns,quiet,longest,firstEmpty,empty,held,peak,carrier;
static int singles,zeroMeals;
static double intake,gripCost,loadCost;
static int degrees[MAT_MAX];
static int by_energy(const void *x,const void *y){
    float a=*(const float*)x,b=*(const float*)y;
    return (a>b)-(a<b);
}
static void after_tick(int head){
    assert(sea.tide.beats[sea.tide.head].tick!=s.tick);
    if(!s.n){empty++;if(!firstEmpty)firstEmpty=s.tick;}
    quiet=head==sea.tide.head?quiet+1:0;
    if(quiet>longest)longest=quiet;
    for(int i=head;i!=sea.tide.head;i=(i+1)%LL_BEATS){
        const LLBeat *e=sea.tide.beats+i;
        Life *a=lives+e->a;
        assert(e->tick==s.tick&&a->epoch==s.epoch);
        if(e->kind==LL_FEED){
            singles++;zeroMeals+=!e->value;intake+=e->value;
        }else if(e->kind==LL_TAKE||e->kind==LL_PURSUIT){
            assert(lives[e->b].epoch==s.epoch);
            a->stolen+=e->value;
            if(e->kind==LL_PURSUIT){
                a->followed++;a->paid+=e->value>0;lives[e->b].pursued++;
            }
        }else if(e->kind==LL_LOSS){
            assert(!a->end);a->end=s.tick;
        }
    }
    int loaded=0;
    for(int j=0;j<s.n;j++){
        const Mote *a=s.life+j;
        Life *p=lives+a->id;
        assert(p->root&&!p->end);
        if(a->motor[0]>.7f)p->turn=(p->turn>0?p->turn:0)+1;
        else if(a->motor[0]<-.7f)p->turn=(p->turn<0?p->turn:0)-1;
        else p->turn=0;
        turns+=abs(p->turn)>=6*HZ;
        if(!a->holding)continue;
        int i=a->holding-1;
        const LLFrond *r=s.materials.pieces+i;
        assert(r->owner==a->id);
        // Same grip and carry terms as materials_cost. Count retained hauls
        // only. The whole-arm lab.cost includes releases and failed grips too.
        int links=r->born==s.tick?0:degrees[i];
        gripCost+=.011f*sq(mx(0.f,a->grip))/HZ;
        loadCost+=(.028f+.022f*links)/(HZ*(.66f+.58f*a->power));
        held++;loaded++;
        if(++carrying[a->id]>carrying[carrier])carrier=a->id;
    }
    if(loaded>peak)peak=loaded;
}
static void checkpoint(void){
    assert(ll_valid(&sea)&&s.serial-s.deaths==s.n&&!s.handControl&&!s.materials.controls);
    LLShoreHashes h;
    assert(ll_shore_hashes(&sea,&h));
    int families[31]={0},lines=0,total=0,deaths=0,eligible=0,survived=0;
    for(int id=1;id<=s.serial;id++){
        Life p=lives[id];
        assert(p.root>0);
        deaths+=p.end!=0;
        if(!p.end&&p.root<=30){total++;families[p.root]++;}
        if(p.parent&&p.start+MINUTE<=s.tick){
            eligible++;survived+=!p.end||p.end>p.start+MINUTE;
        }
    }
    assert(deaths==s.deaths);
    int squares=0;
    for(int i=1;i<=30;i++){lines+=families[i]>0;squares+=families[i]*families[i];}
    double energy=0;
    float live[MAX]={0};
    for(int i=0;i<s.n;i++){live[i]=s.life[i].energy;energy+=live[i];}
    qsort(live,s.n,sizeof(float),by_energy);
    int last=s.n?s.n-1:0;
    const LLMaterials *m=&s.materials;
    printf("%u,%u,%d,%u,%u,%u,%u,%u,%u,%u,",sea.seed,ll_rules(&sea),s.tick,
        ll_hash(&sea),ll_tide_hash(&sea),ll_social_hash(&sea),h.rules,h.body,h.lights,s.rng);
    printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%d,%d,%d,%d,%d,%d,%d,",
        s.epoch,s.n,s.births,s.deaths,exposures,firstEmpty,empty,longest,lines,
        squares?(double)total*total/squares:0,eligible,survived,turns,occupancy(s.tick),s.gifts,m->firstSite,m->shared);
    printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9g,%.9g,%.9g\n",
        lab.decisions,m->grips,m->placements,held,peak,carrier,carrying[carrier],singles,zeroMeals,
        lab.solo+lab.paired,intake,lab.given,lab.cost+lab.light,lab.light,gripCost,loadCost,energy,
        live[last/10],live[last/2],live[9*last/10]);
}
/* TEST:field-main */
int main(int argc,char **argv){
    assert(argc==3);
    unsigned seed=(unsigned)strtoul(argv[1],NULL,10),rules=(unsigned)strtoul(argv[2],NULL,10);
    assert(seed>=71001&&seed<=71048&&(rules==LL_RULE_WILD||rules==LL_RULE_WORKING_SHORE_V1));
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
    configure("active");
    assert(ll_init_rules(&sea,seed,rules)&&ll_rules(&sea)==rules);
    admitted();
    /* TEST:field-columns */
    puts("seed,rules,tick,hash,tideHash,socialHash,ruleHash,bodyHash,lightHash,rng,"
         "epoch,population,births,deaths,bodyTicks,firstEmpty,emptyTicks,longestQuietTicks,lines,effective,"
         "eligible60,survived60,turnTicks,overlapTicks,gifts,firstSite,shared,decisions,grips,placements,held,"
         "peakHeld,topCarrier,topHeld,singles,zeroMeals,food,singleEnergy,giftEnergy,cost,signalCost,gripCost,loadCost,"
         "energy,energy10,energy50,energy90");
    /* TEST:field-columns-end */
    for(int t=1;t<=DURATION;t++){
        int prior=s.serial,head=sea.tide.head;
        assert(prior+MAX<MAX_IDS);
        exposures+=s.n;
        for(int i=0;i<s.materials.count;i++)degrees[i]=mat_degree(s.materials.pieces+i);
        ll_step(&sea,1);
        assert(t==s.tick);
        if(prior!=s.serial)admitted();
        after_tick(head);
        if(t==2*MINUTE||t==10*MINUTE||t==12*MINUTE||t==DURATION)checkpoint();
    }
    return ferror(stdout)!=0;
}
