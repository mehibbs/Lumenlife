#pragma once
#include "../../LumenCore/Core/reed_contact.h"

// Transform the light into the reed frame and intersect a strip with
// circular ends. Sample without the solver's cells or interval bounds,
// then refine the first entry. This alone cannot certify a near miss.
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
