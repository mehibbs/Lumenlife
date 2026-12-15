// Common pre-switch experience in the native 5.0 environment. Only the
// food schedule is controlled. Fronds, calls, weather and all contacts remain.
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#define LL_LAB 1
#include "../LumenCore/LumenCore.c"
static LLContext sea,base,run;
static void arrange(int side){
    memset(s.lights,0,sizeof s.lights);
    for(int j=0;j<s.n;j++){
        Mote *a=s.life+j;
        float t=TAU*j/s.n-PI;
        a->energy=62;a->reward=0;a->vx=a->vy=0;
        a->x=W/2+side*cs(t)*104;a->y=H/2+sn(t)*152;
        a->angle=side<0?diff(PI-t):t;
        a->holding=0;a->light=-1;
    }
    for(int i=0;i<s.materials.count;i++)s.materials.pieces[i].owner=0;
}
// Both layouts receive the same 192 scheduled offers in 48 s, 3:1.
// All slots, food classes and arrival times are independent of the policy.
static void offer(int i,int side){
    if(i%4)return;
    int k=i/4;
    float angle=TAU*((k*13)%47)/47-PI;
    float offset=k%4?1.f:-1.f;
    float r=25.f+((k*53)%78);
    s.lights[k]=(Light){W/2+side*(offset*142+r*cs(angle)),H/2+r*sn(angle),1+(k%9==0),s.tick+1};
}
int main(int argc,char **argv){
    assert(argc==5);
    puts("seed,arm,mirror,checkpoint,cohort,survivors,firstMealTicks,solo,paired,foodPerLume,travel,cost,children,epoch,valid,hash,runtimeSec");
    for(int n=0;n<atoi(argv[2]);n++){
        int seed=atoi(argv[1])+n;
        configure("active");ll_init_shore(&sea,seed);ll_step(&sea,4800);
        for(int side=-1;side<=1;side+=2){
            base=sea;activeContext=&base;
            configure("active");lab.switching=1;
            arrange(side);
            for(int i=0;i<768;i++){offer(i,side);ll_step(&base,1);}
            arrange(-side);
            const int cohort=s.n,births=s.births;
            const uint fingerprint=ll_hash(&base);
            char arms[512],*cursor=NULL;
            strcpy_s(arms,sizeof arms,argv[3]);
            for(char *a=strtok_s(arms,",",&cursor);a;a=strtok_s(NULL,",",&cursor)){
                run=base;activeContext=&run;
                configure(a);lab.switching=1;
                for(int j=0;j<cohort;j++)lab.cohort[s.life[j].id]=1;
                clock_t begin=clock();
                for(int i=0;i<768;i++){offer(i,-side);ll_step(&run,1);}
                int alive=0,valid=ll_valid(&run);
                for(int j=0;j<s.n;j++)alive+=lab.cohort[s.life[j].id];
                printf("%d,%s,%d,%u,%d,%d,%d,%.8f,%.8f,%.8f,%.6f,%.7f,%d,%d,%d,%u,%.6f\n",seed,a,side,
                    fingerprint,cohort,alive,lab.first?lab.first-5568:-1,lab.solo,lab.paired,
                    cohort?(lab.solo+lab.paired)/cohort:0,lab.distance,lab.cohortCost,s.births-births,
                    s.epoch,valid,ll_hash(&run),(clock()-begin)/(double)CLOCKS_PER_SEC);
                fflush(stdout);assert(valid);
            }
        }
    }
    return 0;
}
