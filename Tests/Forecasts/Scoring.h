// An issue remains immutable until it is scored. Fits only see completed,
// observed transitions from this life. A death never adds training examples.
enum { BUCKETS=7, CASES=16 };
typedef struct { int n; double truth,estimate,absolute,squared; } Error;
static Error errors[2][HORIZONS][MODELS][TARGETS],bins[2][HORIZONS][TARGETS][BUCKETS];
static int resolved[HORIZONS],losses[HORIZONS],pending[HORIZONS];
static FILE *scores,*calibration,*fixtures;
static const char *targets[]={"range","contact","hit","food","energy"};
static const char *models[]={"online","pooled","shuffled","neutral","fixed","persistence"};
static void record_error(Error *e,float value,float truth){
    assert(isfinite(value)&&isfinite(truth));
    double diff=(double)value-truth;
    e->n++;e->truth+=truth;e->estimate+=value;e->absolute+=fabs(diff);e->squared+=diff*diff;
}
#include "Contact.h"
static int bucket(int k,float value){
    if(k==CONTACT||k==HIT){
        assert(value>=0&&value<=1);
        return value<.01f?0:value<.05f?1:value<.1f?2:value<.25f?3:value<.5f?4:value<.75f?5:6;
    }
    float v=k==RANGE?value/10:value;
    return v< -2?0:v< -1?1:v<0?2:v<.5f?3:v<1?4:v<2?5:6;
}
static void score_transition(const Ticket *t,int h,int died,Estimate actual){
    if(t->tick+delay[h]>DURATION)return;
    resolved[h]++;losses[h]+=died;
    for(int k=0;k<TARGETS;k++){
        if(died&&k==RANGE)continue;
        for(int m=0;m<MODELS;m++){
            float f=t->guess[h][m].y[k];
            record_error(&errors[0][h][m][k],f,actual.y[k]);
            if(t->ordinal>WARMUP)record_error(&errors[1][h][m][k],f,actual.y[k]);
            if(m==ONLINE){
                record_error(&bins[0][h][k][bucket(k,f)],f,actual.y[k]);
                if(t->ordinal>WARMUP)record_error(&bins[1][h][k][bucket(k,f)],f,actual.y[k]);
            }
        }
    }
}
static void write_scores(unsigned seed,int social){
    for(int h=0;h<HORIZONS;h++){
        assert(resolved[h]+pending[h]==lab.decisions);
        for(int k=0;k<TARGETS;k++){
            for(int warm=0;warm<2;warm++)for(int m=0;m<MODELS;m++){
                Error e=errors[warm][h][m][k];
                assert(e.n>0);
                fprintf(scores,"%u,%d,%d,%d,%s,%s,%d,%.12g,%.12g,%.12g,%.12g\n",
                    seed,social,warm,delay[h],targets[k],models[m],e.n,e.truth,e.estimate,e.absolute,e.squared);
            }
            for(int warm=0;warm<2;warm++)for(int b=0;b<BUCKETS;b++){
                Error e=bins[warm][h][k][b];
                if(e.n)fprintf(calibration,"%u,%d,%d,%d,%s,%d,%d,%.12g,%.12g\n",
                    seed,social,warm,delay[h],targets[k],b,e.n,e.truth,e.estimate);
            }
        }
    }
}
// Fixtures report issue and disclosure ticks separately. Select the first
// example in each category, never train or select a subject from future success.
static int examples[HORIZONS][CASES];
static void example(const Ticket *t,int h,int died,Estimate actual,int id){
    unsigned seed=activeContext->seed;
    if(!fixtures||t->tick+delay[h]>DURATION)return;
    Estimate e=t->guess[h][ONLINE];
    int kind=-1;
    if(seed==709&&id==1&&t->tick>=1710&&t->tick<=1750)kind=0;
    else if(died)kind=1;
    else if(t->ordinal<=WARMUP&&e.y[HIT]>=.75f&&!actual.y[HIT])kind=8;
    else if(t->ordinal>WARMUP){
        if(actual.y[HIT]&&e.y[HIT]<.03f)kind=2;
        else if(!actual.y[HIT]&&e.y[HIT]>.25f)kind=3;
        else if(!actual.y[CONTACT]&&e.y[CONTACT]>.75f)kind=4;
        else if(actual.y[CONTACT]&&e.y[CONTACT]>.75f)kind=5;
        else if(actual.y[HIT]&&e.y[HIT]>.25f)kind=6;
        else if(actual.y[ENERGY]<-30)kind=7;
    }
    if(kind<0||(kind&&examples[h][kind]++))return;
    fprintf(fixtures,"score-%u-%d,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g",
        seed,activeContext->social.enabled,seed,activeContext->social.enabled,s.epoch,id,
        t->ordinal,t->tick,delay[h],s.tick,died,kind,t->turn,t->pace,t->energy);
    for(int k=0;k<TARGETS;k++){
        fprintf(fixtures,",%.9g",e.y[k]);
        if(k==RANGE&&died)fprintf(fixtures,",NA");
        else fprintf(fixtures,",%.9g",actual.y[k]);
    }
    fputc('\n',fixtures);
}
