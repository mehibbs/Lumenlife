#ifndef LL_SHORE_LOAD_H
#define LL_SHORE_LOAD_H
// Include after shore_body.h. All inputs describe the same instant. No
// context lookup, random draws, motor updates or persistent state here.
typedef struct {
    float station,hipForward,hipSide,share,strength,span;
    float targetX,targetY,pickupRadius;
} ShoreLoadPair;
typedef struct {
    int id,pairs;
    float x,y,fx,fy,radius,power,pace,bulk,affinity;
    ShoreLoadPair pair[SHORE_BODY_PAIRS]; // key - 1
} ShoreLoadBody;
typedef struct {
    int pair,piece,reachable;
    float dx,dy,offset,distance2;
} ShoreLoadContact;
typedef struct { float forward,side,support,stroke; } ShoreLoadFoot;
typedef struct {
    int supportPairs;
    float centerForward,centerSide,stance,tilt,slip;
    float load,leverage,support,stroke,propulsion;
    ShoreLoadFoot foot[SHORE_BODY_PAIRS];
} ShoreLoadPose;

// The caller supplies shore_body_map(a,1,...) and tide_juvenile(a).
// The scalar bias is already neutralised for fixed and marker controls.
// Opposite stations cancel. Total capacity is one at every pair count.
static int shore_load_build(const Mote *a,const ShoreBodyMap *front,float bias,float juvenile,ShoreLoadBody *out){
    if(!out)return 0;
    memset(out,0,sizeof *out);
    if(!a||!front||front->version!=SHORE_BODY_VERSION||front->gripPair!=SHORE_FRONT_PAIR||
       front->pairs<2||front->pairs>SHORE_BODY_PAIRS||!(front->radius>0&&isfinite(front->radius)&&
       bias>=-1&&bias<=1&&juvenile>=0&&juvenile<=1))return 0;
    out->id=a->id;out->pairs=front->pairs;
    out->x=a->x;out->y=a->y;out->fx=cs(a->angle);out->fy=sn(a->angle);
    out->radius=front->radius;out->power=a->power;
    out->pace=a->gene[0];out->bulk=a->gene[2];out->affinity=a->gene[5];
    float growth=1-.35f*juvenile;
    float arm=1.06f+.52f*a->reach;
    float extension=arm-front->hip[0].forward;
    for(int i=0;i<out->pairs;i++){
        ShoreLoadPair *p=out->pair+i;
        p->station=(float)(out->pairs-1-2*i)/(out->pairs-1);
        p->hipForward=front->hip[i].forward;p->hipSide=front->hip[i].side;
        float change=.5f*bias*p->station;
        p->share=(1+change)/out->pairs;
        p->strength=(.57f+.92f*out->power)*(1+change)*growth;
        // Half the relative capacity change goes into extension. The native
        // radius already includes growth. Span runs from hip to target.
        p->span=out->radius*root(sq(extension*(1+.5f*change))+sq(p->hipSide));
        float reach=out->radius*arm;
        if(i)reach+=out->radius*(p->hipForward-front->hip[0].forward);
        reach+=out->radius*extension*.5f*change;
        p->targetX=out->x+reach*out->fx;p->targetY=out->y+reach*out->fy;
        p->pickupRadius=front->pickupRadius*growth*(1+.5f*change);
    }
    return 1;
}

// Local inputs 0..7 and grip output 0 bind together. Zero means no reading.
static int shore_load_binding(const ShoreLoadBody *body,int heldPair,const ShoreLoadContact *best){
    if(!body)return 0;
    int key=heldPair?heldPair:(best&&best->piece?best->pair:0);
    return key>=1&&key<=body->pairs?key:0;
}

// Start best at zero and visit the candidate shafts for each free pair.
// At this discrete contact step, first prefer physically reachable shafts,
// then the shortest gap. Other visible shafts supply sensing only. A held
// pair stays bound until release. The caller applies the grip threshold.
static int shore_load_contact(const ShoreLoadBody *body,int pair,const LLFrond *p,int piece,ShoreLoadContact *best){
    if(!body||!p||!best||pair<1||pair>body->pairs||pair>SHORE_BODY_PAIRS||
       piece<1||piece>MAT_MAX||(p->owner&&p->owner!=body->id))return 0;
    const ShoreLoadPair *hand=body->pair+pair-1;
    float dx=p->x-hand->targetX,dy=p->y-hand->targetY;
    if(sq(dx)+sq(dy)>sq(92.f+p->half))return 0;
    float u=cs(p->angle),v=sn(p->angle);
    float offset=limit(-dx*u-dy*v,-p->half,p->half);
    dx+=offset*u;dy+=offset*v;
    float d=sq(dx)+sq(dy);
    if(!(d<sq(92.f)))return 0;
    int reachable=d<sq(hand->pickupRadius);
    if(best->piece){
        if(reachable!=best->reachable){if(!reachable)return 0;}
        else if(d>best->distance2||(d==best->distance2&&
            (piece>best->piece||(piece==best->piece&&pair>=best->pair))))return 0;
    }
    *best=(ShoreLoadContact){pair,piece,reachable,dx,dy,offset,d};
    return 1;
}

