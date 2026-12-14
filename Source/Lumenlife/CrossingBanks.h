#ifndef LUMEN_CROSSING_BANKS_H
#define LUMEN_CROSSING_BANKS_H

// C11 and C++. Native XY throughout. The map is copied at departure.
// Feed only completed observations through the displayed tick. Rebuild
// from the same first sample on rewind, separately for each replay arm.
#include <math.h>
#include <string.h>

enum { CROSSING_COLUMNS=181, CROSSING_ROWS=118,
       CROSSING_MAP=CROSSING_COLUMNS*CROSSING_ROWS, CROSSING_SAMPLES=129 };
enum { CROSSING_INCOMPLETE=-1, CROSSING_PENDING=0, CROSSING_OTHER_BANK,
       CROSSING_RETURN, CROSSING_SAME_BANK };
typedef struct {
    int ready,level;
    unsigned char height[CROSSING_MAP];
    unsigned short root[CROSSING_MAP];
} CrossingBanks;
typedef struct {
    int tick,epoch,id,birth;
    float x,y,radius,angle;
} CrossingPoint;
typedef struct {
    int outcome,samples,fromBank,toBank,wet;
    CrossingPoint departure,entry,exit,last;
} CrossingTrack;

static inline int crossing_root(const CrossingBanks *b,int i){
    while(b->root[i]!=i+1)i=b->root[i]-1;
    return i;
}
static inline void crossing_join(CrossingBanks *b,int i,int j){
    i=crossing_root(b,i);j=crossing_root(b,j);
    if(i<j)b->root[j]=(unsigned short)(i+1);
    else b->root[i]=(unsigned short)(j+1);
}

// Each dry component is named by its lowest row-major vertex, one-based
// in the full map. The same terrain and level serve both replay arms.
// The supplied native starting coordinate must lie on the map. It never
// crops the search, even when a bay closes a long way from the traveller.
static inline int crossing_banks(CrossingBanks *b,const unsigned char *height,
                                 int count,int level,float x,float y){
    if(!b)return 0;
    memset(b,0,sizeof *b);
    if(!height||count!=CROSSING_MAP||level<0||level>256||
       !(x>=0&&x<=1800&&y>=0&&y<=1170))return 0;
    b->level=level;
    memcpy(b->height,height,CROSSING_MAP);
    for(int j=0;j<CROSSING_ROWS;j++)for(int i=0;i<CROSSING_COLUMNS;i++){
        int k=i+j*CROSSING_COLUMNS;
        if(b->height[k]>level){
            b->root[k]=(unsigned short)(k+1);
            if(i&&b->root[k-1])crossing_join(b,k,k-1);
            if(j&&b->root[k-CROSSING_COLUMNS])crossing_join(b,k,k-CROSSING_COLUMNS);
        }
        if(!i||!j)continue;
        // Diagonally dry corners connect only if the bilinear saddle
        // is strictly above water. An exact touch at sea level is wet.
        int tl=k-CROSSING_COLUMNS-1,tr=tl+1,bl=k-1;
        int a=b->height[tl]-level,c=b->height[tr]-level;
        int d=b->height[bl]-level,e=b->height[k]-level;
        if(a>0&&e>0&&c<=0&&d<=0&&a*e>c*d)crossing_join(b,tl,k);
        if(c>0&&d>0&&a<=0&&e<=0&&c*d>a*e)crossing_join(b,tr,bl);
    }
    for(int i=0;i<CROSSING_MAP;i++)if(b->root[i])
        b->root[i]=(unsigned short)(crossing_root(b,i)+1);
    b->ready=1;
    return 1;
}

