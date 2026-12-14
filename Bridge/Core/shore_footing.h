#ifndef LL_SHORE_FOOTING_H
#define LL_SHORE_FOOTING_H

// Internal, after materials.h. All arrays belong to the caller for one
// frozen movement sample. No context, terrain, RNG or shade writes here.
enum { SHORE_FEET=2*SHORE_BODY_PAIRS };
typedef struct { float x,y,support; } ShoreSole;
typedef struct {
    int id;
    float weight,support,slip;
    ShoreSole foot[SHORE_FEET]; // 2*(pair key-1), positive side first
} ShoreFootprint;
typedef struct {
    int id,piece[SHORE_FEET]; // one-based slot in the frozen sample, 0 for no contact
    float contact,slip,relief;
} ShoreFooting;
typedef struct {
    int peer; // one touching, reciprocal neighbour, never a second credit
    float strength,demand,wear;
} ShoreBearing;

// Use the same instant for mat_body, mat_balance, dryArea and the actual
// held reed. The neutral allocation works without changing rule 100 drag.
static int shore_footprint(const ShoreLoadBody *body,const ShoreLoadPose *pose,
                           const LLFrond *held,float dry,ShoreFootprint *out){
    if(!out)return 0;
    memset(out,0,sizeof *out);
    if(!body||!pose||body->id<=0||body->pairs<2||body->pairs>SHORE_BODY_PAIRS||
       !(dry>=0&&dry<=1&&body->radius>0&&isfinite(body->radius)&&
         pose->slip>=0&&pose->slip<=1&&pose->load>=0&&isfinite(pose->load))||
       !!held!=(pose->load>0))return 0;
    if(held&&(held->owner!=body->id||!(held->half>=14&&held->half<=27&&
                                      held->width>=6&&held->width<=10)))return 0;
    out->id=body->id;
    if(dry==0||dry==1)return 1; // No edge penalty in open water or on firm ground.
    if(!(pose->support>0&&pose->support<=1.000001f))return 0;
    // Same square body and half-density reed as shore_load_pose. Only the
    // grounded fraction bears weight. Divide it over the remaining feet.
    out->weight=dry*(4*sq(body->radius)+(held?held->half*held->width:0));
    out->support=pose->support;
    out->slip=pose->slip;
    for(int i=0;i<body->pairs;i++){
        const ShoreLoadFoot *p=pose->foot+i;
        if(!p->support)continue; // includes the gripping pair
        for(int j=0;j<2;j++){
            float side=j?-p->side:p->side;
            ShoreSole *foot=out->foot+2*i+j;
            foot->x=body->x+body->radius*(p->forward*body->fx-side*body->fy);
            foot->y=body->y+body->radius*(p->forward*body->fy+side*body->fx);
            foot->support=.5f*p->support;
        }
    }
    return 1;
}

// A surviving logical joint may have slack. Require the real round-ended
// shafts to touch even when the ordinary link and its shade still exist.
static int shore_bearings(const LLMaterials *m,ShoreBearing *bearing,int *ready){
    int n=0;
    for(int i=0;i<m->count;i++){
        const LLFrond *p=m->pieces+i;
        if(!(p->x>=0&&p->x<=W&&p->y>=0&&p->y<=H&&p->angle>=-PI&&p->angle<=PI&&
             p->half>=14&&p->half<=27&&p->width>=6&&p->width<=10&&
             p->wet>=0&&p->wet<=1&&p->wear>=0&&p->wear<=1))return -1;
        bearing[i]=(ShoreBearing){0};
    }
    for(int i=0;i<m->count;i++){
        const LLFrond *p=m->pieces+i;
        ShoreBearing *b=bearing+i;
        for(int k=0;k<MAT_LINKS;k++){
            if(!p->links[k])continue;
            if(p->links[k]<1||p->links[k]>m->count||p->links[k]==i+1)return -1;
            const LLFrond *q=m->pieces+p->links[k]-1;
            int reciprocal=0;
            for(int z=0;z<MAT_LINKS;z++)reciprocal+=q->links[z]==i+1;
            if(reciprocal!=1)return -1;
            if(p->owner||q->owner||!mat_touch(p,q,.5f*(p->width+q->width)))continue;
            float strength=mn(p->wet*(1-p->wear),q->wet*(1-q->wear));
            if(strength>b->strength||(strength==b->strength&&p->links[k]<b->peer)){
                b->strength=strength;
                b->peer=p->links[k];
            }
        }
        if(b->peer)ready[n++]=i;
    }
    return n;
}

