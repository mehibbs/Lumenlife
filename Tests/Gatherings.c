// Read-only observer. The program steps exactly the same C code as the game.
// The event buffer is read once per tick so short-lived animals are included.
#include <stdio.h>
#include <stdlib.h>
#include "../LumenCore/LumenCore.c"
int main(int argc,char **argv){
    unsigned int first=argc>1?(unsigned int)strtoul(argv[1],0,10):3001;
    int num=argc>2?atoi(argv[2]):48;
    LLContext *ctx=calloc(1,ll_size());
    if(!ctx||num<1||num>2000)return 1;
    printf("seed,epoch,tick,kind,first,second,x,y\n");
    for(int n=0;n<num;n++){
        unsigned int seed=first+n;
        ll_init_shore(ctx,seed);
        for(int j=0;j<600*HZ;++j){
            int cutoff=s.logN;
            ll_step(ctx,1);
            if(!s.firstLand)continue;
            for(int k=cutoff;k<s.logN;k++){
                const Event *e=&s.events[k%LOG];
                if(!land(e->x,e->y))continue;
                const char *kind=e->type==PAIR?"pair":e->type==GIFT?"gift":e->type==TAUGHT?"lesson":e->type==DRAIN?"drain":0;
                if(!kind)continue;
                printf("%u,%d,%d,%s,%d,%d,%.2f,%.2f\n",seed,s.epoch,e->tick,kind,e->a,e->b,e->x,e->y);
            }
        }
        if(!ll_valid(ctx))return 2;
        printf("%u,%d,9600,hash,%u,0,0,0\n",seed,s.epoch,ll_hash(ctx));
        fflush(stdout);
    }
    free(ctx);return 0;
}
