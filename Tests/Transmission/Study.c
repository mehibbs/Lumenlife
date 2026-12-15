// Two read-only passes over one native world. Experiments run only on disposable copies.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#undef IN
#undef near
#undef far
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef NDEBUG
#error Assertions are part of this experiment
#endif
#define LL_LAB 1
#include "../../LumenCore/LumenCore.c"

enum { IDLE, CENSUS, FORK, REPLAY };
enum { LIMIT=30*60*HZ, WINDOW=15*HZ, FOLLOW=6*HZ, SEQUENCE=12*HZ, NEXT=120*HZ,
       BODIES=4096, LENGTH=3, LANES=8 };
static int phase,mode;
static uint seed;
static LLContext field;
static FILE *worlds,*receptions,*pupils,*examples,*courses;
static FILE *table(const char *file,const char *header){
    char name[128];FILE *f=NULL;
    sprintf_s(name,sizeof name,"%s-%u-%d.csv",file,seed,mode);
    assert(!fopen_s(&f,name,"w")&&f);
    fprintf(f,"seed,social,%s\n",header);
    return f;
}
static Mote *person(LLContext *c,int id){
    for(int i=0;i<c->state.n;i++)if(c->state.life[i].id==id)return c->state.life+i;
    return NULL;
}
static void start(void){
    configure("active");
    if(mode)ll_init_social(&field,seed);else ll_init_wild(&field,seed);
}
static int checkpoint(int tick){
    return tick==120*HZ||tick==600*HZ||tick==720*HZ||tick==LIMIT;
}
static void verify(void){
    assert(ll_valid(&field)&&ll_is_social(&field)==mode);
    fprintf(worlds,"%u,%d,%d,%d,%u,%u,%u,%d,%d,%d,%d\n",seed,mode,phase,s.tick,ll_hash(&field),
        ll_tide_hash(&field),ll_social_hash(&field),s.epoch,s.births,s.deaths,s.lessons);
}

#include "Light.h"
#include "Solo.h"
#include "Teaching.h"

// Read the nearest neighbour after visibility, social recall and teacher choice.
static void observe(Mote *a,Mote *other,Mote *teacher,float *f){
    if(phase==CENSUS)select_light(a,other,f);
    if(phase==FORK)check_light(a,other,teacher,f);
    if(phase==REPLAY)learn_on_copies(a,teacher,f);
}
static void acted(Mote *a){
    if(phase==FORK)measure_light(a);
    if(phase==REPLAY)check_lesson(a);
}
static void survey(void){
    phase=CENSUS;start();
    for(int t=1;t<=LIMIT;t++){
        int cut=s.logN;
        ll_step(&field,1);
        assert(s.logN-cut<=LOG);
        for(int j=cut;j<s.logN;j++){
            Event e=s.events[j%LOG];
            if(e.type==DIED)life[e.a].death=t;
        }
        if(checkpoint(t))verify();
    }
    assert(s.serial==s.epoch*30+s.births&&accepted==s.lessons);
    link_pupils();
}
static void experiments(void){
    phase=REPLAY;start();
    for(int t=1;t<=LIMIT;t++){
        Exposure *x=&sample[(t-1)/WINDOW];
        if(t==x->tick)light_forks(x);
        ll_step(&field,1);
        if(t==x->tick)assert(!memcmp(&field,&firstTick,sizeof field));
        if(t==checkTick)assert(!memcmp(&field,&sixSeconds,sizeof field));
        if(pendingCount)run_courses();
        if(checkpoint(t))verify();
    }
    report_lessons();
}
int main(int argc,char **argv){
    assert(argc==3);
    seed=(uint)strtoul(argv[1],NULL,10);mode=atoi(argv[2]);
    assert(seed>=71001&&seed<=71048&&(mode==0||mode==1));
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
    unsigned int saved=ll_fp_begin();
    worlds=table("World","pass,tick,hash,tideHash,socialHash,epoch,births,deaths,lessons");
    light_tables();teaching_tables();
    survey();experiments();
    assert(!fclose(worlds)&&!fclose(receptions)&&!fclose(pupils)&&!fclose(examples)&&!fclose(courses));
    ll_fp_end(saved);
    return 0;
}
