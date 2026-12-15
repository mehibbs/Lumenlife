// The ordinary world is the independent oracle. No intervention flags touch it.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "../LumenCore/LumenCore.c"
enum { CONTROL, WITHOUT, MOTOR, HAND, ALL, SWAP, OTHER, CASES };
static const char *names[]={"noop","one","movement","grip","all","swap","parent"};
static const int mode[]={0,3,1,2,3,0,3};
static LLContext original,checkpoint,copies[CASES],fresh;
static LLHistory record0,book,logs[CASES];
static LL6Trial trials[CASES];
static int first[CASES][6],suppressed[CASES];
static FILE *open_csv(const char *name,const char *header){
    FILE *f=NULL;assert(!fopen_s(&f,name,"w"));puts(header);fprintf(f,"%s\n",header);return f;
}
static Mote *actor(LLContext *c,int id){
    for(int j=0;j<c->state.n;j++)if(c->state.life[j].id==id)return c->state.life+j;
    return NULL;
}
static void verify(const LLContext *c,const LLHistory *h){
    assert(!memcmp(c,&original,sizeof original));
    assert(!memcmp(h,&record0,sizeof record0));
}
static void vector(FILE *f,const float *v,int count){
    for(int i=0;i<count;i++)fprintf(f,",%.9g",v[i]);
}
// Transplant only the two learned policies into one matched body. No fronds,
// partners, light trails, previous movement, private memory or new training.
static void isolated(FILE *f,int tick){
    ll_init_shore(&fresh,98467);
    Mote *p=actor(&copies[0],61),*q=actor(&copies[1],61);
    if(!p||!q){fprintf(f,"%d,unavailable,,,,\n",tick);return;}
    s.tick=tick;s.firstLand=3500;s.n=1;
    memset(s.lights,0,sizeof s.lights);memset(s.traces,0,sizeof s.traces);
    memset(&s.materials,0,sizeof s.materials);night=darkness();
    for(int k=0;k<16;k++){
        float turn[2],sample[2];float angle=k*TAU/16-PI;
        for(int b=0;b<2;b++){
            Mote *a=s.life,*src=b?q:p;
            memset(a,0,sizeof *a);a->id=61;a->x=900;a->y=585;a->energy=61;
            memcpy(a->gene,p->gene,sizeof a->gene);
            memcpy(a->hidden,src->hidden,sizeof a->hidden);memcpy(a->bornHidden,a->hidden,sizeof a->hidden);
            memcpy(a->brain,src->brain,sizeof a->brain);memcpy(a->base,a->brain,sizeof a->brain);
            s.lights[0]=(Light){900+cs(angle)*65,585+sn(angle)*65,1,tick};
            s.rng=hash(5+k);senseGrid();decide(a);
            turn[b]=a->probs[0];sample[b]=a->motor[0];
        }
        fprintf(f,"%d,%d,%.9g,%.9g,%.9g,%.9g\n",tick,k,turn[0],turn[1],sample[0],sample[1]);
    }
}
static void later_event(FILE *f,const char *arm,const Event *e){
    if(e->a!=61&&e->b!=61&&!(e->type==DIED&&e->a==48))return;
    fprintf(f,"%s,%d,%d,%d,%d,%d\n",arm,e->tick,e->type,e->a,e->b,e->detail);
}
int main(void){
    const LL6Layout layout=ll6_layout();
    assert(layout.version==60001&&layout.cells==10&&layout.mask==1023&&layout.trialBytes==sizeof(LL6Trial));
    printf("body=%zu context=%zu observer=%zu diagnostics=%zu\n",sizeof(Mote),sizeof(LLContext),sizeof(LLHistory),sizeof(LL6Trial));
    FILE *summary=open_csv("Outcomes.csv","seed,epoch,arm,lesson,pupil,teacher,ordinal,removed,tick,firstPreference,firstAction,firstMotion,firstEnergy,firstEvent,firstRngSplit,x,y,travel,energy,food,solo,paired,given,received,drains,attacked,laterLessons,lastTeacher,demonstrated,death,teacherDeath,rng,hash");
    FILE *actions=open_csv("Decision.csv","arm,tick,sequence,pupil,teacher,parent,priorTeacher,root,teacherRoot,gainTick,kind,partner,amount,replacements,axis,shown,weightL1,birth,preference,noise,sampled,actual");
    FILE *inputs=open_csv("Inputs.csv","arm,block,index,value");
    FILE *freshFile=open_csv("Isolated.csv","tick,bearing,observedTurn,withoutTurn,observedSample,withoutSample");
    FILE *eventsFile=open_csv("Contacts.csv","arm,tick,type,a,b,detail");
    FILE *track=open_csv("Paths.csv","arm,tick,x,y,heading,energy,food,teacherX,teacherY,teacherAlive,pupilAlive");
    clock_t begin=clock();
    ll_init_shore(&original,306);ll_history_init(&original,&record0);
    LL6Key key={306,1,1,6070,61,48,0},other=key;
    // Fix a matched control from a different encounter. Same pupil, other
    // teacher, last previous selection. Record that this teacher is her parent.
    int otherTick=0,others=0;
    float targetGain=0;
    for(int t=1;t<=6070;t++){
        int previous=record0.total;
        ll_history_step(&original,&record0,1);
        if(t==6067)targetGain=actor(&original,48)->show;
        for(int j=previous;j<record0.total;j++){
            LLMemory e=record0.events[j%LL_HISTORY_CAP];
            if(e.a==61&&e.type==LL_TAUGHT){
                if(e.b==48){assert(t==6070);key.sequence=j+1;}
                else{otherTick=t;other.tick=t;other.teacher=e.b;other.sequence=j+1;others++;}
            }
        }
    }
    assert(others==1&&other.teacher==52&&key.sequence==394);
    assert(ll_hash(&original)==320586941u);
    // Reconstruct the closest whole checkpoint before the earliest comparison.
    ll_init_shore(&original,306);ll_history_init(&original,&record0);
    int start=((otherTick-32)/160)*160;
    ll_history_step(&original,&record0,start);
    checkpoint=original;book=record0;
    assert(!actor(&checkpoint,61)); // no earlier lifetime updates
    // Among unrelated adults on this shore, match a previous drain by
    // actual amount credited. Use only observations before the intervention.
    int donor=0,donorTick=0;
    float offer[5]={0},best=1e6f,amount=0;
    LLContext *scan=&fresh;
    ll_init_shore(scan,306);
    static LLHistory archive;
    ll_history_init(scan,&archive);
    for(int t=1;t<6069;t++){
        int cut=scan->state.logN;
        ll_history_step(scan,&archive,1);
        if(t<4140)continue;
        for(int j=cut;j<scan->state.logN;j++){
            Event *e=&scan->state.events[j%LOG];
            if(e->type!=DRAIN||e->a==48||e->a==61)continue;
            Mote *m=actor(scan,e->a);LLPerson *p=ll_observed(&archive,e->a);
            if(!m||!p||p->root==15||t-m->birth<maturity(m)||m->demo!=t+32||m->show>9)continue;
            float gap=fabsf(m->show-targetGain);
            if(gap<best){
                best=gap;donor=m->id;donorTick=t;amount=m->show;
                memcpy(offer,m->shown,sizeof m->shown);offer[4]=m->palm.shown[0];
            }
        }
    }
    assert(donor&&donorTick<6069);
    FILE *donorFile=open_csv("Matched.csv","seed,tick,id,amount,turn,pace,contact,light,grip");
    fprintf(donorFile,"306,%d,%d,%.9g",donorTick,donor,amount);vector(donorFile,offer,5);fputc('\n',donorFile);
    for(int b=0;b<CASES;b++){
        copies[b]=checkpoint;logs[b]=book;
        assert(ll6_start(&copies[b],&logs[b],trials+b,b==OTHER?other:key,mode[b]));
    }
    LL6Trial bad;LL6Key wrong=key;wrong.epoch=0;
    assert(!ll6_start(&checkpoint,&book,&bad,wrong,0));
    int exact=0,allHal=0;
    for(int t=start+1;t<=7030;t++){
        int eventStart=original.state.logN;
        if(t==6070){
            assert(ll_hash(&original)==3911565991u);
            // Make the actual intervention from an immediate, complete checkpoint.
            checkpoint=original;book=record0;
            for(int b=0;b<OTHER;b++){
                verify(copies+b,logs+b);copies[b]=checkpoint;logs[b]=book;
            }
        }
        ll_history_step(&original,&record0,1);
        for(int b=0;b<CASES;b++){
            LL6Trial *q=trials+b;LLContext *c=copies+b;
            int cut=c->state.logN;
            if(b==OTHER&&t>other.tick+LL6_POST)continue;
            if(b==SWAP&&t==6070){
                Mote *h=actor(c,48);
                memcpy(h->shown,offer,sizeof h->shown);h->palm.shown[0]=offer[4];
                memcpy(q->lastGain.shown,offer,sizeof offer);
            }
            assert(ll6_step(c,logs+b,q));
            if(b==SWAP&&t==6070){
                Mote *h=actor(c,48),*control=actor(&original,48);
                assert(h->demo==6099&&c->state.lessons==checkpoint.state.lessons+1);
                memcpy(h->shown,control->shown,sizeof h->shown);h->palm.shown[0]=control->palm.shown[0];
            }
            if(b==ALL)for(int j=cut;j<c->state.logN;j++){
                Event *e=&c->state.events[j%LOG];
                if(e->type==TAUGHT&&e->a==61&&e->b==48){allHal++;assert(t==6070&&q->skipped==3);}
            }
            if(t==q->key.tick)suppressed[b]+=!!q->skipped;
            if(!b||t<q->key.tick)verify(c,logs+b);
            if(t>=6070)for(int j=cut;j<c->state.logN;j++)later_event(eventsFile,names[b],c->state.events+j%LOG);
            if(t==6070&&b<OTHER){
                LL6Decision *d=&q->decision,*ref=&trials->decision;
                assert(q->matched==1&&q->skipped==mode[b]&&d->example.tick&&d->example.tick>=6039);
                assert(!memcmp(d->input,ref->input,sizeof d->input)&&!memcmp(d->memory,ref->memory,sizeof d->memory));
                assert(!memcmp(d->exploration,ref->exploration,sizeof d->exploration));
                assert(!memcmp(d->local,ref->local,sizeof d->local)&&c->state.rng==original.state.rng);
                assert(!memcmp(logs+b,&record0,sizeof record0));
                assert(d->example.tick==6067&&d->example.kind==LL6_DRAIN&&d->example.partner==61);
                assert(d->parent==52&&d->previous==52&&d->root==15&&d->teacherRoot==28);
                assert(d->example.amount==targetGain);
                for(int k=0;k<5;k++){
                    int disabled=mode[b]&(k<4?LL6_MOVEMENT:LL6_GRIP);
                    assert(disabled?d->change[k]==0:d->change[k]>0);
                }
                for(int k=0;k<5;k++){
                    fprintf(actions,"%s,%d,%d,61,48,%d,%d,%d,%d,%d,%d,%d,%.9g,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
                        names[b],t,key.sequence,d->parent,d->previous,d->root,d->teacherRoot,d->example.tick,
                        d->example.kind,d->example.partner,d->example.amount,d->example.replaced,k,d->example.shown[k],
                        d->change[k],d->inherited[k],d->preference[k],d->exploration[k],d->sampled[k],d->actual[k]);
                }
                for(int j=0;j<50;j++)fprintf(inputs,"%s,%s,%d,%.9g\n",names[b],j<32?"input":j<42?"memory":"material",
                    j<32?j:j<42?j-32:j-42,j<32?d->input[j]:j<42?d->memory[j-32]:d->local[j-42]);
            }
            Mote *a=actor(c,61),*p=actor(&original,61),*adult=actor(c,48);
            if(a&&b<2&&t>=6038)fprintf(track,"%s,%d,%.6f,%.6f,%.7f,%.7f,%.7f,%.6f,%.6f,%d,1\n",
                names[b],t,a->x,a->y,a->angle,a->energy,q->moment.food,adult?adult->x:0,adult?adult->y:0,!!adult);
            if(t<q->key.tick)continue;
            int changed[]={a&&p&&(memcmp(a->probs,p->probs,4*sizeof(float))||a->palm.now!=p->palm.now),
                a&&p&&(memcmp(a->motor,p->motor,sizeof a->motor)||a->grip!=p->grip),
                (!a!=!p)||(a&&p&&(a->x!=p->x||a->y!=p->y)),(!a!=!p)||(a&&p&&a->energy!=p->energy),
                c->state.logN-cut!=original.state.logN-eventStart,c->state.rng!=original.state.rng};
            for(int j=0;!changed[4]&&j<c->state.logN-cut;j++){
                Event *x=&c->state.events[(cut+j)%LOG],*y=&original.state.events[(eventStart+j)%LOG];
                changed[4]=x->type!=y->type||x->a!=y->a||x->b!=y->b||x->detail!=y->detail;
            }
            for(int j=0;j<6;j++)if(changed[j]&&!first[b][j])first[b][j]=t;
            if(t==6070||t==6118||t==6178||t==6262||t==7030||(b==OTHER&&t==other.tick+960)){
                LL6Moment *m=&q->moment;
                fprintf(summary,"306,1,%s,%d,61,%d,%d,%d,%d",names[b],q->key.tick,q->key.teacher,q->decision.ordinal,q->skipped,t);
                for(int j=0;j<6;j++)fprintf(summary,",%d",first[b][j]);
                float info[]={a?a->x:0,a?a->y:0,m->travel,a?a->energy:0,m->food};
                vector(summary,info,5);
                fprintf(summary,",%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%u,%u\n",m->solo,m->paired,m->giftsOut,m->giftsIn,m->drainsOut,m->drainsIn,
                    m->further,m->latestTeacher,m->demonstrated,m->death,m->teacherDeath,c->state.rng,ll_hash(c));
                assert(ll_valid(c));
            }
        }
        if(t==6070||t==6178||t==6262||t==7030)isolated(freshFile,t);
        if(t==6178)assert(!actor(&original,48));
        if(t==6262){
            assert(trials[CONTROL].moment.food==45&&trials[WITHOUT].moment.food==30);
            assert(trials[MOTOR].moment.food==30&&trials[HAND].moment.food==45);
        }
        exact++;
    }
    assert(!memcmp(&copies[ALL],&copies[WITHOUT],sizeof original));
    assert(trials[ALL].moment.teacherDeath==6178&&suppressed[ALL]==1&&allHal==1);
    assert(first[WITHOUT][0]==6070&&first[WITHOUT][1]==6070&&first[WITHOUT][2]==6070);
    assert(first[WITHOUT][5]==6396&&first[HAND][2]==6318);
    assert(trials[CONTROL].moment.food==90&&trials[WITHOUT].moment.food==90);
    assert(!first[0][0]&&!first[0][4]&&ll_hash(&checkpoint)==3911565991u);
    printf("PASS exact full-context + history ticks %d..7030 (%d). Last checkpoint 6069. Other teacher %d at %d. Hal selected once. %.3fs\n",
        start+1,exact,other.teacher,otherTick,(clock()-begin)/(double)CLOCKS_PER_SEC);
    return 0;
}
