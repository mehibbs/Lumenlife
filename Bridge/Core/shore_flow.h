#ifndef LL_SHORE_FLOW_H
#define LL_SHORE_FLOW_H

#include "reed_contact.h"

// Query a frozen pool after supply and decay, BEFORE senseGrid. Only read,
// height, tick and user are used from the scene. No grid survives a drift.
// The caller owns the batch, checks its scope and commits only x1,y1, all
// together. Ordinary feeding and the later held sweep remain separate.
enum { FLOW_STILL, FLOW_CURRENT, FLOW_UNWORKED, FLOW_ALL };
enum { FLOW_UNTOUCHED=1, FLOW_LINKED, FLOW_HANDLED, FLOW_PLACED };
enum { FLOW_CLEAR, FLOW_JAM, FLOW_BOUNDARY, FLOW_ROUNDING };
typedef struct {
    int light,birth;
    unsigned generation;
    int piece,born,revision,grabTick;
} LLFlowMask;
typedef struct {
    int tick,light,birth; // One-based slot. Birth tick zero is valid.
    unsigned generation;
    int expires;
    float x0,y0,freeX,freeY,x1,y1;
    // First incoming obstruction, or piece zero for free drift. Contact
    // XY is the nearest spine point, fraction along the free step.
    int piece,born,revision,grabTick,kind,contenders,limit;
    float fraction,contactX,contactY,radius;
} LLFlowMove;
typedef struct {
    int count,singles,shallow,vetoed;
    int reeds,visits,pairs,contacts,stalled,jams;
} LLFlowStats;
typedef struct {
    LLFlowStats stats;
    LLFlowMove move[REED_LIGHTS]; // Only [0,count) is defined, in slot order.
} LLFlowBatch;

// Recheck the original instance before applying a batch. The caller must
// also preserve run, rules, era and the same frozen terrain and material.
static int flow_current(const LLReedScene *scene,const LLFlowMove *m){
    if(!scene||!scene->read||!m||scene->tick!=m->tick||m->light<1||
       m->light>REED_LIGHTS||!m->generation||m->birth<0||m->birth>m->tick||
       m->tick>=m->expires)return 0;
    LLReedLight l=scene->read(scene->user,m->light-1);
    return l.type==1&&l.birth==m->birth&&l.generation==m->generation&&
           l.x==m->x0&&l.y==m->y0;
}
static int flow_allowed(const LLReedScene *scene,const LLFlowMove *m){
    LLReedMove path={0};
    path.x0=m->x0;path.y0=m->y0;path.x1=m->x1;path.y1=m->y1;
    return reed_allowed(scene,&path);
}

// Rotate the grade through a right angle. A unit slope reaches full
// speed, flat water has none. A 32-second triangular tide reverses the
// sign each half cycle. The same point has zero mean forcing over a
// cycle. Max 3 units/s, independent of a light's birthplace or a mouth.
static int shore_drift(const LLReedScene *scene,LLFlowBatch *out){
    LLFlowStats work={0};
    if(!out)return 0;
    out->stats=work;
    if(!scene||!scene->read||!scene->height||scene->tick<1||scene->tick>2000000000)return 0;
    const double speed=(fabs(scene->tick%512-256.)-128.)*(3./(16.*128.));
    for(int i=0;i<REED_LIGHTS;i++){
        LLReedLight l=scene->read(scene->user,i);
        if(!l.type||l.type==2)continue;
        if(l.type!=1||!l.generation||l.birth<0||l.birth>scene->tick||
           !(l.x>=0&&l.x<=1800&&l.y>=0&&l.y<=1170))return 0;
        int expires=(l.birth/16+87)*16;
        if(scene->tick>=expires)continue;
        work.singles++;
        float h=scene->height(scene->user,l.x,l.y);
        if(!isfinite(h))return 0;
        if(h< -24||h>=0)continue;
        work.shallow++;
        if(!speed)continue;
        double gx=(double)scene->height(scene->user,l.x+5,l.y)-scene->height(scene->user,l.x-5,l.y);
        double gy=(double)scene->height(scene->user,l.x,l.y+5)-scene->height(scene->user,l.x,l.y-5);
        if(!isfinite(gx)||!isfinite(gy))return 0;
        double scale=speed/fmax(10.,sqrt(gx*gx+gy*gy));
        float x=reed_shift(l.x,gy*scale),y=reed_shift(l.y,-gx*scale);
        if(l.x==x&&l.y==y)continue;
        LLFlowMove m={scene->tick,i+1,l.birth,l.generation,expires,l.x,l.y,x,y,x,y};
        // Preserve the feeding band across the whole swept box, including
        // intervening terrain seams. A blocked current never gets a push.
        if(!flow_allowed(scene,&m)){work.vetoed++;continue;}
        out->move[work.count++]=m;
    }
    out->stats=work;
    return 1;
}