// Native XY and radians in. Both grades are rise per horizontal unit,
// positive uphill along heading or (-sin,cos). Output locations are in
// body radii. Each side of a pair uses the same forward and opposite side.
// A free pose is (heldPair=0, reed=NULL). A held pair has no foot or stroke.
static int shore_load_pose(const ShoreLoadBody *body,int heldPair,const LLFrond *reed,
                           float dry,float rise,float crossSlope,ShoreLoadPose *out){
    if(!out)return 0;
    memset(out,0,sizeof *out);
    if(!body||body->pairs<2||body->pairs>SHORE_BODY_PAIRS||heldPair<0||heldPair>body->pairs||
       !!heldPair!=!!reed||!(dry>=0&&dry<=1&&isfinite(rise)&&isfinite(crossSlope)))return 0;
    float mass=0,along=0,across=0;
    if(reed){
        if(reed->owner!=body->id||!(reed->half>=14&&reed->half<=27&&reed->width>=6&&reed->width<=10&&
           fabsf(reed->grabOffset)<=reed->half&&reed->angle>=-PI&&reed->angle<=PI&&
           reed->x>=0&&reed->x<=W&&reed->y>=0&&reed->y<=H))return 0;
        const ShoreLoadPair *hand=body->pair+heldPair-1;
        float x=reed->x-body->x,y=reed->y-body->y;
        along=(x*body->fx+y*body->fy)/body->radius;
        across=(y*body->fx-x*body->fy)/body->radius;
        // Half-density rectangular reed against the body's diameter square.
        // Water carries the immersed share of the weight. Links add drag.
        mass=dry*reed->half*reed->width/(4*sq(body->radius));
        float u=cs(reed->angle),v=sn(reed->angle),offset=reed->grabOffset/body->radius;
        float armX=along+offset*(u*body->fx+v*body->fy)-hand->hipForward;
        float armY=across+offset*(v*body->fx-u*body->fy);
        out->leverage=1+.25f*dry*root(sq(armX)+sq(armY));
        out->load=(reed->half*reed->width/170.f+.74f*mat_degree(reed))/hand->strength;
    }else out->leverage=1;

    // The remaining pair stations bound a conservative support strip.
    // Finite sole length lets a single pair support a balanced load.
    float back=2,front=-2,width=2,limbCenter=0;
    float freeCapacity=heldPair?1-body->pair[heldPair-1].share:1;
    for(int i=0;i<body->pairs;i++){
        const ShoreLoadPair *p=body->pair+i;
        limbCenter+=p->share*p->hipForward;
        if(i+1==heldPair)continue;
        ShoreLoadFoot *foot=out->foot+i;
        foot->support=dry*p->share;foot->stroke=(1-dry)*p->share;
        out->support+=foot->support;out->stroke+=foot->stroke;
        out->supportPairs+=foot->support>0;
        float span=root(p->share*body->pairs);
        foot->forward=(.795f+.24f*body->pace)*p->station;
        foot->side=(.705f+.086f*body->affinity+.063f*body->bulk-.078f*fabsf(p->station))*span;
        width=mn(width,foot->side);
        back=mn(back,foot->forward-.18f*span);
        front=mx(front,foot->forward+.18f*span);
    }
    // A fifth of body mass follows the limb allocation. Project the combined
    // centre downslope from the usual trunk height. The reed is at ground level.
    float height=(.84f+.08f*body->affinity)/(1+mass);
    float cx=(.2f*limbCenter+mass*along)/(1+mass)-height*dry*limit(rise,-2,2);
    float cy=mass*across/(1+mass)-height*dry*limit(crossSlope,-2,2);
    float dx=cx-limit(cx,back,front),dy=mx(0,fabsf(cy)-width);
    // A stance adjustment has one shared range for stepping and spreading.
    // Use the remaining fore-aft error to pitch the trunk over the support.
    float range=.44f*root(freeCapacity*body->pairs/(body->pairs-!!heldPair));
    float fraction=dry*range/mx(range,root(sq(dx)+sq(dy)));
    float step=dx*fraction,spread=dy*fraction;
    for(int i=0;i<body->pairs;i++)if(i+1!=heldPair){
        out->foot[i].forward+=step;
        out->foot[i].side+=spread;
    }
    float lean=limit((dx-step)/height,-.9f,.9f)*dry;
    out->tilt=asinf(lean); // radians, positive raises the front
    out->centerForward=cx-height*lean;out->centerSide=cy;
    out->stance=dry>0?2*(width+spread):0;
    float error=root(sq(dx-step-height*lean)+sq(dy-spread));
    out->slip=dry*error/(.25f+error);
    // Single held-speed multiplier, including the material drag term.
    // Keep the ordinary energy debit. No extra debit for slip or leverage.
    out->propulsion=freeCapacity*(1-out->slip)/(1+.135f*out->load*out->leverage);
    return 1;
}
#endif
