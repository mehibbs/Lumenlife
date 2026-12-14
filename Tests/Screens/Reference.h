#pragma once
#include "Scene.h"

// Independent distance query on the segment between the two tips. Find
// the minimum by bisecting the derivative of squared distance, then bisect
// the first crossing. No strip intersections, roots or spatial pruning.
typedef struct {
    double x,y,dx,dy,ax,ay,bx,by;
} TrialRay;
static double separation(const TrialRay *ray,double t,LLFlowHit *hit){
    double x=ray->x+t*ray->dx,y=ray->y+t*ray->dy;
    double vx=ray->bx-ray->ax,vy=ray->by-ray->ay;
    double u=((x-ray->ax)*vx+(y-ray->ay)*vy)/(vx*vx+vy*vy);
    u=u<0?0:u>1?1:u;
    hit->x=ray->ax+u*vx;hit->y=ray->ay+u*vy;
    hit->nx=x-hit->x;hit->ny=y-hit->y;hit->time=t;
    return hypot(hit->nx,hit->ny);
}
static int entering(const TrialRay *ray,const LLFlowHit *hit){
    return hit->nx*ray->dx+hit->ny*ray->dy<0;
}
static int reference_entry(const LLReedScene *scene,const LLFrond *p,const LLFlowMove *m,
                           LLFlowHit *hit){
    double hx=p->half*cos(p->angle),hy=p->half*sin(p->angle);
    TrialRay ray={m->x0,m->y0,(double)m->x1-m->x0,(double)m->y1-m->y0,
                  p->x-hx,p->y-hy,p->x+hx,p->y+hy};
    double start=separation(&ray,0,hit);
    if(!entering(&ray,hit))return 0;
    double depth=-scene->height(scene->user,(float)hit->x,(float)hit->y);
    hit->radius=fmin(depth,p->width/2.)*p->wet*(1.-p->wear);
    if(hit->radius<=0)return 0;
    if(start<=hit->radius)return 1;
    double lo=0,hi=1;
    if(separation(&ray,1,hit)>=hit->radius){
        if(entering(&ray,hit))return 0;
        for(int i=0;i<48;i++){
            double mid=(lo+hi)/2;
            separation(&ray,mid,hit);
            if(entering(&ray,hit))lo=mid;
            else hi=mid;
        }
        if(separation(&ray,hi,hit)>=hit->radius)return 0;
    }
    lo=0;
    for(int i=0;i<48;i++){
        double mid=(lo+hi)/2;
        if(separation(&ray,mid,hit)>hit->radius)lo=mid;
        else hi=mid;
    }
    separation(&ray,hi,hit);
    return 1;
}
static int exhaustive(const LLReedScene *scene,const LLFlowMove *path,int skip,int omit,
                      LLFlowHit *best){
    int n=0;
    for(int k=1;k<=s.materials.count;k++){
        const LLFrond *p=s.materials.pieces+k-1;
        if(k==skip||k==omit||p->owner||!p->wet||p->wear==1)continue;
        LLFlowHit candidate={0};
        if(!reference_entry(scene,p,path,&candidate))continue;
        // Ascending slots, opposite to native within-cell traversal.
        if(!n||candidate.time<best->time){*best=candidate;best->piece=k;}
        n++;
    }
    return n;
}

// Compare the winning slot, all contenders and the actual stored chord.
// A blocked chord isn't stored. Reconstruct its float rounding only for
// verifying the second pass against the exhaustive search.
static void reference(const LLReedScene *scene,const LLFlowMask *mask,const LLFlowBatch *result){
    LLFlowBatch freeStep;
    assert(shore_drift(scene,&freeStep)&&freeStep.stats.count==result->stats.count);
    for(int i=0;i<freeStep.stats.count;i++){
        const LLFlowMove *m=result->move+i;
        LLFlowMove path=freeStep.move[i];
        int omit=mask&&mask->light==path.light?mask->piece:0;
        LLFlowHit ref={0};
        int n=exhaustive(scene,&path,0,omit,&ref);
        assert(n==m->contenders&&ref.piece==m->piece);
        if(!n){assert(!memcmp(m,&path,sizeof path));continue;}
        const LLFrond *p=s.materials.pieces+m->piece-1;
        assert(m->light==path.light&&m->born==p->born&&m->revision==p->revision&&m->grabTick==p->grabTick);
        assert(fabs(ref.time-m->fraction)<1e-6&&fabs(ref.radius-m->radius)<1e-6);
        assert(fabs(ref.x-m->contactX)<.0001&&fabs(ref.y-m->contactY)<.0001);
        double dx=(double)path.x1-path.x0,dy=(double)path.y1-path.y0;
        if(m->limit){
            LLFlowHit hit;
            assert(flow_entry(scene,p,path.x0,path.y0,dx,dy,&hit)==1);
            flow_slide(&path,&hit);
            assert(m->x0==m->x1&&m->y0==m->y1);
            if(path.limit==FLOW_ROUNDING){assert(m->limit==FLOW_ROUNDING);continue;}
        }else{
            path.x1=m->x1;path.y1=m->y1;
        }
        // Project the free remainder onto the unit tangent independently.
        double length=hypot(ref.nx,ref.ny),tx=-ref.ny/length,ty=ref.nx/length;
        double travel=(1.-ref.time)*(tx*dx+ty*dy);
        assert(fabs(path.x0+dx*ref.time+travel*tx-path.x1)<.0002);
        assert(fabs(path.y0+dy*ref.time+travel*ty-path.y1)<.0002);
        assert(hypot((double)path.x1-path.x0,(double)path.y1-path.y0)<=hypot(dx,dy)+1e-12);
        LLFlowHit other={0};
        int second=exhaustive(scene,&path,m->piece,omit,&other);
        assert(m->limit==(second?FLOW_JAM:flow_allowed(scene,&path)?FLOW_CLEAR:FLOW_BOUNDARY));
    }
}
