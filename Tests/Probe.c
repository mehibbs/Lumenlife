// Lab only. The hidden gap and reward delay are never game observations.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#define LL_LAB 1
#include "../LumenCore/LumenCore.c"
/* TEST:probe-declarations */
#ifndef LL_TEST_PROBE_CONFIGURE
#define LL_TEST_PROBE_CONFIGURE configure
#define LL_TEST_PROBE_ARMS "norm","cap","bounded","slow"
#endif
static LLContext ctx;
static FILE *report;
static void episode(unsigned seed,const char *arm,int sign,int task,int gap){
    LL_TEST_PROBE_CONFIGURE(arm);
    ll_init_shore(&ctx,seed);
    Mote *a=s.life;
    const char *tasks[]={"remember","credit","reversal"};
    int correct=0,attempts=0,wiped=0,extreme=0,early=0,recover=0,recent[8]={0};
    int length=task==2?192:256;
    float earned=0,pending=0;
    for(int t=0;t<length;t++){
        int group=t/(gap+2),part=t%(gap+2);
        if(task==2){group=t;part=0;}
        if(task==2&&t%64==0){early=recover=0;memset(recent,0,sizeof recent);}
        const int cue=(hash(seed+group*0x4b4d77u)&1)?1:-1;
        int mapping=(task==2&&t>=64&&t<128)?-sign:sign;
        float input[IN]={0};
        input[0]=1;
        if(!part)input[4]=(float)cue;
        else if(task==1)input[4]=(hash(seed*0x7au+73*t)&1)?1.f:-1.f;
        // Never feed a previous motor back as a proxy for the cue.
        int scoreNow=task==0?part==gap+1:part==0;
        s.tick+=6;
        a->reward=earned;earned=0;
        uint scheduled=s.rng;
        Mote blank=*a;
        respond(a,input,NULL);
        extreme+=fabsf(a->motor[0])>.95f;
        if(scoreNow){
            int hit=(a->motor[0]>0?1:-1)==cue*mapping;
            attempts++;correct+=hit;
            if(task==0){
                // Test the same scored movement on one disposable memory-wiped
                // body. Do not train, consume draws or leak the result back.
                uint after=s.rng;
                s.rng=scheduled;memset(blank.memory,0,sizeof blank.memory);
                respond(&blank,input,NULL);
                assert(s.rng==after);
                wiped+=(blank.motor[0]>0?1:-1)==cue*mapping;
            }
            if(task==2){
                recent[t%8]=hit;int wins=0;
                for(int j=0;j<8;j++)wins+=recent[j];
                if(!recover&&t%64>=7&&wins>=6)recover=t%64+1;
                if(t%64<16)early+=!hit;
            }
            earned=hit?11.f:-11.f;
        }
        if(task==1){
            // The scored consequence arrives after exactly gap unrelated
            // decisions. Store it outside the animal until delivery.
            if(!part)pending=earned;
            earned=part==gap?pending:0;
        }
        assert(brain_valid(a));
        if(t==31||t==63||t==127||t==length-1||(task==2&&t==191)){
            fprintf(report,"%u,%s,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.8f\n",seed,arm,sign,
                tasks[task],gap,t+1,attempts,correct,wiped,early,recover,extreme,lab.clipped,lab.caps,lab.saturated,lab.magnitude);
            attempts=correct=wiped=0;
        }
    }
}
int main(void){
    const char *arms[]={"active","frozen","readout","long",LL_TEST_PROBE_ARMS};
    const int gaps[]={1,4,8,16,2,8,16,0};
    assert(!fopen_s(&report,"Probe.csv","w"));
    fprintf(report,"seed,arm,mapping,task,gap,through,attempts,correct,wipedCorrect,first16Errors,recovery,extreme,clipped,caps,saturated,updateL1\n");
    for(unsigned seed=65001;seed<=65064;seed++)for(int sign=-1;sign<=1;sign+=2)
        for(int k=0;k<8;k++)for(int j=0;j<(int)(sizeof arms/sizeof *arms);j++)
            episode(seed,arms[j],sign,k<4?0:k<7?1:2,gaps[k]);
    fclose(report);
    puts("PASS 64 paired seeds x two mappings, memory wipe, credit and reversal");
    return 0;
}
