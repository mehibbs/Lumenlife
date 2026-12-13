// Lab sidecars only. No predictor or remembered position enters the original sea.
enum { USUAL, OMIT, VARIABLE, FORECAST, LATERAL };
enum { LIMIT=4096, LOCAL=19, FEATURES=25, PERIOD=6*HZ, DURATION=30*60*HZ };
typedef struct {
    int root,meal,streak,sign;
    float marker,x,y;
} Past;
typedef struct {
    int epoch,tick,id,mealTick;
    float x[FEATURES],range;
} Observation;
typedef struct {
    long long ticks,turning;
    int firstEmpty,empty,cues,changes;
    double food;
} Counts;
static Past past[LIMIT];
static Counts field;
static Observation view;
static int condition,testing,focal,direction,interventions,offspring;
static float factor;
static double intake,weights[2][LOCAL];

static void on_birth(Mote *a,Mote *p){
    factor=1.f;
    assert(a->id>0&&a->id<LIMIT);
    if(testing){
        if(p&&p->id==focal)offspring++;
        return;
    }
    Past *r=past+a->id;
    assert(!r->root);
    r->root=p?past[p->id].root:a->id;
    unsigned key=hash(activeContext->seed^0x214fe71du^hash(0x5a43b9u*(unsigned)a->id));
    float change=((key>>8)*(2.f/16777216.f)-1)*.08f;
    r->marker=p?limit(past[p->id].marker+change,.6f,1.4f):1.f;
    if(condition==OMIT)factor=0;
    if(condition==VARIABLE)factor=r->marker;
}
static void on_gain(Mote *a,float amount,int kind){
    if(kind==LL6_DRAIN)return;
    if(testing){
        if(a->id==focal)intake+=amount;
        return;
    }
    field.food+=amount;
    Past *r=past+a->id;
    r->meal=s.tick;r->x=a->x;r->y=a->y;
}
static Observation observe_turn(const Mote *a){
    const float *f=a->input[0];
    // Local features only. Positive lateral projections point toward positive turn.
    Observation v={s.epoch,s.tick,a->id,0,{1,f[1],f[2],f[3],f[4],f[5],f[6],f[7],
        f[8],f[9],f[10],f[11],f[21],a->motor[0],a->motor[1],f[4]*f[2],f[7]*f[5],
        f[4]*f[3],f[4]*a->motor[0]},0};
    if(testing){
        Past m=past[a->id];
        v.mealTick=m.meal;
        if(m.meal){
            float dx=m.x-a->x,dy=m.y-a->y,d=root(dx*dx+dy*dy);
            float lateral=(dy*cs(a->angle)-dx*sn(a->angle))/mx(1,d);
            float forward=(dx*cs(a->angle)+dy*sn(a->angle))/mx(1,d);
            v.range=d;
            v.x[LOCAL]=1;v.x[LOCAL+1]=forward;v.x[LOCAL+2]=lateral;
            v.x[LOCAL+3]=mn(1,d/240);v.x[LOCAL+4]=mn(1,(s.tick-m.meal)/(30.f*HZ));
            v.x[LOCAL+5]=forward*lateral;
        }
    }
    return v;
}
static int prediction(const Observation *o){
    double scores[2]={0};
    for(int j=0;j<2;j++)for(int i=0;i<LOCAL;i++)scores[j]+=weights[j][i]*o->x[i];
    if(scores[0]<=0&&scores[1]<=0)return 0;
    return scores[0]>=scores[1]?-1:1;
}
static void on_turn(Mote *a){
    int delta=0;
    if(testing){
        if(focal!=a->id||interventions)return;
        interventions++;view=observe_turn(a);delta=direction;
    }else{
        if(condition<FORECAST||s.tick-a->birth<30*HZ)return;
        field.cues++;
        const Observation o=observe_turn(a);
        if(condition==FORECAST)delta=prediction(&o);
        else{
            const float side=o.x[2]>0?o.x[4]:o.x[7];
            delta=(side>0)-(side<0);
        }
        field.changes+=delta!=0;
    }
    if(delta)a->motor[0]=limit(a->motor[0]+.42f*delta,-1,1);
}
