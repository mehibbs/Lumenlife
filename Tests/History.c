// Standalone MSVC regression. Compile with the same options as Origins.c.
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include "../LumenCore/LumenCore.c"

static void find_event(const LLHistory *h,int tick,int type,int who,int other,int ancestor){
    int count=0;
    for(int i=h->total>LL_HISTORY_CAP?h->total-LL_HISTORY_CAP:0;i<h->total;i++){
        const LLMemory *e=h->events+i%LL_HISTORY_CAP;
        if(e->tick==tick && e->type==type && e->a==who && e->b==other){
            assert(e->root==ancestor);
            count++;
        }
    }
    assert(count==1);
}

static void verify_score(const World *w,const LLHistory *h){
    int byColour[K]={0};
    int n=w->n;
    double mean=0.,div=1.;
    if(!n){assert(h->score==0);return;}
    for(int i=0;i<n;i++){
        byColour[w->life[i].clan]++;
        mean+=(double)w->life[i].gen/n;
    }
    for(int i=0;i<K;i++){
        double ratio=(double)byColour[i]/n;
        div-=ratio*ratio;
    }
    int score=(int)floor(35*fmin(1.,n/24.)+.5)
             +(int)floor(30*fmin(1.,n/10.)*fmax(0.,fmin(1.,div/.8))+.5)
             +(int)floor(35*fmin(1.,n/8.)*fmax(0.,fmin(1.,(mean-1.)/5.))+.5);
    assert(score==h->score);
}