// A grab shorter than the placement threshold can still change geometry.
// A reed pulled into a link by another piece can have no grab of its own.
// These are provenance classes only. All use identical contact physics.
static int flow_kind(const LLFrond *p){
    if(p->revision&&p->maker&&p->placed&&p->grabTick<=p->placed&&
       p->x==p->settledX&&p->y==p->settledY&&p->angle==p->settledAngle)return FLOW_PLACED;
    if(p->grabTick||p->revision||p->maker)return FLOW_HANDLED;
    if(p->builder||p->joined||p->broken||p->links[0]||p->links[1]||p->links[2])return FLOW_LINKED;
    return FLOW_UNTOUCHED;
}
typedef struct {
    int head[REED_CELLS],next[MAT_MAX]; // One-based slots, zero terminates.
} LLFlowGrid;
typedef struct {
    int piece;
    double time,x,y,nx,ny,radius;
} LLFlowHit;

// Point against a finite strip with two round ends. Freeze immersion at
// the nearest point on the incoming spine for the duration of this step.
// A shallow, dry or worn section presents less width to the current.
static int flow_entry(const LLReedScene *scene,const LLFrond *p,float x,float y,
                      double dx,double dy,LLFlowHit *hit){
    double c=cos(p->angle),snA=sin(p->angle);
    double rx=(double)x-p->x,ry=(double)y-p->y;
    double u=c*rx+snA*ry,v=c*ry-snA*rx;
    double du=c*dx+snA*dy,dv=c*dy-snA*dx;
    double a=fmax(-p->half,fmin(p->half,u)),z=u-a;
    // Squared distance to the segment is convex along this line. An
    // existing overlap may leave, including a start on the spine.
    if(z*du+v*dv>=0)return 0;
    float h=scene->height(scene->user,(float)(p->x+c*a),(float)(p->y+snA*a));
    if(!isfinite(h))return -1;
    double r=fmin(-h,.5*p->width)*p->wet*(1.-p->wear);
    if(r<=0)return 0;
    double t=0;
    if(z*z+v*v>r*r){
        // First time inside the infinite strip. Outside the finite shaft
        // there, the near root of that end's circle gives the entry.
        if(fabs(v)>r){
            if(v*dv>=0)return 0;
            t=(copysign(r,v)-v)/dv;
            if(t>=1)return 0;
        }
        if(fabs(u+t*du)>p->half){
            z=u-copysign(p->half,u+t*du);
            double closing=-(z*du+v*dv),cross=z*dv-v*du;
            double disc=r*r*(du*du+dv*dv)-cross*cross;
            if(closing<=0||disc<=0)return 0;
            t=(z*z+v*v-r*r)/(closing+sqrt(disc));
            if(t>=1)return 0;
        }
    }
    a=fmax(-p->half,fmin(p->half,u+t*du));
    double ax=c*a,ay=snA*a,nx=rx+t*dx-ax,ny=ry+t*dy-ay;
    if(nx*dx+ny*dy>=0)return 0;
    *hit=(LLFlowHit){0,t,p->x+ax,p->y+ay,nx,ny,r};
    return 1;
}

// A centre can be at most 27 + 5 + 3/16 units from the starting light.
// Search at most four 120-unit cells, even for a deflected step. Resolve
// exact ties by lower native slot, independent of list order.
static int flow_first(const LLReedScene *scene,const LLFrond *pieces,const LLFlowGrid *grid,
                      const LLFlowMove *m,int omit,int skip,LLFlowHit *best,LLFlowStats *work){
    double dx=(double)m->x1-m->x0,dy=(double)m->y1-m->y0;
    int n=0;
    for(int y=reed_cell(m->y0-33.,9);y<=reed_cell(m->y0+33.,9);y++)
    for(int x=reed_cell(m->x0-33.,14);x<=reed_cell(m->x0+33.,14);x++)
    for(int k=grid->head[x+15*y];k;k=grid->next[k-1]){
        work->visits++;
        if(k==omit||k==skip)continue;
        const LLFrond *p=pieces+k-1;
        double rx=(double)m->x0-p->x,ry=(double)m->y0-p->y;
        double reach=p->half+.5*p->width+3./16;
        if(rx*rx+ry*ry>reach*reach)continue;
        LLFlowHit hit;
        work->pairs++;
        int found=flow_entry(scene,p,m->x0,m->y0,dx,dy,&hit);
        if(found<0)return -1;
        if(!found)continue;
        if(!n||hit.time<best->time||(hit.time==best->time&&k<best->piece)){
            *best=hit;best->piece=k;
        }
        n++;
    }
    return n;
}

