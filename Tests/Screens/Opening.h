#pragma once
// Descriptive check on a single frozen step. For two disjoint straight
// spines a shortest connector touches at least one tip. Require the light
// to cross that connector inside the wet opening, clear of both surfaces.
typedef struct { double x,y; } ScreenXY;
typedef struct { int tick,neighbour,born; double width,clearance; } ScreenOpening;

static ScreenXY spine_point(const LLFrond *p,double distance){
    return (ScreenXY){p->x+distance*cos(p->angle),p->y+distance*sin(p->angle)};
}
static ScreenXY near_spine(const LLFrond *p,ScreenXY xy){
    double d=(xy.x-p->x)*cos(p->angle)+(xy.y-p->y)*sin(p->angle);
    return spine_point(p,fmax(-p->half,fmin(p->half,d)));
}
static double wet_radius(const LLFrond *p,ScreenXY xy){
    double depth=coast()-elevation((float)xy.x,(float)xy.y);
    return fmin(depth,.5*p->width)*p->wet*(1.-p->wear);
}
static void screen_opening(ScreenOpening *best,const LLFrond *pieces,int count,int piece,
                           double x0,double y0,double x1,double y1){
    const LLFrond *p=pieces+piece-1;
    if(p->owner||(x0==x1&&y0==y1))return;
    for(int i=0;i<count;i++){
        const LLFrond *q=pieces+i;
        if(i==piece-1||q->owner)continue;
        // A local gap can span at most one maximum reed length between
        // tips. Ignore remote pairs across open sea.
        double reach=p->half+q->half+54.;
        if(fabs(p->x-q->x)>reach||fabs(p->y-q->y)>reach)continue;
        for(int side=0;side<2;side++)for(int sign=-1;sign<=1;sign+=2){
            const LLFrond *u=side?p:q,*v=side?q:p;
            ScreenXY a=spine_point(u,sign*u->half),b=near_spine(v,a),back=near_spine(u,b);
            if(hypot(back.x-a.x,back.y-a.y)>1e-8)continue;
            double dx=b.x-a.x,dy=b.y-a.y,len=hypot(dx,dy);
            if(len>54||len<=0)continue;
            double before=(x0-a.x)*dy-(y0-a.y)*dx,after=(x1-a.x)*dy-(y1-a.y)*dx;
            if(!before||before*after>0)continue;
            double f=before/(before-after);
            double along=((x0+f*(x1-x0)-a.x)*dx+(y0+f*(y1-y0)-a.y)*dy)/len;
            double r=wet_radius(u,a),w=wet_radius(v,b);
            if(r<=0||w<=0||along<=r||along>=len-w)continue;
            double width=len-r-w;
            if(!best->tick||width<best->width)
                *best=(ScreenOpening){s.tick,i+1,q->born,width,fmin(along-r,len-w-along)};
        }
    }
}