static void replay(unsigned seed,int ticks,int coastal){
    LLContext *w=calloc(1,sizeof *w),*reference=calloc(1,sizeof *reference);
    LLHistory *h=calloc(1,sizeof *h),*copy=calloc(1,sizeof *copy);
    assert(w && reference && h && copy);
    if(coastal)ll_init_shore(w,seed);else ll_init(w,seed);
    memcpy(reference,w,sizeof *w);
    ll_history_init(w,h);
    assert(memcmp(w,reference,sizeof *w)==0);
    ll_history_init(reference,copy);
    assert(h->total==1 && h->events[0].type==LL_START);
    int rank=0,lastTick=0,previous=0,shore=0,best=0,bestAt=0,peak=0,peakAt=0;
    int founders[8192]={0},ate[8192]={0};
    for(int t=0;t<=ticks;t++){
        if(t)ll_history_step(w,h,1);
        const World *live=&w->state;
        assert(h->count==live->n && h->tick==t && h->serial==live->serial);
        assert(h->births==live->births && h->deaths==live->deaths && h->generation==live->record);
        assert(h->gifts==live->gifts && h->lessons==live->lessons && h->epoch==live->epoch);
        verify_score(live,h);
        if(h->score>best){best=h->score;bestAt=t;}
        if(h->count>peak){peak=h->count;peakAt=t;}
        assert(h->bestScore==best && h->bestTick==bestAt);
        assert(h->peakPopulation==peak && h->peakTick==peakAt);
        assert(live->serial<8192);
        for(int i=0;i<h->count;i++){
            const Mote *a=live->life+i;
            const LLPerson *p=h->people+i;
            assert(a->id==p->id && a->parent==p->parent && a->gen==p->gen);
            founders[a->id]=a->parent?founders[a->parent]:a->id;
            assert(p->root>0 && p->root==founders[p->id]);
            assert((a->meals>0)==(p->firstMeal>0));
        }
        for(int j=previous;j<h->total;j++){
            const LLMemory *e=h->events+j%LL_HISTORY_CAP;
            assert(e->tick>=lastTick && e->tick==t);
            assert(e->root==founders[e->a] && e->otherRoot==founders[e->b]);
            if(e->type==LL_MEAL){assert(!ate[e->a]);ate[e->a]=1;}
            if(e->type==LL_LANDBORN)shore++;
            lastTick=e->tick;
        }
        previous=h->total;
        assert(h->shoreBirths==shore);
        if(seed!=306 || !coastal)continue;
        if(t==277){
            find_event(h,237,LL_MEAL,6,0,6);
            find_event(h,244,LL_BORN,32,6,6);
            find_event(h,245,LL_TAUGHT,32,6,6);
            find_event(h,245,LL_GIFT,32,6,6);
            find_event(h,245,LL_GIFT,6,32,6);
            assert(ll_hash(w)==3970162592u);
        }
        if(t==1827)assert(ll_successor(h,32,6,6,&rank)==6 && rank==LL_BOND_PARENT);
        if(t==3168){
            assert(ll_successor(h,6,0,6,&rank)==36 && rank==LL_BOND_PUPIL);
            // Expire this conversation in a copied observer. The pupil's
            // memory still identifies a teacher after the journal rolls.
            LLHistory expired=*h;
            memset(expired.events,0,sizeof expired.events);
            expired.total=0;
            assert(ll_successor(&expired,6,0,6,&rank)==36 && rank==LL_BOND_PUPIL);
        }
        if(t==3500){
            assert(ll_hash(w)==2260479629u);
            find_event(h,3500,LL_ASHORE,48,0,28);
            assert(ll_successor(h,48,28,28,&rank)==47 && rank==LL_BOND_KIN);
        }
        if(t==6178){
            find_event(h,6070,LL_TAUGHT,61,48,15);
            find_event(h,6178,LL_DIED,48,0,28);
            assert(ll_successor(h,48,28,28,&rank)==61 && rank==LL_BOND_PUPIL);
        }
        if(t==8941)assert(s.materials.firstSite==t&&s.materials.sitePiece==41&&s.materials.siteUser==73);
        if(t==9600)assert(ll_hash(w)==539607571u);
        if(t==11520){
            assert(ll_hash(w)==1634034152u);
            assert(h->localBorn==5&&h->localGifts==5&&h->localLessons==18);
            assert(h->marks[LL_LANDFALL].a==48&&h->marks[LL_LANDFALL].tick==3500);
            assert(h->marks[LL_HARBOUR].tick==10722&&h->marks[LL_TENTH_GEN].tick==10722);
            assert(h->bestScore==90&&h->bestTick==11180);
            assert(h->scorePart[0]+h->scorePart[1]+h->scorePart[2]==h->score);
            for(int k=0;k<LL_PAGES;k++)assert(k==LL_FORTY?h->marks[k].tick==0:(h->marks[k].tick>0&&h->marks[k].tick<=t));
        }
    }
    ll_step(reference,ticks);
    assert(!memcmp(w,reference,sizeof *w));
    if(coastal)ll_init_shore(reference,seed);else ll_init(reference,seed);
    for(int left=ticks;left>0;left-=317)ll_history_step(reference,copy,left>317?317:left);
    assert(!memcmp(h,copy,sizeof *h) && !memcmp(w,reference,sizeof *w));
    printf("PASS seed %u tick %d hash %u, score %d best %d @ %d, population %d peak %d @ %d, generation %d births %d shore %d deaths %d lessons %d gifts %d memories %d\n",
           seed,ticks,ll_hash(w),h->score,best,bestAt,h->count,peak,peakAt,h->generation,h->births,h->shoreBirths,h->deaths,h->lessons,h->gifts,h->total);
    free(copy);free(h);free(reference);free(w);
}

static void restart(void){
    LLContext *ctx=calloc(1,sizeof *ctx);
    LLHistory *h=calloc(1,sizeof *h);
    assert(ctx && h);
    ll_init_shore(ctx,306);
    ll_history_init(ctx,h);
    int rank=0;
    // Isolated edge case for an empty population and a fresh epoch.
    for(int j=0;j<ctx->state.n;j++)ctx->state.life[j].ageLimit=0;
    ll_history_step(ctx,h,1);
    assert(h->count==0 && h->score==0);
    assert(ll_successor(h,6,0,6,&rank)==0 && rank==LL_BOND_NONE);
    find_event(h,1,LL_EXTINCT,0,0,0);
    ll_history_step(ctx,h,48);
    assert(h->epoch==2 && h->count==30);
    find_event(h,49,LL_START,0,0,0);
    for(int i=0;i<30;i++)assert(h->people[i].root==31+i);
    assert(ll_successor(h,6,0,6,&rank)>30 && rank==LL_BOND_NEW);
    free(ctx);free(h);
}

int main(void){
    replay(306,11520,1);
    replay(101,11520,1);
    replay(306,4800,0);
    restart();
    printf("PASS independent observer (%zu bytes), exact core equivalence, ordered events, family succession, extinction and reseed\n",sizeof(LLHistory));
    return 0;
}
