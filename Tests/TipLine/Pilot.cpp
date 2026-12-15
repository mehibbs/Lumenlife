#include "../../LumenCore/Core/tip_line.h"
#include "../../Source/ThirdParty/Lumen/LumenCore.h"
#include "../../Source/ThirdParty/Lumen/LumeSocial.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <vector>

extern "C" unsigned tip_rng(const void *);
extern "C" unsigned tip_draw(unsigned,int,int,int,unsigned);
extern "C" int tip_sink(void *,int,int,const LLEntry *);
static_assert(sizeof(LLTipLife)==32);

namespace {
constexpr int End=28800,Capacity=512;
using World=std::vector<unsigned char>;

LLTipLineEvent query(const LLTipLine& line,int id,int tick=End){
    LLTipLineEvent e{};
    assert(ll_tip_line_query(&line,line.run,tick,id,&e));
    assert(e.version==LL_TIP_LINE_ABI&&e.seed==line.seed&&e.run==line.run&&e.arm==line.arm);
    assert(e.id==id&&e.pair==1&&e.admitted<=tick&&e.death<=tick);
    return e;
}

void hidden(const LLTipLine& line,unsigned run,int tick,int id){
    LLTipLineEvent out{},empty{};
    std::memset(&out,0x55,sizeof out);
    assert(!ll_tip_line_query(&line,run,tick,id,&out)&&!std::memcmp(&out,&empty,sizeof out));
}

// Rebuild the same projection and an unaltered duplication control from a
// second world's completed membership. No callbacks or slots from the first.
struct Scan {
    LLTipLife same[Capacity]{},copies[Capacity]{};
    LLTipLine repeat{},duplicate{};
    int slot[Capacity+1]{},moves=0;

    explicit Scan(unsigned seed){
        assert(ll_tip_line_init(&repeat,same,Capacity,seed,2,LL_TIP_LINE_MUTABLE));
        assert(ll_tip_line_init(&duplicate,copies,Capacity,seed,3,LL_TIP_LINE_DUPLICATE));
    }

