// Ordinary development seas. Intervene on one bud and, separately, on
// whole populations. The latter includes drift and subsequent selection.
#define CAPACITY_STUDY 1
#include "Common.h"
#include "Recall.h"

static const char *names[ARMS]={"tenFree","nineFree","tenPaid","ninePaid","free","paid","equal","shuffled"};
static FILE *worlds,*subjects;
static LLContext split,branch,twin;
static int due;
static unsigned char savedLab[sizeof lab];

static void check_cost(Meter m,int charged){
    assert(m.updates>=9*m.decisions&&m.updates<=10*m.decisions);
    assert(m.flips<=m.probes);
    // For the equal-price control the same total is divided between
    // deciders each tick. The float division can differ by a few ulps.
    assert(fabs(m.charged-(charged?m.updates*(double)price:0))<.000001*(1+m.charged));
}
static void compare_child(int id){
    assert(!arm&&!due);
    const int tick=s.tick;
    Meter saved=usage;
    float savedNight=night;
    memcpy(savedLab,&lab,sizeof lab);
    for(int cells=9;cells<=10;cells++)for(int paid=0;paid<=1;paid++){
        branch=sea;activeContext=&branch;night=savedNight;
        Mote *a=find_id(id);
        assert(a&&a->parent&&a->birth==tick&&!a->neural[0]);
        focal=id;focalCells=cells;focalPaid=paid;focalBuds=0;
        usage=(Meter){0};lab.byId[id]=0;
        ll_step(&branch,120*HZ);
        a=find_id(id);
        int alive=!!a;
        double food=lab.byId[id];
        ll_step(&branch,120*HZ);
        assert(!find_id(id)&&ll_valid(&branch));
        check_cost(usage,paid);
        fprintf(subjects,"%u,%d,%d,%d,%d,%d,%d,%.8f,%d,%d,%d,%.8f\n",
            sea.seed,lean,sea.state.epoch,tick,id,cells,paid,food,alive,focalBuds,usage.updates,usage.charged);
        if(!paid&&cells==10){twin=branch;due=s.tick;}
        focal=0;
    }
    activeContext=&sea;night=savedNight;usage=saved;
    memcpy(&lab,savedLab,sizeof lab);
}
typedef struct {int bodyTicks,turns,empty,firstEmpty,birthsAtShift,postTicks;double foodAtShift;} Exposure;
static void measure(Exposure e){
    int livingTen=0,alleles=0,neutral[32]={0},eligible=0,survived=0,buds=0;
    int parentMatches=0,third=0,thirdMatches=0,roots[31]={0},lines=0;
    for(int i=0;i<s.n;i++){
        Mote *a=s.life+i;Marker v=marker[a->id];
        assert(v.epoch==s.epoch&&!lives[a->id].end);
        livingTen+=active_cells(a)==10;
        alleles+=v.bit;
        for(int j=0;j<32;j++)neutral[j]+=(v.neutral>>j)&1;
        int rootId=lives[a->id].root;
        if(rootId<=30)lines+=!roots[rootId]++;
    }
    int shadows=0;
    for(int j=0;j<32;j++)shadows+=neutral[j];
    double spread=0;
    for(int j=0;j<32;j++)spread+=sq((float)(neutral[j]-shadows/32.));
    for(int id=1;id<=s.serial;id++){
        Life p=lives[id];
        assert(p.epoch==marker[id].epoch);
        if(!p.parent)continue;
        parentMatches+=marker[p.parent].bit==marker[id].bit;
        Life mother=lives[p.parent];
        if(mother.parent&&p.start>SHIFT){
            third++;
            thirdMatches+=marker[id].bit==marker[p.parent].bit&&marker[id].bit==marker[mother.parent].bit;
        }
        if(p.start>SHIFT&&p.start+120*HZ<=DURATION){
            eligible++;survived+=!p.end||p.end>p.start+120*HZ;
        }
        if(mother.parent&&mother.start>SHIFT&&mother.start+120*HZ<=DURATION&&p.start<=mother.start+120*HZ)buds++;
    }
    assert(ll_valid(&sea)&&usage.decisions==lab.decisions&&s.n==s.serial-s.deaths);
    check_cost(usage,arm!=BASE&&arm!=NINE_FREE&&arm!=FREE);
    assert(arm!=SHUFFLED||usage.shuffles+usage.fallback==s.births);
    fprintf(worlds,"%u,%s,%d,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%.9f,%d,%d,%d,%d,%d,%d,%.9f,%d,%d,%d,",
        sea.seed,names[arm],lean,ll_hash(&sea),ll_tide_hash(&sea),s.epoch,s.n,s.births,s.deaths,
        e.bodyTicks,e.empty,e.firstEmpty,lines,lab.solo+lab.paired,e.turns,s.materials.firstSite,
        s.materials.shared,occupancy(s.tick),s.births-e.birthsAtShift,e.postTicks,
        lab.solo+lab.paired-e.foodAtShift,eligible,survived,buds);
    fprintf(worlds,"%d,%d,%d,%.8f,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9f,%.9f\n",
        livingTen,alleles,shadows,sqrt(spread/32),parentMatches,third,thirdMatches,usage.shuffles,usage.fallback,
        usage.decisions,usage.updates,usage.probes,usage.flips,usage.charged,lab.cost+lab.light);
}
static void run(uint seed){
    configure("active");
    memset(marker,0,sizeof marker);usage=(Meter){0};
    begin(seed,0);
    memset(lives,0,sizeof lives);admitted();
    Exposure e={0};
    int sampled[2]={0};
    for(int t=1;t<=DURATION;t++){
        int head=sea.tide.head,prior=s.serial;
        e.bodyTicks+=s.n;
        if(t>SHIFT)e.postTicks+=s.n;
        ll_step(&sea,1);
        if(due==t){assert(!memcmp(&twin,&sea,sizeof sea));due=0;}
        if(s.serial>prior)admitted();
        if(!s.n){e.empty++;if(!e.firstEmpty)e.firstEmpty=t;}
        for(int i=head;i!=sea.tide.head;i=(i+1)%LL_BEATS){
            LLBeat event=sea.tide.beats[i];
            Life *a=lives+event.a;
            assert(event.tick==t&&a->epoch==s.epoch);
            if(event.kind==LL_TAKE||event.kind==LL_PURSUIT){
                a->stolen+=event.value;
                if(event.kind==LL_PURSUIT){a->followed++;a->paid+=event.value>0;lives[event.b].pursued++;}
            }else if(event.kind==LL_LOSS){assert(!a->end);a->end=t;}
        }
        for(int i=0;i<s.n;i++){
            Mote *a=s.life+i;
            Life *v=lives+a->id;
            if(a->motor[0]>.7f)v->turn=(v->turn>0?v->turn:0)+1;
            else if(a->motor[0]<-.7f)v->turn=(v->turn<0?v->turn:0)-1;
            else v->turn=0;
            e.turns+=abs(v->turn)>=6*HZ;
        }
        if(t==SHIFT){
            if(!lean)split=sea;else assert(!memcmp(&sea,&split,sizeof sea));
            e.birthsAtShift=s.births;e.foodAtShift=lab.solo+lab.paired;
        }
        if(arm==BASE&&s.serial>prior&&lives[prior+1].parent){
            for(int j=0;j<2;j++){
                int start=(16+6*j)*MINUTE;
                if(!sampled[j]&&t>start&&t<=start+2*MINUTE){
                    sampled[j]=1;compare_child(prior+1);
                }
            }
        }
    }
    assert(!due);measure(e);
}
int main(int argc,char **argv){
    int repeat=argc==3&&!strcmp(argv[2],"repeat");
    assert(argc==2||repeat);
    uint seed=(uint)atoi(argv[1]);
    assert(repeat?(seed>=71025&&seed<=71048):(seed>=71001&&seed<=71024));
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
    uint saved=ll_fp_begin();
    worlds=table("Capacity",seed,"seed,arm,lean,hash,tideHash,epoch,n,births,deaths,bodyTicks,emptyTicks,firstEmpty,lines,food,turnTicks,firstSite,shared,overlapTicks,postBirths,postTicks,postFood,eligible,survived,buds120,ten,alleles,shadows,shadowSD,parentMatches,third,thirdMatches,shuffles,fallback,decisions,updates,probes,flips,charge,cost");
    subjects=table("Focal",seed,"seed,lean,epoch,tick,id,cells,paid,food120,alive120,lifetimeBuds,updates,charge");
    if(repeat){
        lean=0;
        for(arm=TEN_PAID;arm<=NINE_PAID;arm++)run(seed);
    }else for(arm=0;arm<ARMS;arm++)for(lean=0;lean<2;lean++)run(seed);
    assert(!fclose(worlds)&&!fclose(subjects));ll_fp_end(saved);
    return 0;
}
