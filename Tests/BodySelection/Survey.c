// Advance one seed in all five arms. The existing active research counters
// are banked per arm. No learned state, random draws or outcomes are shared.
#define main old_social_main
#include "../Social/Survey.c"
#undef main
#include "Pose.h"

enum { ARMS=5, PEOPLE=4096 };
static const unsigned rules[ARMS]={LL_RULE_WILD,LL_RULE_WORKING_SHORE_V1,
    LL_RULE_SHORE_FIXED,LL_RULE_SHORE_MARKER,LL_RULE_WORKING_SHORE_V2};
typedef struct {
    Life life;
    LLEntry birth;
    int band,maturityTick,matureBand,held,carrying,ready;
} Individual;
typedef struct {
    LLContext world;
    LLShoreTick step;
    LLLifeWatch watch;
    unsigned char counters[sizeof lab];
    Individual actor[PEOPLE];
    unsigned moved[FOOD];
    int exposure,empty,firstEmpty,quiet,longest,turns,carrier,peak,held,singles,zero;
    double intake,gripCost,loadCost;
    int moves,lights,contested,blocked,unresolved,footprints;
    int gain,loss,both,neither,expired,absent,newEra;
    double distance;
    int freeTicks,ready,picked,misses,nonfront,water,mixed,land,carriedMoves,unbound,freeSamples;
    double slip,tilt,load,propulsion,freeTilt;
} Arm;
static Arm runs[ARMS];
static LLContext copy;
static LLShoreTick next;
static int split[ARMS][ARMS],draw[ARMS][ARMS];
static FILE *field,*family,*divergence;
static int habitat(const Mote *a){
    float h=elevation(a->x,a->y)-coast();
    return h< -24?1:h<=0?2:h<=8?3:h<=32?4:5;
}
static int event(void *user,int t,int id,const LLEntry *entry){
    Arm *r=user;
    assert(id>0&&id<PEOPLE&&t==s.tick);
    Individual *p=r->actor+id;
    if(!entry){
        assert(p->life.root&&!p->life.end);
        p->life.end=t;
        return 1;
    }
    assert(!p->life.root&&entry->parent>=0&&entry->parent<id&&entry->epoch==s.epoch);
    for(int i=0;i<s.n;i++){
        Mote *a=s.life+i;
        if(a->id!=id)continue;
        assert(a->parent==entry->parent&&a->birth==entry->birth&&entry->pairs==legs(a));
        assert(entry->shore.version==LL_SHORE_BODY_ABI&&entry->shore.reach==a->reach&&entry->shore.power==a->power);
        p->birth=*entry;
        p->band=habitat(a);p->maturityTick=a->birth+maturity(a);
        p->life.start=t;p->life.parent=a->parent;p->life.epoch=s.epoch;
        p->life.root=a->parent?r->actor[a->parent].life.root:id;
        assert(p->life.root>0&&r->actor[p->life.root].life.epoch==s.epoch);
        return 1;
    }
    return 0;
}
static size_t used(void){
    // Include every possible new serial this tick. No cohort switch is used.
    assert(s.serial+MAX<PEOPLE&&PEOPLE<MAX_IDS&&!lab.switching);
    return (unsigned char*)(lab.byId+s.serial+MAX+1)-(unsigned char*)&lab;
}
static void init_arm(Arm *r,unsigned seed,unsigned rule){
    configure("active");
    assert(ll_init_rules(&r->world,seed,rule)&&ll_rules(&r->world)==rule);
    assert(ll_lives_init(&r->world,&observer,&r->watch,event,r));
    memcpy(r->counters,&lab,sizeof lab);
}
static void opportunities(Arm *r){
    // Freeze eligibility at the previous completed tick, before this turn,
    // other actors' pickups and replacements. Rebuild only transient bins.
    if(!s.materials.count)return;
    memset(matHead,-1,sizeof matHead);
    for(int i=0;i<s.materials.count;i++){
        const LLFrond *p=s.materials.pieces+i;
        int k=grid(p->x,p->y);
        matNext[i]=matHead[k];matHead[k]=i;
    }
    for(int i=0;i<s.n;i++){
        Mote *a=s.life+i;
        if(a->holding)continue;
        r->freeTicks++;
        int ready;
        if(shore_v2(r->world.shore.rules)){
            ShoreLoadBody b;
            assert(mat_body(a,&b));
            ready=mat_contact(&b,0).reachable;
        }else{
            float x,y;
            ready=mat_nearest(a,6.f+9.f*a->reach,&x,&y)>=0;
        }
        if(ready){r->ready++;r->actor[a->id].ready=s.tick+1;}
    }
}
static void record_pose(Arm *r,Mote *a,Individual *p){
    LLShoreBody b;
    assert(ll_shore_body(&r->world,a->id,&b)&&b.scope.complete&&b.scope.tick==s.tick);
    assert(b.scope.version==LL_SHORE_BODY_ABI&&b.scope.epoch==s.epoch&&b.scope.rules==r->world.shore.rules);
    assert(b.poseValid==shore_v2(b.scope.rules)&&pose_valid(&b));
    assert(!memcmp(&p->birth.shore,&b.birth,sizeof b.birth)&&b.grip.birth==a->birth&&b.grip.pairs==p->birth.pairs);
    assert(b.grip.reed.slot==a->holding&&b.growth>=0&&b.growth<=1);
    if(s.tick==a->birth)assert(!b.growth);
    if(s.tick==p->maturityTick)assert(b.growth==1);
    if(!b.poseValid)return;
    assert(isfinite(b.tilt)&&b.slip>=0&&b.slip<=1&&b.propulsion>0&&b.propulsion<=1);
    float budget=0;
    for(int i=0;i<b.grip.pairs;i++){
        const LLShorePair *pair=b.pair+i;
        budget+=pair->capacity;
        if(i+1!=b.grip.activePair)
            assert(fabsf(pair->support[0]+pair->support[1]+pair->stroke[0]+pair->stroke[1]-pair->capacity)<1e-5f);
    }
    assert(fabsf(budget-1)<1e-5f);
    if(!a->holding){
        r->freeSamples++;r->unbound+=!b.grip.boundPair;r->freeTilt+=fabsf(b.tilt);
        assert(!b.grip.activePair&&!b.load&&b.propulsion==1);
        if(!b.grip.boundPair)assert(!b.grip.handX&&!b.grip.handY);
        return;
    }
    int key=b.grip.activePair;
    assert(key&&key==r->world.shore.pair[slot(a)]&&b.load>0);
    r->nonfront+=key>1;
    float dry=dryArea(a);
    if(!dry)r->water++;else if(dry==1)r->land++;else r->mixed++;
    r->slip+=b.slip;r->tilt+=fabsf(b.tilt);r->propulsion+=b.propulsion;r->load+=b.load;
}
static void exposure(Arm *r,int head,const int *degree){
    assert(r->world.tide.beats[r->world.tide.head].tick!=s.tick);
    if(!s.n){r->empty++;if(!r->firstEmpty)r->firstEmpty=s.tick;}
    r->quiet=head==r->world.tide.head?r->quiet+1:0;
    if(r->longest<r->quiet)r->longest=r->quiet;
    for(int i=head;i!=r->world.tide.head;i=(i+1)%LL_BEATS){
        const LLBeat *e=r->world.tide.beats+i;
        Life *p=&r->actor[e->a].life;
        assert(e->tick==s.tick&&p->epoch==s.epoch);
        if(e->kind==LL_FEED){r->singles++;r->intake+=e->value;r->zero+=!e->value;}
        if(e->kind==LL_TAKE||e->kind==LL_PURSUIT){
            p->stolen+=e->value;
            if(e->kind==LL_PURSUIT){p->paid+=e->value>0;p->followed++;r->actor[e->b].life.pursued++;}
        }
    }
    int count=0;
    for(int i=0;i<s.n;i++){
        Mote *a=s.life+i;
        Individual *p=r->actor+a->id;
        assert(p->life.root&&!p->life.end);
        if(s.tick==p->maturityTick){p->matureBand=habitat(a);p->held=a->holding>0;}
        int turn=p->life.turn;
        p->life.turn=a->motor[0]>.7f?(turn>0?turn+1:1):a->motor[0]<-.7f?(turn<0?turn-1:-1):0;
        r->turns+=abs(p->life.turn)>=6*HZ;
        if(r->world.shore.rules&&(a->holding||s.tick==p->maturityTick||s.tick==p->life.start||a->think==s.tick+6))
            record_pose(r,a,p);
        if(!a->holding)continue;
        int j=a->holding-1;
        const LLFrond *reed=s.materials.pieces+j;
        assert(reed->owner==a->id);
        r->picked+=p->ready==s.tick;
        int links=reed->born==s.tick?0:degree[j];
        r->gripCost+=.011f*sq(mx(0.f,a->grip))/HZ;
        r->loadCost+=(.028f+.022f*links)/(HZ*(.66f+.58f*a->power));
        count++;r->held++;
        if(++p->carrying>r->actor[r->carrier].carrying)r->carrier=a->id;
    }
    if(r->peak<count)r->peak=count;
    if(!r->world.shore.rules)return;
    int retained=0,meals=0;
    byte pushed[MAT_MAX]={0};
    for(int i=head;i!=r->world.tide.head;i=(i+1)%LL_BEATS)meals+=r->world.tide.beats[i].kind==LL_FEED;
    assert(meals==r->step.meals);
    for(int i=0;i<r->step.effects;i++){
        const LLShoreEffect *e=r->step.effect+i;
        assert(e->reed.slot>0&&e->reed.slot<=s.materials.count&&e->pair>0);
        pushed[e->reed.slot-1]=1;
    }
    for(int i=0;i<r->step.hauls;i++){
        const LLShoreHaul *h=r->step.haul+i;
        assert(h->pair>0&&h->pair<=r->actor[h->holder].birth.pairs);
        int j=h->reed.slot-1;
        assert(j>=0&&j<s.materials.count&&h->reed.born==s.materials.pieces[j].born);
        if(h->release!=LL_SHORE_HELD){assert(!pushed[j]);continue;}
        assert(s.materials.pieces[j].owner==h->holder);
        retained++;r->misses+=!pushed[j];
    }
    assert(retained==count);
}
static int cell_at(float x,float y){
    int i=(int)limit(x*(HAB_COLS/(float)W)-.5f,0,HAB_COLS-2);
    int j=(int)limit(y*(HAB_ROWS/(float)H)-.5f,0,HAB_ROWS-2);
    return j*HAB_COLS+i;
}
static void contacts(Arm *r){
    int last=0;
    r->blocked+=r->step.blocked;r->unresolved+=r->step.unresolved;
    for(int j=0;j<r->step.effects;j++){
        const LLShoreEffect *e=r->step.effect+j;
        int i=e->light.slot-1;
        assert(i>=last&&i<FOOD&&e->light.generation&&e->contenders>0);
        assert(s.lights[i].type==1&&s.lights[i].birth==e->light.born&&r->world.shore.generation[i]==e->light.generation);
        assert(s.lights[i].x==e->toX&&s.lights[i].y==e->toY);
        double dx=(double)e->toX-e->fromX,dy=(double)e->toY-e->fromY;
        assert(dx*dx+dy*dy>0&&dx*dx+dy*dy<=4);
        r->moves++;r->lights+=r->moved[i]!=e->light.generation;
        r->contested+=e->contenders>1;r->carriedMoves+=e->pair>1;
        r->footprints+=cell_at(e->fromX,e->fromY)!=cell_at(e->toX,e->toY);
        r->distance+=sqrt(dx*dx+dy*dy);
        r->moved[i]=e->light.generation;last=i+1;
    }
}
static void test_reach(Arm *r,const LLShoreEffect *e){
    int t=r->step.scope.tick;
    if(t+1>=(e->light.born/HZ+87)*HZ){r->expired++;return;}
    copy=r->world;
    assert(ll_shore_undo(&copy,e,t));
    assert(ll_shore_step(&copy,&next)&&next.scope.complete&&next.scope.tick==t+1);
    if(next.scope.epoch!=r->step.scope.epoch){r->newEra++;return;}
    for(int i=0;i<next.mouths;i++){
        const LLShoreMouth *a=next.mouth+i;
        if(a->id!=e->holder)continue;
        int prior=d2(a->x,a->y,e->fromX,e->fromY)<sq(a->radius);
        int now=d2(a->x,a->y,e->toX,e->toY)<sq(a->radius);
        if(now&&prior)r->both++;
        else if(now)r->gain++;
        else if(prior)r->loss++;
        else r->neither++;
        return;
    }
    r->absent++;
}
static int ascending(const void *a,const void *b){
    float x=*(const float*)a,y=*(const float*)b;
    return (x>y)-(x<y);
}
static void checkpoint(Arm *r){
    assert(ll_valid(&r->world)&&s.serial==s.n+s.deaths&&!s.materials.controls&&!s.handControl);
    LLShoreHashes h;
    assert(ll_shore_hashes(&r->world,&h));
    int families[31]={0},total=0,lines=0,squares=0,deaths=0,eligible=0,survived=0;
    for(int id=1;id<=s.serial;id++){
        Life p=r->actor[id].life;
        lives[id]=p; // supply precisely this trajectory to the historical feeding screen
        deaths+=p.end!=0;
        if(!p.end&&p.root<=30){families[p.root]++;total++;}
        if(p.parent&&p.start+MINUTE<=s.tick){
            eligible++;survived+=!p.end||p.end>p.start+MINUTE;
        }
    }
    assert(deaths==s.deaths);
    for(int i=1;i<=30;i++){lines+=families[i]>0;squares+=families[i]*families[i];}
    float values[MAX]={0};double energy=0;
    for(int i=0;i<s.n;i++){values[i]=s.life[i].energy;energy+=values[i];}
    qsort(values,s.n,sizeof(float),ascending);
    const int last=s.n?s.n-1:0;
    const LLMaterials *m=&s.materials;
    fprintf(field,"%u,%u,%d,%u,%u,%u,%u,%u,%u,%u,",r->world.seed,ll_rules(&r->world),s.tick,
        ll_hash(&r->world),ll_tide_hash(&r->world),ll_social_hash(&r->world),h.rules,h.body,h.lights,s.rng);
    fprintf(field,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%d,%d,%d,%d,%d,%d,%d,",
        s.epoch,s.n,s.births,s.deaths,r->exposure,r->firstEmpty,r->empty,r->longest,lines,
        squares?(double)total*total/squares:0,eligible,survived,r->turns,occupancy(s.tick),s.gifts,m->firstSite,m->shared);
    fprintf(field,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9g,%.9g,%.9g,",
        lab.decisions,m->grips,m->placements,r->held,r->peak,r->carrier,r->actor[r->carrier].carrying,r->singles,r->zero,
        lab.solo+lab.paired,r->intake,lab.given,lab.cost+lab.light,lab.light,r->gripCost,r->loadCost,energy,
        values[last/10],values[last/2],values[9*last/10]);
    fprintf(field,"%d,%d,%d,%d,%d,%.9f,%d,%d,%d,%d,%d,%d,%d,%d,%d,",
        r->moves,r->lights,r->contested,r->blocked,r->unresolved,r->distance,r->footprints,
        r->gain,r->loss,r->both,r->neither,r->expired,r->absent,r->newEra,r->step.effects);
    fprintf(field,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9f,%.9f,%.9f,%.9f,%.9f\n",
        r->freeTicks,r->ready,r->picked,r->misses,r->nonfront,r->water,r->mixed,r->land,r->carriedMoves,
        r->freeSamples,r->unbound,r->slip,r->tilt,r->load,r->propulsion,r->freeTilt);
}
static void advance_arm(Arm *r,int t){
    activeContext=&r->world;
    memcpy(&lab,r->counters,used());
    int head=r->world.tide.head,serial=s.serial,deaths=s.deaths;
    int degrees[MAT_MAX]={0};
    r->exposure+=s.n;
    opportunities(r);
    for(int i=0;i<s.materials.count;i++)degrees[i]=mat_degree(s.materials.pieces+i);
    if(r->world.shore.rules){
        assert(ll_shore_step(&r->world,&r->step)&&r->step.scope.complete);
        assert(r->step.scope.tick==t&&r->step.scope.rules==r->world.shore.rules);
    }else ll_step(&r->world,1);
    assert(t==s.tick);
    if(serial!=s.serial||deaths!=s.deaths)assert(ll_lives_change(&r->world,&r->watch,event,r));
    exposure(r,head,degrees);
    contacts(r);
    if(t==1920||t==9600||t==11520||t==DURATION)checkpoint(r);
    // Save counters BEFORE probing copies. The next real step reloads its
    // own bank. Zero the extra new-ID region at each bank expansion.
    size_t size=used();
    memset(lab.byId+s.serial+1,0,MAX*sizeof(double));
    memcpy(r->counters,&lab,size);
    if(t<DURATION)for(int i=0;i<r->step.effects;i++)test_reach(r,r->step.effect+i);
}
static void compare_arms(int t){
    for(int i=0;i<ARMS;i++)for(int j=i+1;j<ARMS;j++){
        const LLContext *a=&runs[i].world,*b=&runs[j].world;
        if(!draw[i][j]&&a->state.rng!=b->state.rng)draw[i][j]=t;
        if(split[i][j])continue;
        const size_t tail=offsetof(World,lights);
        int same=!memcmp(&a->state,&b->state,offsetof(World,life)+a->state.n*sizeof(Mote))&&
            !memcmp((const byte*)&a->state+tail,(const byte*)&b->state+tail,sizeof(World)-tail)&&
            !memcmp(&a->tide,&b->tide,sizeof(Tide));
        if(!t)assert(same);
        if(!same)split[i][j]=t;
        if(i==2&&j==3){
            assert(same&&!memcmp(a->shore.generation,b->shore.generation,sizeof a->shore.generation));
            assert(!memcmp(a->shore.pair,b->shore.pair,sizeof a->shore.pair));
            const LLShoreTick *x=&runs[i].step,*y=&runs[j].step;
            assert(x->hauls==y->hauls&&x->effects==y->effects&&x->meals==y->meals);
            assert(!memcmp(x->haul,y->haul,x->hauls*sizeof *x->haul));
            assert(!memcmp(x->effect,y->effect,x->effects*sizeof *x->effect));
            assert(!memcmp(x->meal,y->meal,x->meals*sizeof *x->meal));
        }
    }
}
static FILE *table(const char *dir,unsigned seed,const char *name,const char *header){
    char path[1024];FILE *out=NULL;
    assert(sprintf_s(path,sizeof path,"%s/%u-%s.csv",dir,seed,name)>0);
    assert(!fopen_s(&out,path,"w")&&out);
    fprintf(out,"%s\n",header);
    return out;
}
int main(int argc,char **argv){
    assert(argc==3);
    const unsigned seed=(unsigned)strtoul(argv[1],NULL,10);
    assert(seed>=71001&&seed<=71048);
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
    field=table(argv[2],seed,"Field","seed,rules,tick,hash,tideHash,socialHash,ruleHash,bodyHash,lightHash,rng,"
        "epoch,population,births,deaths,bodyTicks,firstEmpty,emptyTicks,longestQuietTicks,lines,effective,"
        "eligible60,survived60,turnTicks,overlapTicks,gifts,firstSite,shared,decisions,grips,placements,held,"
        "peakHeld,topCarrier,topHeld,singles,zeroMeals,food,singleEnergy,giftEnergy,cost,signalCost,gripCost,loadCost,"
        "energy,energy10,energy50,energy90,moves,lights,contested,blocked,unresolved,distance,footprints,gain,loss,"
        "both,neither,expired,absent,newEra,censored,freeTicks,ready,picked,noPush,nonfront,water,mixed,land,"
        "nonfrontMoves,freeSamples,unbound,slip,tilt,load,propulsion,freeTilt");
    family=table(argv[2],seed,"Lives","seed,rules,id,entry,birth,epoch,parent,gen,pairs,death,band,maturityTick,"
        "matureBand,held,reach,power,hasBias,bias,mutationKey,mutation,carrying");
    divergence=table(argv[2],seed,"Divergence","seed,control,candidate,firstSplit,firstDraw");
    for(int i=0;i<ARMS;i++)init_arm(runs+i,seed,rules[i]);
    compare_arms(0);
    for(int t=1;t<=DURATION;t++){
        for(int i=0;i<ARMS;i++)advance_arm(runs+i,t);
        compare_arms(t);
    }
    for(int i=0;i<ARMS;i++){
        Arm *r=runs+i;
        for(int j=i+1;j<ARMS;j++)
            fprintf(divergence,"%u,%u,%u,%d,%d\n",seed,rules[i],rules[j],split[i][j],draw[i][j]);
        for(int id=1;id<=r->world.state.serial;id++){
            const Individual *p=r->actor+id;
            const LLEntry *e=&p->birth;
            fprintf(family,"%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%d,%.9g,%u,%.9g,%d\n",
                seed,rules[i],id,p->life.start,e->birth,e->epoch,e->parent,e->gen,e->pairs,p->life.end,
                p->band,p->maturityTick,p->matureBand,p->held,e->shore.reach,e->shore.power,e->shore.hasBias,
                e->shore.bias,e->shore.mutationKey,e->shore.mutation,p->carrying);
        }
    }
    assert(!ferror(field)&&!fclose(field)&&!ferror(family)&&!fclose(family)&&!ferror(divergence)&&!fclose(divergence));
    printf("PASS seed %u all arms and exact marker controls\n",seed);
    return 0;
}
