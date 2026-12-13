// Native matched replays. Reuse the historical opportunity sampler and frozen action test.
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#undef IN
#undef near
#undef far
#endif
#define FIELD_TEST 1
#define main legacy_fork_main
#include "HuntFork.c"
#undef main

static LLContext plain;
static FILE *checks,*drains,*episodes,*costs,*buds,*adults,*lives;
static FILE *table(unsigned seed,const char *name,const char *header){
    char file[128];FILE *fp=NULL;
    sprintf_s(file,sizeof file,"%s-%u.csv",name,seed);
    assert(!fopen_s(&fp,file,"w")&&fp);
    fprintf(fp,"%s\n",header);
    return fp;
}
static Mote *find_body(LLContext *world,int id){
    for(int i=0;i<world->state.n;i++)if(world->state.life[i].id==id)return world->state.life+i;
    return NULL;
}
static float energy(Mote *a){return a?a->energy:0;}
static float live(const Ledger *p){return p->dead?0:p->energy;}

typedef struct {double food;float energy;int alive,buds;} Child;
static Child child_test(int remove,Child *later){
    branch=original;
    Mote *a=find_body(&branch,sampleId);
    assert(a&&a->id==alternative.id&&a->birth==s.tick);
    assert(a->power==alternative.power&&a->reach==alternative.reach);
    if(remove){
        // The three policies change together with the origins used during later learning.
        // Display-only transfer magnitudes do not enter the policy.
        memcpy(a->hidden,alternative.hidden,sizeof a->hidden);
        memcpy(a->bornHidden,alternative.bornHidden,sizeof a->bornHidden);
        memcpy(a->brain,alternative.brain,sizeof a->brain);
        memcpy(a->base,alternative.base,sizeof a->base);
        memcpy(a->palm.policy,alternative.palm.policy,sizeof a->palm.policy);
        memcpy(a->palm.origin,alternative.palm.origin,sizeof a->palm.origin);
        if(lab.freeze)assert(!memcmp(&branch,&original,sizeof branch));
    }
    double start=lab.byId[sampleId];
    children=0;focalId=sampleId;
    ll_step(&branch,30*HZ);
    a=find_body(&branch,sampleId);
    Child early={lab.byId[sampleId]-start,energy(a),!!a,children};
    if(later){
        ll_step(&branch,90*HZ);
        a=find_body(&branch,sampleId);
        *later=(Child){lab.byId[sampleId]-start,energy(a),!!a,children};
        assert(later->food>=early.food&&later->buds>=early.buds&&later->alive<=early.alive);
    }
    focalId=0;
    return early;
}
static void compare_child(int follow){
    activeContext=&original;
    Mote *a=find_body(&original,sampleId);
    assert(a&&a->parent);
    Child control[2],contrast[2];
    control[0]=child_test(0,follow?&control[1]:NULL);
    activeContext=&original;
    contrast[0]=child_test(1,follow?&contrast[1]:NULL);
    activeContext=&original;
    for(int i=0;i<=follow;i++){
        Child normal=control[i],omit=contrast[i];
        if(lab.freeze){
            assert(normal.food==omit.food&&normal.alive==omit.alive&&normal.energy==omit.energy&&normal.buds==omit.buds);
            continue;
        }
        if(follow)fprintf(buds,"%d,",i?120:30);
        fprintf(buds,"%d,%d,%d,%d,%d,%.8f,%.8f,%.8f,%.8f,%d,%d,%d,%d\n",
            s.tick,s.epoch,a->id,a->parent,a->gen,normal.food,omit.food,normal.energy,omit.energy,
            normal.alive,omit.alive,normal.buds,omit.buds);
    }
    sampleId=0;
}
static void compare_adult(unsigned seed){
    int target=0,index=choose(seed,&target);
    if(index<0)return;
    int id=s.life[index].id;
    lab.freeze=1;
    Result now=outcome(index,target,0);
    Mote *a=find_body(&branch,id);
    float e=energy(a);int alive=!!a;
    Result base=outcome(index,target,1);
    a=find_body(&branch,id);
    lab.freeze=0;activeContext=&original;
    fprintf(adults,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.8f,%.8f,%d,%d\n",s.tick,s.epoch,id,target,
        now.any,base.any,now.target,base.target,now.drain,base.drain,e,energy(a),alive,!!a);
}

