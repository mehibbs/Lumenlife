#include "../../Bridge/Core/tip_line.h"
#include "../../Source/ThirdParty/Lumen/LumenCore.h"
#include "../../Source/ThirdParty/Lumen/LumeSocial.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <vector>

extern "C" unsigned tip_rng(const void *);
extern "C" int tip_sink(void *,int,int,const LLEntry *);
static_assert(sizeof(LLTipLife)==32);

namespace {
constexpr int End=28800,Capacity=512;
using World=std::vector<unsigned char>;

void stop(std::ostream& file,const World& sea,const LLHistory& notes,unsigned seed){
    auto *ctx=sea.data();
    LLShoreHashes h{};
    assert(ll_rules(ctx)==110&&ll_shore_hashes(ctx,&h)&&!ll_social_hash(ctx));
    file<<seed<<",110,"<<notes.tick<<','<<ll_hash(ctx)<<','<<ll_tide_hash(ctx)<<",0,"
        <<h.rules<<','<<h.body<<','<<h.lights<<','<<tip_rng(ctx)<<','<<notes.epoch<<','
        <<notes.count<<','<<notes.births<<','<<notes.deaths<<','<<notes.serial<<'\n';
}

void pilot(unsigned seed,std::ostream& stops,std::ostream& lives){
    World sea(ll_size()),plain(ll_size());
    LLHistory notes{},control{};
    LLLifeWatch watch{};
    LLTipLife rows[Capacity]{};
    LLTipLine line{};
    LLTipLineWatch reader{&line,sea.data()};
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
        if(tick==1920||tick==9600||tick==11520||tick==End)stop(stops,sea,notes,seed);
    }
    assert(ll_valid(sea.data())&&ll_tip_line_count(&line,1,End)==notes.serial);
    std::printf("PASS rule 110 sea %u, %d ticks, %d admissions, %d deaths, %d eras\n",
        seed,End,notes.serial,notes.deaths,notes.epoch);
    for(int id=1;id<=notes.serial;++id){
        LLTipLineEvent e{};
        assert(ll_tip_line_query(&line,1,End,id,&e));
        lives<<seed<<','<<e.epoch<<','<<id<<','<<e.parent<<','<<e.birth<<','<<e.admitted<<','
            <<e.death<<','<<e.root<<','<<e.key[0]<<','<<e.key[1]<<','<<e.copiedFrom[0]<<','
            <<e.copiedFrom[1]<<','<<e.halfSpread<<','<<e.proposal<<','<<e.accepted<<','<<e.rejected<<','
            <<e.lostKey<<','<<e.inherited<<','<<e.step<<','<<e.topologyKey<<','<<e.spreadKey<<'\n';
        if(e.proposal||e.step)std::printf("Projected %u era %d tick %d #%d -> #%d, %s%s, keys %d/%d, lost %d, spread %d -> %d\n",
            seed,e.epoch,e.admitted,e.parent,id,e.rejected?"reject ":"",
            e.proposal==LL_TIP_LINE_SPLIT?"split":e.proposal==LL_TIP_LINE_LOSS?"loss":"step",
            e.key[0],e.key[1],e.lostKey,e.inherited,e.halfSpread);
    }
}
}

int main(){
    std::ofstream stops("Stops.csv"),lives("Lives.csv");
    stops<<"seed,rules,tick,hash,tideHash,socialHash,ruleHash,bodyHash,lightHash,rng,epoch,population,births,deaths,serial\n";
    lives<<"seed,epoch,id,parent,birth,admitted,death,root,key0,key1,from0,from1,halfSpread,proposal,accepted,rejected,lost,inherited,step,topologyKey,spreadKey\n";
    for(auto seed:{71001u,71038u,71013u})pilot(seed,stops,lives);
    stops.close();lives.close();
    assert(stops&&lives);
}
