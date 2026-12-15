// Read every completed position in four historical seas. The only copies
// stepped here are unchanged replays from earlier native checkpoints.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../../LumenCore/LumenCore.c"
#ifdef NDEBUG
#error Assertions required
#endif
enum { CAP=1024, END=28800 };
typedef struct { int epoch,entry,birth,parent,gen,root,death,last; } Person;
typedef struct { int id,birth;float x,y;int piece,born,grab;float cx,cy; } Track;
typedef struct { int episode,piece,born,revision,first;float energy; } Claim;
_Static_assert(sizeof(Track)==36,"Native XY layout");
static LLContext sea,checkpoint,replay;
static Person life[CAP];
static Claim paid[CAP];
static LLRenewalTick eventLog;
static LLFrond previous[MAT_MAX];
static int episode[MAT_MAX],oldEpoch,issued,validVisits;
static FILE *frames,*credits,*states,*story,*people;
static int social;
static FILE *file(int seed,const char *name,const char *mode){
    char path[90];FILE *out=NULL;
    assert(sprintf_s(path,sizeof path,"%d-%s",seed,name)>0);
    assert(!fopen_s(&out,path,mode)&&out);
    return out;
}
static void close_file(FILE *out){assert(!ferror(out)&&!fclose(out));}
static void persons(void){
    assert(s.serial<CAP);
    for(int i=0;i<s.n;i++){
        const Mote *a=s.life+i;
        Person *v=life+a->id;
        if(!v->root)*v=(Person){s.epoch,s.tick,a->birth,a->parent,a->gen,a->parent?life[a->parent].root:a->id};
        assert(v->root>0&&v->epoch==s.epoch&&v->birth==a->birth&&!v->death);
        v->last=s.tick;
    }
    for(int id=1;id<=s.serial;id++)if(!life[id].death&&life[id].last<s.tick){
        assert(life[id].last==s.tick-1);
        life[id].death=s.tick;
    }
}
static void positions(void){
    int frame[]={s.tick,s.epoch,s.n};
    Track row[MAX];
    for(int i=0;i<s.n;i++){
        const Mote *a=s.life+i;
        row[i]=(Track){a->id,a->birth,a->x,a->y,a->holding};
        if(!a->holding)continue;
        assert(a->holding>0&&a->holding<=s.materials.count);
        const LLFrond *p=s.materials.pieces+a->holding-1;
        assert(p->owner==a->id&&p->grabTick<=s.tick&&p->grabTick>=p->born);
        row[i].born=p->born;row[i].grab=p->grabTick;row[i].cx=p->x;row[i].cy=p->y;
    }
    assert(fwrite(frame,sizeof frame,1,frames)==1);
    assert(fwrite(row,sizeof *row,s.n,frames)==(size_t)s.n);
}
// The whole component must have survived the movement sample. Carry a
// serial only when every member, joint and pose matches the last frame.
static void groups(void){
    const LLMaterials *m=&s.materials;
    int seen[MAT_MAX]={0},next[MAT_MAX]={0};
    for(int i=0;i<m->count;i++){
        if(seen[i]||!mat_degree(m->pieces+i))continue;
        int members[MAT_MAX]={i},n=1,unheld=1,stable=oldEpoch==s.epoch&&episode[i];
        seen[i]=1;
        for(int z=0;z<n;z++){
            int j=members[z];
            const LLFrond *a=m->pieces+j,*b=previous+j;
            if(a->owner)unheld=0;
            if(episode[j]!=episode[i]||a->born!=b->born||a->revision!=b->revision||a->x!=b->x||
               a->y!=b->y||a->angle!=b->angle||memcmp(a->links,b->links,sizeof a->links))stable=0;
            for(int h=0;h<3;h++)if(a->links[h]){
                int other=a->links[h]-1;
                assert(other>=0&&other<m->count);
                if(!seen[other]){seen[other]=1;members[n++]=other;}
            }
        }
        if(!unheld||n<3)continue;
        int key=stable?episode[i]:++issued;
        for(int j=0;j<n;j++)next[members[j]]=key;
    }
    for(int k=0;k<eventLog.shades;k++){
        const LLRenewalShade *r=eventLog.shade+k;
        int i=r->reed.slot-1;
        assert(i>=0&&i<m->count&&r->user>0&&r->user<CAP);
        Claim *v=paid+r->user;
        if(!episode[i]||v->episode!=episode[i]||v->born!=r->reed.born||v->revision!=r->revision||
           v->piece!=r->reed.slot||r->accumulated==r->increment)
            *v=(Claim){episode[i],r->reed.slot,r->reed.born,r->revision,s.tick,0};
        v->energy+=r->increment;
        if(!r->qualified||!next[i]||episode[i]!=next[i]||v->energy<.056f)continue;
        validVisits++;
        const LLFrond *p=m->pieces+i;
        assert(p->revision==r->revision&&p->born==r->reed.born&&p->maker==r->maker);
        if(!r->guest||life[r->maker].epoch!=s.epoch)continue;
        fprintf(credits,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g\n",sea.seed,social,s.epoch,
            r->user,r->birth,v->first,s.tick,next[i],i+1,p->born,p->revision,p->maker,p->x,p->y,v->energy);
    }
    memcpy(episode,next,sizeof next);memcpy(previous,m->pieces,sizeof previous);oldEpoch=s.epoch;
}
static int marked(int t){
    if(t==1920||t==9600||t==11520||t==END)return 1;
    if(sea.seed!=71014)return 0;
    const int dates[]={18679,20445,21331,21905,22000,22001,22016,22017,22150,22151,22152,22165,22197,
        22198,22252,22269,22270,22309,22321,22333,22334,22364,22365,22641,23121,23122,23178,23186,23187};
    for(int i=0;i<(int)(sizeof dates/sizeof *dates);i++)if(t==dates[i])return 1;
    return 0;
}
static void mark(void){
    int t=sea.state.tick,from=checkpoint.state.tick;
    assert(t>from&&t-from<=160);
    replay=checkpoint;
    ll_step(&replay,t-from);
    assert(!memcmp(&replay,&sea,sizeof sea)&&ll_valid(&sea));
    const unsigned world=ll_hash(&sea),tide=ll_tide_hash(&sea),memory=ll_social_hash(&sea);
    fprintf(states,"%u,%d,%d,%d,%d,%u,%u,%u,%u,%d,%d,%d,%d,%d\n",sea.seed,social,s.epoch,t,from,world,
        tide,memory,s.rng,s.n,s.births,s.deaths,issued,validVisits);
    if(sea.seed==71014)for(int i=0;i<s.n;i++){
        const Mote *a=s.life+i;
        if(a->id!=312&&a->id!=324)continue;
        const LLFrond *p=a->holding?s.materials.pieces+a->holding-1:NULL;
        int piece=0;float increment=0;
        for(int j=0;j<eventLog.shades;j++)if(eventLog.shade[j].user==a->id&&eventLog.shade[j].qualified){
            piece=eventLog.shade[j].reed.slot;increment=eventLog.shade[j].increment;
        }
        fprintf(story,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%u,%u,%.9g,%.9g,%d,%d,%d,%d,%.9g\n",
            sea.seed,social,s.epoch,t,a->id,a->birth,life[a->id].entry,a->parent,a->gen,life[a->id].root,
            world,tide,a->x,a->y,a->holding,p?p->born:0,p?p->grabTick:0,piece,increment);
    }
}
static void bookmark(int seed){
    const int ticks[]={14952,18813,18921,26510,20893,23687,28632,15000,20114,17010,20185,20420,18679,20445,22641};
    const int begin=seed==71002?0:seed==71009?4:seed==71010?7:12;
    const int end=seed==71002?4:seed==71009?7:seed==71010?12:15;
    for(int i=begin;i<end;i++)if(s.tick==ticks[i]){
        char name[64];
        assert(sprintf_s(name,sizeof name,"%d.bin",s.tick)>0);
        FILE *out=file(seed,name,"wb");
        assert(fwrite(&sea,sizeof sea,1,out)==1);close_file(out);
    }
}
int main(int argc,char **argv){
    assert(argc==3);
    int seed=atoi(argv[1]),smoke=!strcmp(argv[2],"smoke");
    assert(seed==71014||seed==71009||seed==71002||seed==71010);
    assert(smoke?seed==71014:!strcmp(argv[2],"play"));
    social=seed==71002||seed==71010;
    int resume=seed==71014&&!smoke;
    if(resume){
        FILE *saved=file(seed,"Smoke.bin","rb");
        assert(fread(&sea,sizeof sea,1,saved)==1&&fread(life,sizeof life,1,saved)==1);
        close_file(saved);
        assert(ll_valid(&sea)&&s.tick==1920&&ll_hash(&sea)==3411227098u&&ll_tide_hash(&sea)==1497105503u);
    }else{
        if(social)ll_init_social(&sea,seed);else ll_init_wild(&sea,seed);
        persons();
    }
    states=file(seed,"States.csv","w");
    fprintf(states,"seed,social,epoch,tick,restore,hash,tideHash,socialHash,rng,population,births,deaths,episodes,cleanUses\n");
    if(resume)fprintf(states,"71014,0,1,1920,1760,%u,%u,%u,%u,%d,%d,%d,0,0\n",ll_hash(&sea),ll_tide_hash(&sea),ll_social_hash(&sea),s.rng,s.n,s.births,s.deaths);
    story=file(seed,"Story.csv","w");
    fprintf(story,"seed,social,epoch,tick,id,birth,entry,parent,gen,root,hash,tideHash,x,y,load,born,grab,frond,increment\n");
    frames=file(seed,"Track.bin","wb");
    credits=file(seed,"Payments.csv","w");
    fprintf(credits,"seed,social,epoch,id,birth,start,tick,episode,frond,born,revision,maker,x,y,saved\n");
    int through=smoke?1920:END;
    for(int t=s.tick+1;t<=through;t++){
        if(!((t-1)%160))checkpoint=sea;
        assert(ll_renewal_step(&sea,&eventLog)&&eventLog.scope.complete&&eventLog.scope.tick==t);
        assert(s.tick==t&&eventLog.scope.seed==sea.seed&&eventLog.scope.epoch==s.epoch);
        persons();
        if(s.materials.count)groups();
        if(t>=7000)positions();
        if(marked(t))mark();
        bookmark(seed);
    }
    people=file(seed,"Life.csv","w");
    fprintf(people,"seed,social,epoch,id,birth,entry,parent,gen,root,death\n");
    for(int id=1;id<=s.serial;id++){
        const Person *p=life+id;
        assert(p->root>0);
        fprintf(people,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",seed,social,p->epoch,id,p->birth,p->entry,
            p->parent,p->gen,p->root,p->death);
    }
    if(smoke){
        assert(!s.materials.count&&ll_hash(&sea)==3411227098u&&ll_tide_hash(&sea)==1497105503u&&!ll_social_hash(&sea));
        FILE *saved=file(seed,"Smoke.bin","wb");
        assert(fwrite(&sea,sizeof sea,1,saved)==1&&fwrite(life,sizeof life,1,saved)==1);close_file(saved);
    }
    close_file(frames);close_file(credits);close_file(people);close_file(story);close_file(states);
    printf("PASS %d through %d, %d episodes, %d clean payments, %u/%u/%u\n",
        seed,s.tick,issued,validVisits,ll_hash(&sea),ll_tide_hash(&sea),ll_social_hash(&sea));
    return 0;
}
