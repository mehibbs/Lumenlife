// Compile against the same native engine as play. No laboratory switches.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../LumenCore/LumenCore.c"

static LLContext sea,start,replay,reference;
static LLFaceHistory report;

static void describe(const LLFaceHistory *history){
    for(int i=0;i<history->count;i++){
        const LLFacePair *pair=history->peers+i;
        printf("%d / %d at %d  rows %d  returns %d / %d  reverse %d\n",history->id,pair->id,
               history->tick,pair->count,pair->returns[0],pair->returns[1],pair->reverse.id);
        for(int j=0;j<pair->count;j++){
            const LLFaceRow *row=pair->rows+j;
            printf(" %5d-%5d  %-7s %d  %d/%d  %d/%d  %d/%d  %.2f %.2f\n",row->tick,row->through,
                   ((const char*[]){"","nearest","gift","drain","meal","apart"})[row->kind],
                   row->actor,row->sightings[0],row->sightings[1],row->first[0],row->first[1],
                   row->again[0],row->again[1],row->energy[0],row->energy[1]);
        }
    }
}

static const LLFacePair *pair_with(int id){
    for(int i=0;i<report.count;i++)if(report.peers[i].id==id)return report.peers+i;
    return NULL;
}

static Mote *by_id(LLContext *world,int id){
    for(int i=0;i<world->state.n;i++)if(world->state.life[i].id==id)return world->state.life+i;
    return NULL;
}

