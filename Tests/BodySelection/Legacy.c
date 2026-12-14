// Short control for the admission reader. No injected traits or changes
// to learning. Keep only observed ages and mature poses.
#include <assert.h>
#include <stdio.h>
#include "../../Bridge/LumenCore.c"
#ifdef NDEBUG
#error Assertions required
#endif

static LLContext sea,twin;
static LLHistory history;
static LLLifeWatch watch;
typedef struct {
    int entry,birth,epoch,parent,gen,pairs,death,band,maturityTick,matureBand,held;
    float reach,power,entryRadius,matureRadius;
    LLShoreBirth traits;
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
            e->birth+maturity(a),0,0,a->reach,a->power,rBody(a),0,e->shore};
        assert(r->traits.version==LL_SHORE_BODY_ABI);
        assert(r->traits.reach==a->reach&&r->traits.power==a->power);
        return 1;
    }
    return 0;
}
static int pose_valid(const LLShoreBody *b){
    const LLShoreGrip *g=&b->grip;
    if(g->pairs<2||g->pairs>LL_SHORE_PAIRS||g->boundPair<0||g->boundPair>g->pairs)return 0;
    if(g->activePair<0||g->activePair>g->pairs||!!g->activePair!=!!g->reed.slot)return 0;
    if(g->activePair&&g->boundPair!=g->activePair)return 0;
    // Neither an older rule nor an inert record provides mechanics.
    if(!b->poseValid)return 1;
    if(b->appliedBias!=(b->scope.rules==LL_RULE_WORKING_SHORE_V2?b->birth.bias:0))return 0;
    int supportPairs=0;
    for(int i=0;i<g->pairs;i++){
        const LLShorePair *p=b->pair+i;
        int supporting=0;
        for(int k=0;k<2;k++){
            float foot=p->support[k],stroke=p->stroke[k];
            int label=p->contact[k];
            if(!(foot>=0&&stroke>=0))return 0;
            if(g->activePair==i+1){
                if(label!=LL_SHORE_GRASP||foot||stroke)return 0;
                continue;
            }
            if(foot>0)supporting=1;
            if(foot>stroke&&label!=LL_SHORE_FOOT)return 0;
            if(stroke>foot&&label!=LL_SHORE_PADDLE)return 0;
            if(foot==stroke&&foot>0&&label!=LL_SHORE_FOOT&&label!=LL_SHORE_PADDLE)return 0;
            if(!foot&&!stroke&&label!=LL_SHORE_NO_CONTACT)return 0;
        }
        supportPairs+=supporting;
    }
    return b->supportCount==supportPairs;
}
static void labels(void){
    // Artificial, independent of whether live mechanics have been enabled.
    LLShoreBody b={0};
    b.scope.rules=LL_RULE_WORKING_SHORE_V2;b.grip.pairs=2;b.poseValid=1;b.supportCount=2;
    for(int i=0;i<2;i++)for(int k=0;k<2;k++){
        b.pair[i].support[k]=i?.05f:.2f;b.pair[i].stroke[k]=i?.2f:.05f;
        b.pair[i].contact[k]=i?LL_SHORE_PADDLE:LL_SHORE_FOOT;
    }
    assert(!b.grip.boundPair&&!b.grip.activePair&&pose_valid(&b));
    b.supportCount=4;assert(!pose_valid(&b));b.supportCount=2;
    b.pair[1].contact[0]=LL_SHORE_FOOT;assert(!pose_valid(&b));
    b.pair[1]=(LLShorePair){0};b.pair[1].contact[0]=b.pair[1].contact[1]=LL_SHORE_GRASP;
    b.grip.reed.slot=4;b.supportCount=1;
    assert(!pose_valid(&b));
    b.grip.boundPair=b.grip.activePair=2;assert(pose_valid(&b));
    b.pair[1].stroke[0]=.25f;assert(!pose_valid(&b));
    puts("PASS unbound hand, support pair count, mixed waterline shares and reciprocal grip");
}
static void observe(void){
    assert(serial==s.serial&&history.count==s.n);
    for(int i=0;i<s.n;i++){
        Mote *a=s.life+i;
        Admission *r=records+a->id;
        assert(!r->death&&history.people[i].id==a->id&&r->epoch==s.epoch);
        assert(r->birth==a->birth&&r->reach==a->reach&&r->power==a->power);
        if(sea.shore.rules&&(r->entry==s.tick||r->maturityTick==s.tick||a->holding)){
            LLShoreBody b;
            assert(ll_shore_body(&sea,a->id,&b)&&b.scope.complete&&b.scope.version==LL_SHORE_BODY_ABI);
            assert(b.scope.rules==sea.shore.rules&&b.scope.seed==sea.seed&&b.scope.epoch==r->epoch&&b.scope.tick==s.tick);
            assert(!memcmp(&r->traits,&b.birth,sizeof b.birth)&&b.grip.id==a->id&&b.grip.birth==r->birth);
            assert(b.grip.pairs==r->pairs&&b.grip.reed.slot==a->holding&&pose_valid(&b));
            if(a->holding)assert(b.grip.activePair&&s.materials.pieces[a->holding-1].owner==a->id);
            if(s.tick==r->birth)assert(!b.growth);
            if(s.tick==r->maturityTick)assert(b.growth==1);
        }
        if(s.tick!=r->maturityTick)continue;
        assert(!r->matureBand);
        r->matureBand=band(a);r->held=a->holding>0;r->matureRadius=rBody(a);
    }
}
static void run(unsigned rules,int end,FILE *people,FILE *states){
    serial=0;
    const int marker=rules==LL_RULE_SHORE_MARKER;
    if(marker)assert(ll_init_rules(&twin,71001,LL_RULE_SHORE_FIXED));
    assert(ll_init_rules(&sea,71001,rules)&&ll_lives_init(&sea,&history,&watch,life,NULL));
    if(marker)assert(!memcmp(&sea,&twin,offsetof(LLContext,shore)));
    observe();
    int exposure=0;
    for(int t=1;t<=end;t++){
        exposure+=s.n;
        if(marker)ll_step(&twin,1);
        assert(ll_lives_step(&sea,&history,1,&watch,life,NULL));
        if(marker){
            // Check every tick, including deaths and birth-slot reuse.
            // Compare the active actors, rest of the world, physiology,
            // bound pairs and light generations. Bias and rule may differ.
            size_t tail=offsetof(World,lights);
            assert(!memcmp(&s,&twin.state,offsetof(World,life)+s.n*sizeof(Mote)));
            assert(!memcmp((byte*)&s+tail,(byte*)&twin.state+tail,sizeof(World)-tail));
            assert(!memcmp(&sea.tide,&twin.tide,sizeof(Tide)));
            assert(!memcmp(sea.shore.pair,twin.shore.pair,sizeof sea.shore.pair));
            assert(!memcmp(sea.shore.generation,twin.shore.generation,sizeof sea.shore.generation));
        }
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
        fprintf(people,"71001,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%d,%.9g,%u,%.9g\n",
            rules,id,p->entry,p->birth,p->epoch,p->parent,p->gen,p->pairs,p->death,p->band,p->maturityTick,
            p->matureBand,p->held,p->reach,p->power,p->entryRadius,p->matureRadius,
            p->traits.hasBias,p->traits.bias,p->traits.mutationKey,p->traits.mutation);
    }
}
int main(void){
    labels();
    FILE *people=NULL,*states=NULL;
    assert(!fopen_s(&people,"Admissions.csv","w")&&!fopen_s(&states,"States.csv","w"));
    fputs("seed,rules,id,entry,birth,epoch,parent,gen,pairs,death,band,maturityTick,matureBand,held,"
          "reach,power,entryRadius,matureRadius,hasBias,bias,mutationKey,mutation\n",people);
    fputs("seed,rules,tick,hash,tideHash,socialHash,ruleHash,bodyHash,lightHash,rng,population,births,deaths,bodyTicks\n",states);
    run(LL_RULE_WILD,9600,people,states);
    run(LL_RULE_WORKING_SHORE_V1,9600,people,states);
    run(LL_RULE_SHORE_FIXED,1920,people,states);
    run(LL_RULE_SHORE_MARKER,1920,people,states);
    run(LL_RULE_WORKING_SHORE_V2,1920,people,states);
    assert(!ferror(people)&&!fclose(people)&&!ferror(states)&&!fclose(states));
    return 0;
}
