// Per-serial research sidecar. No marker is an input and none consumes a
// simulation draw. Both states have identical storage and mutation samples.
enum { BASE, NINE_FREE, TEN_PAID, NINE_PAID, FREE, PAID, EQUAL, SHUFFLED, ARMS };
enum { SHIFT=15*60*HZ };
static const float price=.000375f;
typedef struct {int bit,epoch;uint neutral;} Marker;
typedef struct {int decisions,updates,probes,flips,shuffles,fallback;double charged;} Meter;
static Marker marker[MAX_IDS];
static Meter usage;
static int arm,lean,focal,focalCells,focalPaid,focalBuds;
static float equalPrice;
static float turn_without(const Mote *a,const SocialBody *social,int mode);
static int opposite(float x,float y);

static void assign_capacity(Mote *a,Mote *parent){
    assert(a->id>0&&a->id<MAX_IDS);
    if(focal){
        focalBuds+=parent&&parent->id==focal;
        return;
    }
    Marker *v=marker+a->id;
    assert(!v->epoch);v->epoch=s.epoch;
    uint key=hash(activeContext->seed^0xe9ac287bu^hash((uint)a->id));
    if(!parent){
        // Balance every group of 30 founders, including new eras.
        v->bit=slot(a)%2?!marker[a->id-1].bit:(int)(key&1);
        v->neutral=slot(a)%2?~marker[a->id-1].neutral:hash(key^0x4a9e0ea7u);
        return;
    }
    const Marker *p=marker+parent->id;
    assert(p->epoch==v->epoch);
    int inherited=p->bit;
    if(arm==SHUFFLED){
        // Randomly reassign the source at birth among other living adults
        // in this era. Never look ahead to later births or survival.
        int ids[MAX],n=0;
        for(int i=0;i<s.n;i++){
            Mote *b=s.life+i;
            if(b!=parent&&b->energy>0&&s.tick-b->birth>=maturity(b)&&s.tick-b->birth<b->ageLimit)ids[n++]=b->id;
        }
        if(n){
            const Marker *peer=marker+ids[hash(key^0x445af91u)%n];
            assert(peer->epoch==v->epoch);
            inherited=peer->bit;usage.shuffles++;
        }else usage.fallback++;
    }
    v->bit=inherited^((key&15)==0);
    // 32 inert bits with matching symmetric 1/16 mutation probability.
    v->neutral=p->neutral^(hash(key+1)&hash(key+2)&hash(key+3)&hash(key+4));
}
static int active_cells(const Mote *a){
    if(focal)return a->id==focal?focalCells:HID;
    if(arm==BASE||arm==TEN_PAID)return HID;
    if(arm==NINE_FREE||arm==NINE_PAID)return HID-1;
    return HID-1+marker[a->id].bit;
}
static void set_price(void){
    if(arm!=EQUAL)return;
    int n=0,total=0;
    for(int i=0;i<s.n;i++)if(s.life[i].think<=s.tick){n++;total+=active_cells(s.life+i);}
    equalPrice=n?price*total/n:0;
}
static void pay(Mote *a){
    int cells=active_cells(a);
    if(cells<HID){
        assert(!a->memory[HID-1]&&!a->input[0][F-1]&&!a->slope[0][HID-1]);
        assert(!a->trace[F-1]&&!a->value[F-1]);
        assert(!memcmp(a->hidden[HID-1],a->bornHidden[HID-1],sizeof a->hidden[0]));
    }
    if(focal&&a->id!=focal)return;
    if(cells==HID&&((int)a->neural[0]%16)==0){
        usage.probes++;
        usage.flips+=opposite(turn_without(a,NULL,0),turn_without(a,NULL,2));
    }
    usage.decisions++;usage.updates+=cells;
    if(focal?!focalPaid:(arm==BASE||arm==NINE_FREE||arm==FREE))return;
    float charge=arm==EQUAL?equalPrice:cells*price;
    float energy=a->energy,reward=a->reward;
    a->energy-=charge;a->reward-=charge;
    assert(fabs(energy-a->energy-charge)<.00001&&fabs(reward-a->reward-charge)<.00002);
    usage.charged+=charge;
}