// Independent scan of completed states. No observer callbacks here.
static void otis(int details){
    ll_init_social(&start,709);
    sea=start;
    int first=0,second=0,apart[1745]={0},nearest[2][1745]={0};
    for(int tick=1;tick<=1744;tick++){
        ll_step(&sea,1);
        Mote *a=by_id(&sea,1),*b=by_id(&sea,2);
        assert(a&&b);
        apart[tick]=d2(a->x,a->y,b->x,b->y)>300*300;
        for(int j=0;j<2;j++){
            const SocialBody *reader=social_body(j?b:a);
            nearest[j][tick]=reader->decision==tick&&reader->neighbour==2-j;
        }
        if(tick==1726)reference=sea;
    }
    LLSocialView view;
    assert(ll_social(&sea,1,&view));
    assert(ll_faces(&start,&replay,0,&view,&report));
    assert(!watchFaces&&activeContext==&sea&&!memcmp(&sea,&replay,sizeof sea));
    if(details)describe(&report);
    assert(report.first==1&&report.tick==1744&&report.id==1&&report.epoch==1&&report.count==5);
    const LLFacePair *bela=pair_with(2);
    assert(bela&&!bela->clipped&&bela->returns[0]==2&&bela->returns[1]==2);
    LLSocialView reverse;
    assert(ll_social(&sea,2,&reverse)&&!memcmp(&reverse,&bela->reverse,sizeof reverse));
    int last=0,seen[2]={0},away[2]={0},ranges=0,losses=0;
    float given=0,received=0,lost=0;
    for(int i=0;i<bela->count;i++){
        const LLFaceRow *row=bela->rows+i;
        assert(row->tick>=last&&row->through>=row->tick&&row->through<=1744);
        last=row->through;
        if(row->kind==LL_FACE_APART){
            for(int t=row->tick;t<=row->through;t++)assert(apart[t]);
            assert(!apart[row->tick-1]&&row->through<1744&&!apart[row->through+1]);
            away[0]=seen[0];away[1]=seen[1];ranges++;
        }else if(row->kind==LL_FACE_NEAREST){
            for(int side=0;side<2;side++){
                int count=0;
                for(int t=row->tick;t<=row->through;t++)if(nearest[side][t]){
                    if(!count)assert(row->first[side]==t);
                    count++;
                }
                assert(count==row->sightings[side]);
                if(!count)continue;
                assert(row->again[side]==away[side]);
                seen[side]=1;away[side]=0;
            }
            if(row->again[0]){
                if(!first)first=row->first[0];
                else {second=row->first[0];assert(row->first[1]==1304);}
            }
        }else if(row->kind==LL_FACE_GIFT){
            assert(row->energy[0]==row->energy[1]);
            if(row->actor)received+=row->energy[0];else given+=row->energy[0];
        }else{
            assert(row->kind==LL_FACE_DRAIN&&row->actor==1&&row->energy[0]>row->energy[1]);
            assert(row->tick==(losses?1736:1454));
            lost+=row->energy[0];losses++;
        }
    }
    assert(first==574&&second==1312&&ranges==3&&losses==2);
    const LLSocialMemory *memory=NULL;
    for(int i=0;i<view.count;i++)if(view.peers[i].id==2)memory=view.peers+i;
    assert(memory&&memory->returns==4&&memory->lost==lost&&memory->received==received&&memory->given==given);
    assert(pair_with(30)->returns[0]==1&&!pair_with(30)->returns[1]);
    assert(!pair_with(19)->returns[0]&&pair_with(19)->rows[pair_with(19)->count-1].through==1744);
    const LLFacePair *other=pair_with(22);
    assert(other->rows[2].tick==1673&&other->rows[3].tick==1673&&
        other->rows[2].kind==LL_FACE_DRAIN&&other->rows[3].kind==LL_FACE_GIFT&&
        other->rows[2].actor==0&&other->rows[3].actor==1);
    assert(ll_hash(&sea)==2698317306u&&ll_tide_hash(&sea)==1883847961u&&ll_social_hash(&sea)==176570252u);
    assert(ll_social(&reference,1,&view)&&ll_faces(&start,&replay,0,&view,&report));
    assert(!memcmp(&reference,&replay,sizeof replay));
    bela=pair_with(2);
    assert(bela->reverse.tick==1726&&bela->rows[bela->count-1].through==1726);
    losses=0;
    for(int j=0;j<bela->count;j++)losses+=bela->rows[j].kind==LL_FACE_DRAIN;
    assert(losses==1);
    // Reject an inconsistent lookup rather than displaying a partial replay.
    view.epoch++;
    assert(!ll_faces(&start,&replay,0,&view,&report)&&!report.id);
    view.epoch--;view.seed++;
    assert(!ll_faces(&start,&replay,0,&view,&report));
    view.seed--;
    assert(!ll_faces(&start,&start,0,&view,&report)&&!ll_faces(&start,&replay,160,&view,&report));
    assert(ll_faces(&reference,&replay,1726,&view,&report)&&!pair_with(2)->count);
    reference=start;ll_step(&reference,395);
    assert(ll_social(&reference,1,&view)&&ll_faces(&start,&replay,0,&view,&report));
    if(details)describe(&report);
    assert(pair_with(2)&&pair_with(2)->count==2&&pair_with(2)->rows[1].through==395&&!pair_with(2)->returns[0]);
    ll_step(&sea,9600-1744);
    assert(ll_hash(&sea)==2582052840u&&ll_tide_hash(&sea)==2560111041u&&ll_social_hash(&sea)==1353585997u);
    ll_init_wild(&reference,709);
    assert(!ll_faces(&reference,&replay,0,&view,&report));
    ll_step(&reference,9600);
    assert(ll_hash(&reference)==3312381551u&&ll_tide_hash(&reference)==3506400662u&&!ll_social_hash(&reference));
    puts("PASS Sea 709, 4 gaps but 2 verified returns, directional losses, simultaneous events, clipping and continuation in both ecologies");
}

static void limits(void){
    // Exercise equality at the cutoff, a near-only gap and a one-sided
    // return. These fixed positions are unit tests, separate from Sea 709.
    ll_init_social(&sea,71001);
    memset(&report,0,sizeof report);
    report.epoch=s.epoch;report.id=1;report.count=1;
    LLFacePair *pair=report.peers;
    pair->id=2;
    watchFaces=&report;
    s.life[0].x=100;s.life[1].x=400;s.life[0].y=s.life[1].y=100;
    s.tick=1;ll_face_event(LL_FACE_NEAREST,1,2,0,0);
    s.tick=2;ll_face_distances(&report);
    s.tick=150;ll_face_event(LL_FACE_NEAREST,1,2,0,0);
    ll_face_returns(pair);
    assert(pair->count==2&&!pair->returns[0]);
    s.life[1].x=400.01f;
    s.tick=151;ll_face_distances(&report);
    s.tick=152;ll_face_distances(&report);
    assert(pair->count==3&&pair->rows[2].tick==151&&pair->rows[2].through==152);
    s.tick=300;ll_face_event(LL_FACE_NEAREST,2,1,0,0);
    s.tick=302;ll_face_event(LL_FACE_NEAREST,1,2,0,0);
    ll_face_returns(pair);
    assert(pair->returns[0]==1&&!pair->returns[1]);
    for(int i=0;i<LL_FACE_ROWS;i++){
        s.tick+=7;ll_face_event(LL_FACE_NEAREST,1,2,0,0);
    }
    watchFaces=NULL;
    ll_face_returns(pair);
    assert(pair->count==LL_FACE_ROWS&&pair->clipped&&!pair->returns[0]&&!pair->returns[1]);
    puts("PASS exact range boundary, directional filter and bounded history");
}

