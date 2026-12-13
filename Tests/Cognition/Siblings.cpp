#include "../../Source/Lumenlife/SiblingComparison.h"
#include "LumeLives.h"
#include "LumeSocial.h"
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#ifdef NDEBUG
#error Enable assertions for this test
#endif

struct Row {
    int Id,Parent,Era,Entered,Birth,Death;
    float Gene[6];
};
using Ledger=std::vector<Row>;
using Context=std::vector<unsigned char>;
using LumeSiblings::FGroup;

static int collect(void* user,int tick,int id,const LLEntry* e){
    auto& rows=*static_cast<Ledger*>(user);
    if(!e){
        auto& r=rows.at(id-1);
        assert(!r.Death);r.Death=tick;return 1;
    }
    assert(id==int(rows.size())+1);
    Row r{id,e->parent,e->epoch,tick,e->birth};
    std::copy_n(e->gene,6,r.Gene);
    rows.push_back(r);
    return 1;
}
static LLPicture picture;
static int fixtures(const char* filename,unsigned seed,bool social,int end){
    Context world(ll_size()),reference(ll_size());
    auto start=[&](Context& c){
        if(social)ll_init_social(c.data(),seed);else ll_init_wild(c.data(),seed);
    };
    start(world);start(reference);
    Ledger rows;LLHistory history{};LLLifeWatch watch{};
    assert(ll_lives_init(world.data(),&history,&watch,collect,&rows));
    std::vector<Context> stamps;
    for(int t=0;t<=end;t+=160){
        stamps.push_back(world);
        if(t<end)assert(ll_lives_step(world.data(),&history,std::min(160,end-t),&watch,collect,&rows));
    }
    ll_step(reference.data(),end);
    assert(world==reference);
    std::ifstream file(filename);assert(file);
    std::string line;std::getline(file,line);
    int tested=0;
    while(std::getline(file,line)){
        std::istringstream fields(line);
        std::vector<std::string> x;
        for(std::string v;std::getline(fields,v,',');)x.push_back(v);
        if(std::stoul(x.at(1))!=seed||std::stoi(x.at(2))!=int(social))continue;
        int tick=std::stoi(x.at(3)),id=std::stoi(x.at(5));
        FGroup g;
        assert(g.Build(rows.data(),int(rows.size()),id,tick,seed,true,social));
        assert(g.Era==std::stoi(x.at(4))&&g.Parent==std::stoi(x.at(6)));
        Context copy=stamps.at(tick/160);
        ll_step(copy.data(),tick%160);ll_view(copy.data(),&picture);
        g.Observe(picture,social);
        const auto& m=g.Members.front();
        assert(m.Id==id&&m.Entered==std::stoi(x.at(9))&&m.Birth==std::stoi(x.at(10)));
        assert(m.Death==std::stoi(x.at(11))&&m.Children==std::stoi(x.at(12)));
        assert(std::abs(m.Step()-std::stod(x.at(16)))<1e-7&&std::abs(m.CopyChance()-std::stod(x.at(17)))<1e-7);
        assert(m.Observed==(!x.at(18).empty()));
        if(m.Observed)assert(m.Decisions==std::stoi(x.at(18))&&m.Lessons==std::stoi(x.at(19)));
        assert(m.HasTurn()==(!x.at(23).empty()));
        if(m.HasTurn())assert(std::abs(m.Preference-std::stod(x.at(24)))<1e-7);
        if(tick==4548)assert(!g.InRecording(4800,9600));
        assert(g.InRecording(tick,tick)&&!g.InRecording(0,tick-1));
        int peers=0;
        for(const auto& r:rows){
            if(r.Id==id||!r.Parent||r.Parent!=g.Parent||r.Entered>tick||r.Era!=g.Era)continue;
            assert(g.Members.at(++peers).Id==r.Id);
        }
        assert(peers+1==int(g.Members.size()));
        if(id==104&&tick==9600){
            assert(peers==2&&g.Pages(2)==1&&g.Pages(1)==2);
            assert(g.Members[1].Id==115&&g.Members[1].Lessons==7&&g.Members[1].Decisions==113);
            assert(g.Members[2].Id==119&&g.Members[2].Lessons==0&&g.Members[2].Observed);
            std::swap(picture.actors[0],picture.actors[picture.count-1]);
            assert(g.Observe(picture,false)&&m.Observed&&m.Lessons==3);
            assert(!g.Observe(picture,true)&&!m.Observed);
            picture.wild=0;assert(!g.Observe(picture,false));picture.wild=1;
            for(auto& a:picture.actors)if(a.id==104){
                ++a.birthTick;assert(g.Observe(picture,false)&&!m.Observed);--a.birthTick;
                ++a.children;assert(g.Observe(picture,false)&&!m.Observed);--a.children;
                assert(g.Observe(picture,false)&&m.HasTurn()&&m.Command==a.motor[0]);
                break;
            }
            ++picture.seed;assert(!g.Observe(picture,false));--picture.seed;
            --picture.tick;assert(!g.Observe(picture,false));++picture.tick;
            ++picture.epoch;assert(!g.Observe(picture,false));
            assert(!g.Build(rows.data(),int(rows.size()),104,8150,seed,true,false));
            assert(g.Build(rows.data(),int(rows.size()),104,8922,seed,true,false)&&g.Members.size()==1);
            assert(g.Build(rows.data(),int(rows.size()),104,8923,seed,true,false)&&g.Members.size()==2);
            assert(!g.Members[1].Observed);
        }
        ++tested;
    }
    assert(world==reference);
    if(seed==709){
        // Longest rewind between adjacent ten-second checkpoints. Include
        // the copy, native stepping and shared picture in this separate timing.
        std::vector<double> samples;
        FGroup prior;
        assert(prior.Build(rows.data(),int(rows.size()),social?68:104,9599,seed,true,social));
        for(int i=0;i<20;i++){
            auto begin=std::chrono::steady_clock::now();
            Context earlier=stamps.at(9440/160);
            ll_step(earlier.data(),159);
            ll_view(earlier.data(),&picture);
            assert(prior.Observe(picture,social)&&prior.Members[0].Observed);
            samples.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count());
            ll_step(earlier.data(),1);
            assert(earlier==world);
        }
        std::sort(samples.begin(),samples.end());
        std::printf("PASS 709 social=%d, 159-tick copy and observation p95 %.3f ms\n",int(social),samples[18]);
    }
    ll_step(world.data(),160);ll_step(reference.data(),160);assert(world==reference);
    return tested;
}
int main(int argc,char** argv){
    assert(argc==2);
    int n=fixtures(argv[1],709,false,9600)+fixtures(argv[1],709,true,9600)+fixtures(argv[1],70020,false,11520);
    assert(n==42);
    FGroup g;
    {
        Context classic(ll_size());
        Ledger book;LLHistory h{};LLLifeWatch watch{};
        ll_init_shore(classic.data(),306);
        assert(ll_lives_init(classic.data(),&h,&watch,collect,&book));
        assert(ll_lives_step(classic.data(),&h,11520,&watch,collect,&book));
        ll_view(classic.data(),&picture);
        assert(ll_hash(classic.data())==1634034152u);
        assert(g.Build(book.data(),int(book.size()),48,11520,306,false,false));
        assert(g.Parent==28&&g.Members[0].Death==6178&&g.Observe(picture,false)&&!g.Members[0].Observed);
        assert(g.Build(book.data(),int(book.size()),picture.actors[0].id,11520,306,false,false));
        assert(g.Observe(picture,false)&&g.Members[0].Observed);
    }
    Ledger rows(150000);
    for(int i=0;i<int(rows.size());i++)rows[i]={i+1,i<3?0:i-2,1,i,i,0};
    rows[4].Parent=1;rows[5].Parent=1;
    rows[8].Parent=1;rows[8].Era=2;
    assert(!g.Build<Row>(nullptr,0,1,0,306,false,false));
    assert(g.Build(rows.data(),int(rows.size()),1,150000,306,false,false)&&g.Members.size()==1);
    assert(g.Build(rows.data(),int(rows.size()),5,150000,306,false,false)&&g.Members.size()==3);
    assert(g.Members[1].Id==4&&g.Members[2].Id==6);
    rows[8].Era=1;rows[8].Parent=6;
    std::vector<double> timings;
    for(int i=0;i<100;i++){
        auto begin=std::chrono::steady_clock::now();
        assert(g.Build(rows.data(),int(rows.size()),5,150000,306,false,false));
        assert(g.Members.size()==3&&g.Members[0].Children==1);
        timings.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count());
    }
    std::sort(timings.begin(),timings.end());
    std::printf("PASS %d family fixtures, visibility, stream identity and exact continuation. 150000 rows p95 %.3f ms\n",n,timings[94]);
}
