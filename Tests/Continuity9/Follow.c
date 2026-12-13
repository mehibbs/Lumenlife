// Follow a fixed geographical disk independently of the objects now in it.
// Reads the same native bridge as Survey.c from the private build directory.
#define main historical_main
#include "../Homes/Homes.c"
#undef main
#include "Repair.h"

enum { AREAS=32, PRIOR=30*HZ, NEXT=120*HZ, RADIUS=96, AWAY=144 };
typedef struct {int n,epoch;float x[MAX],y[MAX];} Positions;
typedef struct {int from,last,away;} Stay;
typedef struct {
    float x,y,height,fertility,shade;
    int n,traffic,food,pearls,worked;
} Scene;
typedef struct {
    int found,solo,paired,changed;
    Scene scene;
    Stay stays[PEOPLE];
} Disk;
typedef struct {
    int site,epoch,start,enrol,through;
    float x,y;
    Disk disk[3];
} Area;
static Positions history[PRIOR];
static Area areas[AREAS];
static int nArea;
static FILE *stays,*matches;

static int inside(float x,float y,const Scene *b){return d2(x,y,b->x,b->y)<=sq(RADIUS);}
static int worked(const Scene *b){
    for(int i=0;i<s.materials.count;i++){
        const LLFrond *p=s.materials.pieces+i;
        if((p->grabTick||p->maker||mat_degree(p))&&inside(p->x,p->y,b))return 1;
    }
    return 0;
}
static void supplied(float x,float y,int type){
    if(test)return; // the branch must not update observed opportunities
    for(int i=0;i<nArea;i++){
        Area *a=areas+i;
        if(s.epoch!=a->epoch||s.tick<=a->enrol||s.tick>a->enrol+NEXT)continue;
        for(int k=0;k<3;k++){
            Disk *d=a->disk+k;
            if(d->found&&inside(x,y,&d->scene)){
                if(type==1)d->solo++;else d->paired++;
            }
        }
    }
}
static Scene measure(float x,float y,int control){
    Scene b={x,y};
    b.worked=worked(&b);
    if(control&&b.worked)return b;
    b.height=elevation(x,y)-coast();b.fertility=habitat_sample(x,y,0);
    for(int j=0;j<FOOD;j++){
        const Light *p=s.lights+j;
        if(p->type&&inside(p->x,p->y,&b)){b.food++;b.pearls+=p->type==2;}
    }
    for(int j=0;j<s.n;j++)b.n+=inside(s.life[j].x,s.life[j].y,&b);
    for(int k=0;k<PRIOR;k++){
        const Positions *r=history+k;
        if(r->epoch==s.epoch)for(int j=0;j<r->n;j++)b.traffic+=inside(r->x[j],r->y[j],&b);
    }
    // Average available cover at the centre and eight points half way out.
    for(int k=0;k<9;k++){
        float px=x+(k?48*cs(k*TAU/8):0),py=y+(k?48*sn(k*TAU/8):0),high=0;
        for(int i=0;i<s.materials.count;i++){
            const LLFrond *p=s.materials.pieces+i;
            if(p->owner||d2(p->x,p->y,px,py)>sq(72.f))continue;
            high=mx(high,mat_shade(mat_separation(px,py,p),p->width,p->wet,mat_degree(p),p->wear));
        }
        b.shade+=high/9;
    }
    return b;
}
static void match(Area *a,int kind){
    Disk *d=a->disk+kind;
    Scene b=a->disk[0].scene;
    float best=1e20f;
    for(int i=0;i<(kind==1?s.materials.count:FOOD);i++){
        float x,y;
        if(kind==1){
            const LLFrond *p=s.materials.pieces+i;
            if(p->owner||p->grabTick||p->maker||mat_degree(p))continue;
            x=p->x;y=p->y;
        }else{
            const Light *p=s.lights+i;
            if(!p->type)continue;
            x=p->x;y=p->y;
        }
        if(d2(x,y,a->x,a->y)<=sq(2.f*RADIUS)||land(x,y)!=land(a->x,a->y))continue;
        Scene c=measure(x,y,1);
        if(c.worked || (kind==2&&c.food<2) || abs(b.food-c.food)>2 || abs(b.pearls-c.pearls)>1 ||
           abs(b.n-c.n)>1 || fabsf(b.height-c.height)>60)continue;
        float score=sq((b.traffic-c.traffic)/(float)PRIOR)+sq((float)(b.n-c.n))+
            sq(.6f*(b.food-c.food))+sq((float)(b.pearls-c.pearls))+sq((b.height-c.height)/40.f)+
            sq(2*(b.fertility-c.fertility))+sq(5*(b.shade-c.shade));
        if(score<best){best=score;d->found=1;d->scene=c;}
    }
}
static void emit(Area *a,int kind,int id,Stay *v){
    if(v->from)fprintf(stays,"%d,%d,%d,%d,%d,%d\n",a->site,kind,id,v->from,v->last,v->away);
    *v=(Stay){0};
}
static void watch(void){
    for(int i=0;i<nArea;i++){
        Area *a=areas+i;
        if(s.epoch!=a->epoch||s.tick<a->start)continue;
        a->through=s.tick;
        if(s.tick==a->start){
            a->disk[0].found=1;
            a->disk[0].scene.x=a->x;a->disk[0].scene.y=a->y;
        }
        if(s.tick==a->enrol){
            a->disk[0].scene=measure(a->x,a->y,0);
            match(a,1);match(a,2);
        }
        for(int kind=0;kind<3;kind++){
            Disk *d=a->disk+kind;
            if(!d->found || (kind&&s.tick>a->enrol+NEXT))continue;
            if(kind&&!d->changed&&worked(&d->scene))d->changed=s.tick;
            for(int j=0;j<s.n;j++){
                Mote *p=s.life+j;
                assert(p->id<PEOPLE);
                Stay *v=d->stays+p->id;
                if(inside(p->x,p->y,&d->scene)){
                    if(v->from&&v->last<s.tick-1)emit(a,kind,p->id,v);
                    if(!v->from)v->from=s.tick;
                    v->last=s.tick;
                }else if(v->from&&!v->away&&d2(p->x,p->y,d->scene.x,d->scene.y)>sq(AWAY))v->away=s.tick;
            }
        }
    }
    Positions *r=history+s.tick%PRIOR;
    r->n=s.n;r->epoch=s.epoch;
    for(int j=0;j<s.n;j++){r->x[j]=s.life[j].x;r->y[j]=s.life[j].y;}
}
static void finish_areas(void){
    for(int i=0;i<nArea;i++){
        Area *a=areas+i;
        assert(a->through>=a->enrol);
        for(int kind=0;kind<3;kind++){
            Disk *d=a->disk+kind;
            Scene b=d->scene;
            for(int id=1;id<PEOPLE;id++)emit(a,kind,id,d->stays+id);
            fprintf(matches,"%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%d,%d,%d,%d,%d,%d,%d\n",
                a->site,a->enrol,a->through,kind,d->found,b.x,b.y,b.height,b.fertility,b.shade,b.n,b.traffic,
                b.food,b.pearls,b.worked,d->changed,d->solo,d->paired);
        }
    }
}
int main(int argc,char **argv){
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
    assert(argc==3);
    int seed=atoi(argv[1]),social=atoi(argv[2]),cases;
    assert(seed>=71001&&seed<=71048&&(social==0||social==1));
    char file[64];
    sprintf_s(file,sizeof file,"enrol-%d-%d.txt",seed,social);
    FILE *input=NULL;
    assert(!fopen_s(&input,file,"r")&&input);
    assert(fscanf_s(input,"%d",&nArea)==1&&nArea>=0&&nArea<=AREAS);
    for(int i=0;i<nArea;i++){
        Area *a=areas+i;
        assert(fscanf_s(input,"%d%d%d%d%f%f",&a->site,&a->epoch,&a->start,&a->enrol,&a->x,&a->y)==6);
        assert(a->site==i+1&&a->start<=a->enrol&&a->enrol<=28800);
    }
    assert(fscanf_s(input,"%d",&cases)==1&&cases>=0&&cases<=3);
    for(int i=0;i<cases;i++){
        Trial *t=tests+i;
        assert(fscanf_s(input,"%d%d%d%d%d%d",&t->block,&t->grab,&t->tick,&t->maker,&t->p,&t->q)==6);
        assert(t->grab<=t->tick&&t->grab>9600*t->block&&t->tick+HORIZON<=9600*(t->block+1));
    }
    assert(!fclose(input));
    const char *tag=social?"1":"0";
    trials=report("trials",seed,tag,"block,grab,tick,maker,p,q,mode,applied,fixedTicks,died,carrying,effort,fee,saving,guestSaving,start,energy,alive,assist,meals,kids,n,totalEnergy,births,deaths,epoch,hash,tideHash,socialHash");
    stays=report("stays",seed,tag,"site,kind,id,from,to,away");
    matches=report("matches",seed,tag,"site,enrol,through,kind,found,x,y,height,fertility,shade,n,traffic,food,pearls,worked,changed,solo,paired");
    plain=report("replay",seed,tag,"tick,hash,tideHash,socialHash,cases");
    if(social)ll_init_social(&world,seed);else ll_init_wild(&world,seed);
    int checked=0;
    for(int k=1;k<=28800;k++){
        if(checked<cases&&k==tests[checked].grab)experiment(tests+checked);
        ll_step(&world,1);
        watch();
        if(checked<cases&&k==tests[checked].tick+HORIZON){
            assert(!memcmp(&expected,&world,sizeof world));
            checked++;
        }
    }
    assert(checked==cases&&ll_valid(&world));
    finish_areas();
    fprintf(plain,"%d,%u,%u,%u,%d\n",s.tick,ll_hash(&world),ll_tide_hash(&world),ll_social_hash(&world),checked);
    FILE *files[]={trials,stays,matches,plain};
    for(int i=0;i<sizeof files/sizeof *files;i++){assert(!ferror(files[i]));assert(!fclose(files[i]));}
    return 0;
}
