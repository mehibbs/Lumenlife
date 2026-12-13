#ifndef LL_REED_CONTACT_H
#define LL_REED_CONTACT_H

// Internal, tick-local C interface. Capture immediately around mat_haul.
// Resolve after ALL hauls and ordinary feeding, before rebuilding senseGrid.
// A release or a missing endpoint never supplies a sweep. Do not substitute
// the hand position, the beginning of a carry, or a previous slot occupant.
#include <math.h>
#include "material_types.h"

enum { REED_LIGHTS=320, REED_CELLS=150, REED_HELD=1, REED_LIMIT=128, REED_DEPTH=28 };
typedef struct { float x,y,angle; int born,holder; } LLReedPose;
typedef struct {
    int tick,piece,release; // One-based frond. Only REED_HELD qualifies, zero is unknown.
    float half,width;
    LLReedPose before,after;
} LLReedSweep;
typedef struct { float x,y; int type,birth; unsigned generation; } LLReedLight;
typedef struct {
    int tick;
    const int *head,*next; // Native 15 x 10 light lists, zero-based, -1 terminates.
    const void *user;
    LLReedLight (*read)(const void *user,int index); // Frozen post-feed slot.
    float (*height)(const void *user,float x,float y); // elevation - coast at tick.
} LLReedScene;
typedef struct {
    double time; // Fraction of this haul, in [0,1).
    int tick,light,birth; // One-based light. Birth at tick zero is valid.
    unsigned generation; // Nonzero instance within this context, including same-tick reuse.
    int piece,born,holder,contenders;
    float x0,y0,x1,y1,along; // Signed material coordinate at contact.
    float contactX,contactY; // Nearest point on the spine at time of contact.
    int expires; // First scheduled expiry check.
} LLReedMove;
typedef struct {
    // Pairs surviving spatial pruning, pushes before arbitration, lights
    // with multiple pushes, vetoed winners and lights with unresolved contact.
    // Iterations and worst count squared-distance samples, total and per pair.
    int moving,pairs,hits,contested,blocked,unresolved,iterations,worst;
} LLReedStats;

// The centre travels linearly. The axis follows the shorter arc in radians.
// Minimise squared distance over the whole spine, including both round caps.
typedef struct {
    double x,y,vx,vy,angle,turn,half,radius,curvature;
    int evaluations;
} LLReedPath;
static double reed_gap(LLReedPath *p,double t){
    double x=p->x-t*p->vx,y=p->y-t*p->vy,a=p->angle+t*p->turn;
    double u=cos(a),v=sin(a),along=x*u+y*v;
    if(along>p->half)along=p->half;
    if(along< -p->half)along=-p->half;
    x-=along*u;y-=along*v;p->evaluations++;
    return x*x+y*y-p->radius*p->radius;
}

// For each fixed point on the reed, gap'' <= 2 * curvature. Thus the
// endpoint chord minus curvature * (t-lo) * (hi-t) bounds its gap below.
// The minimum over the spine inherits that bound. Search left first, never
// stepping over an untested tip arc. Return -1 on unresolved grazing.
static int reed_enter(LLReedPath *p,double lo,double hi,double left,double right,int depth,double *time){
    double bound=p->curvature*(hi-lo)*(hi-lo);
    if(right>=0&&(left>=bound||right>=bound))return 0;
    if(depth==REED_DEPTH){
        if(right>=0)return -1;
        *time=left==0?lo:hi;
        return 1;
    }
    if(p->evaluations>=REED_LIMIT)return -1;
    double mid=(lo+hi)*.5,gap=reed_gap(p,mid);
    int first=reed_enter(p,lo,mid,left,gap,depth+1,time);
    if(first)return first;
    return reed_enter(p,mid,hi,gap,right,depth+1,time);
}

