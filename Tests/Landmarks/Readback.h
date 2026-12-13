// One selected 9.0 example through the same public picture interface as the
// observer. No UI, saves, journal or audio on the query copy.
enum { FROM=8160, FIRST=8290, BACK=8608, LAST_STILL=9768 };
static const int cursors[]={8289,FIRST,8321,8322,8393,8394,8431,8607,BACK,8635,8636,9600,9719,9720,LAST_STILL};
static const int members[]={5,62,73,129};
static LLContext preview;
static LLHistory notes;
static LLPicture frame;
typedef struct {unsigned worldHash,tideHash,socialHash;} Fingerprint;
static Fingerprint checked(const LLContext *ctx){
    return (Fingerprint){ll_hash(ctx),ll_tide_hash(ctx),ll_social_hash(ctx)};
}
static int stationary(const LLMaterials *m,const LLMaterials *base){
    for(int j=0;j<4;j++){
        int slot=members[j]-1;
        const LLFrond *a=base->pieces+slot,*b=m->pieces+slot;
        if(a->born!=b->born||a->revision!=b->revision||b->owner||a->angle!=b->angle||
           a->x!=b->x||a->y!=b->y||memcmp(a->links,b->links,sizeof a->links))return 0;
    }
    return 1;
}
static void readback(void){
    const int n=sizeof cursors/sizeof cursors[0];
    Fingerprint reference[sizeof cursors/sizeof cursors[0]];
    ll_init_social(&world,71028);ll_history_init(&world,&notes);
    ll_history_step(&world,&notes,FROM);
    preview=world;
    for(int i=0;i<n;i++){
        ll_history_step(&world,&notes,cursors[i]-ll_tick(&world));
        reference[i]=checked(&world);
    }
    assert(ll_tick(&world)==LAST_STILL&&notes.tick==LAST_STILL);
    Fingerprint finish=checked(&world);
    const LLMaterials base=*ll_materials(&preview);
    FILE *out=NULL,*heights=NULL,*intervals=NULL;
    assert(!fopen_s(&out,"Readback.csv","w")&&!fopen_s(&heights,"Heights.csv","w")&&!fopen_s(&intervals,"Intervals.csv","w"));
    fprintf(out,"seed,social,epoch,id,tick,hash,tideHash,socialHash,first,away,out,back,distance,peak,quietTicks\n");
    fprintf(heights,"x,y,height,water\n");
    fprintf(intervals,"first,last,occupied\n");
    unsigned char grid[GW*GH];
    ll_map(&preview,grid);
    int first=0,left=0,farTick=0,back=0,quiet=0,index=0,begin=0,prior=0;
    float x=0,y=0,peak=0;
    double distance=0;
    for(int tick=FROM;tick<=LAST_STILL;tick++){
        if(tick>FROM)ll_step(&preview,1);
        ll_view(&preview,&frame);
        assert(frame.tick==tick&&frame.seed==71028&&frame.epoch==1&&ll_is_social(&preview));
        assert(frame.level==120&&stationary(&frame.materials,&base));
        if(tick==FIRST)for(int j=25;j<=49;j++)for(int k=149;k<=178;k++)
            fprintf(heights,"%d,%d,%d,%d\n",10*k,10*j,grid[GW*j+k],frame.level);
        int occupied=0,found=0,use=0;
        for(int i=0;i<MAT_VISITORS;i++){
            const LLExposure *v=frame.materials.visits+i;
            if(v->actor==89&&v->visitTick==tick&&v->visited==5&&v->visitBorn==base.pieces[4].born&&
               v->visitRevision==base.pieces[4].revision)use++;
        }
        for(int i=0;i<frame.count;i++){
            const LLActor *a=frame.actors+i;
            float closest=1e9f;
            for(int j=0;j<4;j++){
                const LLFrond *p=frame.materials.pieces+members[j]-1;
                closest=mn(closest,d2(a->x,a->y,p->x,p->y));
            }
            occupied|=closest<=sq(72);
            if(a->id!=89)continue;
            found=1;
            if(first&&!back){
                distance+=root(d2(a->x,a->y,x,y));
                peak=mx(peak,root(closest));
                if(!left&&closest>sq(72))left=tick;
                if(!farTick&&closest>sq(150))farTick=tick;
                if(use&&left&&tick-first>96)back=tick;
            }
            if(use&&!first)first=tick;
            x=a->x;y=a->y;
        }
        assert(!use||found);
        if(first&&!back)assert(found);
        quiet=occupied?0:quiet+1;
        if(tick>=FIRST&&(!begin||occupied!=prior)){
            if(begin)fprintf(intervals,"%d,%d,%d\n",begin,tick-1,prior);
            begin=tick;prior=occupied;
        }
        if(tick!=cursors[index])continue;
        Fingerprint h=checked(&preview);
        assert(!memcmp(&h,reference+index,sizeof h));
        assert(first==(tick<FIRST?0:FIRST)&&left==(tick<8322?0:8322));
        assert(farTick==(tick<8394?0:8394)&&back==(tick<BACK?0:BACK));
        fprintf(out,"71028,1,1,89,%d,%u,%u,%u,%d,%d,%d,%d,%.6f,%.6f,%d\n",tick,
            h.worldHash,h.tideHash,h.socialHash,first,left,farTick,back,distance,peak,quiet);
        index++;
    }
    fprintf(intervals,"%d,%d,%d\n",begin,LAST_STILL,prior);
    assert(index==n&&!memcmp(&preview,&world,sizeof world));
    ll_step(&preview,1);
    assert(!stationary(ll_materials(&preview),&base));
    Fingerprint unchanged=checked(&world);
    assert(!memcmp(&finish,&unchanged,sizeof finish)&&notes.tick==LAST_STILL);
    assert(!fclose(out)&&!fclose(heights)&&!fclose(intervals));
    puts("PASS 15 copied cursor checks and full context at the final stationary tick");
}
