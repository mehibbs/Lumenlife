// Fixed.h is the prefix of the 9.0 Recognition test through choice().
// Only the diagnostic controller's social readout has three more columns.
#include "Fixed.h"

enum { SLOW, RECENT_ONLY, BOTH, DUPLICATE, SHUFFLE, ARMS };
enum { FIXED_CUES, STABLE, CROSS, DONOR, DINER, TASKS };
enum { PHASE=128, STEPS=3*PHASE, PERIOD=16, EVENTS=STEPS/PERIOD, GAP=60 };
static const char *arms[]={"slow","short","both","duplicate","shuffle"};
static const char *tasks[]={"fixed","stable","cross","donor","diner"};
typedef struct {float x[3];} Recent;
typedef struct {float slow[4];Recent recent,shuffled;} History;
typedef struct {History pair[2];} Sample;
static Sample stimuli[STEPS],prior[2];
static void fade(Recent *r){
    for(int j=0;j<3;j++)r->x[j]*=.8f;
}
static void add(Recent *r,const Recent *amount){
    for(int j=0;j<3;j++)r->x[j]=mn(1,r->x[j]+amount->x[j]/10.f);
}
static Recent receipt(Mote *a,const LLSocialMemory *m,const LLSocialMemory *before,float food){
    // The clearing contains at most one pearl and no other food. Ignore
    // transfers initiated by the subject and count a loss before conversion.
    assert(before->id==m->id&&m->lastContact==s.tick);
    return (Recent){{m->received-before->received,m->lost-before->lost,
        m->shared>before->shared?tide_body(a)->gathered-food:0}};
}
static void mixed(void){
    configure("active");ll_init_social(&field,65001);s.tick=800;
    Mote *a=s.life,*peer=a+1;
    LLSocialMemory *m=social_recall(a,peer->id);
    Recent r={0};
    for(int i=0;i<3;i++){
        LLSocialMemory before=*m;
        social_exchange(i==2?a:peer,i==2?peer:a,i==0?6.f:4.f,i!=1);
        Recent q=receipt(a,m,&before,0);
        add(&r,&q);
    }
    assert(r.x[0]==.6f&&r.x[1]==.4f&&!r.x[2]);
    fade(&r);social_fade(social_body(a));
    assert(r.x[0]<m->trace[LL_RECEIVED]&&r.x[1]<m->trace[LL_LOST]);
    Recent large={{8,0,0}};
    add(&r,&large);
    assert(r.x[0]==1&&r.x[1]==.4f*.8f&&!r.x[2]);
}
static Recent scrambled(uint seed,const Recent *events,int n){
    // Permute the already observed receipts of this peer, preserving times,
    // amounts and count. No access to future events or the simulation RNG.
    int order[EVENTS];
    for(int i=0;i<n;i++)order[i]=i;
    for(int i=n-1;i>0;i--){
        int j=hash(seed^((uint)n<<16)^(uint)i)%(i+1);
        int tmp=order[i];order[i]=order[j];order[j]=tmp;
    }
    Recent r={0};
    for(int i=0;i<n;i++){
        if(i)for(int t=0;t<6;t++)fade(&r);
        add(&r,events+order[i]);
    }
    return r;
}
static int changed(int task,int peer,int phase){
    return phase==1&&(task==CROSS||(task==DONOR&&!peer)||(task==DINER&&peer));
}
static int target(int task,int peer,int phase,int rule){
    int flip=task==FIXED_CUES?phase==1:changed(task,peer,phase);
    return (peer^flip)?-rule:rule;
}
static void history(uint seed,int task,int k){
    // Two independent, equally spaced exposure sequences from the same
    // founder. Each exposure is a real gift or a joint meal in a clearing.
    ll_init_social(&field,seed);
    s.tick=800;s.n=3;
    memset(s.lights,0,sizeof s.lights);
    Mote *a=s.life,*peer=a+1+k;
    for(int i=0;i<s.n;i++){
        Mote *v=a+i;
        v->x=200;v->y=585;v->birth=0;v->motor[2]=0;
    }
    a->x=900;
    SocialBody *b=social_body(a);
    Recent events[EVENTS]={0};
    History h={0};
    uint rng=s.rng;
    for(int e=0;e<EVENTS;e++){
        int first=e*PERIOD;
        if(first==PHASE||first==2*PHASE)prior[first/PHASE-1].pair[k]=h;
        int gift=(k==0)^changed(task,k,first/PHASE);
        // Same absorbed energy for every receipt. The exposure generator
        // and its energy rewards are separate from the learning trials.
        a->energy=114.5f;peer->energy=61;
        int gifts=s.gifts,joins=s.joins;
        LLSocialMemory *m=social_recall(a,peer->id);
        LLSocialMemory before=*m;
        float food=tide_body(a)->gathered;
        if(gift){
            peer->x=a->x-20;peer->motor[2]=-.9f;
            meet(peer,a);
        }else{
            peer->x=a->x+46;
            s.lights[0]=(Light){a->x+23,a->y,2,s.tick};
            senseGrid();contact(a);
        }
        assert(s.gifts==gifts+gift&&s.joins==joins+!gift);
        events[e]=receipt(a,m,&before,food);
        assert(events[e].x[0]==(gift?7.5f:0)&&!events[e].x[1]&&events[e].x[2]==(gift?0:7.5f));
        add(&h.recent,events+e);
        h.shuffled=scrambled(seed,events,e+1);
        if(first<PHASE||task==STABLE)assert(!memcmp(&h.recent,&h.shuffled,sizeof h.recent));
        social_sense(a,peer);
        assert(m->sightings==e+1&&m->id==peer->id);
        for(int i=0;i<PERIOD;i++){
            memcpy(h.slow,m->trace,sizeof h.slow);
            stimuli[first+i].pair[k]=h;
            int t=s.tick/HZ;
            s.tick+=6;
            if(s.tick/HZ>t){social_fade(b);fade(&h.recent);fade(&h.shuffled);}
        }
        memcpy(h.slow,m->trace,sizeof h.slow);
    }
    assert(s.rng==rng&&s.gifts+s.joins==EVENTS);
}
static void samples(uint seed,int task,const Cue *cues){
    if(task==FIXED_CUES){
        Sample fixed={0};
        for(int k=0;k<2;k++){
            History *h=&fixed.pair[k];
            memcpy(h->slow,cues[k].extra,sizeof h->slow);
            // Both fixed histories saturate their active column before
            // Recognition applies ten one-second fades.
            h->recent.x[k?2:0]=1;
            for(int i=0;i<10;i++)fade(&h->recent);
            h->shuffled=h->recent;
        }
        for(int i=0;i<STEPS;i++)stimuli[i]=fixed;
        prior[0]=prior[1]=fixed;
    }else{
        for(int k=0;k<2;k++)history(seed,task,k);
    }
    for(int i=0;i<STEPS;i++){
        const History *p=stimuli[i].pair;
        assert(p[0].slow[LL_FAMILIAR]==p[1].slow[LL_FAMILIAR]);
        if(i>=PHASE)continue;
        assert(p[0].slow[LL_RECEIVED]==p[1].slow[LL_TOGETHER]&&p[0].recent.x[0]==p[1].recent.x[2]);
    }
}
static Cue input(const Cue *templateCue,History h,int arm,int delay){
    Cue cue=*templateCue;
    for(int i=0;i<delay;i++){
        for(int j=0;j<4;j++)h.slow[j]*=.98f;
        fade(&h.recent);fade(&h.shuffled);
        cue.old[15]*=.994f;
    }
    cue.extra[0]=h.slow[0];
    for(int j=0;j<3;j++){
        cue.extra[1+j]=arm==RECENT_ONLY?h.recent.x[j]:h.slow[1+j];
        cue.extra[4+j]=arm==BOTH?h.recent.x[j]:arm==DUPLICATE?h.slow[1+j]:
            arm==SHUFFLE?h.shuffled.x[j]:0;
    }
    return cue;
}
static int probe(Mote *a,Cue cue){
    uint draw=s.rng;
    Mote before=*a;
    SocialBody *b=social_body(a),initial=*b;
    int action=choice(a,&cue,ACTIVE);
    *a=before;*b=initial;s.rng=draw;
    return action;
}
static void session(FILE *f,uint seed,int mirror,int rule,int task,int arm,const Cue *cues){
    configure("active");ll_init_social(&field,seed);
    Mote *a=s.life;
    uint initial=s.rng;
    for(int phase=0;phase<3;phase++)for(int block=0;block<4;block++){
        int wins=0,correct[2]={0},stranger=0,swapped=0,delayed=0,pre=0;
        for(int i=0;i<32;i++){
            int t=phase*PHASE+block*32+i;
            s.tick+=6;
            int shown=hash(seed+0x4b4d77u*(uint)(t+1))&1;
            Cue pair[2];
            int action[2],wanted[2];
            for(int k=0;k<2;k++){
                wanted[k]=target(task,k,phase,rule);
                History h=stimuli[t].pair[k];
                pair[k]=input(cues+k,h,arm,0);
                action[k]=probe(a,pair[k]);
                correct[k]+=action[k]==wanted[k];
                delayed+=probe(a,input(cues+k,h,arm,GAP))==wanted[k];
                // One untrained probe before the first new receipt, excluded
                // from the 32 choices that already have evidence.
                if(phase&&!block&&!i)
                    pre+=probe(a,input(cues+k,prior[phase-1].pair[k],arm,0))==wanted[k];
            }
            swapped+=(action[0]==wanted[1])+(action[1]==wanted[0]);
            stranger+=probe(a,cues[STRANGER])==wanted[shown];
            int move=choice(a,pair+shown,ACTIVE);
            assert(move==action[shown]&&brain_valid(a)&&social_valid());
            int win=move==wanted[shown];
            wins+=win;
            a->reward=win?11.f:-11.f;
        }
        if(task<=CROSS||phase!=1)assert(correct[0]+correct[1]+swapped==64);
        fprintf(f,"%u,%d,%d,%s,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",seed,mirror,rule,tasks[task],arms[arm],
            phase+1,32*(block+1),wins,correct[0],correct[1],swapped,stranger,delayed,pre);
    }
    assert(s.rng==initial+STEPS*MOT*3u*0x9e3779b9u);
}
int main(void){
    assert(LL_SOCIAL_INPUTS==7&&PERIOD*6==HZ*6);
    mixed();
    FILE *f=table("Choices.csv","seed,mirror,rule,task,arm,phase,through,trained,first,second,swapped,stranger,delayed,before");
    for(uint seed=65001;seed<=65064;seed++){
        Cue views[2][N_CUES];
        make_cues(seed,-1,views[0]);make_cues(seed,1,views[1]);
        for(int task=FIXED_CUES;task<TASKS;task++){
            samples(seed,task,views[0]);
            for(int view=0;view<2;view++)for(int rule=-1;rule<=1;rule+=2)
                for(int arm=SLOW;arm<ARMS;arm++)
                    session(f,seed,2*view-1,rule,task,arm,views[view]);
        }
    }
    assert(!fclose(f));
    puts("Matched 64 development controllers, both mirrors and both reward assignments");
    return 0;
}