// Round each component toward the source so float storage cannot enlarge
// either a short remaining stroke or the two-unit displacement limit.
static float reed_shift(float x,double delta){
    float y=(float)(x+delta);
    return fabs((double)y-x)>fabs(delta)?nextafterf(y,x):y;
}
static int reed_push(LLReedPath *p,const LLReedLight *light,LLReedMove *move){
    double time=0,start=reed_gap(p,0);
    if(start>0){
        double end=reed_gap(p,1);
        int found=reed_enter(p,0,1,start,end,0,&time);
        if(found<=0)return found;
    }
    double x=p->x-time*p->vx,y=p->y-time*p->vy,a=p->angle+time*p->turn;
    double u=cos(a),v=sin(a),along=x*u+y*v;
    if(along>p->half)along=p->half;
    if(along< -p->half)along=-p->half;
    x-=along*u;y-=along*v;
    double vx=p->vx-p->turn*along*v,vy=p->vy+p->turn*along*u;
    // The nearest material point must approach the light, or already
    // coincide with it. A receding overlap and a fixed pivot do no work.
    if(x*vx+y*vy<=0&&x*x+y*y>1e-18)return 0;
    double speed=sqrt(vx*vx+vy*vy);
    if(speed==0)return 0;
    double duration=1-time;
    if(speed*duration>2)duration=2/speed;
    move->time=time;move->along=(float)along;
    move->contactX=(float)(light->x-x);move->contactY=(float)(light->y-y);
    move->x0=light->x;move->y0=light->y;
    move->x1=reed_shift(light->x,duration*vx);
    move->y1=reed_shift(light->y,duration*vy);
    return move->x0!=move->x1||move->y0!=move->y1;
}

// Match the wild nutrition bands, splitting the shallows at land().
static int reed_band(float h){
    return h< -24?1:h<=0?2:h<=8?3:h<=32?4:5;
}
static int reed_allowed(const LLReedScene *scene,const LLReedMove *m){
    if(!(m->x1>=0&&m->x1<=1800&&m->y1>=0&&m->y1<=1170))return 0;
    // Native relief is bilinear on a ten-unit lattice. Check all corners
    // of the swept box, including any intervening seam. This conservative
    // test also rejects a crossing that returns to the original band.
    float xs[]={m->x0,m->x1,0},ys[]={m->y0,m->y1,0};
    int nx=1+(m->x0!=m->x1),ny=1+(m->y0!=m->y1);
    int i=(int)(m->x0/10),j=(int)(m->x1/10);
    if(i!=j)xs[nx++]=10.f*(i>j?i:j);
    i=(int)(m->y0/10);j=(int)(m->y1/10);
    if(i!=j)ys[ny++]=10.f*(i>j?i:j);
    int band=0;
    for(int ix=0;ix<nx;ix++)for(int iy=0;iy<ny;iy++){
        float h=scene->height(scene->user,xs[ix],ys[iy]);
        if(!isfinite(h)||(band&&band!=reed_band(h)))return 0;
        band=reed_band(h);
    }
    return 1;
}
static int reed_cell(double x,int last){
    return x<=0?0:x>=120*last?last:(int)(x/120);
}
static int reed_pose_valid(LLReedPose p){
    return p.x>=0&&p.x<=1800&&p.y>=0&&p.y<=1170&&fabs(p.angle)<=3.1415927f;
}

