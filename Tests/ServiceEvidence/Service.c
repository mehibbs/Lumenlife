// Limited historical observations, independently instrumented in scratch.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "LumenCore.c"
#ifdef NDEBUG
#error Assertions required
#endif
enum { LIVE, SHAM, DISABLED, PASSIVE, UNREDUCED, PEOPLE=1024 };
typedef struct { int seed,social,anchor,work,user,end;float x,y; } Study;
static const Study cases[]={
    {71003,0,10132,12585,148,13894,722.5496825f,1051.459412f},
    {71012,0,9853,12687,124,13216,1418.341187f,571.071228f},
    {71012,1,19553,0,234,21946,132.35965f,612.482727f}
};
static const Study *trial;
static LLContext actual,prior,copy;
static LLFrond reference[MAT_MAX],passive[MAT_MAX],weathered[MAT_MAX],last[MAT_MAX];
static int survivor[MAT_MAX],repaired[MAT_MAX],serial[MAT_MAX],focus,mode,seq,changed;
static float noWear[MAT_MAX];
static double effort[MAT_MAX];
static int born[PEOPLE],dead[PEOPLE],seen[PEOPLE],parent[PEOPLE],generation[PEOPLE],start[PEOPLE];
static FILE *life,*pieces,*edges,*moves,*payments,*loss,*matches,*vacancy,*hashes;
static LLRenewalTick view,independent;
static int releaseCount,bondCount,incrementCount;
typedef struct {
    int id,winner,visited;
    float x,y,base,effort,high,other,credit,wear,motor[4];
} Receipt;
static Receipt receipt,observed;
static FILE *table(const char *name,const char *columns){
    FILE *file=NULL;
    assert(!fopen_s(&file,name,"w")&&file);
    fprintf(file,"seed,social,epoch,tick,%s\n",columns);
    return file;
}
static void prefix(FILE *out){
    fprintf(out,"%d,%d,%d,%d,",trial->seed,trial->social,s.epoch,s.tick);
}
static void open_tables(void){
    life=table("Life.csv","id,birth,gen,parent,death");
    pieces=table("Pieces.csv","piece,born,revision,placed,maker,grab,owner,x,y,angle,half,width,wet,wear,l1,l2,l3");
    edges=table("Edges.csv","seq,kind,id,p,bp,rp,q,bq,rq,wp,wq,afterP,afterQ");
    moves=table("Moves.csv","seq,id,p,born,grab,previous,revision,placed,grip,strain,depleted,aged,effort,distance,liftX,liftY,liftAngle,x,y,angle,decision,energy");
    payments=table("Visits.csv","first,id,p,born,revision,maker,placed,saved,x,y");
    loss=table("Opportunities.csv","id,p,inside,nearby,x,y,cost,winner,observed,credit,reference,alternative,intact,added");
    matches=table("Probes.csv","mode,id,p,x,y,winner,base,effort,raw,nextBest,credit,focal,wear,energy,visit,changed");
    vacancy=table("Presence.csv","circle,count,first");
    hashes=table("Hashes.csv","hash,tide,socialHash,rng,population,placements,joins,repairs,uses,shared");
}
static int has(const LLFrond *p,int other){
    for(int k=0;k<3;k++)if(p->links[k]==other)return 1;
    return 0;
}
static void capture_effort(Mote *a,float amount){
    if(mode||!a->holding)return;
    int i=a->holding-1;
    LLFrond *p=s.materials.pieces+i;
    if(p->grabTick!=serial[i]){serial[i]=p->grabTick;effort[i]=0;}
    effort[i]+=amount;
}
static void capture_release(Mote *a,int i){
    if(mode)return;
    LLFrond *p=s.materials.pieces+i;
    float x,y;mat_hand(a,&x,&y);
    float dx=x-p->x-p->grabOffset*cs(p->angle),dy=y-p->y-p->grabOffset*sn(p->angle);
    int grip=a->grip<-.14f,strain=sq(dx)+sq(dy)>sq(22.f+25.f*a->power);
    int depleted=a->energy<=0,aged=s.tick-a->birth>=a->ageLimit;
    assert(grip||strain||depleted||aged);
    int placed=d2(p->liftX,p->liftY,p->x,p->y)>=sq(10.f);
    assert(independent.releases<MAT_MAX);
    LLRelease *event=independent.release+independent.releases++;
    *event=(LLRelease){{i+1,p->born},a->id,a->birth,p->grabTick,1,p->maker,p->revision,p->revision+placed,
        (unsigned)(grip+2*strain+4*depleted+8*aged),a->palm.decisions?a->think-6:0};
    prefix(moves);
    fprintf(moves,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.12g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%.9g\n",
        ++seq,a->id,i+1,p->born,p->grabTick,p->maker,p->revision+placed,placed,grip,strain,depleted,aged,
        effort[i],hypot(p->liftX-p->x,p->liftY-p->y),p->liftX,p->liftY,p->liftAngle,p->x,p->y,p->angle,
        event->decisionTick,a->energy);
    if(s.tick==trial->work&&placed&&(a->id==(trial->seed==71003?105:98)||i+1==98||i+1==130||i+1==45)){
        assert(!focus);
        focus=i+1;
        memcpy(passive,s.materials.pieces,sizeof passive);
    }
}
static void capture_edge(int i,int j,Mote *a,int kind,float wp,float wq){
    if(mode)return;
    LLFrond *p=s.materials.pieces+i,*q=s.materials.pieces+j;
    assert(has(p,j+1)&&has(q,i+1));
    assert(independent.links<576);
    independent.link[independent.links++]=(LLRenewalLink){kind?LL_RENEWAL_JOIN:LL_RENEWAL_BREAK,
        {i+1,p->born},{j+1,q->born},p->revision,q->revision,a?a->id:0,a?a->birth:0,kind==2,
        kind?wp:p->wear,kind?wq:q->wear,p->wear,q->wear};
    if(kind==2){
        LLRelease *r=independent.release+independent.releases-1;
        assert(independent.releases&&r->mover==a->id&&r->reed.slot==i+1);
        r->flags|=LL_RELEASE_REJOIN;
    }
    prefix(edges);
    fprintf(edges,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g\n",++seq,kind,a?a->id:0,
        i+1,p->born,p->revision,j+1,q->born,q->revision,kind?wp:p->wear,kind?wq:q->wear,p->wear,q->wear);
    if(s.tick!=trial->work||focus!=i+1||!kind)return;
    survivor[j]=1;
    if(kind==2){
        if(!repaired[i])noWear[i]=wp;
        if(!repaired[j])noWear[j]=wq;
        repaired[i]=repaired[j]=1;
    }
}
static void capture_increment(Mote *a,int i,float saving,const LLExposure *v){
    if(mode)return;
    assert(a->id>0&&a->id<PEOPLE);
    if(!v->energy)start[a->id]=s.tick;
    float total=v->energy+saving;
    if(v->paid||total<.056f)return;
    LLFrond *p=s.materials.pieces+i;
    prefix(payments);
    fprintf(payments,"%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g\n",start[a->id],a->id,i+1,p->born,
        p->revision,p->maker,p->placed,total,a->x,a->y);
}
static LLFrond *cover_at(Mote *a,int i){
    if(a->id==trial->user){
        if((mode==DISABLED||mode==PASSIVE)&&i+1==focus)return NULL;
        if(mode==PASSIVE&&survivor[i])return passive+i;
    }
    return s.materials.pieces+i;
}
static void capture_shade(Mote *a,float base,float charge,int best,float high,float other){
    LLExposure *v=s.materials.visits+slot(a);
    if(!mode&&a->assist>0){
        assert(best>=0&&independent.shades<256);
        const LLFrond *p=s.materials.pieces+best;
        independent.shade[independent.shades++]=(LLRenewalShade){{best+1,p->born},p->revision,p->maker,
            a->id,a->birth,p->maker!=a->id,v->visitTick==s.tick,a->x,a->y,base-base*(1-high),a->assist,v->energy};
    }
    if(a->id==trial->user&&s.tick>trial->end-96){
        receipt=(Receipt){a->id,best+1,v->visitTick==s.tick,a->x,a->y,base,charge,high,other,a->assist,
            focus?s.materials.pieces[focus-1].wear:0};
        memcpy(receipt.motor,a->motor,sizeof receipt.motor);
    }
    if(mode||s.tick<=trial->anchor||s.tick>=trial->work)return;
    int inside=d2(a->x,a->y,trial->x,trial->y)<=sq(96.f);
    for(int i=0;i<s.materials.count;i++){
        const LLFrond *p=reference+i;
        if(!p->maker||p->owner||!mat_degree(p)||d2(p->x,p->y,trial->x,trial->y)>sq(96.f))continue;
        int nearby=d2(p->x,p->y,a->x,a->y)<=sq(72.f);
        if(!inside&&!nearby)continue;
        float restored=nearby?mat_shade(mat_separation(a->x,a->y,p),p->width,p->wet,mat_degree(p),p->wear):0;
        float old=mat_shade(mat_dist2(a->x-p->priorX,a->y-p->priorY,p->priorAngle,p->half),
            p->width,p->wet,mat_degree(p),p->wear);
        float cap=mat_shade(mat_dist2(a->x-p->settledX,a->y-p->settledY,p->settledAngle,p->half),
            p->width,p->wet,mat_degree(p),p->wear);
        float alt=best==i?other:high;
        float restoredCredit=base*(mn(cap,restored)-mx(old,alt));
        float added=base*(mn(cap,restored)-mx(old,high));
        prefix(loss);
        fprintf(loss,"%d,%d,%d,%d,%.9g,%.9g,%.9g,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",a->id,i+1,
            inside,nearby,a->x,a->y,base,best+1,base*high,best==i?a->assist:0,base*restored,base*alt,
            restoredCredit>.00001f?restoredCredit:0,added>.00001f?added:0);
    }
}
static void check_observer(void){
    assert(view.scope.version==LL_RENEWAL_ABI&&view.scope.complete&&view.scope.tick==s.tick&&
        view.scope.seed==actual.seed&&view.scope.rules==ll_rules(&actual)&&view.scope.epoch==s.epoch);
    assert(view.releases==independent.releases&&view.shades==independent.shades&&view.links==independent.links);
    assert(!memcmp(view.shade,independent.shade,view.shades*sizeof *view.shade));
    assert(!memcmp(view.link,independent.link,view.links*sizeof *view.link));
    for(int i=0;i<view.releases;i++){
        const LLRelease *a=view.release+i,*b=independent.release+i;
        assert(!memcmp(a,b,offsetof(LLRelease,initial)));
    }
    releaseCount+=view.releases;bondCount+=view.links;incrementCount+=view.shades;
}
static int shape_change(const LLFrond *p,const LLFrond *q){
    return p->born!=q->born||p->revision!=q->revision||p->owner!=q->owner||p->maker!=q->maker||
        p->x!=q->x||p->y!=q->y||p->angle!=q->angle||memcmp(p->links,q->links,sizeof p->links);
}
static void follow_members(void){
    LLMaterials *m=&s.materials;
    if(s.tick==trial->anchor)memcpy(reference,m->pieces,sizeof reference);
    for(int i=0;i<m->count;i++){
        LLFrond *p=m->pieces+i;
        if(!shape_change(p,last+i)&&p->grabTick==last[i].grabTick)continue;
        if(p->owner&&p->owner==last[i].owner&&p->grabTick==last[i].grabTick&&
           !memcmp(p->links,last[i].links,sizeof p->links))continue;
        prefix(pieces);
        fprintf(pieces,"%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%d,%d\n",
            i+1,p->born,p->revision,p->placed,p->maker,p->grabTick,p->owner,p->x,p->y,p->angle,
            p->half,p->width,p->wet,p->wear,p->links[0],p->links[1],p->links[2]);
        last[i]=*p;
    }
}
static void family(void){
    assert(s.serial<PEOPLE);
    for(int j=0;j<s.n;j++){
        Mote *a=s.life+j;
        assert(!dead[a->id]);
        if(!seen[a->id]){
            born[a->id]=a->birth;parent[a->id]=a->parent;generation[a->id]=a->gen;
        }
        seen[a->id]=s.tick+1;
    }
    for(int id=1;id<=s.serial;id++)if(!dead[id]&&seen[id]!=s.tick+1){
        assert(seen[id]==s.tick);
        dead[id]=s.tick;
    }
}
static void advance_survivors(void){
    if(!trial->work||s.tick<trial->work)return;
    LLMaterials *m=&s.materials;
    if(s.tick==trial->work){
        assert(focus&&m->pieces[focus-1].placed==s.tick);
        // Freeze the entire standing side of each new joint, excluding
        // the reed which was still held at the time of the observation.
        int added;
        do{
            added=0;
            for(int i=0;i<m->count;i++)if(survivor[i]){
                for(int k=0;k<3;k++){
                    int j=passive[i].links[k]-1;
                    if(j<0||j+1==focus||survivor[j])continue;
                    survivor[j]=1;added++;
                }
            }
        }while(added);
        memcpy(weathered,m->pieces,sizeof weathered);
        return;
    }
    for(int i=0;i<m->count;i++){
        if(!survivor[i]&&i+1!=focus)continue;
        const LLFrond *p=m->pieces+i;
        if(!changed&&(shape_change(p,weathered+i)||p->grabTick!=weathered[i].grabTick||p->wear>=1))
            changed=s.tick;
        if((s.tick+i)%HZ)continue;
        if(repaired[i])noWear[i]=mat_unit(noWear[i]+(.00049f+.00054f*(1-p->wet))/(1+.67f*mat_degree(p)));
        if(!survivor[i])continue;
        LLFrond *q=passive+i;
        float high=elevation(q->x,q->y)-coast();
        int n=mat_degree(q);
        float damp=mat_unit(1.f-high*.032f);
        float humid=mat_unit(.26f+.72f*damp+.12f*n+.12f*night);
        q->wet=mat_unit(q->wet+(humid-q->wet)*(humid>q->wet?.18f:.018f));
        q->wear=mat_unit(q->wear+(.00049f+.00054f*(1-q->wet))/(1+.67f*n));
        if(q->wear>=1&&!changed)changed=s.tick;
    }
}
static void presence(int circle,float x,float y){
    int n=0,id=0;
    for(int i=0;i<s.n;i++){
        const Mote *a=s.life+i;
        if(d2(a->x,a->y,x,y)>sq(96.f))continue;
        if(!id||a->id<id)id=a->id;
        n++;
    }
    prefix(vacancy);fprintf(vacancy,"%d,%d,%d\n",circle,n,id);
}
static void state(void){
    prefix(hashes);
    fprintf(hashes,"%u,%u,%u,%u,%d,%d,%d,%d,%d,%d\n",ll_hash(&actual),ll_tide_hash(&actual),
        ll_social_hash(&actual),s.rng,s.n,s.materials.placements,s.materials.joins,s.materials.repairs,
        s.materials.uses,s.materials.shared);
}
static void probe_row(int kind){
    if(!receipt.id)return;
    float energy=0;
    for(int i=0;i<s.n;i++)if(s.life[i].id==receipt.id)energy=s.life[i].energy;
    prefix(matches);
    fprintf(matches,"%d,%d,%d,%.9g,%.9g,%d,%.9g,%.9g,%.12g,%.12g,%.12g,%.12g,%.9g,%.9g,%d,%d\n",
        kind,receipt.id,focus,receipt.x,receipt.y,receipt.winner,receipt.base,receipt.effort,
        receipt.base-receipt.base*(1-receipt.high),receipt.base*receipt.other,receipt.credit,
        receipt.winner==focus?receipt.credit:0,receipt.wear,energy,receipt.visited,changed);
}
static void probes(const float *priorWear){
    observed=receipt;
    probe_row(LIVE);
    for(mode=SHAM;mode<=(trial->social?DISABLED:UNREDUCED);mode++){
        copy=prior;
        if(mode==UNREDUCED)for(int i=0;i<copy.state.materials.count;i++)if(repaired[i])
            copy.state.materials.pieces[i].wear=priorWear[i];
        receipt=(Receipt){0};
        ll_step(&copy,1);
        if(mode==SHAM)assert(!memcmp(&actual,&copy,sizeof actual));
        assert(receipt.id==observed.id&&receipt.x==observed.x&&receipt.y==observed.y&&
            receipt.base==observed.base&&receipt.effort==observed.effort&&
            !memcmp(receipt.motor,observed.motor,sizeof receipt.motor));
        assert(copy.state.rng==actual.state.rng);
        if(mode==UNREDUCED&&!changed)for(int i=0;i<s.materials.count;i++)if(repaired[i])
            assert(s.materials.pieces[i].wear==noWear[i]);
        if(mode!=SHAM)probe_row(mode);
    }
    mode=LIVE;activeContext=&actual;
}
static void run(const Study *test){
    trial=test;mode=seq=changed=0;focus=test->social?65:0;
    releaseCount=bondCount=incrementCount=0;
    memset(last,0,sizeof last);memset(reference,0,sizeof reference);
    memset(effort,0,sizeof effort);memset(serial,0,sizeof serial);
    memset(repaired,0,sizeof repaired);memset(survivor,0,sizeof survivor);
    memset(noWear,0,sizeof noWear);memset(start,0,sizeof start);
    memset(seen,0,sizeof seen);memset(dead,0,sizeof dead);
    if(test->social)ll_init_social(&actual,test->seed);else ll_init_wild(&actual,test->seed);
    family();
    for(int t=1;t<=test->end;t++){
        int measure=t>test->end-96;
        float before[MAT_MAX];
        if(measure){prior=actual;memcpy(before,noWear,sizeof before);}
        receipt=(Receipt){0};
        independent.releases=independent.links=independent.shades=0;
        assert(ll_renewal_step(&actual,&view));
        check_observer();
        assert(activeContext==&actual&&s.tick==t&&s.epoch==1);
        family();follow_members();advance_survivors();
        if(test->social){
            if(t>=16599)presence(1,test->x,test->y);
            if(t>=17146)presence(2,99.3896561f,623.920288f);
        }
        if(t==1920||t==9600||t==11520||t==test->anchor||t==test->anchor-1||
           t==test->work-1||t==test->work||t==test->end-1||t==test->end||
           t==9410||t==10638||t==11899||t==19591||t==19592||t==21713||t==21714||t==21852||
           (t>=test->anchor-1&&t<test->work&&t>test->work-200)){
            assert(ll_valid(&actual));state();
        }
        if(measure)probes(before);
    }
    for(int id=1;id<=s.serial;id++){
        prefix(life);
        fprintf(life,"%d,%d,%d,%d,%d\n",id,born[id],generation[id],parent[id],dead[id]);
    }
    printf("PASS %d social %d through %d, frond %d, change %d, world %u tide %u social %u\n",
        test->seed,test->social,s.tick,focus,changed,ll_hash(&actual),ll_tide_hash(&actual),ll_social_hash(&actual));
    printf("PASS %d releases, %d ordered changes and %d shade increments\n",releaseCount,bondCount,incrementCount);
    fflush(stdout);
}
int main(void){
    open_tables();
    for(int i=0;i<3;i++)run(cases+i);
    FILE *files[]={life,pieces,edges,moves,payments,loss,matches,vacancy,hashes};
    for(int i=0;i<9;i++)assert(!ferror(files[i])&&!fclose(files[i]));
    return 0;
}
