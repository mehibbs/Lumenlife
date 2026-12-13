// Standalone swept-segment checks. No engine, animal positions or random stream.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../../Bridge/Core/reed_contact.h"

enum { TICK=1600 };
static LLReedLight food[320];
static int head[150],nextLight[320];
static float floorHeight,grade;

static LLReedLight read_light(const void *data,int index){
    return ((const LLReedLight*)data)[index];
}
static float height(const void *data,float x,float y){
    (void)data;(void)y;
    return floorHeight+grade*(x-120.f);
}
static float ridge(const void *data,float x,float y){
    (void)data;(void)y;
    return .25f-fabsf(x-120);
}
static LLReedScene scene={TICK,head,nextLight,food,read_light,height};
static LLReedMove result[320];
static LLReedStats stats;

static void reset(void){
    memset(food,0,sizeof food);
    memset(head,-1,sizeof head);
    floorHeight=-10;grade=0;
}
static void light(int number,float x,float y){
    int i=number-1,cell=(int)(x/120)+15*(int)(y/120);
    assert(i>=0&&i<320&&cell>=0&&cell<150&&!food[i].type);
    food[i]=(LLReedLight){x,y,1,TICK-3,(unsigned)(number+90)};
    nextLight[i]=head[cell];head[cell]=i;
}
static LLReedSweep sweep(int piece,float x,float y,float dx,float dy){
    LLReedPose start={x,y,0,400+piece,piece+30},end=start;
    end.x+=dx;end.y+=dy;
    return (LLReedSweep){TICK,piece,REED_HELD,20,8,start,end};
}
static int run(const LLReedSweep *sweeps,int n){
    LLReedLight frozen[320];
    memcpy(frozen,food,sizeof food);
    int moved=reed_contacts(sweeps,n,&scene,result,320,&stats);
    assert(moved>=0&&memcmp(frozen,food,sizeof food)==0);
    for(int i=0;i<moved;i++){
        const LLReedMove *m=result+i;
        assert(m->light>0&&m->light<=320&&(!i||m->light>result[i-1].light));
        const LLReedLight *p=food+m->light-1;
        assert(m->tick==TICK&&p->type==1&&m->generation==p->generation&&m->birth==p->birth);
        assert(m->x0==p->x&&m->y0==p->y&&m->expires>TICK);
        assert(m->time>=0&&m->time<1&&fabs(m->along)<=27);
        double d=hypot(m->x1-m->x0,m->y1-m->y0);
        assert(d>0&&d<=2);
    }
    return moved;
}

static void translations(void){
    for(int sign=-1;sign<=1;sign+=2){
        reset();
        LLReedSweep a=sweep(1,120,120,0,0);
        light(4,120,120);
        assert(!run(&a,1)); // Stationary coincidence.
        a.after.y+=sign*3;
        light(9,105,120+sign*6.f); // Opposite side of the cell edge.
        light(2,135,120-sign*2.f); // Separating overlap.
        light(6,127,120+sign*7.001f);
        assert(run(&a,1)==2&&result[0].light==4&&result[1].light==9);
        assert(result[0].time==0&&result[0].y1==120+sign*2);
        assert(fabs(result[1].time-2./3)<1e-7&&fabs(result[1].y1-(120+sign*7))<1e-5);

        reset();
        a=sweep(5,120,120,sign*20.f,0);
        light(320,120+sign*34.f,120); // Entire pass through the rounded tip.
        light(15,120+sign*35.f,124.001f);
        assert(run(&a,1)==1&&result[0].light==320);
        assert(result[0].time==.5&&result[0].along==sign*20&&result[0].x1==120+sign*36);
        assert(result[0].contactX==120+sign*30&&result[0].contactY==120);
    }
}

static void rotations(void){
    reset();
    LLReedSweep a=sweep(1,120,120,0,0);
    a.before.angle=-1.4f;a.after.angle=1.4f;
    light(1,143,120);light(2,97,120);light(3,120,120);light(4,144.001f,120);
    assert(run(&a,1)==2&&result[0].along==20&&result[1].along==-20);
    assert(result[0].time==result[1].time&&result[0].y1>120&&result[1].y1<120);
    double angle=acos((23.*23+20.*20-4.*4)/(2*23.*20));
    assert(fabs(result[0].time-(.5-angle/2.8))<1e-7);

    reset();
    a.before.angle=3.06f;a.after.angle=-3.06f;
    light(1,120,137); // A long turn across zero would hit this.
    light(2,139,124);
    assert(run(&a,1)==1&&result[0].light==2&&result[0].y1>124);
}

