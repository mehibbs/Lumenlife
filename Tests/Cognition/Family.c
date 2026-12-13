// Unmodified 9.0 core. Separate the actual birth ledger from live-only
// observations. Inspect prefixes again after later births, deaths and reseeding.
#include "Common.h"
#include "Recall.h"
enum { LIMIT=512, VIEWS=5 };
typedef struct {int entered,end,root; LLEntry entry;} Member;
typedef struct {
    int count,tick,live,lines,siblings;
    uint hash,tideHash,socialHash;
} View;
static LLContext world,plain;
static LLHistory history;
static LLLifeWatch watch;
static LLPicture picture;
static Member rows[LIMIT];
static FILE *family,*snapshots;
static int serial;
static int record_member(void *user,int tick,int id,const LLEntry *entry){
    assert(user==&world&&id>0&&id<LIMIT&&tick==s.tick);
    Member *r=rows+id;
    if(!entry){assert(!r->end&&id<=serial);r->end=tick;return 1;}
    assert(id==serial+1&&entry->parent<id&&entry->birth<=tick);
    if(entry->parent)assert(rows[entry->parent].entry.epoch==entry->epoch&&!rows[entry->parent].end);
    r->entered=tick;r->entry=*entry;r->root=entry->parent?rows[entry->parent].root:id;
    serial=id;
    return 1;
}
static View inspect(int tick,int live){
    View v={0,tick};
    int children[LIMIT]={0},count[LIMIT]={0};
    for(int id=1;id<=serial&&rows[id].entered<=tick;id++){
        Member *r=rows+id;v.count++;
        if(r->entry.parent)children[r->entry.parent]++;
        if(!r->end||r->end>tick){v.live++;v.lines+=!count[r->root]++;}
    }
    for(int id=1;id<=v.count;id++)v.siblings+=children[id]>=2;
    if(!live)return v;
    assert(tick==s.tick&&v.live==s.n&&v.count==s.serial);
    plain=world;
    ll_view(&world,&picture);
    v.hash=ll_hash(&world);v.tideHash=ll_tide_hash(&world);v.socialHash=ll_social_hash(&world);
    for(int id=1;id<=v.count;id++){
        Member *r=rows+id;
        const LLEntry *e=&r->entry;
        float rate=.014f+.054f*e->gene[3],chance=.12f+.64f*e->gene[4];
        fprintf(family,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.8f,%.8f,%.8f,%.8f",
            world.seed,world.social.enabled,tick,e->epoch,id,e->parent,r->root,e->gen,r->entered,e->birth,
            r->end,children[id],count[r->root],e->gene[3],e->gene[4],rate,chance);
        Mote *a=find_id(id);
        if(!a){assert(r->end&&r->end<=tick);fputs(",,,,,,,,,\n",family);continue;}
        const LLActor *actor=picture.actors+slot(a);
        assert(!r->end&&actor->id==id&&actor->children==children[id]&&history.people[slot(a)].root==r->root);
        assert(!memcmp(actor->gene,e->gene,sizeof actor->gene));
        // The two native totals precede clipping. Only handInherited is
        // already available through LLActor. Social additions are separate.
        fprintf(family,",%d,%d,%.8f,%.8f,%.8f",actor->decisions,actor->lessons,
            actor->handInherited,a->uptake,a->neural[5]);
        LLMind mind;
        if(!ll_mind(&world,id,&mind)){assert(!actor->decisions);fputs(",,,,\n",family);continue;}
        assert(mind.tick<=tick&&mind.tick==a->think-6);
        const SocialBody *b=world.social.enabled?social_body(a):NULL;
        assert(turn_without(a,b,0)==actor->prob[0]);
        fprintf(family,",%d,%.8f,%.8f,%.8f\n",mind.tick,actor->prob[0],turn_without(a,b,1),turn_without(a,b,2));
    }
    assert(!memcmp(&world,&plain,sizeof world));
    return v;
}
static void sample(uint seed,int social){
    int ordinary[]={0,4548,4549,8735,9600},memory[]={0,1726,1744,4549,9600},gap[]={0,7881,7882,7929,7930};
    const int *ticks=seed==70020?gap:social?memory:ordinary;
    View seen[VIEWS];
    int decisions=0,any=0,last=0;
    serial=0;memset(rows,0,sizeof rows);
    begin(&world,seed,social);
    assert(ll_lives_init(&world,&history,&watch,record_member,&world));
    for(int j=0;j<VIEWS;j++){
        while(s.tick<ticks[j]){
            assert(ll_lives_step(&world,&history,1,&watch,record_member,&world));
            for(int i=0;i<s.n;i++){
                Mote *a=s.life+i;
                if(!a->neural[0]||a->think!=s.tick+6)continue;
                const SocialBody *b=social?social_body(a):NULL;
                float turn=turn_without(a,b,0);
                decisions++;any+=opposite(turn,turn_without(a,b,1));last+=opposite(turn,turn_without(a,b,2));
            }
        }
        View v=seen[j]=inspect(ticks[j],1);
        fprintf(snapshots,"%u,%d,%d,%d,%d,%d,%d,%d,%u,%u,%u,%d,%d,%d\n",seed,social,s.tick,s.epoch,
            v.count,v.live,v.lines,v.siblings,v.hash,v.tideHash,v.socialHash,decisions,any,last);
    }
    for(int j=0;j<VIEWS;j++){
        View prefix=inspect(ticks[j],0),v=seen[j];
        assert(prefix.count==v.count&&prefix.live==v.live&&prefix.lines==v.lines&&prefix.siblings==v.siblings);
    }
    if(seed==709){
        assert(ll_hash(&world)==(social?2582052840u:3312381551u));
        assert(ll_tide_hash(&world)==(social?2560111041u:3506400662u));
        assert(ll_social_hash(&world)==(social?1353585997u:0u));
        if(!social)assert(rows[41].end==4549&&rows[57].entered==4549&&seen[4].count==121&&seen[4].lines==5);
    }else assert(!seen[2].live&&!seen[3].live&&seen[4].live==30&&rows[54].entered==7930&&rows[54].entry.birth==7576);
    begin(&plain,seed,social);ll_step(&plain,ticks[VIEWS-1]);
    assert(!memcmp(&plain,&world,sizeof world));
}
int main(int argc,char **argv){
    assert(argc==2);
    uint seed=(uint)atoi(argv[1]);assert(seed==709||seed==70020);
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
    uint saved=ll_fp_begin();
    family=table("Family",seed,"seed,social,tick,epoch,id,parent,root,gen,entered,birth,death,children,lineLiving,learnGene,imitateGene,rate,eligibleChance,decisions,lessons,handL1,motorPreClip,recurrentPreClip,decision,turn,withoutPrevious,withoutTenth");
    snapshots=table("Views",seed,"seed,social,tick,epoch,lives,alive,lines,parentsOfSiblings,hash,tideHash,socialHash,decisions,changedAll,changedLast");
    sample(seed,0);
    if(seed==709)sample(seed,1);
    assert(!fclose(family)&&!fclose(snapshots));ll_fp_end(saved);
    return 0;
}
