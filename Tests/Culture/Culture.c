// Native one-decision counterfactuals on wild juvenile lessons. Isolated test only.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#undef IN
#undef near
#undef far
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef NDEBUG
#error Keep all study assertions
#endif
enum { USUAL, SKIP, MIRROR, MASK, INVERT, ARMS };
static int treatment;
#define LL_LAB 1
#include "../LumenCore/LumenCore.c"

enum { WINDOW=30*HZ, LIMIT=30*60*HZ, DELAY=6*HZ, LATER=120*HZ, LANES=8 };
static LLContext natural,prior,branch,arena;
static int line[MAX_IDS],parent[MAX_IDS],death[MAX_IDS],checked[LIMIT+DELAY+1];
static uint expected[LIMIT+DELAY+1],expectedTide[LIMIT+DELAY+1];
static FILE *results,*relays,*summary;
typedef struct {int tick,epoch,pupil,teacher;} Lesson;
static Lesson seen[65536];
static int chosen[LIMIT/WINDOW],lessonCount,eligible,admissions;
typedef struct {int alive,hits,agree,bits;double alignment;} Solo;
typedef struct {LL6Trial trial;Solo first,later;int alive,teacher;float energy;} Measure;
static FILE *csv(uint seed,const char *file,const char *header){
    char name[128];FILE *stream=NULL;
    sprintf_s(name,sizeof name,"%s-%u.csv",file,seed);
    assert(!fopen_s(&stream,name,"w")&&stream);
    fprintf(stream,"%s\n",header);return stream;
}
static Mote *find_actor(LLContext *ctx,int id){
    for(int i=0;i<ctx->state.n;i++)if(ctx->state.life[i].id==id)return ctx->state.life+i;
    return NULL;
}
static void register_bodies(void){
    const World *w=&natural.state;
    if(admissions==w->serial)return;
    assert(w->serial+MAX<MAX_IDS);
    for(int i=0;i<w->n;i++){
        const Mote *a=w->life+i;
        if(a->id<=admissions)continue;
        parent[a->id]=a->parent;
        line[a->id]=a->parent?line[a->parent]:a->id;
        assert(line[a->id]>0);
    }
    for(int i=admissions+1;i<=w->serial;i++)assert(line[i]);
    admissions=w->serial;
}

// A food light 70 units away on one of four matched pairs of bearings.
// No teacher, other animals, incoming memory, trails, previous motion or new training.
static Solo solo(int id,float demo,uint key){
    Mote *src=find_actor(&branch,id);
    Solo out={0};
    if(!src)return out;
    out.alive=1;
    int age=branch.state.tick-src->birth;
    TideBody *physical=&branch.tide.bodies[src-branch.state.life];
    activeContext=&arena;lab.freeze=1;
    for(int lane=0;lane<LANES;lane++){
        float bearing=(lane&1?-1.f:1.f)*(1+lane/2)*PI/10;
        s.n=1;s.tick=1200;s.rng=hash(key^hash(lane/2+1u));night=darkness();
        Mote *a=s.life;
        memset(a,0,sizeof *a);memset(tide_body(a),0,sizeof(TideBody));
        a->id=1;a->birth=s.tick-age;a->x=900;a->y=585;a->energy=60;a->light=-1;
        memcpy(a->gene,src->gene,sizeof a->gene);
        memcpy(a->calls,src->calls,3*sizeof(float));
        memcpy(tide_body(a)->genes,physical->genes,sizeof physical->genes);
        memcpy(a->hidden,src->hidden,sizeof a->hidden);
        memcpy(a->bornHidden,src->bornHidden,sizeof a->bornHidden);
        memcpy(a->brain,src->brain,sizeof a->brain);
        memcpy(a->base,src->base,sizeof a->base);
        s.lights[0]=(Light){a->x+70*cs(bearing),a->y+70*sn(bearing),1,s.tick};
        for(int j=0;j<3*HZ&&!a->meals;j++){
            s.tick++;night=darkness();senseGrid();signals_step(a);move(a);
            if(!j){
                out.agree+=(a->motor[0]>0)==(demo>0);
                out.bits|=(a->motor[0]>0)<<lane;
                out.alignment+=fabsf(a->probs[0]-demo)/LANES;
            }
            contact(a);
        }
        out.hits+=a->meals>0;
    }
    lab.freeze=0;activeContext=&branch;
    return out;
}

