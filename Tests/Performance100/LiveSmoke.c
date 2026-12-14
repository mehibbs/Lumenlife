// Short untimed fixture linked to the same probe library as Shipping.
// Every live batch is interleaved with a discarded one-tick render copy.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "LiveTrace.h"
#include "../../Source/ThirdParty/Lumen/LumenCore.h"
#include "../../Source/ThirdParty/Lumen/LumeShore.h"
#include "../../Source/ThirdParty/Lumen/LumeHistory.h"
#include "../../Source/ThirdParty/Lumen/LumeSocial.h"
static LLHistory log100;
static LLPicture picture;
int main(int argc,char **argv){
    if(argc!=2)return 2;
    void *world=calloc(1,ll_size()),*ahead=calloc(1,ll_size());
    unsigned rules=(unsigned)atoi(argv[1]);
    if(!world||!ahead||!ll_init_rules(world,709,rules))return 3;
    ll_history_init(world,&log100);
    live100_begin(world);
    puts("tick,pop,lives,rng,decisions,sequence,held,hauls,effects,example,world,tide,memory,rules,body,lights,history");
    for(int t=0;t<=40;t+=5){
        if(t)ll_history_step(world,&log100,5);
        memcpy(ahead,world,ll_size());
        ll_step(ahead,1);
        ll_view(world,&picture);
        Live100Counts c=live100_counts();
        LLShoreHashes extra;
        if(!ll_valid(world)||c.ticks!=(unsigned)t||!ll_shore_hashes(world,&extra))return 4;
        printf("%d,%d,%d,%u,%u,%u,0,0,0,0",t,picture.count,log100.serial,live100_rng(world),c.decisions,c.sequence);
        if(!t||t==40)printf(",%u,%u,%u,%u,%u,%u,%u",ll_hash(world),ll_tide_hash(world),ll_social_hash(world),
            extra.rules,extra.body,extra.lights,live100_history(&log100));
        else printf(",,,,,,,");
        puts("");
    }
    free(world);free(ahead);
    return ferror(stdout)!=0;
}
