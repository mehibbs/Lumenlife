// Independent contact calculation. No engine lookup, body map, growth or
// candidate helper calls. The simulation's heading is not a unit vector.
typedef struct { float x,y; } Point;
typedef struct {
    Point point[2];
    int key[2],count;
    float radius;
} Pads;
typedef struct {
    int slot,index,key,cell;
    float error2,along;
} Hit;
typedef struct {
    const LLFrond *pieces;
    int size,slot[MAT_MAX];
} Nearby;

static float square(float x){return x*x;}
static float bound(float x,float lo,float hi){return x<lo?lo:x>hi?hi:x;}
static float heading(float angle){
    if(angle>3.14159265f)angle-=6.28318531f;
    if(angle< -3.14159265f)angle+=6.28318531f;
    float y=1.27323954f*angle-.405284735f*angle*fabsf(angle);
    return y*(.775f+.225f*fabsf(y));
}
static Point direction(float angle){
    return (Point){heading(angle+1.5707963f),heading(angle)};
}
static int joint_count(const LLFrond *r){
    return (r->links[0]!=0)+(r->links[1]!=0)+(r->links[2]!=0);
}
static float pressure_cost(float grip){return .011f*square(grip>0?grip:0)/16;}
static float load_cost(float power,const LLFrond *r){
    return (.028f+.022f*joint_count(r))/(16*(.66f+.58f*power));
}

static void grow(LLBlueprintBody *b,int units){
    CHECK(units>=-4&&units<=4);
    b->d=units/32.f;
    b->scale=1+b->stage*b->d;
    float forward=1.06f+.52f*b->reach;
    float base=b->radius*(forward-b->hipForward);
    b->extension=base*b->scale;
    float arm=b->scale==1?b->radius*forward:b->radius*b->hipForward+b->extension;
    b->targetX=b->x+arm*b->fx;
    b->targetY=b->y+arm*b->fy;
    b->pickupRadius=(6+9*b->reach)/sqrtf(b->scale);
    CHECK(b->scale>=.875f&&b->scale<=1.125f);
    SAME(b->extension*square(b->pickupRadius),base*square(6+9*b->reach));
}
static LLBlueprintBody body_from(const Mote *a,int units){
    LLBlueprintBody b={0};
    b.scope=(LLShoreScope){110001,110,activeContext->seed,s.epoch,s.tick,1};
    b.id=a->id;b.birth=a->birth;b.reach=a->reach;b.power=a->power;
    b.pairs=2+(int)(3*(.65f*a->gene[5]+.35f*a->gene[2]));
    b.pair=b.tip=1;
    b.maturity=(int)((23+13*a->gene[2])*16);
    b.stage=bound((s.tick-a->birth)/(float)b.maturity,0,1);
    b.radius=(7.4f+9*a->gene[2])*(.65f+.35f*b.stage);
    b.hipForward=.49f+.105f*a->gene[0];
    b.angle=a->angle;b.x=a->x;b.y=a->y;
    Point axis=direction(b.angle);
    b.fx=axis.x;b.fy=axis.y;
    b.shoulderX=b.x+b.radius*b.hipForward*b.fx;
    b.shoulderY=b.y+b.radius*b.hipForward*b.fy;
    CHECK(b.pairs>=2&&b.pairs<=4&&b.radius>0&&b.radius<=16.4f);
    CHECK(b.reach>=.03f&&b.reach<=.97f&&b.power>=.03f&&b.power<=.97f);
    grow(&b,units);
    return b;
}

// Coincident pads occupy a single effective disk. With two separate
// contacts each receives half of the original disk's area.
static Pads pads(const LLBlueprintBody *b,int key0,int key1,int spread){
    CHECK(key0>0&&key1>=0&&key0!=key1&&spread>=-4&&spread<=4&&(!spread||key1));
    Pads p={0};
    p.count=1+(key1>0);
    p.key[0]=key0;p.key[1]=key1;
    float side=b->radius*(spread/8.f);
    p.point[0]=(Point){b->targetX-side*b->fy,b->targetY+side*b->fx};
    p.point[1]=(Point){b->targetX+side*b->fy,b->targetY-side*b->fx};
    p.radius=spread?b->pickupRadius*sqrtf(.5f):b->pickupRadius;
    CHECK(p.radius>0);
    SAME(square(p.radius)*(spread?2:1),square(b->pickupRadius));
    return p;
}

// Test every shaft. Discard distant centres once for the entire sweep.
// Even the longest arm is under 29, lateral shift under 9, radius under
// 16 and half-length <=27. Ninety leaves room for the heading approximation.
static void collect(Nearby *list,const LLFrond *pieces,int n,float x,float y){
    list->pieces=pieces;
    list->size=0;
    for(int j=0;j<n;j++){
        const LLFrond *r=pieces+j;
        if(!r->owner&&fabsf(r->x-x)<=90&&fabsf(r->y-y)<=90)list->slot[list->size++]=j+1;
    }
}
static int cell_index(const LLFrond *r){
    return (int)bound(r->x/120,0,14)+15*(int)bound(r->y/120,0,9);
}
static Hit measure(const Pads *p,int i,const LLFrond *r,int slot){
    float x=p->point[i].x-r->x,y=p->point[i].y-r->y;
    if(square(x)+square(y)>square(r->half+p->radius))return (Hit){0};
    Point axis=direction(r->angle);
    float d=bound(x*axis.x+y*axis.y,-r->half,r->half);
    float error=square(x-d*axis.x)+square(y-d*axis.y);
    if(error>=square(p->radius))return (Hit){0};
    return (Hit){slot,i,p->key[i],cell_index(r),error,d};
}
static int precedes(Hit a,Hit b){
    if(!a.slot)return 0;
    if(!b.slot)return 1;
    if(a.error2!=b.error2)return a.error2<b.error2;
    if(a.cell!=b.cell)return a.cell<b.cell;
    if(a.slot!=b.slot)return a.slot>b.slot;
    return a.key<b.key;
}
static Hit first_hit(const Pads *p,const Nearby *list){
    Hit best={0};
    for(int j=0;j<list->size;j++){
        int slot=list->slot[j];
        for(int i=0;i<p->count;i++){
            Hit candidate=measure(p,i,list->pieces+slot-1,slot);
            if(precedes(candidate,best))best=candidate;
        }
    }
    return best;
}
static Hit second_hit(const Pads *p,const LLFrond *shaft,Hit primary){
    if(p->count<2||(p->point[0].x==p->point[1].x&&p->point[0].y==p->point[1].y))
        return (Hit){0};
    return measure(p,1-primary.index,shaft,primary.slot);
}