static void compare(uint seed,Lesson e){
    Mote *teacher=find_actor(&prior,e.teacher);
    assert(teacher&&teacher->demo>e.tick&&prior.state.tick==e.tick-1);
    const float demo=teacher->shown[0];
    const uint key=hash(seed^hash((uint)e.tick)^hash((uint)e.pupil*0x9e3779b9u));
    Measure samples[ARMS]={0};
    const LL6Decision *reference=&samples[USUAL].trial.decision;
    for(int arm=0;arm<ARMS;arm++){
        Measure *v=&samples[arm];
        LL6Trial *trial=&v->trial;
        trial->key=(LL6Key){seed,1,e.epoch,e.tick,e.pupil,e.teacher,0};
        trial->omit=arm==SKIP?LL6_BOTH:LL6_KEEP;
        branch=prior;watch6=trial;treatment=arm;
        ll_step(&branch,1);
        treatment=USUAL;watch6=NULL;
        LL6Decision *d=&trial->decision;
        assert(trial->matched==1&&d->parent==parent[e.pupil]);
        if(arm==SKIP)assert(trial->skipped&LL6_MOVEMENT);
        assert(!memcmp(d->exploration,reference->exploration,4*sizeof(float)));
        assert(!memcmp(d->memory,reference->memory,sizeof d->memory));
        for(int i=0;i<IN;i++)
            if(arm<MASK||(i!=12&&i!=13&&i!=27))assert(d->input[i]==reference->input[i]);
        if(arm==MASK)assert(!d->input[12]&&!d->input[13]&&!d->input[27]);
        if(arm==INVERT)assert(d->input[12]==reference->input[13]&&d->input[13]==reference->input[12]&&d->input[27]==-reference->input[27]);
        if(arm==USUAL||(arm==MASK&&!reference->input[12]&&!reference->input[13]&&!reference->input[27]))
            assert(!memcmp(&natural,&branch,sizeof natural));
        v->first=solo(e.pupil,demo,key);
        watch6=trial;
        ll_step(&branch,DELAY);
        watch6=NULL;
        if(arm==USUAL){
            checked[e.tick+DELAY]=1;
            expected[e.tick+DELAY]=ll_hash(&branch);
            expectedTide[e.tick+DELAY]=ll_tide_hash(&branch);
        }
        Mote *p=find_actor(&branch,e.pupil);
        v->alive=!!p;v->energy=p?p->energy:0;v->teacher=!!find_actor(&branch,e.teacher);
        v->later=solo(e.pupil,demo,key);
        fprintf(results,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%d",
            seed,e.epoch,e.tick,e.pupil,e.teacher,line[e.pupil],line[e.teacher],arm,d->ordinal,d->hand,
            demo,d->input[12],d->input[13],d->input[27],d->preference[0],d->actual[0],
            trial->moment.food,v->energy,v->alive,v->teacher);
        for(int j=0;j<2;j++){
            const Solo *p0=j?&v->later:&v->first;
            fprintf(results,",%d,%d,%d,%d,%.9g",p0->alive,p0->hits,p0->agree,p0->bits,p0->alignment);
        }
        fputc('\n',results);
    }
    activeContext=&natural;
}
static void observations(uint seed){
    results=csv(seed,"trials","seed,epoch,tick,pupil,teacher,line,teacherLine,arm,ordinal,hand,demo,pos,neg,peer,preference,actual,food,energy,alive,teacherAlive,start,hits,agree,bits,mismatch,later,laterHits,laterAgree,laterBits,laterMismatch");
    summary=csv(seed,"world","seed,tick,hash,tideHash,epoch,births,deaths,lessons,eligible,samples,verified");
    relays=csv(seed,"relays","seed,epoch,tick,pupil,teacher,death,teacherDeath,observed,nextTick,nextPupil");
    configure("active");
    ll_init_wild(&prior,seed);ll_init_wild(&natural,seed);register_bodies();
    arena.tide.wild=1;arena.seed=seed;
    int samples=0,verified=0;
    for(int t=1;t<=LIMIT+DELAY;t++){
        int cut=natural.state.logN;
        ll_step(&natural,1);
        if(checked[t]){
            assert(ll_hash(&natural)==expected[t]&&ll_tide_hash(&natural)==expectedTide[t]);verified++;
        }
        if(t>LIMIT)continue;
        register_bodies();
        assert(s.logN-cut<=LOG);
        int window=(t-1)/WINDOW;
        for(int i=cut;i<s.logN;i++){
            Event event=s.events[i%LOG];
            if(event.type==DIED)death[event.a]=t;
            if(event.type!=TAUGHT)continue;
            assert(++lessonCount<65536&&line[event.a]&&line[event.b]);
            Lesson e=seen[lessonCount]=(Lesson){t,s.epoch,event.a,event.b};
            if(!parent[e.pupil]||parent[e.pupil]==e.teacher)continue;
            eligible++;
            if(chosen[window])continue;
            chosen[window]=lessonCount;samples++;
            float savedNight=night;
            compare(seed,e);
            night=savedNight;
        }
        ll_step(&prior,1);
        if(t%WINDOW==0)assert(!memcmp(&prior,&natural,sizeof prior));
        if(t==LIMIT){
            assert(ll_valid(&prior)&&s.lessons==lessonCount);
            assert(s.serial==30*s.epoch+s.births&&s.serial-s.deaths==s.n);
        }
    }
    assert(samples==verified);
    activeContext=&prior;
    fprintf(summary,"%u,%d,%u,%u,%d,%d,%d,%d,%d,%d,%d\n",seed,s.tick,ll_hash(&prior),ll_tide_hash(&prior),
        s.epoch,s.births,s.deaths,lessonCount,eligible,samples,verified);
    for(int w=0;w<LIMIT/WINDOW;w++)if(chosen[w]){
        int i=chosen[w];
        Lesson e=seen[i],next={0};
        int observed=e.tick<=LIMIT-LATER;
        if(observed)for(int j=i+1;j<=lessonCount&&seen[j].tick<=e.tick+LATER;j++){
            Lesson f=seen[j];
            if(f.epoch==e.epoch&&f.teacher==e.pupil&&parent[f.pupil]&&line[f.pupil]!=line[e.pupil]&&line[f.pupil]!=line[e.teacher]){
                next=f;break;
            }
        }
        fprintf(relays,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",seed,e.epoch,e.tick,e.pupil,e.teacher,
            death[e.pupil],death[e.teacher],observed,next.tick,next.pupil);
    }
    assert(!fclose(results)&&!fclose(summary)&&!fclose(relays));
}
int main(int argc,char **argv){
    assert(argc==2);
    uint seed=(uint)strtoul(argv[1],NULL,10);
    assert(seed>=71001&&seed<=71024);
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
    unsigned int saved=ll_fp_begin();observations(seed);ll_fp_end(saved);
    return 0;
}
