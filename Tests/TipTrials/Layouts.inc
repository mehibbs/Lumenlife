// All distances are native units. Every layout starts at the same
// developed hand. Only the imposed trajectory or load changes.
static LLBlueprintBody adult;
static LLBlueprintBody place_body(LLBlueprintBody b,float x,float y,float angle){
    b.x=x;b.y=y;b.angle=angle;b.fx=cs(angle);b.fy=sn(angle);
    b.shoulderX=x+b.radius*b.hipForward*b.fx;
    b.shoulderY=y+b.radius*b.hipForward*b.fy;
    LLGrowthTip g;
    assert(ll_growth_tip(x,y,b.fx,b.fy,b.radius,b.hipForward,b.reach,b.stage,b.d,&g));
    b.targetX=g.targetX;b.targetY=g.targetY;
    b.scale=g.scale;b.extension=g.extension;b.pickupRadius=g.pickupRadius;
    return b;
}

static void layout(Input *r,LLFrond *shaft,int heldOut,int number,int angle,int offset,int load,int path,int side){
    assert(adult.id==47&&adult.stage==1);
    memset(r,0,sizeof *r);
    r->number=number;r->frames=TICKS;r->side=side;
    r->start.shaft.reed.slot=1;
    LLBlueprintBody body=place_body(adult,900,600,0);
    r->start.actual.body=body;
    r->start.grip=.8f;
    static const float half[]={14,20,27,23},width[]={6,8,10,7};
    static const int degree[]={0,1,3,2};
    *shaft=(LLFrond){0};
    shaft->half=half[load];shaft->width=width[load];shaft->wet=.75f;
    shaft->angle=side*(heldOut?-PI/3:angle*(PI/4));
    for(int j=0;j<degree[load];j++)shaft->links[j]=j+2;
    float along=heldOut?.6f*shaft->half:offset==1?-.75f*shaft->half:0;
    float across=heldOut?-.35f*body.radius:offset==1?.20f*body.radius:offset==2?.9f*body.pickupRadius:0;
    float u=cs(shaft->angle),v=sn(shaft->angle);
    shaft->x=body.targetX+(along*u-side*across*v);
    shaft->y=body.targetY+(along*v+side*across*u);
    float speed=body.radius*(heldOut?.11f:path?.10f:0);
    float turn=side*(heldOut?path*.04f:path==2?.06f:0);
    for(int i=0;i<TICKS;i++){
        Frame *f=r->path+i;
        float heading=turn*i;
        body=place_body(body,body.x+speed*cs(heading),body.y+speed*sn(heading),heading);
        body.scope.tick=adult.scope.tick+i;
        f->body=body;
        f->pressure=r->start.grip;
        f->wet=shaft->wet;
        f->links=degree[load];
    }
}
