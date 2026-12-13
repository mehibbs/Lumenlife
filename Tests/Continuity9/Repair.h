// Each case branches from the unmodified context just before the actual grip.
// Only one copy advances at a time. The ordinary fork must subsequently equal
// the independent uninterrupted sea through the last tick, byte for byte.
enum { ORDINARY, NO_RENEWAL, NO_PULL, FEE, HORIZON=30*HZ };
typedef struct { int block,grab,tick,maker,p,q; } Trial;
static Trial tests[3],*test;
static int mode,applied,window,ownerDied;
static float before[2];
static double wearSaving,guestSaving,costNow,otherNow,carrying,totalEffort;
static LLContext forked,expected;
static FILE *trials;

static void paid_tick(Mote *a,int i,float saved){(void)a;(void)i;(void)saved;}
static int omit_grab(Mote *a,int i){
    if(test && mode==NO_PULL && a->id==test->maker && i+1==test->p && s.tick<=test->tick){
        applied++;
        return 1;
    }
    return 0;
}
static void carry_cost(Mote *a,float amount){
    if(!test || a->id!=test->maker || s.tick>test->tick)return;
    totalEffort+=amount;
    if(a->holding==test->p)carrying+=amount;
}
static void on_link(int i,int j,Mote *a,int repair){
    if(!test || s.tick!=test->tick || i+1!=test->p || j+1!=test->q || mode==NO_PULL)return;
    assert(a->id==test->maker && repair && !applied);
    before[0]=s.materials.pieces[i].wear;before[1]=s.materials.pieces[j].wear;
    applied=1;
}
// Hold the observed route, other cover, hydration and geometry fixed. Track
// unreduced wear at the same native updates until the next disturbance.
static void weather(int i,float wet,int joints){
    if(!window)return;
    int k=i+1==test->p?0:i+1==test->q?1:-1;
    if(k>=0)before[k]=mat_unit(before[k]+(.00049f+.00054f*(1-wet))/(1+.67f*joints));
}
static void cost_at(Mote *a,int best,float cost,float high){
    if(!window || (best+1!=test->p && best+1!=test->q))return;
    float alternate=0;
    for(int i=0;i<s.materials.count;i++){
        LLFrond *p=s.materials.pieces+i;
        if(p->owner||d2(p->x,p->y,a->x,a->y)>sq(72.f))continue;
        float wear=i+1==test->p?before[0]:i+1==test->q?before[1]:p->wear;
        alternate=mx(alternate,mat_shade(mat_separation(a->x,a->y,p),p->width,p->wet,mat_degree(p),wear));
    }
    assert(alternate<=high);
    costNow+=cost*(high-alternate);
    if(a->id!=test->maker)otherNow+=cost*(high-alternate);
}
static Mote *actor(int id){
    for(int i=0;i<s.n;i++)if(s.life[i].id==id)return s.life+i;
    return NULL;
}
static void experiment(Trial *t){
    assert(activeContext==&world&&s.tick==t->grab-1);
    test=t;
    for(mode=ORDINARY;mode<=FEE;mode++){
        forked=world;activeContext=&forked;
        Mote *a=actor(t->maker);
        // A new animal can make a grip on its first completed tick.
        assert(a&&!a->holding);
        int initialMeals=a->meals,initialKids=a->kids,meals=0,kids=0,fixedTicks=0;
        float start=a->energy,fee=0;
        double paid=0;
        applied=window=ownerDied=0;
        wearSaving=guestSaving=carrying=totalEffort=0;
        for(int k=t->grab;k<=t->tick+HORIZON;k++){
            costNow=otherNow=0;
            ll_step(&forked,1);
            LLFrond *p=s.materials.pieces+t->p-1,*q=s.materials.pieces+t->q-1;
            a=actor(t->maker);
            if(a){meals=a->meals-initialMeals;kids=a->kids-initialKids;}
            else if(!ownerDied)ownerDied=k;
            if(k==t->tick){
                assert(applied);
                if(mode!=NO_PULL){
                    assert(p->grabTick==t->grab&&p->fixed==k&&q->fixed==k);
                    assert(p->wear==before[0]*.79f&&q->wear==before[1]*.79f);
                    if(mode==NO_RENEWAL){p->wear=before[0];q->wear=before[1];}
                    if(mode==ORDINARY)window=1;
                    // A separate stress test charges the measured effort again.
                    // Never charge a vanished actor or create negative reserves.
                    if(mode==FEE&&a){
                        fee=mn(a->energy,(float)carrying);
                        a->energy-=fee;a->reward-=fee;
                    }
                }
            }else if(window){
                if(p->grabTick>t->tick||q->grabTick>t->tick||p->fixed!=t->tick||q->fixed!=t->tick||
                   before[0]>=1||before[1]>=1)window=0;
                else {wearSaving+=costNow;guestSaving+=otherNow;fixedTicks++;}
            }
            if(k>=t->tick && a)paid+=a->assist;
        }
        assert(ll_valid(&forked));
        if(mode==ORDINARY)expected=forked;
        double energy=0;
        for(int i=0;i<s.n;i++)energy+=s.life[i].energy;
        fprintf(trials,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%.9g,%d,%d,%d,%.9g,%d,%d,%d,%u,%u,%u\n",
            t->block,t->grab,t->tick,t->maker,t->p,t->q,mode,applied,fixedTicks,ownerDied,
            carrying,totalEffort,fee,wearSaving,guestSaving,start,a?a->energy:0,!!a,paid,meals,kids,
            s.n,energy,s.births,s.deaths,s.epoch,ll_hash(&forked),ll_tide_hash(&forked),ll_social_hash(&forked));
    }
    activeContext=&world;test=NULL;window=0;
}
