// Same-site comparison. Keep the observed food inputs in each branch.
// Leave movement, carrying costs, wear, links and the learner enabled.
#define main historical_main
#include "../Homes/Homes.c"
#undef main
enum { LIVE, RECORD, REPEAT, WILD_ONLY, FOOD_ONLY };
enum { LIMIT=120*HZ, MAX_LIGHTS=2*LIMIT, SITES=32 };
typedef struct {int id,epoch,tick;float x,y;} Target;
typedef struct {int ticks,occupied,inputs,local,pearls,matched;double gain;} Outcome;
static int mode,cursor,length,failed;
static Target site;
static LLContext original,copy;
static Light tape[MAX_LIGHTS];
static FILE *results;

static int local(float x,float y){return d2(x,y,site.x,site.y)<=sq(96.f);}
static int suppress(Mote *a,LLFrond *p){
    if(mode<WILD_ONLY || !local(a->x,a->y))return 0;
    return mode==FOOD_ONLY || p->grabTick || p->maker || mat_degree(p);
}
static void supply(Light *l){
    if(mode==LIVE)return;
    if(mode==RECORD){
        assert(length<MAX_LIGHTS);
        tape[length++]=*l;
    }else if(cursor>=length||tape[cursor].birth!=s.tick)failed=1;
    else *l=tape[cursor++];
}

static Outcome run_copy(int variant,int end){
    mode=variant;cursor=failed=0;
    copy=world;
    Outcome o={0};
    for(int k=site.tick+1;k<=end;k++){
        int head=copy.tide.head;
        ll_step(&copy,1);
        if(s.epoch!=site.epoch){failed=1;break;}
        if(mode!=RECORD&&cursor<length&&tape[cursor].birth<=k)failed=1;
        int n=0;
        for(int i=0;i<s.n;i++)n+=local(s.life[i].x,s.life[i].y);
        o.ticks+=n;o.occupied+=n>0;
        for(int i=head;i!=copy.tide.head;i=(i+1)%LL_BEATS){
            LLBeat e=copy.tide.beats[i];
            if((e.kind==LL_SHARE||e.kind==LL_FEED)&&local(e.x,e.y))o.gain+=e.value;
        }
    }
    assert(ll_valid(&copy));
    o.inputs=mode==RECORD?length:cursor;
    for(int i=0;i<o.inputs;i++)if(local(tape[i].x,tape[i].y)){
        o.local++;o.pearls+=tape[i].type==2;
    }
    o.matched=!failed&&o.inputs==length;
    activeContext=&world;
    return o;
}
static void contrast(Target t){
    site=t;length=0;
    assert(s.epoch==site.epoch&&site.tick==s.tick);
    int end=s.tick+LIMIT>28800?28800:s.tick+LIMIT;
    Outcome factual=run_copy(RECORD,end);
    original=copy;
    for(int k=REPEAT;k<=FOOD_ONLY;k++){
        Outcome o=run_copy(k,end);
        if(k==REPEAT)assert(!memcmp(&original,&copy,sizeof copy)&&o.ticks==factual.ticks&&o.gain==factual.gain);
        fprintf(results,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%d,%d,%u,%u,%u\n",site.id,site.epoch,
            site.tick,end,k-REPEAT,o.matched,o.inputs,o.local,o.pearls,o.ticks,o.occupied,o.gain,
            copy.state.n,copy.state.deaths,ll_hash(&copy),ll_tide_hash(&copy),ll_social_hash(&copy));
    }
    mode=LIVE;
}
int main(int argc,char **argv){
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
    assert(argc==3);
    int seed=atoi(argv[1]),social=atoi(argv[2]),n;
    assert(seed>=71001&&seed<=71048&&(social==0||social==1));
    Target sites[SITES];
    char file[64];
    sprintf_s(file,sizeof file,"enrol-%d-%d.txt",seed,social);
    FILE *input=NULL;
    assert(!fopen_s(&input,file,"r")&&input);
    assert(fscanf_s(input,"%d",&n)==1&&n>=0&&n<=SITES);
    for(int i=0;i<n;i++){
        Target *t=sites+i;
        int start;
        assert(fscanf_s(input,"%d%d%d%d%f%f",&t->id,&t->epoch,&start,&t->tick,&t->x,&t->y)==6);
        assert(t->id==i+1&&start<=t->tick&&t->tick<=28800);
    }
    assert(!fclose(input));
    if(social)ll_init_social(&world,seed);else ll_init_wild(&world,seed);
    const char *tag=social?"1":"0";
    results=report("supply",seed,tag,"site,epoch,enrol,end,mode,matched,inputs,local,pearls,ticks,occupied,gain,population,deaths,hash,tideHash,socialHash");
    plain=report("end",seed,tag,"tick,hash,tideHash,socialHash");
    for(int k=1;k<=28800;k++){
        ll_step(&world,1);
        for(int i=0;i<n;i++)if(k==sites[i].tick)contrast(sites[i]);
    }
    assert(ll_valid(&world));
    fprintf(plain,"%d,%u,%u,%u\n",s.tick,ll_hash(&world),ll_tide_hash(&world),ll_social_hash(&world));
    assert(!ferror(results)&&!ferror(plain)&&!fclose(results)&&!fclose(plain));
    return 0;
}
