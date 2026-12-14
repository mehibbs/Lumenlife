// The observed rule 112 trajectory supplies every pair. A second pass
// reaches the input by raw steps, without taking nutrition receipts.
static LLContext observed,input[2],result[2];
typedef void (*Step)(void *,int);
static void empty(void *ctx,int ticks){(void)ctx;(void)ticks;}

// Keep the same address and working-data prefetch for the two rules.
// Copying, touching cache lines and comparing all bytes are outside QPC.
__declspec(noinline) static long long sample(Step step,int arm){
    work.ctx=input[arm];
    volatile const byte *bytes=(const byte*)&work.ctx;
    size_t occupied=offsetof(World,life)+work.ctx.state.n*sizeof(Mote);
    for(size_t i=0;i<occupied;i+=64)(void)bytes[i];
    for(size_t i=offsetof(World,lights);i<sizeof work.ctx;i+=64)(void)bytes[i];
    long long begin=mark();
    step(&work.ctx,1);
    long long elapsed=mark()-begin;
    const LLContext *expected=step==empty?input+arm:result+arm;
    assert(!memcmp(&work.ctx,expected,sizeof work.ctx));
    return elapsed;
}

static void project(void){
    assert(ll_valid(input+1)&&ll_rules(input+1)==LL_RULE_TASTE);
    input[0]=input[1];
    input[0].shore.rules=LL_RULE_BLUEPRINT;
    input[0].blueprint.rules=LL_RULE_BLUEPRINT;
    // The taste block occupies otherwise inactive social storage. Never
    // interpret a disabled member of that union as a live social body.
    memset(&input[0].social,0,sizeof input[0].social);
    assert(ll_valid(input)&&ll_rules(input)==LL_RULE_BLUEPRINT);
    unsigned disabled;
    assert(ll_taste_hash(input,&disabled)&&!disabled);
    assert(!memcmp(input,input+1,offsetof(LLContext,social)));
    assert(input[0].social.enabled==input[1].social.enabled);
    const size_t pair=offsetof(LLContext,shore)+offsetof(ShoreState,pair);
    const size_t rule=offsetof(LLContext,blueprint)+offsetof(BlueprintState,rules);
    assert(!memcmp((const byte*)input+pair,(const byte*)(input+1)+pair,rule-pair));
    assert(!memcmp(input[0].blueprint.gene,input[1].blueprint.gene,sizeof input[0].blueprint.gene));
}

static void matched_step(int kind,int index,int changed,int smoke){
    project();
    const LLContext *p=input+1;
    const int tick=p->state.tick;
    unsigned taste;
    assert(ll_taste_hash(p,&taste)&&taste==checksum(&p->social.taste,sizeof(TasteState)));
    unsigned frameHash=read_frame(p);
    for(int arm=0;arm<2;arm++){
        result[arm]=input[arm];
        ll_step(result+arm,1);
        assert(ll_valid(result+arm)&&result[arm].state.tick==tick+1);
    }
    assert(!memcmp(&observed,result+1,sizeof observed));
    if(!changed)assert(!memcmp(result,result+1,offsetof(LLContext,social)));
    unsigned physical=ll_hash(p);
    assert(physical==ll_hash(input));
    unsigned worldA=ll_hash(result),worldB=ll_hash(result+1);
    unsigned afterA=checksum(result,sizeof *result),afterB=checksum(result+1,sizeof *result);
    Step raw=candidate112()->raw;
    for(int round=0;round<=(smoke?2:ROUNDS);round++){
        timing=!smoke&&round;
        for(int stage=0;stage<2;stage++){
            int cycles=2<<stage;
            int first=(round+stage+tick)%2;
            long long calls[2]={0},overhead=0;
            for(int i=0;i<cycles;i++){
                overhead+=sample(empty,0);
                calls[first]+=sample(raw,first);
                calls[1-first]+=sample(raw,1-first);
                calls[1-first]+=sample(raw,1-first);
                calls[first]+=sample(raw,first);
                overhead+=sample(empty,1);
            }
            if(!round)continue;
            printf("%u,%d,%d,%d,%d,%d,%d,%d,%lld,%lld,%lld,%lld,%d,%d,%u,%d,%d,%u,%u,%u,%u,%u,%u,%u\n",
                p->seed,tick,kind,index,round,cycles,first,2*cycles,frequency,overhead,calls[0],calls[1],
                p->state.n,held(p),p->state.rng,shoreBill.meals,changed,physical,taste,frameHash,
                worldA,worldB,afterA,afterB);
        }
    }
}

static void run_matched(int smoke){
    puts("seed,tick,kind,sample,round,cycles,first,calls,hz,empty,a,b,pop,held,rng,"
         "contacts,changed,input,taste,frame,worldA,worldB,afterA,afterB");
    for(int scene=0;scene<(smoke?1:2);scene++){
        int first=smoke?960:START_TICK;
        int limit=smoke?1:6;
        int samples[3]={0};
        assert(ll_init_rules(&observed,smoke?71038:seeds[scene],LL_RULE_TASTE));
        ll_step(&observed,first);
        input[1]=observed;
        for(int i=0;i<(smoke?160:TICKS);i++){
            int tick=observed.state.tick;
            int changed=observe(&observed,LL_RULE_TASTE);
            int kind=changed?2:shoreBill.meals?1:0;
            if(samples[kind]>=limit)continue;
            if(tick>input[1].state.tick)ll_step(input+1,tick-input[1].state.tick);
            assert(input[1].state.tick==tick);
            matched_step(kind,++samples[kind],changed,smoke);
            if(samples[0]+samples[1]+samples[2]==3*limit)break;
        }
    }
}