static void contenders(void){
    reset();
    light(1,120,120);light(100,120,119);
    LLReedSweep a[]={sweep(7,120,114,0,4),sweep(2,120,126,0,-4)};
    assert(run(a,2)==2&&stats.contested==2);
    assert(result[0].piece==2&&result[0].y1==118&&result[0].contenders==2);
    assert(result[1].piece==7&&result[1].y1==121&&result[1].time==.25);
    LLReedMove original[2]={result[0],result[1]};
    LLReedSweep reverse[]={a[1],a[0]};
    assert(run(reverse,2)==2&&!memcmp(original,result,sizeof original));
    LLReedMove guard=original[1];
    assert(reed_contacts(a,2,&scene,&guard,1,NULL)<0&&!memcmp(&guard,original+1,sizeof guard));
    a[0].release=0;
    assert(run(a,2)==2&&stats.contested==0);
    a[0].after.holder=0;a[0].release=2;
    assert(run(a,2)==2&&result[1].piece==2&&stats.contested==0);
    a[1].after.born++;assert(!run(a,2));
    a[1].after=a[1].before;a[1].after.y-=4;a[1].after.holder++;
    assert(!run(a,2));
    a[1].after.holder--;a[1].tick--;assert(!run(a,2));
    a[1].tick++;a[1].before.born=a[1].after.born=0;
    assert(run(a,2)==2&&result[0].born==0);
}

static void eligibility(void){
    reset();
    LLReedSweep a=sweep(1,95,120,4,0);
    for(int i=1;i<=5;i++)light(i,119.5f,120);
    food[0].type=0; // Still on the sensing list after feeding.
    food[1].type=2;
    food[2].birth=TICK-86*16-1;
    food[3].generation=0;
    food[4].birth=TICK-86*16;
    assert(run(&a,1)==1&&result[0].light==5&&result[0].expires==TICK+16);
    const float levels[]={-24,0,8,32};
    for(int i=0;i<4;i++){
        floorHeight=levels[i];grade=1;
        assert(!run(&a,1)&&stats.blocked==1);
        grade=-1;assert(!run(&a,1)&&stats.blocked==1);
        grade=0;assert(run(&a,1)==1);
    }
    scene.height=ridge;
    assert(!run(&a,1)&&stats.blocked==1); // Same endpoints' band, waterline in between.
    scene.height=height;
    reset();
    a=sweep(3,1774,1169,4,0);
    light(1,1799,1169);
    assert(!run(&a,1)&&stats.blocked==1);
}

