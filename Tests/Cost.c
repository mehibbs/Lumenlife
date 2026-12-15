// Build this translation unit unchanged against the reference and the candidate.
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#undef IN
#undef MAX
#undef near
#include "../LumenCore/LumenCore.c"
static LLContext before,world;
static LLHistory initial,history;
static LARGE_INTEGER freq;
static double now_ms(void){
    LARGE_INTEGER reading;QueryPerformanceCounter(&reading);
    return 1000.*reading.QuadPart/freq.QuadPart;
}
int main(void){
    QueryPerformanceFrequency(&freq);
    FILE *f=NULL;
    assert(!fopen_s(&f,"Cost.csv","w"));
    fprintf(f,"bodies,clustered,rep,ms,hash,contextBytes,observerBytes\n");
    const int sizes[]={30,128,256,256};
    for(int k=0;k<4;k++){
        ll_init_shore(&before,306);
        if(!k)ll_step(&before,9600);
        else{
            init(306,sizes[k]);s.firstLand=3500;s.tick=9600;
            for(int j=0;j<s.n;j++){
                Mote *a=s.life+j;a->birth+=s.tick;a->think+=s.tick;a->breed+=s.tick;
                if(k==3){a->x=900+j%16;a->y=585+j/16;}
            }
        }
        ll_history_init(&before,&initial);
        const int n=s.n;
        for(int j=-4;j<80;j++){
            world=before;history=initial;
            double begin=now_ms();ll_history_step(&world,&history,16);
            double elapsed=now_ms()-begin;
            assert(ll_valid(&world));
            if(j>=0)fprintf(f,"%d,%d,%d,%.6f,%u,%zu,%zu\n",n,k==3,j,elapsed,ll_hash(&world),sizeof world,sizeof history);
        }
    }
    fclose(f);return 0;
}
