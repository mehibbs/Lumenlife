#include "Sample.h"

enum { N=96, CELLS96=N*N };
typedef struct {
    int area,deep,standing,cut,unworn,natural,food,both,patches,largest,run,gaps,widest;
    double integral;
    byte covered[CELLS96],grouped[CELLS96];
} Map;
typedef struct {int n,nearby[MAT_MAX],nf,lights[FOOD];byte standing[MAT_MAX];} Index;
static Frame original,changed;
static FILE *maps,*stockTable,*placements,*strips,*transfers;
static int enrolled[SITE_COUNT][MAT_MAX];
static void index_frame(const Frame *f,Index *ix){
    const Site *d=sites+f->site;
    byte seen[MAT_MAX]={0};
    memset(ix,0,sizeof *ix);
    for(int i=0;i<f->count;i++){
        const LLFrond *p=f->reeds+i;
        if(!p->owner&&d2(d->x,d->y,p->x,p->y)<=sq(169))ix->nearby[ix->n++]=i;
        if(seen[i])continue;
        int queue[MAT_MAX]={i},count=1,held=0,placed=0;
        seen[i]=1;
        for(int j=0;j<count;j++){
            const LLFrond *q=f->reeds+queue[j];
            held|=!!q->owner;placed|=!!q->revision;
            for(int k=0;k<MAT_LINKS;k++)if(q->links[k]){
                int v=q->links[k]-1;
                assert(v>=0&&v<f->count);
                if(!seen[v]){seen[v]=1;queue[count++]=v;}
            }
        }
        if(!held&&placed&&count>=3)for(int k=0;k<count;k++)ix->standing[queue[k]]=1;
    }
    for(int i=0;i<FOOD;i++){
        const Light *p=f->lights+i;
        if(p->type==1&&d2(d->x,d->y,p->x,p->y)<sq(115))ix->lights[ix->nf++]=i;
    }
}
static int at_point(const Frame *f,const Index *ix,float x,float y,int mute,Map *out,byte *grouped){
    float high=0;
    int standing=0,cut=0,natural=0,unworn=0,food=0;
    for(int j=0;j<ix->n;j++){
        int i=ix->nearby[j];
        const LLFrond *p=f->reeds+i;
        if(i==mute||d2(p->x,p->y,x,y)>sq(72.f))continue;
        float dist=mat_separation(x,y,p);
        int degree=mat_degree(p);
        float shade=mat_shade(dist,p->width,p->wet,degree,p->wear);
        if(shade>high)high=shade;
        if(!out)continue;
        if(shade>=.1f){standing|=ix->standing[i];natural|=!p->revision;}
        cut|=mat_shade(dist,p->width,p->wet,0,p->wear)>=.1f;
        unworn|=mat_shade(dist,p->width,p->wet,degree,0)>=.1f;
    }
    if(out){
        for(int j=0;j<ix->nf&&!food;j++){
            const Light *p=f->lights+ix->lights[j];
            food=d2(x,y,p->x,p->y)<sq(18);
        }
        out->deep+=4*(high>=.2f);out->standing+=4*standing;out->natural+=4*natural;
        out->cut+=4*cut;out->unworn+=4*unworn;out->food+=4*food;out->both+=4*(food&&high>=.1f);
        out->integral+=4.*high;
        *grouped=(byte)standing;
    }
    return high>=.1f;
}
static void components(Map *m){
    byte seen[CELLS96]={0};
    int queue[CELLS96];
    for(int i=0;i<CELLS96;i++)if(m->covered[i]&&!seen[i]){
        int n=1;queue[0]=i;seen[i]=1;
        for(int j=0;j<n;j++){
            int k=queue[j],v[]={k-N,k+N,k%N?k-1:-1,k%N==N-1?-1:k+1};
            for(int a=0;a<4;a++){
                int b=v[a];
                if(b>=0&&b<CELLS96&&m->covered[b]&&!seen[b]){queue[n++]=b;seen[b]=1;}
            }
        }
        m->patches++;
        if(m->largest<4*n)m->largest=4*n;
    }
}
static int measure(const Frame *f,int mute,int step,Map *out,int detail){
    const Site *d=sites+f->site;
    Index ix;
    index_frame(f,&ix);
    int area=0,n=192/step;
    if(out){assert(step==2);memset(out,0,sizeof *out);}
    for(int j=0;j<n;j++)for(int i=0;i<n;i++){
        float x=(i+.5f)*step-RADIUS,y=(j+.5f)*step-RADIUS;
        if(sq(x)+sq(y)>sq(RADIUS))continue;
        int covered=at_point(f,&ix,d->x+x,d->y+y,mute,detail?out:NULL,detail?out->grouped+j*N+i:NULL);
        if(out)out->covered[j*N+i]=(byte)covered;
        area+=step*step*covered;
    }
    if(out)out->area=area;
    if(detail){
        components(out);
        int last=-1,run=0;
        for(int i=0;i<192;i++){
            if(!at_point(f,&ix,d->x+i+.5f-RADIUS,d->y,mute,NULL,NULL)){run=0;continue;}
            if(last>=0&&last+1<i){
                out->gaps++;
                if(i-last-1>out->widest)out->widest=i-last-1;
            }
            last=i;
            if(++run>out->run)out->run=run;
        }
        assert(out->cut<=area&&out->standing<=area&&area<=out->unworn);
    }
    return area;
}
static int sever(LLFrond *p,int slot){
    for(int k=0;k<MAT_LINKS;k++)if(p->links[k]==slot){p->links[k]=0;return 1;}
    return 0;
}
static int without_joints(Frame *f){
    const LLRelease *r=&f->release;
    LLFrond *p=f->reeds+r->reed.slot-1;
    int removed=0;
    for(int j=0;j<r->joins;j++){
        LLFrond *q=f->reeds+f->peer[j].slot-1;
        assert(q->born==f->peer[j].born);
        int found=sever(p,f->peer[j].slot);
        assert(found==sever(q,r->reed.slot));
        removed+=found;
    }
    return removed;
}
// Exploratory follow-up. A placement in one selected disk can remove shade
// from the other. Both maps use the release tick, including wear and weather.
static int at_site(const Frame *f,int k,int step){
    static Frame view;
    view=*f;view.site=k;
    return measure(&view,-1,step,NULL,0);
}
static void transfer(const Frame *f,const Frame *lift,int area,int liftArea){
    const Site *to=sites+f->site;
    const LLRelease *r=&f->release;
    for(int k=0;k<SITE_COUNT;k++){
        const Site *from=sites+k;
        if(from==to||from->seed!=to->seed||from->epoch!=f->epoch||!inside(from,r->initial.x,r->initial.y))continue;
        assert(d2(from->x,from->y,to->x,to->y)>sq(2*RADIUS));
        int source=at_site(f,k,2),sourceLift=at_site(lift,k,2);
        int fineSource=at_site(f,k,1),fineSourceLift=at_site(lift,k,1);
        int fineTarget=at_site(f,f->site,1),fineTargetLift=at_site(lift,f->site,1);
        fprintf(transfers,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
            to->seed,f->epoch,from->number,to->number,r->reed.slot,r->reed.born,r->newRevision,
            r->heldSince,f->tick,r->mover,source,sourceLift,area,liftArea,source-sourceLift+area-liftArea,
            fineSource,fineSourceLift,fineTarget,fineTargetLift,fineSource-fineSourceLift+fineTarget-fineTargetLift);
    }
}
static void addition(void){
    const Frame *f=&original;
    const Site *d=sites+f->site;
    const LLRelease *r=&f->release;
    int i=r->reed.slot-1;
    const LLFrond *p=f->reeds+i;
    assert(!p->owner&&p->born==r->reed.born&&p->revision==r->newRevision&&p->placed==f->tick);
    Map now,lift;
    measure(f,-1,2,&now,0);
    int mute=measure(f,i,2,NULL,0);
    changed=*f;
    int removed=without_joints(&changed);
    int cut=measure(&changed,-1,2,NULL,0),both=measure(&changed,i,2,NULL,0);
    assert(!memcmp(f->lights,changed.lights,sizeof f->lights));
    LLFrond *q=changed.reeds+i;
    q->x=r->initial.x;q->y=r->initial.y;q->angle=r->initial.angle;
    measure(&changed,-1,2,&lift,0);
    transfer(f,&changed,now.area,lift.area);
    int retained=0;
    for(int j=0;j<CELLS96;j++)retained+=4*(now.covered[j]&&lift.covered[j]);
    assert(mute<=now.area&&cut<=now.area&&both<=cut&&both<=mute);
    fprintf(placements,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%u,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
        d->seed,d->number,f->epoch,f->tick,i+1,p->born,p->revision,p->maker,r->heldSince,r->flags,
        r->initial.x,r->initial.y,r->initial.angle,p->x,p->y,p->angle,p->wet,p->wear,r->joins,removed,
        now.area,mute,cut,both,lift.area,now.area-retained,lift.area-retained,retained);
}
// Maximal runs of like cells. x1 is exclusive, with rows increasing along world y.
static void save_strips(const Frame *f,const Map *m){
    const Site *d=sites+f->site;
    for(int row=0;row<N;row++)for(int x=0;x<N;){
        int i=row*N+x;
        if(!m->covered[i]){x++;continue;}
        int first=x++;
        while(x<N&&m->covered[row*N+x]&&m->grouped[row*N+x]==m->grouped[i])x++;
        fprintf(strips,"%d,%d,%d,%d,%d,%d,%d\n",d->seed,d->number,f->tick,row,first,x,m->grouped[i]);
    }
}
static void snapshot(void){
    const Frame *f=&original;
    const Site *d=sites+f->site;
    Map m;
    measure(f,-1,2,&m,1);
    if(f->kind==LOOSE||f->tick==d->enrol||f->tick==END_TICK)save_strips(f,&m);
    int fine=f->fine?measure(f,-1,1,NULL,0):-1;
    int local=0,loose=0,fresh=0,held=0,standing=0;
    double wear=0;
    Index ix;
    index_frame(f,&ix);
    for(int i=0;i<f->count;i++){
        const LLFrond *p=f->reeds+i;
        int here=inside(d,p->x,p->y),degree=mat_degree(p);
        if(here){
            local++;held+=!!p->owner;loose+=!p->owner&&!degree;
            fresh+=!p->owner&&!degree&&!p->grabTick;
            wear+=p->wear;standing+=ix.standing[i];
            if(f->tick==d->enrol)enrolled[f->site][i]=1;
        }
        if(f->fine&&(here||(f->tick==END_TICK&&enrolled[f->site][i])))
            fprintf(stockTable,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
                d->seed,d->number,f->epoch,f->tick,f->kind,i+1,p->born,p->revision,p->placed,p->maker,p->grabTick,
                p->owner,p->links[0],p->links[1],p->links[2],here,p->x,p->y,p->angle,p->half,p->width,p->wet,p->wear);
    }
    fprintf(maps,"%d,%d,%d,%d,%d,%.9g,%.9g,%d,%d,%d,%d,%d,%d,%.9g,%d,%d,%d,%.9g,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
        d->seed,d->number,f->epoch,f->tick,f->kind,d->x,d->y,f->level,local,loose,fresh,held,standing,wear,
        m.area,fine,m.deep,m.integral,m.standing,m.cut,m.natural,m.unworn,m.food,m.both,
        m.area+m.food-m.both,m.patches,m.largest,m.run,m.gaps,m.widest,d->enrol);
}
static void fixtures(void){
    Frame *f=&original;
    const Site *d=sites;
    f->count=1;
    LLFrond *p=f->reeds;
    p->x=d->x;p->y=d->y;p->half=20;p->width=8;p->wet=1;
    f->lights[0]=(Light){d->x,d->y,1,0};
    Map m;
    int one=measure(f,-1,2,&m,1);
    assert(one&&m.patches==1&&m.largest==one&&m.food==m.both&&m.natural==one&&!m.standing);
    assert(!measure(f,0,2,NULL,0));
    p->owner=1;assert(!measure(f,-1,2,NULL,0));p->owner=0;
    p->wear=1;assert(measure(f,-1,2,&m,1)<one&&m.unworn==one);p->wear=0;
    f->count=2;p[1]=*p;
    assert(measure(f,-1,2,NULL,0)==one);
    p->x-=50;p[1].x+=50;
    measure(f,-1,2,&m,1);
    assert(m.gaps==1&&m.widest>0&&m.patches==2);
    p->links[0]=2;p[1].links[0]=1;
    f->release.reed.slot=1;f->release.joins=1;f->peer[0].slot=2;
    assert(without_joints(f)==1&&!mat_degree(p)&&!mat_degree(p+1));
    puts("PASS shade cutoff, overlap, wear, held exclusion, disconnected patches, diameter gap and reciprocal omission");
}
static void verify(int key){
    static LLContext clean,observed;
    FILE *file=open_file(key==71014?"71014.bin":"71012.bin","rb");
    assert(fread(&observed,sizeof observed,1,file)==1&&fgetc(file)==EOF);finish(file);
    ll_init_wild(&clean,key);ll_step(&clean,END_TICK);
    assert(ll_valid(&clean)&&!memcmp(&clean,&observed,sizeof clean));
    printf("PASS %d all %u context bytes equal\n",key,ll_size());
}
int main(int argc,char **argv){
    assert(argc==2);
    if(!strcmp(argv[1],"fixtures")){fixtures();return 0;}
    if(!strcmp(argv[1],"verify")){verify(71014);verify(71012);return 0;}
    assert(!strcmp(argv[1],"analyse"));
    FILE *input=open_file("Frames.bin","rb");
    maps=table("Cover.csv","seed,site,epoch,tick,looseStart,x,y,level,local,loose,ungathered,held,standingPieces,wearSum,area,fineArea,deepArea,integral,standingArea,noLinks,unplaced,unworn,food,both,union,patches,largest,run,gaps,widest,enrol");
    stockTable=table("Stock.csv","seed,site,epoch,tick,looseStart,piece,born,revision,placed,maker,grabTick,owner,l1,l2,l3,inside,x,y,angle,half,width,wet,wear");
    placements=table("Additions.csv","seed,site,epoch,tick,piece,born,revision,maker,heldSince,flags,x0,y0,a0,x1,y1,a1,wet,wear,joins,removed,area,mute,cut,both,lift,gained,lost,retained");
    strips=table("Strips.csv","seed,site,tick,row,x0,x1,standing");
    transfers=table("Transfers.csv","seed,epoch,from,to,piece,born,revision,heldSince,tick,maker,fromArea,fromLift,toArea,toLift,net,fromFine,fromFineLift,toFine,toFineLift,fineNet");
    size_t size;
    while((size=fread(&original,1,sizeof original,input))!=0){
        assert(size==sizeof original&&original.site>=0&&original.site<SITE_COUNT&&original.count==MAT_MAX);
        assert(original.kind==SNAP||original.kind==LOOSE||original.kind==ADDITION);
        if(original.kind==ADDITION)addition();else snapshot();
    }
    assert(feof(input));finish(input);finish(maps);finish(stockTable);finish(placements);finish(strips);finish(transfers);
    puts("PASS fixed geography, matched omissions and snapshot maps");
    return 0;
}
