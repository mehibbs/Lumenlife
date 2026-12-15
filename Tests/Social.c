// Pilot in a clean flat native clearing. The only stored demonstration is
// visible motion. Legacy imitation has its own, deliberately separate input.
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#define LL_LAB 1
#include "../LumenCore/LumenCore.c"
enum { ALONE, COMPANY, VISIBLE, SHUFFLED, RANDOM, LEGACY };
static const char *arms[]={"alone","company","visible","shuffled","random","legacy"};
typedef struct {
    float x,y,angle,turn,side,progress,flash,contact;
} Observation;
typedef struct {
    int n,choice,meal,first;
    Observation steps[8];
} Film;
static LLContext ctx;
static FILE *out;
static int adultId;
static void clearing(uint seed){
    configure("active");ll_init_shore(&ctx,seed);
    s.tick=4200;s.firstLand=3400;s.n=1;
    memset(topo,196,GW*GH);memset(s.traces,0,sizeof s.traces);
    memset(s.lights,0,sizeof s.lights);night=darkness();
}
// Reset the place and physical pose. Preserve learned weights, traces,
// private memory and reward. A treatment never sees the scoring label.
static void reset_pose(Mote *a,int unfamiliar){
    a->x=unfamiliar?1100:810;a->y=unfamiliar?710:520;
    a->vx=a->vy=a->angle=0;a->energy=60;a->walking=1;a->stance=1;
    a->light=-1;a->flash=a->alarm=a->boost=0;a->think=s.tick+1;
    memset(a->motor,0,sizeof a->motor);memset(s.traces,0,sizeof s.traces);
    s.lights[0]=(Light){a->x+84,a->y,1,s.tick};
}
static Film run_route(Mote *a,const Film *film,int arm,uint key,float *trust,int unfamiliar){
    Film result={0};
    reset_pose(a,unfamiliar);
    float x=a->x,y=a->y;
    s.rng=key;
    for(int j=0;j<8;j++){
        float px=a->x,py=a->y,heading=a->angle;
        float side=sn(-heading),dist=root(d2(px,py,x+84,y));
        if(dist>0)side=((y-py)*cs(heading)-(x+84-px)*sn(heading))/dist;
        lab.bias=0;
        if(film&&film->n&&s.lights[0].type&&dist<132+165*a->gene[1]&&
           (arm==VISIBLE||arm==RANDOM||arm==SHUFFLED)){
            // Cosine similarity between two body-relative object directions.
            int index=j%film->n;
            if(arm==SHUFFLED)index=(film->n+2-index)%film->n;
            const Observation *o=&film->steps[index];
            float cosA=cs(heading)*(x+84-px)+sn(heading)*(y-py);
            float sim=mx(0,(cosA/mx(.01f,dist))*root(mx(0,1-sq(o->side)))+side*o->side);
            float turn=arm==RANDOM?(hash(key+j)&1?fabsf(o->turn):-fabsf(o->turn)):o->turn;
            lab.bias=.24f*sim*turn*(*trust)*(.6f+.4f*o->progress);
        }
        int ate=a->meals;
        for(int t=0;t<6;t++){
            s.tick++;night=darkness();senseGrid();signals_step(a);move(a);contact(a);
        }
        int hit=a->meals>ate;
        if(hit){result.meal++;result.first=j+1;}
        if(trust)*trust=limit(.96f*(*trust)+.02f+.36f*hit-.015f*(1-hit),0,1);
        if(j==3)result.choice=a->y>y;
        // The observer is 20 units behind the departure point. Both
        // endpoints must fall within its 132-unit minimum visual range.
        if(!result.meal||hit)if(d2(px,py,x-20,y)<=sq(132)&&d2(a->x,a->y,x-20,y)<=sq(132)){
            Observation *o=&result.steps[result.n++];
            o->x=px-x;o->y=py-y;o->angle=heading;
            o->turn=limit(diff(a->angle-heading)/.51f,-1,1);
            o->side=side;o->progress=limit((dist-root(d2(a->x,a->y,x+84,y)))/20,0,1);
            o->flash=a->flash;o->contact=(float)hit;
        }
    }
    lab.bias=0;
    return result;
}
static Film adult(unsigned seed,Mote *legacy){
    for(int n=0;n<512;n++){
        clearing(hash(seed*512+n));
        Mote *a=s.life;a->birth=s.tick-48*HZ;
        Film path=run_route(a,NULL,ALONE,hash(seed+n),NULL,0);
        if(path.meal&&path.first>=4&&path.n>=5&&path.steps[3].y!=0&&path.steps[path.n-1].contact){
            *legacy=*a;adultId=n;
            return path;
        }
    }
    return (Film){0};
}
static void expose(Mote *p,const Film *film,const Mote *legacy,int arm){
    // The pupil watches from a fixed spot. No partner, trails or objects
    // survive into practice or assessment. All observers get equal time.
    reset_pose(p,0);s.lights[0].type=0;
    for(int j=0;j<8;j++){
        float f[IN]={0};f[0]=1;f[1]=(p->energy-61)/61;f[21]=1;
        s.tick+=6;
        Mote donor,*teacher=NULL;
        if(arm!=ALONE&&j<film->n){
            const Observation *o=&film->steps[j];
            receptor(f+8,o->x+20,o->y,132+165*p->gene[1],1,0);
            f[11]=.18f;
            if(arm==LEGACY&&o->contact){
                donor=*legacy;donor.demo=s.tick+32;teacher=&donor;
            }
        }
        respond(p,f,teacher);
    }
}
static Film student(unsigned seed,int arm,int link,const Film *example,const Mote *legacy,Mote *next){
    // Two unrelated founders, different both from one another and the adult.
    clearing(seed+100*link);
    Mote *a=s.life;
    *a=s.life[link+1];a->birth=s.tick;
    expose(a,example,legacy,arm);
    float trust=.5f;
    int meals=0;
    for(int n=0;n<11;n++){
        Film attempt=run_route(a,n<5?example:NULL,arm,hash(seed+link*91+n),&trust,0);
        meals+=attempt.meal;
    }
    assert(s.tick-a->birth>=maturity(a));
    // The delayed, solo trial uses neither copying nor an observational bias.
    a->reward=0;
    Film clean=run_route(a,NULL,ALONE,hash(seed+link*79),NULL,1);
    assert(brain_valid(a));*next=*a;
    fprintf(out,"%d,%d,%d,%d,%d,%d,%.5f,%d,%d\n",link,a->id,clean.choice,clean.meal,clean.first,meals,trust,arm==ALONE?0:example->n,clean.n);
    return clean;
}
int main(void){
    assert(!fopen_s(&out,"Social.csv","w"));
    fprintf(out,"seed,arm,variant,adultAttempt,link,pupil,choice,meal,first,practiceMeals,trust,observed,shown\n");
    int failures=0;
    for(unsigned seed=66001;seed<=66064;seed++){
        Mote model;Film route=adult(seed,&model);
        if(!route.n){fprintf(out,"%u,missing,-1,-1,0,0,0,0,0,0,0,0,0\n",seed);failures++;continue;}
        for(int variant=0;variant<2;variant++){
            Film display=route;Mote donor=model;
            if(route.choice!=variant){
                // Reflect the measured demonstration in the forward axis.
                for(int k=0;k<display.n;k++){
                    Observation *o=&display.steps[k];
                    o->y=-o->y;o->angle=-o->angle;o->turn=-o->turn;o->side=-o->side;
                }
                donor.shown[0]=-donor.shown[0];
            }
            for(int arm=0;arm<=LEGACY;arm++){
                Mote first,second;
                fprintf(out,"%u,%s,%d,%d,",seed,arms[arm],variant,adultId);
                Film transfer=student(seed,arm,1,&display,&donor,&first);
                fprintf(out,"%u,%s,%d,%d,",seed,arms[arm],variant,adultId);
                student(seed,arm,2,&transfer,&first,&second);
            }
        }
    }
    fclose(out);
    printf("Recorded two-link mirrored pilot, %d missing demonstrations\n",failures);
    return 0;
}
