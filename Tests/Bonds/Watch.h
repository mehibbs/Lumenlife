// Included by the test-only copy of brain.h after affinity() is defined.
enum { LAST_ID=1024, WINDOW=6*HZ, STOP_TICK=30*60*HZ };
enum { QUIET, COLLECT, PASS, MASK };
enum { GAVE=1, RECEIVED=2, SHARED=4, TOOK=8, LOST=16 };
typedef struct {
    int last,kind,away,seen,selected;
} Pair;
typedef struct {
    int epoch,tick,a,b,rootA,rootB,last,kind,away;
    float tie,other,distance;
    int donor;
    float replacement;
} Scene;
typedef struct {
    int reads,gift,otherGift,shared,take,loss,alive,peerAlive;
    float amount,action,energy,peerEnergy;
} Result;
static Pair history[LAST_ID][LAST_ID];
static int roots[LAST_ID],parent[LAST_ID];
static Scene scenes[MAX],focus;
static int mode,count,firstSeen,triggered,swapInput;
static Result result;
static float read_tie(Mote *a,Mote *b,float tie){
    if(mode==COLLECT){
        assert(a->id<LAST_ID&&b->id<LAST_ID);
        if(a->parent==b->id||b->parent==a->id)return tie;
        Pair *p=&history[a->id][b->id];
        if(!p->last||!p->away||p->selected||s.tick-p->last<10*HZ)return tie;
        float d=d2(a->x,a->y,b->x,b->y);
        if(d<sq(40)||d>sq(100))return tie;
        if(!p->seen){firstSeen++;p->seen=1;}
        if(!tie)return tie;
        assert(count<MAX&&roots[a->id]&&roots[b->id]&&p->away>p->last);
        p->selected=1;
        int donor=0;
        if(swapInput){
            // Pick another remembered score without drawing from the world stream.
            for(int j=0;j<EDGE;j++){
                const Trust *v=&a->ties[j];
                if(v->id&&v->id!=b->id&&v->value*tie<0&&(!donor||hash((uint)v->id)<hash((uint)donor)))donor=v->id;
            }
            if(!donor)return tie;
        }
        scenes[count++]=(Scene){s.epoch,s.tick,a->id,b->id,roots[a->id],roots[b->id],
            p->last,p->kind,p->away,tie,affinity(b,a->id),root(d),donor,donor?affinity(a,donor):0};
    }else if((mode==PASS||mode==MASK)&&a->id==focus.a&&b->id==focus.b){
        if(result.reads==0)assert(s.tick==focus.tick&&tie==focus.tie);
        result.reads++;
        if(mode==MASK)return swapInput?affinity(a,focus.donor):0;
    }
    return tie;
}
static void watch_action(Mote *a){
    if((mode==PASS||mode==MASK)&&s.tick==focus.tick&&a->id==focus.a){
        assert(!triggered&&result.reads==1&&a->input[0][15]==(mode==MASK?focus.replacement:focus.tie));
        result.action=a->motor[2];
        triggered=1;
    }
}
