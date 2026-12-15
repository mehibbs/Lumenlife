// Untimed reference from the unmodified core. Count decisions due before
// movement, independently of the Shipping hook after the controller runs.
#include <stdio.h>
#include <stdlib.h>
#include "LiveTrace.h"
#include "../../LumenCore/LumenCore.c"

static LLContext sea;
static LLHistory journal;
static LLShoreTick work;
static Live100Counts due={0,0,2166136261u};

static int row(int verify,int hauls,int effects,int example){
    int held=0;
    for(int i=0;i<sea.state.n;i++)held+=sea.state.life[i].holding>0;
    printf("%d,%d,%d,%u,%u,%u,%d,%d,%d,%d",sea.state.tick,sea.state.n,sea.state.serial,sea.state.rng,
        due.decisions,due.sequence,held,hauls,effects,example);
    if(verify){
        LLShoreHashes h;
        if(!ll_valid(&sea)||!ll_shore_hashes(&sea,&h)||journal.tick!=sea.state.tick)return 0;
        printf(",%u,%u,%u,%u,%u,%u,%u",ll_hash(&sea),ll_tide_hash(&sea),ll_social_hash(&sea),
            h.rules,h.body,h.lights,shore_hash(&journal,sizeof journal));
    }else printf(",,,,,,,");
    puts("");
    return 1;
}
int main(int argc,char **argv){
    if(argc!=5)return 2;
    unsigned seed=(unsigned)strtoul(argv[1],NULL,10),rule=(unsigned)strtoul(argv[2],NULL,10);
    int first=atoi(argv[3]),last=atoi(argv[4]);
    if(first<0||last<=first||last>116080||!ll_init_rules(&sea,seed,rule)||ll_rules(&sea)!=rule)return 2;
    ll_history_init(&sea,&journal);
    puts("tick,pop,lives,rng,decisions,sequence,held,hauls,effects,example,world,tide,memory,rules,body,lights,history");
    if(seed==709&&first==9600&&last==116080){
        const int points[]={9600,115199,115200,116080};
        for(int i=0;i<4;i++){
            ll_history_step(&sea,&journal,points[i]-journal.tick);
            if(!row(1,0,0,0))return 3;
        }
        return ferror(stdout)!=0;
    }
    ll_history_step(&sea,&journal,first);
    if(!row(1,0,0,0))return 3;
    // Re-run the same Working Shore interval on an observation copy to
    // witness the actual workload, including the archived 71028 contact.
    static LLContext observed;
    const int working=rule==LL_RULE_WORKING_SHORE_V1||rule==LL_RULE_WORKING_SHORE_V2;
    if(working)observed=sea;
    for(int tick=first+1;tick<=last;tick++){
        // An era beginning inside a live window would create new actors
        // before move(). Refuse to infer their first decisions from a gap.
        if(!sea.state.n&&tick>=sea.state.wipe)return 4;
        for(int i=0;i<sea.state.n;i++){
            const Mote *a=sea.state.life+i;
            if(a->think<=tick)live100_choice(&due,tick,a->id,(unsigned)a->neural[0]+1u);
        }
        ll_history_step(&sea,&journal,1);
        int hauls=0,effects=0,example=0;
        if(working){
            if(!ll_shore_step(&observed,&work)||!work.scope.complete||work.scope.tick!=tick)return 5;
            hauls=work.hauls;effects=work.effects;
            if(seed==71028&&tick==23838)for(int i=0;i<effects;i++){
                const LLShoreEffect *e=&work.effect[i];
                example+=e->holder==302&&e->reed.slot==51&&e->light.slot==172&&
                    e->light.born==23526&&e->light.generation==18;
            }
        }
        if(!row(tick==last,hauls,effects,example))return 3;
    }
    return ferror(stdout)||(working&&memcmp(&observed,&sea,sizeof sea));
}
