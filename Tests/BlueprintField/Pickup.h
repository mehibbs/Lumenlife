// Independent all-shaft query for the rule 100 front hand. No native
// body map, contact routine, spatial bins or rendering coordinates.
#pragma once
typedef struct {
    int born,revision,owner,links;
    float x,y,angle,half,tx,ty;
} Shaft;
typedef struct {
    int id,held,frame;
    float x,y,angle;
} Prior;
typedef struct { float x,y,radius; } Hand;
typedef struct {
    int slot,occupied;
    float distance2,along;
} Choice;

static Hand tip(const Prior *a,float angle,float bulk,float stage,float reach){
    float length=(7.4f+9*bulk)*(.65f+.35f*stage)*(1.06f+.52f*reach);
    return (Hand){a->x+length*cs(angle),a->y+length*sn(angle),6.f+9.f*reach};
}

static float separation(Hand hand,const Shaft *p,float *offset){
    const float dx=hand.x-p->x,dy=hand.y-p->y;
    float axial=dx*p->tx+dy*p->ty;
    if(axial>p->half)axial=p->half;
    if(axial< -p->half)axial=-p->half;
    const float x=dx-axial*p->tx,y=dy-axial*p->ty;
    *offset=axial;
    return x*x+y*y;
}

static float centre2(Hand hand,const Shaft *p){
    float x=hand.x-p->x,y=hand.y-p->y;
    return x*x+y*y;
}
static float extent2(Hand hand,const Shaft *p){
    float extent=hand.radius+p->half;
    return extent*extent;
}
static int order(const Shaft *p){
    // Traverse cells row-major, descending native slot within a cell.
    int x=(int)(p->x/120),y=(int)(p->y/120);
    return (y>9?9:y)*15+(x>14?14:x);
}
static Choice closest(Hand hand,const Shaft *pieces,int n){
    const float radius2=hand.radius*hand.radius;
    Choice best={0,0,radius2,0};
    for(int j=0;j<n;j++){
        const Shaft *p=pieces+j;
        // 27 half-length and <15 contact radius, with rounding room.
        if(fabsf(hand.x-p->x)>45 || fabsf(hand.y-p->y)>45)continue;
        float along;
        float d=separation(hand,p,&along);
        // The native axis is approximate. A projected point can be
        // inside even when the centre lies beyond half length + radius.
        if(d>=radius2 || centre2(hand,p)>extent2(hand,p))continue;
        if(p->owner){best.occupied++;continue;}
        if(d<best.distance2 || (d==best.distance2 && order(p)<=order(&pieces[best.slot-1]))){
            best.slot=j+1;best.distance2=d;best.along=along;
        }
    }
    return best;
}

static void boundaries(void){
    Shaft pair[2]={{.x=115,.y=122,.half=14,.tx=1},{.x=124,.y=122,.half=14,.tx=1}};
    Hand hand={120,130,8};
    assert(!closest(hand,pair,2).slot);
    hand.y=nextafterf(130,122);
    assert(closest(hand,pair,2).slot==1);
    pair[1].x=115;
    assert(closest(hand,pair,2).slot==2);
    pair[1].owner=10;
    assert(closest(hand,pair,2).slot==1 && closest(hand,pair,2).occupied==1);
    pair[0].owner=11;
    assert(!closest(hand,pair,2).slot && closest(hand,pair,2).occupied==2);
    pair[0].owner=0;
    hand.y=122;hand.x=137;
    assert(!closest(hand,pair,2).slot);
    hand.x=136;
    assert(closest(hand,pair,2).along==14);
    hand.x=94;
    assert(closest(hand,pair,2).along==-14);
    hand.x=137.01f;
    pair[0].tx=1.001f;
    float along;
    assert(separation(hand,pair,&along)<64 && centre2(hand,pair)>extent2(hand,pair));
    assert(!closest(hand,pair,1).slot);
}
