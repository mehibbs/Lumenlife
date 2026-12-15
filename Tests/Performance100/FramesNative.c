// Independent replay of the Shipping workload without graphics or timers.
// ALumeStage advances 810 fixed 1/60 s draws after tick 9600. Population
// includes draws 91..810 only, even where several ticks pass per draw.
#include <stdio.h>
#include "../../LumenCore/LumenCore.c"

static LLContext sea;
static int endpoints(unsigned seed,unsigned rule,const char *mode){
    const int quarters[]={1,4,12,40};
    const char *speed[]={"0.25","1","3","10"};
    int population[2161];
    if(!ll_init_rules(&sea,seed,rule)||ll_rules(&sea)!=rule)return 0;
    ll_step(&sea,9600);
    population[0]=sea.state.n;
    for(int rate=0;rate<4;rate++){
        int target=9600+54*quarters[rate];
        while(ll_tick(&sea)<target){
            ll_step(&sea,1);
            population[ll_tick(&sea)-9600]=sea.state.n;
        }
        int lo=MAX,hi=0;
        for(int frame=91;frame<=810;frame++){
            int n=population[frame*quarters[rate]/15];
            if(n<lo)lo=n;
            if(n>hi)hi=n;
        }
        LLShoreHashes h;
        if(!ll_valid(&sea)||ll_tick(&sea)!=target||!ll_shore_hashes(&sea,&h))return 0;
        printf("%u,%s,%s,%d,%d,%d,%u,%u,%u,%u,%u,%u,%u\n",seed,mode,speed[rate],target,lo,hi,
               sea.state.rng,ll_hash(&sea),ll_tide_hash(&sea),ll_social_hash(&sea),h.rules,h.body,h.lights);
    }
    return 1;
}
int main(int argc,char **argv){
    const int body=argc==2&&!strcmp(argv[1],"body");
    if(argc!=1&&!body)return 2;
    puts("seed,mode,speed,tick,min,max,rng,world,tide,memory,rules,body,lights");
    const unsigned seeds[]={91932,91638};
    for(int i=0;i<2;i++){
        if(!endpoints(seeds[i],LL_RULE_WILD,"Ordinary")||
           !endpoints(seeds[i],LL_RULE_SOCIAL,"Social")||
           !endpoints(seeds[i],LL_RULE_WORKING_SHORE_V1,"Working"))return 1;
        if(body&&!endpoints(seeds[i],LL_RULE_WORKING_SHORE_V2,"Load"))return 1;
    }
    return ferror(stdout)!=0;
}
