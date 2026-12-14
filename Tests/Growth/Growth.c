// Run.ps1 redirects only the hand projection, pickup and sensing radii
// and adds a pre-drag observation to a private build of the core.
#include <assert.h>
#include <stdio.h>
#include "LumenCore.c"
#include "Core/growth.h"
#ifdef NDEBUG
#error Enable assertions
#endif

__declspec(dllimport) void growth_reference(const void *,unsigned,int,void *);

static LLContext sea,prior,copy,frozen;
static int queries,projections,centreStops;
static struct {
    int id,active,capture;
    float d,reach;
} change;

static float age_stage(Mote *a){
    return mn(1.f,(float)(s.tick-a->birth)/maturity(a));
}
static LLGrowthTip develop(const Mote *a,float reach,float d){
    ShoreBodyMap base;
    assert(shore_body_map(a,SHORE_FRONT_PAIR,&base));
    LLGrowthTip tip;
    assert(ll_growth_tip(a->x,a->y,cs(a->angle),sn(a->angle),base.radius,
                         base.hip[0].forward,reach,age_stage((Mote*)a),d,&tip));
    if(reach==a->reach&&d==0){
        float x,y;
        original_hand(a,&x,&y);
        assert(x==tip.targetX&&y==tip.targetY&&base.pickupRadius==tip.pickupRadius);
    }
    return tip;
}

static LLGrowthTip hand(const Mote *a){
    ++projections;
    int swap=change.active&&a->id==change.id;
    return develop(a,swap&&change.reach?change.reach:a->reach,swap?change.d:0);
}

static void mat_hand(const Mote *a,float *x,float *y){
    LLGrowthTip tip=hand(a);
    *x=tip.targetX;
    *y=tip.targetY;
}
static float fixture_radius(const Mote *a,float ordinary){
    LLGrowthTip tip=hand(a);
    if(activeContext==&sea&&!change.active)assert(ordinary==tip.pickupRadius);
    return tip.pickupRadius;
}

// Exhaustive rule 100 oracle. No bins, native contact routines or
// tolerances. Use the game's two direction components as given, with
// single-precision rounding and the strict squared boundary.
typedef struct {
    int piece;
    float offset,dx,dy,distance2;
} Hit;
static Hit project(LLGrowthTip tip,int piece){
    const LLFrond *p=s.materials.pieces+piece-1;
    float x=tip.targetX-p->x,y=tip.targetY-p->y;
    float u=cs(p->angle),v=sn(p->angle),along=x*u+y*v;
    if(along>p->half)along=p->half;
    if(along< -p->half)along=-p->half;
    float dx=u*along-x,dy=v*along-y;
    return (Hit){piece,along,dx,dy,dx*dx+dy*dy};
}
static int tie_order(int piece){
    const LLFrond *p=s.materials.pieces+piece-1;
    // Cells in row-major order, newest insertion (largest slot) first.
    int col=(int)(p->x/120.f),row=(int)(p->y/120.f);
    int cell=(col>14?14:col)+15*(row>9?9:row);
    return (cell+1)*MAT_MAX-piece;
}
static int closer(Hit a,Hit b){
    return !b.piece||a.distance2<b.distance2||
           (a.distance2==b.distance2&&tie_order(a.piece)<tie_order(b.piece));
}
static Hit all_shafts(int id,LLGrowthTip tip,float radius,Hit *uncapped){
    Hit best={0};
    for(int i=1;i<=s.materials.count;i++){
        const LLFrond *p=s.materials.pieces+i-1;
        if(p->owner&&p->owner!=id)continue;
        Hit h=project(tip,i);
        if(h.distance2>=radius*radius)continue;
        if(uncapped&&closer(h,*uncapped))*uncapped=h;
        // Native direction vectors can be slightly longer than one.
        // The centre bound is a second observable part of rule 100.
        float x=tip.targetX-p->x,y=tip.targetY-p->y,bound=p->half+radius;
        if(x*x+y*y<=bound*bound&&closer(h,best))best=h;
    }
    return best;
}
static int mat_nearest(Mote *a,float radius,float *dx,float *dy){
    if(radius!=92.f)radius=fixture_radius(a,radius);
    int i=original_nearest(a,radius,dx,dy);
    LLGrowthTip tip=hand(a);
    Hit raw={0},h=all_shafts(a->id,tip,radius,&raw);
    if(raw.piece!=h.piece){
        assert(activeContext==&sea&&s.tick==5254&&a->id==52);
        assert(change.active&&change.d==3.f/32&&raw.piece==178&&!h.piece);
        const LLFrond *p=s.materials.pieces+raw.piece-1;
        assert(raw.distance2<radius*radius);
        assert(d2(tip.targetX,tip.targetY,p->x,p->y)>sq(p->half+radius));
        printf("Centre bound t%d #%d d=%g r=%.9g grid=%d projection-only=%d direction=%.9g "
            "centre=%.9g limit=%.9g projected=%.9g\n",
            s.tick,a->id,change.active?change.d:0,radius,i+1,raw.piece,
            sqrtf(sq(cs(p->angle))+sq(sn(p->angle))),
            sqrtf(d2(tip.targetX,tip.targetY,p->x,p->y)),p->half+radius,sqrtf(raw.distance2));
        ++centreStops;
    }
    assert(i+1==h.piece);
    if(i>=0)assert(*dx==h.dx&&*dy==h.dy);
    ++queries;
    return i;
}

static void screen(Mote *a);
// Swap only the geometric expression from the instant of pickup. Earlier
// decisions and exploration, earlier grabs, all competitors and the target
// reed are byte-identical across arms. Keep this binding off the live core.
static void fixture_before_drag(Mote *a){
    if(activeContext==&sea&&!a->holding&&a->grip>.15f)screen(a);
    if(activeContext!=&copy||a->id!=change.id||change.active)return;
    if(change.capture)frozen=copy;
    else assert(!memcmp(&frozen,&copy,sizeof copy));
    change.active=1;
}

static const LLShoreEffort *checked_effort(const LLShoreTick *record,Mote *a,int piece){
    const LLShoreEffort *found=NULL;
    for(int i=0;i<record->efforts;i++){
        const LLShoreEffort *e=record->effort+i;
        if(e->id!=a->id)continue;
        assert(!found&&e->piece==piece&&e->pair==!!piece);
        float grip=a->grip>0?a->grip:0;
        assert(e->grip==.011f*(grip*grip)/16);
        float carry=0;
        if(piece){
            const LLFrond *p=s.materials.pieces+piece-1;
            int links=0;
            for(int k=0;k<3;k++)links+=p->links[k]!=0;
            carry=(.028f+.022f*links)/(16*(.66f+.58f*a->power));
        }
        assert(e->carry==carry);
        found=e;
    }
    assert(found);
    return found;
}

#include "Matched.inc"
#include "Family.inc"
#include "Controls.inc"

int main(void){
    family();
    controls();
    printf("PASS %d exhaustive shaft queries and %d hand projections\n",queries,projections);
    return 0;
}
