#include "../Source/ThirdParty/Lumen/LumenCore.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <stdint.h>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#include <xmmintrin.h>
#endif
static int actor(LLPicture *p,int id){
    for(int i=0;i<p->count;i++)if(p->actors[i].id==id)return i;
    return -1;
}
int main(int argc,char **argv){
    void *world=calloc(1,ll_size()),*clone=calloc(1,ll_size());
    LLPicture *p=calloc(1,sizeof(*p));
    assert(world&&clone&&p);
    unsigned int seed=argc>1?(unsigned int)strtoul(argv[1],0,10):306;
#ifdef _WIN32
    if(getenv("LUMEN_TEST_FTZ"))_mm_setcsr(_mm_getcsr()|0x8040u);
    unsigned int caller_flags=_mm_getcsr()&0xffc0u;
#endif
    ll_init(world,seed);
    if(argc>2){
#ifdef _WIN32
        _setmode(_fileno(stdout),_O_BINARY);
#endif
        for(int i=2;i<argc;i++){
            int tick=atoi(argv[i]);
            if(tick<ll_tick(world))return 2;
            ll_step(world,tick-ll_tick(world));
            if(!ll_valid(world))return 3;
            if(fwrite(ll_bytes(world),1,ll_state_size(),stdout)!=ll_state_size())return 4;
        }
        return 0;
    }
    ll_step(world,3404);
    memcpy(clone,world,ll_size());ll_step(world,96);ll_view(world,p);
    printf("Seed %u, tick %d, landing %d, pioneer %d, living %d, checksum %u\n",
      seed,p->tick,p->firstLanding,p->pioneer,p->count,ll_hash(world));
    int i=actor(p,p->pioneer);
    if(i>=0){
      LLActor *hero=p->actors+i;
      printf("Pioneer %d, %d legs, %.2f / %.2f, %d decisions, %d trail points\n",
         hero->id,hero->pairs*2,10*hero->x,10*hero->y,hero->decisions,hero->trailCount);
    }
    for(int j=0;j<96;j++){ll_step(clone,1);ll_view(clone,p);}
    assert(ll_valid(clone)&&ll_valid(world));
    assert(memcmp(ll_bytes(clone),ll_bytes(world),ll_state_size())==0);
    ll_step(clone,2400);ll_init(world,101);ll_step(world,8480);int t=ll_tick(world);
    assert(ll_nudge(clone,1,326,514));
    assert(ll_tick(world)==t);
#ifdef _WIN32
    assert((_mm_getcsr()&0xffc0u)==caller_flags);
#endif
    printf("PASS replay and isolated worlds\n");
    free(world);free(clone);free(p);
    return 0;
}
