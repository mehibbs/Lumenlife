// Small personal tables. No world access, sensed identity, position or clock.
// Only the feature constructor knows the receptor layout.
enum { RANGE, CONTACT, HIT, FOOD_GAIN, ENERGY, TARGETS };
enum { SOON, LATER, HORIZONS, CELLS_PER_CUE=13, RESERVE_CELLS=6, WARMUP=64 };
typedef struct { float y[TARGETS]; } Estimate;
typedef struct { int meal,body,reserve; } Bins;
typedef struct {
    int n;
    float range,hits,food;
} Meals;
typedef struct { int n;float sum; } Average;
typedef struct {
    Meals meals[CELLS_PER_CUE],all;
    Average bumps[CELLS_PER_CUE],contact;
    Average other[RESERVE_CELLS],net;
} Table;
typedef struct { Table at[HORIZONS]; } Predictor;

static int cue_bin(const float *cue,float vision,float turn,float pace,int longView){
    if(!cue[0])return 0;
    // Approximate how far away the nearest source is relative to the
    // current pace. The heading term is a single projection, no rollout.
    float d=(1-cue[0])*vision/limit(1+.4f*pace,.6f,1.4f);
    float w=(longView?.7f:.25f)*turn;
    float alignment=(cue[1]*(1-.5f*w*w)+cue[2]*w)/cue[0];
    return 1+3*(d<26?0:d<52?1:d<100?2:3)+(alignment<0?0:alignment<.76f?1:2);
}
static Bins local_bins(const float *sensors,float vision,float turn,float pace,int h){
    return (Bins){cue_bin(sensors+2,vision,turn,pace,h),cue_bin(sensors+8,vision,turn,pace,h),
        2*(sensors[1]<-.35f?0:sensors[1]<.4f?1:2)+(sensors[26]>0)};
}
static float smooth(float sum,int n,float all,int count){
    return (sum+6.f*(count?all/count:0))/(n+6.f);
}
static Estimate predict(const Predictor *model,int h,Bins b,int pooled){
    const Table *t=&model->at[h];
    const Meals *m=pooled?&t->all:t->meals+b.meal;
    const Average *c=pooled?&t->contact:t->bumps+b.body;
    const Average *e=pooled?&t->net:t->other+b.reserve;
    Estimate out;
    out.y[RANGE]=smooth(m->range,m->n,t->all.range,t->all.n);
    out.y[HIT]=smooth(m->hits,m->n,t->all.hits,t->all.n);
    out.y[FOOD_GAIN]=smooth(m->food,m->n,t->all.food,t->all.n);
    out.y[CONTACT]=smooth(c->sum,c->n,t->contact.sum,t->contact.n);
    out.y[ENERGY]=out.y[FOOD_GAIN]+smooth(e->sum,e->n,t->net.sum,t->net.n);
    return out;
}
static void update_model(Predictor *model,int h,Bins b,Estimate outcome){
    Table *t=model->at+h;
    for(int all=0;all<2;all++){
        Meals *m=all?&t->all:t->meals+b.meal;
        Average *c=all?&t->contact:t->bumps+b.body;
        Average *e=all?&t->net:t->other+b.reserve;
        m->n++;m->range+=outcome.y[RANGE];m->hits+=outcome.y[HIT];m->food+=outcome.y[FOOD_GAIN];
        c->n++;c->sum+=outcome.y[CONTACT];
        e->n++;e->sum+=outcome.y[ENERGY]-outcome.y[FOOD_GAIN];
    }
}
