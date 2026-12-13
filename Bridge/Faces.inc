// Observations are taken at the event itself. At the end of a tick a meal
// may already have displaced a sighting, or the animal may have died.
static LLFaceRow *ll_face_append(LLFacePair *pair,int kind){
    if(pair->count==LL_FACE_ROWS){
        pair->clipped=1;
        memmove(pair->rows,pair->rows+1,(--pair->count)*sizeof(LLFaceRow));
    }
    LLFaceRow *row=pair->rows+pair->count++;
    *row=(LLFaceRow){s.tick,s.tick,kind};
    return row;
}

static void ll_face_event(int kind,int actor,int peer,float one,float two){
    LLFaceHistory *history=watchFaces;
    if(s.epoch!=history->epoch||(actor!=history->id&&peer!=history->id))return;
    int side=actor!=history->id;
    int id=side?actor:peer;
    for(int i=0;i<history->count;i++){
        LLFacePair *pair=history->peers+i;
        if(pair->id!=id)continue;
        if(kind==LL_FACE_NEAREST){
            // Group nearby sightings but never across a transfer, meal
            // or separation. Keep each side's own first tick and count.
            LLFaceRow *row=pair->count?pair->rows+pair->count-1:NULL;
            if(!row||row->kind!=kind||s.tick-row->through>6)row=ll_face_append(pair,kind);
            row->through=s.tick;
            if(!row->sightings[side]++)row->first[side]=s.tick;
        }else{
            LLFaceRow *row=ll_face_append(pair,kind);
            row->actor=side;
            row->energy[side]=one;
            row->energy[1-side]=two;
        }
        return;
    }
}

static void ll_face_distances(LLFaceHistory *history){
    if(s.epoch!=history->epoch)return;
    const Mote *subject=NULL,*peers[LL_SOCIAL_SLOTS]={0};
    for(int i=0;i<s.n;i++){
        const Mote *a=s.life+i;
        if(a->id==history->id)subject=a;
        for(int j=0;j<history->count;j++)if(a->id==history->peers[j].id)peers[j]=a;
    }
    if(!subject)return;
    for(int i=0;i<history->count;i++){
        LLFacePair *pair=history->peers+i;
        const Mote *other=peers[i];
        if(!other||!pair->count)continue;
        // Every completed tick, both bodies alive, beyond even the maximum
        // vision of 132 + 165. Darkness and concealment can reduce it.
        if(d2(subject->x,subject->y,other->x,other->y)<=sq(LL_FACE_DISTANCE))continue;
        LLFaceRow *row=pair->rows+pair->count-1;
        if(row->kind==LL_FACE_APART&&row->through==s.tick-1)row->through=s.tick;
        else ll_face_append(pair,LL_FACE_APART);
    }
}

// Classify only after clipping. All three observations supporting each
// return must still be readable in the report, in this direction.
static void ll_face_returns(LLFacePair *pair){
    for(int side=0;side<2;side++){
        int seen=0,apart=0;
        pair->returns[side]=0;
        for(int j=0;j<pair->count;j++){
            LLFaceRow *row=pair->rows+j;
            if(row->kind==LL_FACE_APART)apart=seen;
            if(row->sightings[side]){
                row->again[side]=apart;
                pair->returns[side]+=apart;
                seen=1;apart=0;
            }
        }
    }
}

int ll_faces(const void *checkpoint,void *scratch,int after,const LLSocialView *view,LLFaceHistory *out){
    if(!out)return 0;
    memset(out,0,sizeof *out);
    if(!checkpoint||!scratch||scratch==checkpoint||!view||watchFaces||watch6||
       !ll_is_social(checkpoint)||view->version!=LL_SOCIAL_ABI||view->id<1||
       view->seed!=((const LLContext*)checkpoint)->seed||view->count<0||view->count>LL_SOCIAL_SLOTS||
       after<ll_tick(checkpoint)||after-ll_tick(checkpoint)>=160||view->tick<after||
       view->tick>2000000000||view->tick-after>LL_FACE_TICKS)return 0;
    out->seed=view->seed;out->epoch=view->epoch;out->id=view->id;
    out->first=after+1;out->tick=view->tick;out->count=view->count;
    for(int i=0;i<view->count;i++)out->peers[i].id=view->peers[i].id;

    LLContext *previous=activeContext;
    unsigned int saved=ll_fp_begin();
    activeContext=memcpy(scratch,checkpoint,sizeof(LLContext));
    advance(after-s.tick);
    watchFaces=out;
    while(s.tick<view->tick){
        step();
        if(s.epoch!=out->epoch)out->first=s.tick+1;
        else ll_face_distances(out);
    }
    watchFaces=NULL;
    activeContext=previous;
    ll_fp_end(saved);

    LLSocialView actual;
    if(!ll_social(scratch,view->id,&actual)||memcmp(&actual,view,sizeof actual)){
        memset(out,0,sizeof *out);
        return 0;
    }
    for(int i=0;i<out->count;i++){
        LLFacePair *pair=out->peers+i;
        ll_social(scratch,pair->id,&pair->reverse);
        ll_face_returns(pair);
    }
    return 1;
}