// Remove only the inward component of the remaining motion. The stored
// straight chord must end on the near side of the contact tangent, even
// after float rounding. Round outward if necessary and never add speed.
static void flow_slide(LLFlowMove *m,const LLFlowHit *hit){
    double dx=(double)m->freeX-m->x0,dy=(double)m->freeY-m->y0;
    double nx=hit->nx,ny=hit->ny,dot=nx*dx+ny*dy;
    double scale=(1.-hit->time)*dot/(nx*nx+ny*ny);
    double x=m->x0+dx-nx*scale,y=m->y0+dy-ny*scale;
    float tx=(float)x,ty=(float)y;
    double ux=(double)tx-m->x0,uy=(double)ty-m->y0;
    if(nx*ux+ny*uy<hit->time*dot){
        // Adjust the dominant normal component. Nudging the transverse
        // one instead can walk a head-on light sideways at every tick.
        if(fabs(nx)>=fabs(ny))tx=nextafterf(tx,tx+copysignf(1,(float)nx));
        else ty=nextafterf(ty,ty+copysignf(1,(float)ny));
        ux=(double)tx-m->x0;uy=(double)ty-m->y0;
    }
    if(ux*ux+uy*uy>dx*dx+dy*dy||((ux||uy)&&dx*ux+dy*uy<=0)||nx*ux+ny*uy<hit->time*dot){
        tx=m->x0;ty=m->y0;m->limit=FLOW_ROUNDING;
    }
    m->x1=tx;m->y1=ty;
}

// Optional matched-copy intervention. Keep every other light and reed,
// held motion, shade, feeding and incoming supply intact. A stale pair
// fails the query. The caller sets the time window and checks provenance.
static int shore_flow(const LLReedScene *scene,const LLFrond *pieces,int count,int mode,
                      const LLFlowMask *omit,LLFlowBatch *out){
    if(!out)return 0;
    out->stats=(LLFlowStats){0};
    if(mode<FLOW_STILL||mode>FLOW_ALL||count<0||count>MAT_MAX||(!pieces&&count)||
       (omit&&mode!=FLOW_ALL))return 0;
    if(mode==FLOW_STILL)return 1;
    if(!shore_drift(scene,out))return 0;
    if(mode==FLOW_CURRENT)return 1;
    LLFlowStats work=out->stats;
    out->stats=(LLFlowStats){0};
    if(omit){
        if(omit->piece<1||omit->piece>count||omit->light<1||omit->light>REED_LIGHTS)return 0;
        const LLFrond *p=pieces+omit->piece-1;
        LLReedLight l=scene->read(scene->user,omit->light-1);
        if(p->owner||p->born!=omit->born||p->revision!=omit->revision||p->grabTick!=omit->grabTick||
           l.type!=1||l.birth!=omit->birth||l.generation!=omit->generation||
           scene->tick>=(l.birth/16+87)*16)return 0;
    }
    LLFlowGrid grid={0};
    for(int i=0;i<count;i++){
        const LLFrond *p=pieces+i;
        if(!(p->x>=0&&p->x<=1800&&p->y>=0&&p->y<=1170&&fabs(p->angle)<=3.1415927f&&
             p->half>=14&&p->half<=27&&p->width>=6&&p->width<=10&&
             p->wet>=0&&p->wet<=1&&p->wear>=0&&p->wear<=1)||
           p->born<0||p->born>scene->tick||p->revision<0||p->owner<0||
           (p->grabTick&&(p->grabTick<p->born||p->grabTick>scene->tick))||
           (p->revision?(p->placed<p->born||p->placed>scene->tick):p->placed!=0))return 0;
        if(p->owner||!p->wet||p->wear==1||(mode==FLOW_UNWORKED&&flow_kind(p)!=FLOW_UNTOUCHED))continue;
        int cell=reed_cell(p->x,14)+15*reed_cell(p->y,9);
        grid.next[i]=grid.head[cell];grid.head[cell]=i+1;
        work.reeds++;
    }
    for(int i=0;i<work.count&&work.reeds;i++){
        LLFlowMove *m=out->move+i;
        int disabled=omit&&m->light==omit->light?omit->piece:0;
        LLFlowHit hit;
        int n=flow_first(scene,pieces,&grid,m,disabled,0,&hit,&work);
        if(n<0)return 0;
        if(!n)continue;
        const LLFrond *p=pieces+hit.piece-1;
        m->piece=hit.piece;m->born=p->born;m->revision=p->revision;m->grabTick=p->grabTick;
        m->kind=flow_kind(p);m->contenders=n;m->fraction=(float)hit.time;
        m->contactX=(float)hit.x;m->contactY=(float)hit.y;m->radius=(float)hit.radius;
        work.contacts++;
        flow_slide(m,&hit);
        // No recursive sliding or tunnelling through a neighbour. Withhold
        // single-piece attribution if the new chord meets a second surface.
        if(m->x1!=m->x0||m->y1!=m->y0){
            int second=flow_first(scene,pieces,&grid,m,disabled,m->piece,&hit,&work);
            if(second<0)return 0;
            if(second||!flow_allowed(scene,m)){
                if(second){m->limit=FLOW_JAM;work.jams++;}
                else {m->limit=FLOW_BOUNDARY;work.vetoed++;}
                m->x1=m->x0;m->y1=m->y0;
            }
        }
        if(m->x1==m->x0&&m->y1==m->y0)work.stalled++;
    }
    out->stats=work;
    return 1;
}
#endif