// Slow reference for the finite scenes below. Transform the light into
// the reed frame and intersect a strip with circular ends. Sample all
// pairs without cells or spatial pruning and refine the first entry.
// Analytic tip and tangent fixtures cover events between sample times.
static double reference_distance(const LLReedSweep *a,const LLReedLight *l,double t,
                                 double turn,double *along,double *closing){
    double angle=a->before.angle+t*turn,c=cos(angle),v=sin(angle);
    double dx=(double)a->after.x-a->before.x,dy=(double)a->after.y-a->before.y;
    double x=l->x-(a->before.x+dx*t),y=l->y-(a->before.y+dy*t);
    double u=c*x+v*y,w=c*y-v*x;
    *along=fmax(-a->half,fmin(a->half,u));
    *closing=(u-*along)*(c*dx+v*dy)+w*(c*dy-v*dx+turn*(*along));
    return hypot(fmax(0,fabs(u)-a->half),w)-a->width*.5;
}
static int reference_pair(const LLReedSweep *a,const LLReedLight *l,double *time,
                          double *x,double *y){
    double angle=(double)a->after.angle-a->before.angle;
    double turn=atan2(sin(angle),cos(angle));
    double u=0,closing=0,lo=0,hi=0;
    int steps=2048;
    for(int j=0;j<=steps;j++){
        hi=(double)j/steps;
        if(reference_distance(a,l,hi,turn,&u,&closing)<=0)break;
        if(j==steps)return 0;
        lo=hi;
    }
    for(int i=0;i<40;i++){
        double mid=.5*(lo+hi);
        if(reference_distance(a,l,mid,turn,&u,&closing)<=0)hi=mid;
        else lo=mid;
    }
    double d=reference_distance(a,l,hi,turn,&u,&closing);
    if(closing<=0&&d+a->width*.5>1e-9)return 0;
    double theta=a->before.angle+hi*turn;
    double vx=(double)a->after.x-a->before.x-u*turn*sin(theta);
    double vy=(double)a->after.y-a->before.y+u*turn*cos(theta);
    double speed=hypot(vx,vy);
    if(!speed||hi==1)return 0;
    double scale=fmin(1-hi,2/speed);
    *time=hi;*x=l->x+scale*vx;*y=l->y+scale*vy;
    return 1;
}
static void all_pairs(void){
    reset();
    LLReedSweep moves[]={sweep(18,108,126,22,-7),sweep(5,136,114,-17,12),
                         sweep(9,130,129,-8,-9),sweep(2,123,121,0,0)};
    moves[0].before.angle=.3f;moves[0].after.angle=.475f;
    moves[1].half=14;moves[1].width=6;moves[1].before.angle=2;moves[1].after.angle=-2.3f;
    moves[2].half=27;moves[2].width=10;moves[2].before.angle=.7f;moves[2].after.angle=-.8f;
    moves[3].before.angle=1.4f;moves[3].after.angle=-1.6f;
    for(int j=0;j<15;j++)for(int i=0;i<15;i++)
        light(1+15*j+i,85.3f+i*5.1f,84.2f+j*5.3f);
    light(317,380,520);light(295,500,580);
    int n=run(moves,4),checked=0,pairs=0,contested=0;
    assert(!stats.unresolved&&stats.worst<=REED_LIMIT);
    for(int i=0;i<320;i++)if(food[i].type){
        int winner=0,seen=0;
        double earliest=2,x=0,y=0;
        for(int j=0;j<4;j++){
            double t,dx,dy;
            pairs++;
            if(!reference_pair(moves+j,food+i,&t,&dx,&dy))continue;
            seen++;
            if(t<earliest||(t==earliest&&moves[j].piece<winner)){
                earliest=t;winner=moves[j].piece;x=dx;y=dy;
            }
        }
        if(!winner)continue;
        assert(checked<n);
        const LLReedMove *m=result+checked++;
        assert(m->light==i+1&&m->piece==winner&&m->contenders==seen);
        assert(fabs(earliest-m->time)<2e-6&&fabs(m->x1-x)<.00003&&fabs(m->y1-y)<.00003);
        contested+=seen>1;
    }
    assert(checked==n&&n>20&&contested>0&&contested==stats.contested&&stats.pairs<pairs);
    printf("PASS %d exhaustive pairs, %d narrow, %d moves, %d contested, %d unresolved, "
           "%d distance evaluations, max %d/pair\n",
           pairs,stats.pairs,n,contested,stats.unresolved,stats.iterations,stats.worst);
}
static void limits(void){
    reset();
    LLReedSweep a=sweep(1,120,120,20,0);
    light(3,150,124); // A grazing tip followed by a tangent slide.
    assert(!run(&a,1)&&stats.unresolved==1&&stats.worst<=REED_LIMIT);
    printf("PASS tangent withheld, %d unresolved, %d evaluations\n",stats.unresolved,stats.iterations);
    nextLight[2]=2;
    assert(reed_contacts(&a,1,&scene,result,320,NULL)<0);
    reset();
    for(int i=320;i>0;i--)light(i,150,120);
    assert(run(&a,1)==320);
    assert(reed_contacts(NULL,0,NULL,NULL,0,NULL)==0);
    a.after.x=NAN;
    assert(reed_contacts(&a,1,&scene,result,320,NULL)<0);
    printf("PASS full pool, cycles, non-finite pose, empty query, move %zu B, sweep %zu B\n",
           sizeof(LLReedMove),sizeof(LLReedSweep));
}

int main(void){
    translations();
    rotations();
    contenders();
    eligibility();
    puts("PASS stationary, mirrored pulls and sweeps, both tips, wrap, release, identity, feeding and bounds");
    all_pairs();
    limits();
    return 0;
}
