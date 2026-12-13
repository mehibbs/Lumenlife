// Three equally wide linear additions to the turn logit. All use the
// existing TD error and exploration score. The other motors stay ordinary.
enum { BASE, FORECAST, DUPLICATE, SHUFFLE, CUE, ARMS };
typedef struct {
    float input[F],columns[HEADS][FEATURES],eps;
    unsigned rng;
} Stimulus;
static Stimulus stimulus;
static int probeArm,eligible,driven;
static float emitted;

static void prepare_inputs(const Mote *a,Personal *p,const float *x){
    float *v=p->inputs[FORECAST-1];
    for(int h=0;h<HORIZONS;h++){
        // Before the choice we know only the last controls. Ask about
        // continuation, without substituting the movement about to be drawn.
        Bins b=local_bins(x,132+165*a->gene[1],x[24],x[25],h);
        Estimate out=predict(&p->model,h,b,0);
        float *z=v+h*TARGETS;
        z[RANGE]=limit(out.y[RANGE]/(h?64:24),-1,1);
        z[CONTACT]=out.y[CONTACT];z[HIT]=out.y[HIT];
        z[FOOD_GAIN]=mn(out.y[FOOD_GAIN]/16,1);
        z[ENERGY]=limit(out.y[ENERGY]/12,-1,1);
    }
    for(int i=0;i<FEATURES;i++){
        p->inputs[DUPLICATE-1][i]=x[i+1];
        p->inputs[SHUFFLE-1][i]=p->count?p->recent[old_index(p->count)][i]:0;
    }
    memcpy(p->recent[p->count%HISTORY],v,sizeof p->recent[0]);
}
static int mature(Mote *a,const Personal *p,int tick){
    return p->count>=WARMUP&&tick-a->birth>=maturity(a);
}
static float extra_turn(Mote *a,float step,float direction,float eps){
    if(testing&&(a->id!=branchId||candidate))return 0;
    Personal *p=owner(a->id);
    int arm=testing?probeArm:variant;
    int use=mature(a,p,s.tick);
    if(testing){
        assert(use);
        memcpy(stimulus.input,a->input[0],sizeof stimulus.input);
        memcpy(stimulus.columns,p->inputs,sizeof stimulus.columns);
        stimulus.eps=eps;stimulus.rng=s.rng;
    }else eligible+=use;
    float shift=0;
    for(int j=0;j<HEADS;j++){
        // On a reference path the three readouts track past experience
        // passively. These are shadow updates, not three past worlds.
        if(!testing&&variant&&variant!=j+1)continue;
        float raw=0;
        for(int i=0;i<FEATURES;i++){
            float *w=p->weights[j]+i,*el=p->trace[j]+i,x=p->inputs[j][i];
            *w=limit(*w+step*(*el)-.0003f*(*w),-2,2);
            *el=.84f*(*el)+direction*x;
            raw+=(*w)*x;
        }
        if(use&&arm==j+1)shift=raw;
    }
    if(!testing)driven+=shift!=0;
    return shift;
}
static void apply_cue(Mote *a,const Personal *p){
    if((testing?probeArm:variant)==CUE&&mature(a,p,s.tick)){
        const float *x=a->input[0];
        float side=x[2]>0?x[4]:x[7];
        int sign=(side>0)-(side<0);
        if(sign){
            a->motor[0]=limit(a->motor[0]+.42f*sign,-1,1);
            if(!testing)driven++;
        }
    }
    if(testing)emitted=a->motor[0];
}
