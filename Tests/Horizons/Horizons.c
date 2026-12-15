// Three steering choices in the same world, followed by whole-sea controls.
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#undef IN
#undef near
#undef far
#endif
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#ifdef NDEBUG
#error Assertions must be enabled
#endif
#include "../LumenCore/LumenCore.c"
static LLContext mainSea,copySea,checkSea;
typedef struct {double early,food;float energy;int alive,buds;} Score;

static FILE *open_file(const char *name,unsigned seed){
    FILE *fp=NULL;char file[80];
    sprintf_s(file,sizeof file,"%s-%u.csv",name,seed);
    assert(!fopen_s(&fp,file,"w")&&fp);
    return fp;
}
static int choose(unsigned seed){
    int id=0;uint rank=0;
    for(int i=0;i<s.n;i++){
        Mote *a=&s.life[i];
        if(s.tick+1-a->birth<30*HZ||a->think>s.tick+1)continue;
        uint score=hash(seed^hash((unsigned)s.tick)^hash((unsigned)a->id*0x485bca7u));
        if(!id||score>rank){rank=score;id=a->id;}
    }
    return id;
}
static Score probe(int id,int sign){
    testing=1;focal=id;direction=sign;intake=0;interventions=offspring=0;
    copySea=mainSea;
    ll_step(&copySea,24);
    assert(interventions==1&&view.id==id&&view.tick==mainSea.state.tick+1);
    Score score={intake};
    ll_step(&copySea,PERIOD-24);
    score.food=intake;score.buds=offspring;
    for(int i=0;i<s.n;i++)if(s.life[i].id==id){
        score.alive=1;score.energy=s.life[i].energy;
    }
    if(!sign)checkSea=copySea;
    activeContext=&mainSea;
    testing=0;focal=0;
    return score;
}
static void report(FILE *fp,int id){
    float originalNight=night;
    Score current=probe(id,0);
    Observation evidence=view;
    Score sides[2];
    for(int i=0;i<2;i++){
        sides[i]=probe(id,i?1:-1);
        assert(!memcmp(view.x,evidence.x,sizeof evidence.x));
    }
    night=originalNight;
    fprintf(fp,"%d,%d,%d,%d,%.9g",view.tick,view.epoch,id,view.mealTick,view.range);
    for(int k=0;k<FEATURES;k++)fprintf(fp,",%.9g",view.x[k]);
    for(int k=0;k<3;k++){
        Score o=k?sides[k-1]:current;
        fprintf(fp,",%.9g,%.9g,%.9g,%d,%d",o.early,o.food,o.energy,o.alive,o.buds);
    }
    fputc('\n',fp);
}
static void step_count(void){
    field.ticks+=s.n;
    ll_step(&mainSea,1);
    if(s.n==0){
        field.empty++;
        if(!field.firstEmpty)field.firstEmpty=s.tick;
    }
    for(int i=0;i<s.n;i++){
        Mote *a=&s.life[i];Past *r=past+a->id;
        int sign=(a->motor[0]>.7f)-(a->motor[0]<-.7f);
        r->streak=sign?(r->sign==sign?r->streak+1:1):0;
        r->sign=sign;field.turning+=r->streak>=PERIOD;
    }
}
static void measure(FILE *fp,unsigned seed){
    int families[LIMIT]={0},original=0,originalSum=0,founders=0;
    double marker=0,spread=0;
    for(int i=0;i<s.n;i++){
        Past r=past[s.life[i].id];
        assert(r.root>0&&r.root<=s.serial&&r.marker>=.6f&&r.marker<=1.4f);
        families[r.root]++;marker+=r.marker;spread+=sq(r.marker-1);
        if(r.root<=30)original++;
    }
    for(int i=1;i<=30;i++){
        founders+=families[i]>0;
        originalSum+=families[i]*families[i];
    }
    double effective=originalSum?original*(double)original/originalSum:0;
    assert(ll_valid(&mainSea)&&field.ticks>0);
    fprintf(fp,"%u,%d,%d,%u,%u,%d,%d,%d,%d,%d,%lld,%.10f,%d,%d,%d,%d,%d,%d,%.10f,%lld,%d,%d,%.10f,%.10f\n",
        seed,condition,s.tick,ll_hash(&mainSea),ll_tide_hash(&mainSea),s.n,s.epoch,s.record,s.births,s.deaths,
        field.ticks,field.food,s.gifts,s.joins,s.materials.shared,field.firstEmpty,field.empty,founders,effective,
        field.turning,field.cues,field.changes,s.n?marker/s.n:0,s.n?sqrt(spread/s.n):0);
}
static void run(FILE *fp,unsigned seed,int arm,int survey){
    condition=arm;memset(past,0,sizeof past);memset(&field,0,sizeof field);
    ll_init_wild(&mainSea,seed);
    FILE *file=NULL;
    if(survey){
        file=open_file("choices",seed);
        fprintf(file,"tick,epoch,id,mealTick,range");
        for(int i=0;i<FEATURES;i++)fprintf(file,",x%d",i);
        for(int i=0;i<3;i++)fprintf(file,",early%d,food%d,energy%d,alive%d,buds%d",i,i,i,i,i);
        fputc('\n',file);
    }
    for(int t=0;t<DURATION;t+=PERIOD){
        int id=survey&&t>=60*HZ?choose(seed):0;
        if(id)report(file,id);
        for(int j=0;j<PERIOD;j++)step_count();
        if(id)assert(!memcmp(&mainSea,&checkSea,sizeof mainSea));
        if(s.tick==10*60*HZ||s.tick==DURATION)measure(fp,seed);
    }
    if(file)assert(!fclose(file));
}
int main(int argc,char **argv){
#ifdef _WIN32
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
#endif
    assert(argc==2);
    unsigned seed=(unsigned)strtoul(argv[1],NULL,10);
    assert(seed>=71001&&seed<=71048);
    unsigned saved=ll_fp_begin();
    FILE *fp=open_file("runs",seed);
    fprintf(fp,"seed,arm,tick,hash,tideHash,n,epoch,generation,births,deaths,bodyTicks,food,gifts,pearls,shared,firstEmpty,emptyTicks,founders,effective,turnTicks,decisions,changes,marker,spread\n");
    run(fp,seed,USUAL,seed<=71024);
    if(seed<=71024){
        run(fp,seed,OMIT,0);run(fp,seed,VARIABLE,0);
    }else{
        FILE *model=NULL;
        assert(!fopen_s(&model,"model.txt","r")&&model);
        for(int j=0;j<2;j++)for(int i=0;i<LOCAL;i++)
            assert(fscanf_s(model,"%lf",&weights[j][i])==1&&isfinite(weights[j][i]));
        assert(!fclose(model));
        run(fp,seed,FORECAST,0);run(fp,seed,LATERAL,0);
    }
    assert(!fclose(fp));ll_fp_end(saved);
    return 0;
}