// Return the component at a point, zero for wet and -1 outside the map.
// Follow the higher interpolated row and then its higher endpoint. Each
// segment is linear, so a dry point reaches a vertex without crossing water.
static inline int crossing_bank_at(const CrossingBanks *b,float x,float y,float *above){
    if(!b||!b->ready||!above||!(x>=0&&x<=1800&&y>=0&&y<=1170))return -1;
    float px=.1f*x,py=.1f*y;
    if(px>179.999f)px=179.999f;
    if(py>116.999f)py=116.999f;
    int i=(int)px,j=(int)py;
    float u=px-i,v=py-j;
    int k=i+j*CROSSING_COLUMNS;
    const unsigned char *h=b->height;
    float upper=h[k]*(1-u)+h[k+1]*u;
    float lower=h[k+CROSSING_COLUMNS]*(1-u)+h[k+CROSSING_COLUMNS+1]*u;
    *above=upper*(1-v)+lower*v-b->level;
    if(*above<=0)return 0;
    if(lower>upper)k+=CROSSING_COLUMNS;
    if(h[k+1]>h[k])k++;
    if(!b->root[k])return -1;
    return b->root[k];
}

// Match the native dryArea disk, including the engine's sine approximation.
static inline float crossing_sine(float x){
    const float pi=3.14159265f;
    if(x>pi)x-=2*pi;
    float y=1.27323954f*x-.405284735f*x*fabsf(x);
    return y*(.775f+.225f*fabsf(y));
}
static inline float crossing_unit(float x){return x<0?0:x>1?1:x;}
static inline int crossing_ground(const CrossingBanks *b,const CrossingPoint *p,float *dry){
    if(!p||!dry||!(p->radius>0&&p->radius<=17))return -1;
    float h=0;
    int bank=crossing_bank_at(b,p->x,p->y,&h);
    if(bank<0)return -1;
    float scale=.5f/(.17f*p->radius);
    float total=2*crossing_unit(.5f+scale*h);
    for(int i=0;i<8;i++){
        float a=i*6.28318531f*.125f-3.14159265f;
        float x=p->x+p->radius*crossing_sine(a+1.5707963f);
        float y=p->y+p->radius*crossing_sine(a);
        if(crossing_bank_at(b,x,y,&h)<0)return -1;
        total+=crossing_unit(.5f+scale*h);
    }
    *dry=b->level==256?0:total*.1f;
    return bank;
}

// Zero initialise once. Missing ticks, identity changes or missing terrain
// invalidate the observation. A bank outcome says nothing about footing.
static inline int crossing_sample(const CrossingBanks *b,CrossingTrack *t,const CrossingPoint *p){
    if(!t)return 0;
    if(!b||!p||t->outcome==CROSSING_INCOMPLETE||t->samples>=CROSSING_SAMPLES||
       p->tick<0||p->tick>2000000000||p->epoch<1||p->id<1||p->birth>p->tick||
       !(p->x>=0&&p->x<=1800&&p->y>=0&&p->y<=1170&&p->radius>0&&p->radius<=17&&
         p->angle>=-3.141593f&&p->angle<=3.141593f))goto invalid;
    if(t->samples&&(p->tick!=t->last.tick+1||p->epoch!=t->last.epoch||
       p->id!=t->last.id||p->birth!=t->last.birth))goto invalid;
    t->last=*p;t->samples++;
    if(t->outcome==CROSSING_PENDING){
        float dry=0;
        int bank=crossing_ground(b,p,&dry);
        if(bank<0)goto invalid;
        if(!bank&&t->fromBank){
            if(!t->wet)t->entry=*p;
            t->wet++;
        }else if(bank&&dry>=.74f){
            if(!t->wet){t->departure=*p;t->fromBank=bank;}
            else{
                t->toBank=bank;t->exit=*p;
                float dx=p->x-t->departure.x,dy=p->y-t->departure.y;
                float diameter=2*t->departure.radius;
                t->outcome=bank!=t->fromBank?CROSSING_OTHER_BANK:
                    dx*dx+dy*dy<=diameter*diameter?CROSSING_RETURN:CROSSING_SAME_BANK;
            }
        }
    }
    return 1;
invalid:
    memset(t,0,sizeof *t);
    t->outcome=CROSSING_INCOMPLETE;
    return 0;
}
#endif