// Pure query. Scope all IDs to the caller's run and era. Return one move
// per light, ordered by slot. No partial output on invalid input (-1) or
// insufficient space (-2). A missing or unresolved instance cannot move.
// The caller applies only x1,y1 together after validating the instances.
static int reed_contacts(const LLReedSweep *sweeps,int count,const LLReedScene *scene,
                         LLReedMove *out,int capacity,LLReedStats *stats){
    LLReedStats work={0};
    if(stats)*stats=work;
    if(count<0||count>MAT_MAX||capacity<0||(!out&&capacity)||(!sweeps&&count))return -1;
    if(!count)return 0;
    if(!scene||scene->tick<=0||scene->tick>2000000000||
       !scene->head||!scene->next||!scene->read||!scene->height)return -1;
    LLReedMove best[REED_LIGHTS];
    int touches[REED_LIGHTS]={0};
    unsigned char seen[MAT_MAX]={0},visited[REED_LIGHTS]={0};
    for(int k=0;k<count;k++){
        const LLReedSweep *r=sweeps+k;
        LLReedPose a=r->before,b=r->after;
        if(r->tick!=scene->tick||r->release!=REED_HELD||a.holder<=0||a.holder!=b.holder||
           a.born<0||a.born!=b.born||a.born>r->tick)continue;
        if(r->piece<1||r->piece>MAT_MAX||seen[r->piece-1]||
           !reed_pose_valid(a)||!reed_pose_valid(b)||
           !(r->half>=14&&r->half<=27&&r->width>=6&&r->width<=10))return -1;
        seen[r->piece-1]=1;
        LLReedPath path={0};
        path.vx=(double)b.x-a.x;path.vy=(double)b.y-a.y;
        path.half=r->half;path.radius=r->width*.5;
        path.angle=a.angle;path.turn=(double)b.angle-a.angle;
        const double pi=3.14159265f;
        if(path.turn>pi)path.turn-=2*pi;
        if(path.turn< -pi)path.turn+=2*pi;
        if(!path.vx&&!path.vy&&!path.turn)continue;
        work.moving++;
        // Bound even a fast rotation by the whole spine radius at every
        // centre on the haul, not just the two endpoint silhouettes.
        double reach=path.half+path.radius;
        double x0=(a.x<b.x?a.x:b.x)-reach,x1=(a.x>b.x?a.x:b.x)+reach;
        double y0=(a.y<b.y?a.y:b.y)-reach,y1=(a.y>b.y?a.y:b.y)+reach;
        double speed=sqrt(path.vx*path.vx+path.vy*path.vy)+path.half*fabs(path.turn);
        for(int cy=reed_cell(y0,9);cy<=reed_cell(y1,9);cy++)
        for(int cx=reed_cell(x0,14);cx<=reed_cell(x1,14);cx++){
            for(int i=scene->head[15*cy+cx];i!=-1;i=scene->next[i]){
                if(i<0||i>=REED_LIGHTS||visited[i]==r->piece)return -1;
                visited[i]=(unsigned char)r->piece;
                LLReedLight l=scene->read(scene->user,i);
                if(l.type!=1||!l.generation||l.birth<0||l.birth>scene->tick)continue;
                int expires=(l.birth/16+87)*16; // Strict age > 86 s, checked every 16 ticks.
                if(scene->tick>=expires||l.x<x0||l.x>x1||l.y<y0||l.y>y1)continue;
                if(!(l.x>=0&&l.x<=1800&&l.y>=0&&l.y<=1170))return -1;
                path.x=(double)l.x-a.x;path.y=(double)l.y-a.y;
                double endX=path.x-path.vx,endY=path.y-path.vy;
                double d0=path.x*path.x+path.y*path.y,d1=endX*endX+endY*endY;
                double farthest=sqrt(d0>d1?d0:d1)+path.half;
                path.curvature=speed*speed+farthest*path.half*path.turn*path.turn;
                LLReedMove hit={0};
                path.evaluations=0;
                int contact=reed_push(&path,&l,&hit);
                work.pairs++;work.iterations+=path.evaluations;
                if(work.worst<path.evaluations)work.worst=path.evaluations;
                if(contact<0){touches[i]=-1;continue;}
                if(!contact)continue;
                work.hits++;
                if(touches[i]<0)continue;
                // Compare the frozen light before filtering destinations.
                // Equal contact times use the lower stable frond slot.
                if(!touches[i]||hit.time<best[i].time||
                   (hit.time==best[i].time&&r->piece<best[i].piece)){
                    hit.tick=r->tick;hit.light=i+1;hit.birth=l.birth;hit.generation=l.generation;
                    hit.piece=r->piece;hit.born=a.born;hit.holder=a.holder;hit.expires=expires;
                    best[i]=hit;
                }
                touches[i]++;
            }
        }
    }
    int n=0;
    for(int i=0;i<REED_LIGHTS;i++){
        if(touches[i]<0){work.unresolved++;continue;}
        if(!touches[i])continue;
        if(touches[i]>1)work.contested++;
        if(!reed_allowed(scene,best+i)){work.blocked++;continue;}
        if(n>=capacity)return -2;
        best[i].contenders=touches[i];
        best[n++]=best[i];
    }
    for(int i=0;i<n;i++)out[i]=best[i];
    if(stats)*stats=work;
    return n;
}
#endif
