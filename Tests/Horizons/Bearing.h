// Scratch records for the directional feeding experiment.
enum { CAP=4096 };
typedef struct {
    int parent,root,epoch,gen,start,end,paid,pursuits,hits,sign,turn;
    double food,stolen,pursued;
    float fang,plate;
} Record;
typedef struct {float x,y,nx,ny;} Pose;
typedef struct {int a,b,paid;float gain,q;} Edge;
static Record life[CAP];
static int variant,edges;
static Pose positions[MAX];
static Edge drains[MAX];
static double offered,weighted,net;
static float calibration;
static int pursuits,returned,negative,turnTicks;
static void admit(Mote *a,Mote *p){
    assert(a->id>0&&a->id<CAP);
    Record *r=life+a->id;
    assert(!r->root);
    r->epoch=s.epoch;r->gen=a->gen;r->parent=a->parent;
    r->root=p?life[p->id].root:a->id;r->start=s.tick;
    r->fang=tide_body(a)->genes[TIDE_FANG];r->plate=tide_body(a)->genes[TIDE_PLATE];
    if(p)assert(life[p->id].epoch==r->epoch);
}
static void snapshot(void){
    for(int i=0;i<s.n;i++){
        Mote *a=s.life+i;
        positions[i]=(Pose){a->x,a->y,cs(a->angle),sn(a->angle)};
        int sign=(a->motor[0]>.7f)-(a->motor[0]<-.7f);
        Record *r=life+a->id;
        r->turn=sign?(r->sign==sign?r->turn+1:1):0;
        r->sign=sign;turnTicks+=r->turn>=6*HZ;
    }
    edges=0;
}
static float orientation(Pose a,Pose b){
    float x=b.x-a.x,y=b.y-a.y,d=root(x*x+y*y);
    return d>.0001f?limit((x*a.nx+y*a.ny)/d,-1,1):0;
}
static float scale_offer(Mote *a,Mote *b,float draw){
    float k=1+.20f*orientation(positions[slot(a)],positions[slot(b)]);
    offered+=draw;weighted+=draw*k;
    return variant==0?draw:draw*(variant==1?k:calibration);
}
static void log_drain(Mote *a,Mote *b,float q,float gain){
    Tide *t=&activeContext->tide;
    LLBeat e=t->beats[(t->head+LL_BEATS-1)%LL_BEATS];
    assert(edges<MAX&&e.a==a->id&&e.b==b->id);
    int pursuit=e.kind==LL_PURSUIT,paid=pursuit&&gain>0;
    Record *r=life+a->id;
    r->stolen+=gain;r->pursuits+=pursuit;r->paid+=paid;
    if(pursuit){life[b->id].hits++;r->pursued+=gain;}
    drains[edges++]=(Edge){a->id,b->id,paid,gain,q};
}
static void balance_tick(void){
    for(int i=0;i<edges;i++)if(drains[i].paid){
        Edge e=drains[i];float loss=0;
        for(int j=0;j<edges;j++)if(drains[j].a==e.b&&drains[j].b==e.a)loss=drains[j].q;
        pursuits++;returned+=loss>0;negative+=loss>e.gain;
        net+=e.gain-loss;
    }
}