    void collect(const World& sea,const LLHistory& h,const LLTipLine& first){
        if(h.serial==repeat.size&&h.count==repeat.alive)return;
        assert(h.serial<=Capacity);
        int next[Capacity+1]{};
        for(int i=0;i<h.count;i++){
            int id=h.people[i].id;
            assert(id>0&&id<=h.serial&&!next[id]);
            next[id]=i+1;
            moves+=slot[id]&&slot[id]!=next[id];
        }
        for(int id=1;id<=repeat.size;id++){
            if(slot[id]&&!next[id]){
                LLBlueprintBirth absent{};
                assert(!ll_blueprint_birth(sea.data(),id,&absent)&&!absent.id);
                assert(ll_tip_line_death(&repeat,h.tick,id)&&ll_tip_line_death(&duplicate,h.tick,id));
            }
            assert((same[id-1].death==0)==(next[id]!=0));
        }
        for(int id=repeat.size+1;id<=h.serial;id++){
            LLBlueprintBirth b{};
            assert(next[id]&&ll_blueprint_birth(sea.data(),id,&b));
            assert(ll_tip_line_admit(&repeat,h.tick,&b)&&ll_tip_line_admit(&duplicate,h.tick,&b));
            hidden(first,first.run,h.tick-1,id);
            auto e=query(first,id,h.tick);
            assert(e.parent==b.parent&&e.epoch==b.epoch&&e.birth==b.birth&&e.admitted==h.tick&&!e.death);
        }
        assert(ll_tip_line_finish(&repeat,&h)&&ll_tip_line_finish(&duplicate,&h));
        assert(!std::memcmp(first.rows,same,sizeof(LLTipLife)*h.serial));
        for(int i=0;i<h.count;i++){
            const auto& person=h.people[i];
            const auto& row=same[person.id-1];
            assert(row.root==person.root&&row.parent==person.parent&&row.epoch==h.epoch&&!row.death);
        }
        std::memcpy(slot,next,sizeof slot);
    }
};

// Check the receipt independently against the previous generation. The
// projection must preserve the introducing birth even after the source dies.
void inheritance(const LLTipLineEvent& e,const LLTipLineEvent& p){
    assert(e.count==1||e.count==2);
    assert(e.key[0]>0&&e.key[0]<=e.id&&e.halfSpread>=-4&&e.halfSpread<=4);
    if(e.count==1)assert(!e.key[1]&&!e.copiedFrom[1]&&!e.halfSpread);
    else assert(e.key[1]>e.key[0]&&e.key[1]<=e.id&&e.copiedFrom[1]==e.key[0]);
    if(!e.parent){
        assert(e.count==1&&e.id==e.root&&e.key[0]==e.id&&!e.copiedFrom[0]);
        assert(!e.proposal&&!e.topologyKey&&!e.spreadKey&&!e.step);
        return;
    }
    assert(e.parent==p.id&&p.epoch==e.epoch&&p.root==e.root&&p.admitted<e.admitted&&!p.death);
    assert(e.birth==e.admitted&&e.inherited==p.halfSpread);
    unsigned top=tip_draw(e.seed,e.epoch,e.parent,e.id,0);
    unsigned spread=tip_draw(e.seed,e.epoch,e.parent,e.id,1);
    assert(e.topologyKey==top&&e.spreadKey==spread);
    int proposal=top%64==0?LL_TIP_LINE_SPLIT:top%64==1?LL_TIP_LINE_LOSS:LL_TIP_LINE_NONE;
    bool split=proposal==LL_TIP_LINE_SPLIT&&p.count==1;
    bool loss=proposal==LL_TIP_LINE_LOSS&&p.count==2;
    assert(e.proposal==proposal&&e.accepted==(split||loss)&&e.rejected==(proposal&&!split&&!loss));
    assert(e.count==p.count+split-loss);
    int kept=loss?1-int(top/64%2):0;
    assert(e.key[0]==p.key[kept]&&e.copiedFrom[0]==p.copiedFrom[kept]);
    assert(e.lostKey==(loss?p.key[1-kept]:0));
    if(e.count==2)assert(e.key[1]==(split?e.id:p.key[1]));
    int step=spread%16==0?-1:spread%16==1?1:0;
    if(e.count==1||(split&&e.arm==LL_TIP_LINE_DUPLICATE))step=0;
    int next=p.halfSpread+step;
    if(next>4)next=3;
    if(next< -4)next=-3;
    assert(e.step==step&&e.halfSpread==(loss?0:next));
    assert(e.silent==((split||loss)&&!p.halfSpread&&!e.halfSpread));
    assert(e.separationChanged==(p.halfSpread!=e.halfSpread));
}

void rewind(const LLTipLine& line,int id,const LLTipLineEvent& e){
    hidden(line,line.run,e.admitted-1,id);
    hidden(line,line.run+1,End,id);
    LLTipLineEvent open=e;
    open.death=0;
    auto first=query(line,id,e.admitted);
    assert(!std::memcmp(&first,&open,sizeof open));
    if(e.death){
        assert(e.death>e.admitted);
        auto before=query(line,id,e.death-1),closed=query(line,id,e.death);
        assert(!std::memcmp(&before,&open,sizeof open)&&!std::memcmp(&closed,&e,sizeof e));
    }
}

void fixtures(){
    // Constructed shapes on known draw identities. No pilot reached the
    // endpoints naturally. Reflect, including after a cap rejection.
    for(int from=-4;from<=4;from++)for(int sign:{-1,1}){
        LLTipLineEvent e{};
        e.seed=71013;e.epoch=2;e.arm=LL_TIP_LINE_MUTABLE;
        e.parent=sign>0?103:154;e.id=sign>0?115:194;
        e.count=2;e.key[0]=79;e.key[1]=e.parent;e.inherited=from;
        ll_tip_line_edit(&e);
        assert(e.count==2&&e.key[0]==79&&e.key[1]==e.parent&&!e.accepted&&e.rejected==(sign<0));
        assert(e.step==sign&&e.halfSpread==(from==4*sign?3*sign:from+sign));
    }

    World sea(ll_size());
    assert(ll_init_rules(sea.data(),71038,110));
    LLTipLine line{};
    LLTipLife rows[30]{};
    LLTipLineWatch reader{&line,sea.data()};
    LLHistory h{};
    LLLifeWatch watch{};
    assert(!ll_tip_line_init(&line,rows,30,71038,0,LL_TIP_LINE_MUTABLE));
    assert(!ll_tip_line_init(&line,rows,30,71038,1,7));
    assert(ll_tip_line_init(&line,rows,29,71038,1,LL_TIP_LINE_MUTABLE));
    assert(!ll_lives_init(sea.data(),&h,&watch,tip_sink,&reader));
    assert(line.size==29&&!ll_tip_line_finish(&line,&h)&&ll_tip_line_count(&line,1,0)<0);
    hidden(line,1,0,1);

    LLBlueprintBirth founder{};
    assert(ll_blueprint_birth(sea.data(),1,&founder));
    assert(ll_tip_line_init(&line,rows,30,71038,2,LL_TIP_LINE_MUTABLE));
    auto bad=founder;bad.rules=LL_RULE_BLUEPRINT_MARKER;
    assert(!ll_tip_line_admit(&line,0,&bad));
    bad=founder;bad.seed++;
    assert(!ll_tip_line_admit(&line,0,&bad));
    bad=founder;bad.id++;
    assert(!ll_tip_line_admit(&line,0,&bad));
    assert(!line.size&&ll_tip_line_admit(&line,0,&founder));
    assert(!ll_tip_line_death(&line,0,1)&&ll_tip_line_death(&line,1,1)&&!ll_tip_line_death(&line,2,1));
    bad=founder;bad.id=2;bad.birth=2;bad.parent=1;
    assert(!ll_tip_line_admit(&line,2,&bad));
    bad=founder;bad.id=2;bad.epoch=2;bad.birth=10;
    assert(ll_tip_line_admit(&line,49,&bad));
    bad.id=3;bad.parent=1;bad.birth=50;
    assert(!ll_tip_line_admit(&line,50,&bad)&&line.size==2);
    std::puts("PASS constructed bounds, incomplete sink, wrong rule, seed, run, serial, death and era checks");
}

// Replay one direct line in small batches. Check what an observer could
// actually see then against the later transcript clipped to the same date.
void slices(const LLTipLine& full){
    World sea(ll_size());
    LLHistory h{};
    LLLifeWatch watch{};
    LLTipLife rows[Capacity]{};
    LLTipLine line{};
    LLTipLineWatch reader{&line,sea.data()};
    assert(ll_tip_line_init(&line,rows,Capacity,71013,4,LL_TIP_LINE_MUTABLE));
    assert(ll_init_rules(sea.data(),71013,110)&&ll_lives_init(sea.data(),&h,&watch,ll_tip_line_sink,&reader));
    assert(ll_tip_line_finish(&line,&h));
    auto to=[&](int target){
        while(h.tick<target){
            int batch=std::min(39,target-h.tick);
            assert(ll_lives_step(sea.data(),&h,batch,&watch,ll_tip_line_sink,&reader));
            assert(ll_tip_line_count(&line,4,h.tick)<0&&ll_tip_line_finish(&line,&h));
            assert(ll_tip_line_count(&full,1,h.tick)==h.serial);
        }
    };
    to(7816);
    assert(!h.count&&h.epoch==1&&query(line,53,h.tick).death==7816);
    to(7863);
    assert(!h.count&&h.serial==53);
    hidden(line,4,7863,79);
    to(7864);
    assert(h.count==30&&h.epoch==2&&h.serial==83);
    for(int id=54;id<=83;id++){
        auto e=query(line,id,h.tick);
        assert(e.root==id&&!e.parent&&e.key[0]==id&&e.admitted==7864&&e.epoch==2);
    }
    assert(query(line,79,h.tick).birth==7855);
    const int chain[][2]={{146,11984},{154,12465},{171,13434},{180,13997},{186,14475},
        {203,15622},{224,16841},{252,18653},{282,20684},{292,21506},{308,22497},{316,23216}};
    int parent=141;
    for(const auto& [id,tick]:chain){
        to(tick-1);
        hidden(line,4,tick-1,id);
        to(tick);
        auto e=query(line,id,tick),expected=query(full,id,tick);
        expected.run=4;
        assert(!std::memcmp(&e,&expected,sizeof e));
        assert(e.admitted==tick&&e.birth==tick&&e.parent==parent&&!e.death&&e.root==79);
        assert(e.key[0]==(id<308?79:154)&&e.key[1]==(id>146&&id<308?154:0));
        assert(e.lostKey==(id==308?79:0)&&e.halfSpread==(id==292?-1:0));
        if(id>=308)assert(e.copiedFrom[0]==79&&!e.key[1]);
        parent=id;
    }
    // Reject a mismatched result, a duplicate key or a damaged source.
    rows[308-1].halfSpread=1;hidden(line,4,h.tick,308);rows[308-1].halfSpread=0;
    rows[154-1].key[1]=79;hidden(line,4,h.tick,154);hidden(line,4,h.tick,316);
    std::puts("PASS rule 110 sea 71013 replacement and sliced projected line #146 through #316, original 79 lost");
}

void stop(std::ostream& file,const World& sea,const LLHistory& notes,unsigned seed){
    auto *ctx=sea.data();
    LLShoreHashes h{};
    assert(ll_rules(ctx)==110&&ll_shore_hashes(ctx,&h)&&!ll_social_hash(ctx));
    file<<seed<<",110,"<<notes.tick<<','<<ll_hash(ctx)<<','<<ll_tide_hash(ctx)<<",0,"
        <<h.rules<<','<<h.body<<','<<h.lights<<','<<tip_rng(ctx)<<','<<notes.epoch<<','
        <<notes.count<<','<<notes.births<<','<<notes.deaths<<','<<notes.serial<<'\n';
}

// Selected historical examples. Include every link between the introduction
// and survival of key 154, and keep the earlier split on its own branch.
void transcript(std::ostream& file,const LLTipLineEvent& p,const LLTipLineEvent& e){
    bool selected=false;
    if(e.seed==71013){
        for(int id:{44,53,54,79,103,115,119,130,141,143,146,154,171,180,186,194,203,224,252,282,292,308,316,321})
            selected|=e.id==id;
    }else if(e.seed==71001)selected=e.id==277||e.id==297;
    else selected=e.id==36||e.id==83;
    if(!selected)return;
    const char *edit=!e.parent?"founder":e.step?"spread":"inherit";
    if(e.proposal==LL_TIP_LINE_SPLIT)edit=e.rejected?"reject split":e.silent?"silent split":"split";
    if(e.proposal==LL_TIP_LINE_LOSS)edit=e.rejected?"reject loss":e.silent?"silent loss":"loss";
    file<<e.seed<<','<<e.epoch<<','<<e.admitted<<','<<e.parent<<','<<e.id<<','<<e.birth<<','<<e.death<<','
        <<edit<<','<<p.key[0]<<','<<p.key[1]<<','<<e.key[0]<<','<<e.key[1]<<','<<e.copiedFrom[0]<<','
        <<e.copiedFrom[1]<<','<<e.lostKey<<','<<e.inherited<<','<<e.step<<','<<e.halfSpread<<'\n';
}

void pilot(unsigned seed,std::ostream& stops,std::ostream& lives,std::ostream& sample){
    World sea(ll_size()),plain(ll_size());
    LLHistory notes{},control{};
    LLLifeWatch watch{};
    LLTipLife rows[Capacity]{};
    LLTipLine line{};
    LLTipLineWatch reader{&line,sea.data()};
    Scan scan(seed);
    std::vector<int> counts;
    assert(ll_tip_line_init(&line,rows,Capacity,seed,1,LL_TIP_LINE_MUTABLE));
    assert(ll_init_rules(sea.data(),seed,110)&&ll_init_rules(plain.data(),seed,110));
    ll_history_init(plain.data(),&control);
    assert(ll_lives_init(sea.data(),&notes,&watch,tip_sink,&reader));
    for(int tick=0;tick<=End;++tick){
        if(tick){
            ll_history_step(plain.data(),&control,1);
            assert(ll_lives_step(sea.data(),&notes,1,&watch,tip_sink,&reader));
        }
        assert(notes.tick==tick&&ll_tip_line_finish(&line,&notes));
        assert(sea==plain&&!std::memcmp(&notes,&control,sizeof notes));
        scan.collect(plain,control,line);
        counts.push_back(control.serial);
        if(tick==1920||tick==9600||tick==11520||tick==End)stop(stops,sea,notes,seed);
    }
    assert(ll_valid(sea.data())&&scan.moves>0);
    assert(ll_tip_line_finish(&scan.repeat,&control)&&ll_tip_line_finish(&scan.duplicate,&control));
    for(int tick=End;tick>=0;--tick)assert(ll_tip_line_count(&line,1,tick)==counts[tick]);
    assert(ll_tip_line_count(&line,2,End)<0&&ll_tip_line_count(&line,1,End+1)<0);
    hidden(line,1,End+1,1);hidden(line,1,End,0);hidden(line,1,End,notes.serial+1);
    int splits=0,silent=0,losses=0,cap=0,last=0,steps=0;
    for(int id=1;id<=notes.serial;++id){
        auto e=query(line,id),r=query(scan.repeat,id),d=query(scan.duplicate,id);
        r.run=e.run;
        assert(!std::memcmp(&e,&r,sizeof e));
        auto parent=e.parent?query(line,e.parent,e.admitted):LLTipLineEvent{};
        inheritance(e,parent);
        inheritance(d,d.parent?query(scan.duplicate,d.parent,d.admitted):LLTipLineEvent{});
        assert(e.topologyKey==d.topologyKey&&e.spreadKey==d.spreadKey&&e.count==d.count);
        assert(e.key[0]==d.key[0]&&e.key[1]==d.key[1]&&e.lostKey==d.lostKey);
        if(e.accepted&&e.proposal==LL_TIP_LINE_SPLIT)assert(d.silent&&!d.halfSpread);
        rewind(line,id,e);
        transcript(sample,parent,e);
        splits+=e.accepted&&e.proposal==LL_TIP_LINE_SPLIT;
        silent+=e.silent&&e.proposal==LL_TIP_LINE_SPLIT;
        losses+=e.accepted&&e.proposal==LL_TIP_LINE_LOSS;
        cap+=e.rejected&&e.proposal==LL_TIP_LINE_SPLIT;
        last+=e.rejected&&e.proposal==LL_TIP_LINE_LOSS;
        steps+=e.step!=0;
        lives<<seed<<','<<e.epoch<<','<<id<<','<<e.parent<<','<<e.birth<<','<<e.admitted<<','
            <<e.death<<','<<e.root<<','<<e.key[0]<<','<<e.key[1]<<','<<e.copiedFrom[0]<<','
            <<e.copiedFrom[1]<<','<<e.halfSpread<<','<<e.proposal<<','<<e.accepted<<','<<e.rejected<<','
            <<e.lostKey<<','<<e.inherited<<','<<e.step<<','<<e.topologyKey<<','<<e.spreadKey<<'\n';
    }
    using Totals=std::array<int,6>;
    Totals actual{splits,silent,losses,cap,last,steps};
    Totals expected=seed==71001?Totals{4,3,1,1,6,9}:seed==71038?Totals{6,5,0,0,8,1}:Totals{4,4,1,2,3,25};
    assert(actual==expected);
    assert(sea==plain&&!std::memcmp(&notes,&control,sizeof notes));
    std::printf("PASS rule 110 sea %u, %d steps, %d admissions, %d deaths, eras %d, slot moves %d\n",
        seed,End,notes.serial,notes.deaths,notes.epoch,scan.moves);
    std::printf("Projected study, buds %d, splits %d (%d silent), losses %d, rejected splits %d, "
        "rejected losses %d, dimension steps %d\n",notes.births,splits,silent,losses,cap,last,steps);
    if(seed==71013)slices(line);
}
}

int main(){
    fixtures();
    std::ofstream stops("Stops.csv"),lives("Lives.csv"),sample("Examples.csv");
    stops<<"seed,rules,tick,hash,tideHash,socialHash,ruleHash,bodyHash,lightHash,rng,epoch,population,births,deaths,serial\n";
    lives<<"seed,epoch,id,parent,birth,admitted,death,root,key0,key1,from0,from1,halfSpread,proposal,accepted,rejected,lost,inherited,step,topologyKey,spreadKey\n";
    sample<<"seed,epoch,admitted,parent,id,birth,death,projectedEdit,before0,before1,key0,key1,from0,from1,lost,inherited,step,halfSpread\n";
    for(auto seed:{71001u,71038u,71013u})pilot(seed,stops,lives,sample);
    stops.close();lives.close();sample.close();
    assert(stops&&lives&&sample);
    std::puts("PASS C and C++ projections, unaltered duplication, repeat, provenance, death and all earlier cursors");
}