static void late_sea(int details){
    ll_init_social(&start,709);
    ll_step(&start,7680);
    sea=start;
    ll_step(&sea,1920);
    int meals=0,dead=0,forgot=0;
    for(int i=0;i<sea.state.n&&!(meals&&dead&&forgot);i++){
        const int id=sea.state.life[i].id;
        LLSocialView view;
        assert(ll_social(&sea,id,&view));
        assert(!ll_faces(&start,&replay,7679,&view,&report));
        assert(ll_faces(&start,&replay,7680,&view,&report));
        assert(!memcmp(&sea,&replay,sizeof sea));
        if(details&&id==92)describe(&report);
        for(int j=0;j<report.count;j++){
            const LLFacePair *pair=report.peers+j;
            assert(pair->id==view.peers[j].id);
            const Mote *peer=by_id(&sea,pair->id);
            assert((peer!=NULL)==(pair->reverse.id!=0));
            int hasRecord=0;
            for(int k=0;k<pair->reverse.count;k++)hasRecord+=pair->reverse.peers[k].id==id;
            if(!hasRecord&&peer)forgot++;
            if(!peer)dead++;
            int shared=0;
            for(int k=0;k<pair->count;k++){
                const LLFaceRow *row=pair->rows+k;
                assert(row->tick>7680&&row->through<=9600);
                if(row->kind==LL_FACE_MEAL){
                    assert(row->energy[0]>=0&&row->energy[1]>=0);
                    if(id==92&&pair->id==88){
                        assert(row->tick==9354&&row->actor==1);
                        assert(fabsf(row->energy[0]-12.39f)<.005f&&fabsf(row->energy[1]-14.59f)<.005f);
                    }
                    shared++;
                }
            }
            meals+=shared;
            if(details)printf("Sea 709 at 9600: %d slot %d peer %d alive %d reverse %d meals %d repeated %d\n",
                id,j,pair->id,peer!=NULL,hasRecord,shared,pair->returns[0]);
        }
    }
    assert(meals&&dead&&forgot);
    puts("PASS two-minute window, shared food, missing reverse record and death");
}

static void epochs(void){
    ll_init_social(&start,71009);
    ll_step(&start,4320);
    sea=start;
    ll_step(&sea,6273-4320);
    assert(!s.n&&s.epoch==1);
    int prior=s.serial;
    ll_step(&sea,48);
    assert(s.n==30&&s.epoch==2);
    LLSocialView view;
    assert(!ll_social(&sea,1,&view)&&ll_social(&sea,prior+1,&view));
    assert(!ll_faces(&start,&replay,4400,&view,&report));
    assert(ll_faces(&start,&replay,4401,&view,&report));
    assert(report.first==6321&&report.epoch==2&&!memcmp(&replay,&sea,sizeof sea));
    ll_step(&sea,70);
    assert(ll_social(&sea,prior+1,&view)&&ll_faces(&start,&replay,4471,&view,&report));
    assert(report.count&&report.first==6321&&!memcmp(&replay,&sea,sizeof sea));
    for(int j=0;j<report.count;j++){
        const LLFacePair *pair=report.peers+j;
        assert(pair->id>prior&&pair->count&&pair->rows[0].tick>=6321);
    }
    puts("PASS expiry, extinction and new founders on the original rewind");
}

int main(int argc,char **argv){
    assert(sizeof report<32768);
    limits();
    otis(argc>1);
    late_sea(argc>1);
    epochs();
    printf("PASS report %zu bytes, context %u\n",sizeof report,ll_size());
    return 0;
}
