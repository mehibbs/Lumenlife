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

static void parity(FILE *out,unsigned seed,unsigned rules,int ticks){
    assert(reference_begin(&plain,sizeof plain,seed,rules));
    assert(ll_init_rules(&observed,seed,rules)&&!memcmp(&observed,&plain,sizeof plain));
    double total=0;
    int singles=0,zero=0;
    for(int tick=1;tick<=ticks;tick++){
        int head=plain.tide.head;
        reference_step(&plain);
        if(observed.shore.rules){
            assert(ll_shore_step(&observed,&frame)&&frame.scope.complete&&frame.scope.tick==tick);
        }else ll_step(&observed,1);
        assert(plain.state.tick==tick&&plain.state.rng==s.rng);
        assert(!memcmp(&observed,&plain,sizeof plain));
        assert(plain.tide.beats[plain.tide.head].tick!=tick); // no unobserved lap
        int found=0;
        for(int j=head;j!=plain.tide.head;j=(j+1)%LL_BEATS){
            const LLBeat *b=plain.tide.beats+j;
            assert(b->tick==tick);
            if(b->kind!=LL_FEED)continue;
            assert(b->value>=0);
            if(observed.shore.rules){
                assert(found<frame.meals);
                const LLShoreMeal *m=frame.meal+found;
                assert(m->eater==b->a&&m->absorbed==b->value&&m->x==b->x&&m->y==b->y);
            }
            found++;singles++;zero+=b->value==0;total+=b->value;
        }
        if(observed.shore.rules)assert(found==frame.meals);
    }
    LLShoreHashes h;
    assert(ll_valid(&observed)&&ll_rules(&observed)==rules&&ll_shore_hashes(&observed,&h));
    fprintf(out,"%u,%u,%d,%u,%u,%u,%u,%u,%u,%u,%d,%d,%.9f\n",
        seed,rules,ticks,ll_hash(&observed),ll_tide_hash(&observed),ll_social_hash(&observed),
        h.rules,h.body,h.lights,s.rng,singles,zero,total);
    printf("PASS sea %u rule %u through tick %d, %d paid singles, %d zero, %.9f absorbed\n",
        seed,rules,ticks,singles-zero,zero,total);
}

int main(void){
    FILE *out=NULL;
    assert(!fopen_s(&out,"Historical.csv","w"));
    fprintf(out,"seed,rules,tick,hash,tideHash,socialHash,ruleHash,bodyHash,lightHash,rng,singles,zeroMeals,singleEnergy\n");
    const unsigned rules[]={1,2,3,4,100,101};
    for(int j=0;j<6;j++){
        unsigned rule=rules[j];
        parity(out,71001,rule,rule==3||rule==100||rule==101?1920:64);
    }
    assert(!fclose(out));
    return 0;
}