// out[count] follows input order. bearing[m->count] follows material slots.
// Return 0 for inconsistent input. Discard both arrays on failure. Disabled
// samples retain the same contact opportunities but spend no support wear.
static int shore_footing(const LLMaterials *m,const ShoreFootprint *feet,int count,int enabled,
                         ShoreFooting *out,ShoreBearing *bearing){
    if(!m||m->count<0||m->count>MAT_MAX||count<0||count>MAT_VISITORS||
       (count&&(!feet||!out))||(m->count&&!bearing))return 0;
    int ready[MAT_MAX],order[MAT_VISITORS];
    int n=shore_bearings(m,bearing,ready);
    if(n<0)return 0;
    // Accumulate loads in stable life order even after slot compaction.
    for(int i=0;i<count;i++){
        const ShoreFootprint *f=feet+i;
        if(f->id<=0||!(f->weight>=0&&isfinite(f->weight)&&f->slip>=0&&f->slip<=1&&
           f->support>=0&&f->support<=1.000001f))return 0;
        int j=i;
        while(j&&feet[order[j-1]].id>f->id){order[j]=order[j-1];j--;}
        if(j&&feet[order[j-1]].id==f->id)return 0;
        order[j]=i;
    }
    for(int a=0;a<count;a++){
        int i=order[a];
        const ShoreFootprint *f=feet+i;
        ShoreFooting *r=out+i;
        *r=(ShoreFooting){f->id};
        float total=0;
        for(int k=0;k<SHORE_FEET;k++){
            const ShoreSole *foot=f->foot+k;
            if(!foot->support)continue;
            if(!(foot->support>0&&foot->support<=f->support&&isfinite(foot->x)&&
                 isfinite(foot->y)&&f->weight>0))return 0;
            total+=foot->support;
            // One closest finite shaft per foot. Ascending slot breaks ties.
            float best=0;
            for(int j=0;j<n;j++){
                int index=ready[j];
                const LLFrond *p=m->pieces+index;
                if(d2(foot->x,foot->y,p->x,p->y)>sq(p->half+.5f*p->width+1))continue;
                float gap=mat_separation(foot->x,foot->y,p);
                if(gap<=sq(.5f*p->width)&&(!r->piece[k]||gap<best)){
                    best=gap;
                    r->piece[k]=index+1;
                }
            }
            if(!r->piece[k])continue;
            r->contact+=foot->support;
            bearing[r->piece[k]-1].demand+=f->weight*(foot->support/f->support);
        }
        if(fabsf(total-f->support)>.000001f)return 0;
    }
    for(int j=0;j<n;j++){
        int i=ready[j];
        ShoreBearing *b=bearing+i;
        if(!isfinite(b->demand))return 0;
        const LLFrond *p=m->pieces+i;
        float pressure=b->demand/(2*p->half*p->width);
        // One nominal load uses the same wear as a zero-strain haul.
        // Return the debit once per piece for application after shade.
        if(enabled)b->wear=mn(1-p->wear,.000018f*pressure);
        b->strength/=mx(1,pressure);
    }
    if(!enabled)return 1;
    for(int i=0;i<count;i++){
        ShoreFooting *r=out+i;
        if(!r->contact)continue;
        float grip=0;
        for(int k=0;k<SHORE_FEET;k++)if(r->piece[k])
            grip+=feet[i].foot[k].support*bearing[r->piece[k]-1].strength;
        grip*=1-feet[i].slip;
        r->slip=mat_unit(1-grip/r->contact);
        r->relief=.5f*mat_unit(grip);
    }
    return 1;
}

// Recover at most half of the edge loss in locomotion. Leave stance,
// swimming, ordinary material drag, grip effort and shading with the caller.
static float shore_footing_speed(float speed,float dry,float blend,const ShoreFooting *r){
    if(!r->relief)return speed;
    float penalty=.57f*(4*dry*(1-dry))*blend;
    return speed+speed*(penalty/(1-penalty))*r->relief;
}
#endif