typedef struct {int tick,a,b;float energyA,energyB;int aliveA,aliveB;} Counter;
static Counter skipped[MAX_EVENTS];
static int forks,returned;
static void compare_contact(int a,int b){
    assert(forks<MAX_EVENTS&&plain.state.tick==s.tick-1);
    Counter *v=&skipped[forks++];
    v->a=a;v->b=b;v->tick=s.tick;
    branch=plain;
    blockA=a;blockB=b;blockTick=s.tick;blocked=0;
    ll_step(&branch,1+DELAY);
    assert(blocked>=1&&blocked<=2);
    blockTick=0;
    Mote *p=find_body(&branch,a),*q=find_body(&branch,b);
    v->aliveA=!!p;v->energyA=energy(p);v->aliveB=!!q;v->energyB=energy(q);
    activeContext=&original;
}
static void print_flow(FILE *fp,const Ledger *p,const Ledger *q){
    fprintf(fp,",%.8f,%d,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%d",q->energy,q->dead,
        q->cost-p->cost,q->signal-p->signal,q->food-p->food,q->taken-p->taken,q->lost-p->lost,
        q->given-p->given,q->received-p->received,q->buds-p->buds);
}
static void print_episode(const Course *c){
    LifeRecord *a=&book[c->a],*b=&book[c->b];
    fprintf(episodes,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%d,%.8f,%.8f,%.8f,%.8f",
        a->epoch,c->a,c->b,c->start,c->qual,c->end,c->reason,c->pose[0].habitat,c->pose[1].habitat,
        facing(c->pose[0],c->pose[1]),facing(c->pose[1],c->pose[0]),c->pose[0].speed,c->pose[1].speed,
        c->pose[0].fatigue,c->pose[1].fatigue,c->forward.pursuit,c->forward.removed,c->forward.gain,
        c->back.removed,c->back.gain);
    for(int k=0;k<2;k++){
        fprintf(episodes,",%.8f",c->initial[k].energy);
        print_flow(episodes,&c->initial[k],&c->atEnd[k]);
        print_flow(episodes,&c->initial[k],k?&b->now:&a->now);
    }
    fputc('\n',episodes);
}
static void resolve_tick(void){
    for(int i=0;i<s.n;i++)check_ledger(s.life+i);
    if(s.tick<=DURATION){
        for(int i=0;i<nActors;i++){
            LifeRecord *r=&book[actors[i]];
            Course *c=&r->course;
            if(c->qual&&!c->end){
                if(r->death||book[c->b].death)close_course(c,LOST);
                else if(r->drain.to)close_course(c,BREAK_OFF);
                else if(s.tick>=c->qual+DELAY)close_course(c,TIMEOUT);
                else if(s.tick==DURATION)close_course(c,CENSORED);
            }
            Transfer x=r->drain;
            if(!x.to)continue;
            LifeRecord *t=&book[x.to];
            Transfer y=to(t->id,r->id);
            fprintf(drains,"%d,%d,%d,%d,%d,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%d,%d,%d\n",
                s.tick,s.epoch,r->id,t->id,x.pursuit,x.removed,x.converted,x.gain,y.removed,
                facing(r->pos,t->pos),facing(t->pos,r->pos),r->pos.habitat,r->death==s.tick,t->death==s.tick);
            if(x.pursuit&&x.gain>0)compare_contact(r->id,t->id);
        }
        while(flushed<endings){
            Course *c=&finished[flushed++];
            c->atEnd[0]=book[c->a].now;c->atEnd[1]=book[c->b].now;
            c->forward=to(c->a,c->b);c->back=to(c->b,c->a);
        }
    }
    while(scored<endings&&finished[scored].end+DELAY==s.tick)print_episode(&finished[scored++]);
    while(returned<forks&&skipped[returned].tick+DELAY==s.tick){
        Counter *v=&skipped[returned++];
        Ledger *a=&book[v->a].now,*b=&book[v->b].now;
        fprintf(costs,"%d,%d,%d,%.8f,%.8f,%d,%d,%.8f,%.8f,%d,%d\n",v->tick,v->a,v->b,
            live(a),v->energyA,!a->dead,v->aliveA,live(b),v->energyB,!b->dead,v->aliveB);
    }
}
static void checkpoint(unsigned seed){
    assert(ll_valid(&original)&&ll_valid(&plain));
    assert(!memcmp(&original,&plain,sizeof original));
    activeContext=&original;
    assert(s.raids==exchangeCount);
    fprintf(checks,"%u,%d,%u,%u,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.10f\n",
        seed,s.tick,ll_hash(&original),ll_tide_hash(&original),ll_hash(&plain),ll_tide_hash(&plain),
        s.n,s.epoch,s.record,s.births,s.deaths,s.raids,forks,s.gifts,s.materials.shared,maxResidual);
    if(s.tick!=DURATION)return;
    for(int i=1;i<=s.serial;i++){
        LifeRecord *r=&book[i];
        assert(r->id==i&&r->epoch==book[r->root].epoch);
        fprintf(lives,"%d,%d,%d,%d,%d,%d,%d,%.8f,%.8f,%d,%d,%d,%d,%.8f,%.8f,%.8f,%d,%d,%d,%d\n",
            i,r->parent,r->root,r->epoch,r->gen,r->entry,r->death,r->fang,r->plate,
            r->now.buds,r->paid,r->pursuits,r->hits,r->now.food,r->now.taken,r->pursued,
            r->residence[0],r->residence[1],r->residence[2],r->residence[3]);
    }
}
#define LEDGER(k) "," k "Energy," k "Dead," k "Move," k "Signal," k "Food," k "Absorbed," k "Lost," k "Given," k "Received," k "Buds"
static void watch(unsigned seed){
    checks=table(seed,"checks","seed,tick,hash,tideHash,plainHash,plainTideHash,n,epoch,generation,births,deaths,drains,paid,gifts,shared,maxResidual");
    drains=table(seed,"drains","tick,epoch,a,b,pursuit,removed,converted,gain,returned,heading,otherHeading,habitat,deadA,deadB");
    episodes=table(seed,"episodes","epoch,a,b,start,qualified,end,reason,habitatA,habitatB,headingA,headingB,speedA,speedB,fatigueA,fatigueB,pursuit,removed,gain,returned,backGain"
        ",startA" LEDGER("a") LEDGER("laterA") ",startB" LEDGER("b") LEDGER("laterB"));
    costs=table(seed,"costs","tick,a,b,energy,omitEnergy,alive,omitAlive,other,omitOther,otherAlive,omitOtherAlive");
    buds=table(seed,"buds","tick,epoch,id,parent,gen,food,omitFood,energy,omitEnergy,alive,omitAlive,buds,omitBuds");
    adults=table(seed,"adults","tick,epoch,id,target,any,birthAny,named,birthNamed,drain,birthDrain,energy,birthEnergy,alive,birthAlive");
    lives=table(seed,"lives","id,parent,root,epoch,gen,start,end,fang,plate,buds,paid,pursuits,hits,food,stolen,pursued,deep,shallows,coast,high");
    configure("active");birthMinute=-1;
    ll_init_wild(&plain,seed);
    recording=1;ll_init_wild(&original,seed);
    for(int tick=1;tick<=DURATION+DELAY;tick++){
        recording=1;ll_step(&original,1);recording=0;
        float savedNight=night;
        resolve_tick();
        if(sampleId)compare_child(0);
        if(tick<DURATION&&tick%(10*HZ)==0){night=savedNight;compare_adult(seed);}
        night=savedNight;
        if(tick<=DURATION){
            ll_step(&plain,1);
            if(tick%(30*60*HZ)==0)checkpoint(seed);
        }
    }
    assert(scored==endings&&forks==returned&&contacts>0);
    assert(!fclose(checks)&&!fclose(drains)&&!fclose(episodes)&&!fclose(costs)&&!fclose(buds)&&!fclose(adults)&&!fclose(lives));
}
static void mechanisms(void){
    configure("frozen");birthMinute=-1;birthControl=1;
    ll_init_wild(&original,71044);
    for(int i=0;i<60*HZ&&!sampleId;i++)ll_step(&original,1);
    assert(sampleId);
    birthControl=0;
    compare_child(1);
    // A drain can be capped, fatal or returned. Check the two ledgers even with a third actor.
    for(int mode=0;mode<5;mode++){
        memset(book,0,sizeof book);
        recording=1;ll_init_wild(&original,709);
        Mote *a=s.life,*b=a+1,*c=b+1;
        s.tick=1000;
        a->motor[2]=b->motor[2]=c->motor[2]=1;
        a->energy=book[1].prev.energy=mode==2?121.99f:60;
        b->energy=book[2].prev.energy=mode==3?.1f:60;
        meet(a,b);
        if(mode==1)meet(b,a);
        if(mode==4)meet(c,a);
        check_ledger(a);check_ledger(b);check_ledger(c);
        assert(to(1,2).gain>0&&(!to(2,1).removed)==(mode!=1));
        if(mode==2)assert(to(1,2).gain<to(1,2).converted&&a->energy==122);
        if(mode==3)assert(b->energy==0);
        if(mode==4)assert(to(3,1).removed>0&&to(2,1).removed==0);
        recording=0;
    }
    puts("PASS frozen bud, one-way, reciprocal, capped, fatal and three-body contacts");
}
// Separate cohort with a historical 12-minute reference and an hour-long extension.
static void follow_births(unsigned seed){
    checks=table(seed,"followChecks","seed,tick,hash,tideHash,births,deaths,epoch,n");
    buds=table(seed,"follow","seconds,tick,epoch,id,parent,gen,food,omitFood,energy,omitEnergy,alive,omitAlive,buds,omitBuds");
    configure("active");birthMinute=-1;
    ll_init_wild(&original,seed);
    ll_init_wild(&plain,seed);
    for(int t=1;t<=DURATION;t++){
        birthControl=1;ll_step(&original,1);birthControl=0;
        float saved=night;
        if(sampleId)compare_child(1);
        night=saved;
        if(t==12*60*HZ||t==DURATION){
            ll_step(&plain,t-plain.state.tick);
            assert(ll_valid(&original)&&!memcmp(&original,&plain,sizeof original));
            fprintf(checks,"%u,%d,%u,%u,%d,%d,%d,%d\n",seed,s.tick,ll_hash(&original),ll_tide_hash(&original),
                s.births,s.deaths,s.epoch,s.n);
        }
    }
    assert(!fclose(buds)&&!fclose(checks));
}
int main(int argc,char **argv){
#ifdef _WIN32
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
#endif
    if(argc==1){mechanisms();return 0;}
    assert(argc==2);
    unsigned seed=(unsigned)strtoul(argv[1],NULL,10);
    if(seed>=70001&&seed<=70064&&seed!=70025&&seed!=70063){follow_births(seed);return 0;}
    assert(seed>=71001&&seed<=71048);
    watch(seed);
    return 0;
}
