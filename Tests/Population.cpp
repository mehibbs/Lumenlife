// Compare the same change series the UI consumes with a direct observation of
// every completed native tick. Link against LumenCore.lib.
#include "../Source/Lumenlife/PopulationSeries.h"
#include "../Source/ThirdParty/Lumen/LumeHistory.h"
#include "../Source/ThirdParty/Lumen/LumenCore.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <memory>
#include <numeric>

namespace
{
    struct FRecord
    {
        int Id,Parent,Root,Era,Gen,Entered,Death,Values[5];
    };

    int Read(const FRecord& Row,int Trait){return Row.Values[Trait];}
    using LumePopulation::FSeries;

    void Replay(unsigned Seed,bool Wild,int End,int Root,unsigned Expected,unsigned Tide)
    {
        auto History=std::make_unique<LLHistory>();
        auto Picture=std::make_unique<LLPicture>();
        std::vector<unsigned char> Memory(ll_size());
        void* Context=Memory.data();
        if(Wild)ll_init_wild(Context,Seed);else ll_init_shore(Context,Seed);
        ll_history_init(Context,History.get());

        std::vector<FRecord> Rows;
        std::vector<int> Counts,Members;
        int Births=0,Deaths=0,Epochs=0;
        for(int Tick=0;Tick<=End;++Tick)
        {
            const int First=History->total;
            if(Tick)ll_history_step(Context,History.get(),1);
            int InLine=0;
            for(int I=0;I<History->count;++I)if(History->people[I].root==Root)++InLine;
            Counts.push_back(History->count);
            Members.push_back(InLine);
            if(History->births==Births && History->deaths==Deaths && History->epoch==Epochs)continue;
            Births=History->births;Deaths=History->deaths;Epochs=History->epoch;
            assert(History->total-First<=LL_HISTORY_CAP);
            for(int I=First;I<History->total;++I)
            {
                const auto& Event=History->events[I%LL_HISTORY_CAP];
                if(Event.type==LL_DIED)Rows.at(Event.a-1).Death=Tick;
            }
            ll_view(Context,Picture.get());
            const int Previous=int(Rows.size());
            Rows.resize(History->serial);
            for(int I=0;I<Picture->count;++I)
            {
                const auto& Body=Picture->actors[I];
                if(Body.id<=Previous)continue;
                FRecord& Row=Rows.at(Body.id-1);
                Row={Body.id,Body.parent,History->people[I].root,History->epoch,Body.gen,Tick,0,{}};
                const float Extra[]={Body.fang,Body.plate,Body.veil,Body.burst,Body.rot};
                for(int T=0;T<5;++T)Row.Values[T]=int(std::nearbyint(100.f*(Wild?Extra[T]:Body.gene[T])));
            }
        }
        assert(ll_hash(Context)==Expected && ll_tide_hash(Context)==Tide);
        FSeries Data;
        Data.Build(Rows,End,Root,Read);
        assert(Data.Peak==History->peakPopulation && Data.PeakTick==History->peakTick);
        assert(Data.Births==Births && Data.Deaths==Deaths && Data.Alive==History->count);
        assert(Data.Alive+Deaths==int(Rows.size()) && int(Data.Lines.size())+Births==int(Rows.size()));
        int Sum=0;
        for(const auto& Line:Data.Lines)Sum+=Line.Alive;
        assert(Sum==Data.Alive);
        for(int T=0;T<5;++T)
        {
            assert(std::accumulate(Data.Bins[T].begin(),Data.Bins[T].end(),0)==Data.Alive);
            for(int B=0;B<10;++B)
            {
                int Matches=0;
                for(const auto& R:Rows)if(!R.Death && Read(R,T)>=Data.Low(B) && Read(R,T)<=Data.High(B))++Matches;
                assert(Data.Bins[T][B]==Matches);
            }
        }
        for(int Tick=0;Tick<=End;++Tick)
        {
            const auto& A=Data.At(Tick);
            assert(A.Alive==Counts[Tick] && A.InLine==Members[Tick]);
        }
        if(Seed==709)
        {
            assert(Data.At(4549).Births==1 && Data.At(4549).Deaths==1 && Data.At(4549).Alive==15);
            assert(Data.Bins[1][9]==4 && Data.Alive==38 && Data.LivingLines==5 && Data.At(End).InLine==18);
            assert(Data.Peak==41 && Data.PeakTick==8933);
            assert(Data.PopulationStep()==10 && Data.TimeStep(10)==960);
        }
        if(Seed==70020)
        {
            assert(Data.FirstEmpty==7882 && Data.At(7929).Alive==0 && Data.At(7930).Founders==30);
            assert(Data.At(End).InLine==0);
            const auto Thin=Data.Columns(1);
            for(int Tick:{7882,7930})assert(std::find(Thin.begin(),Thin.end(),Data.IndexAt(Tick))!=Thin.end());
            Data.Build(Rows,7929,54,Read);
            assert(Data.Root!=54 && Data.Alive==0 && Data.Lines.size()==30);
        }
        for(int Tick=0;Tick<=End;Tick+=113)
        {
            Data.Build(Rows,Tick,Root,Read);
            assert(Data.Alive==Counts[Tick] && Data.At(Tick).InLine==Members[Tick]);
            assert(Data.Changes.back().Tick<=Tick);
            assert(Data.Peak==*std::max_element(Counts.begin(),Counts.begin()+Tick+1));
        }
    }

    void Stress(int Size)
    {
        std::vector<FRecord> Rows;
        Rows.reserve(Size);
        for(int I=0;I<Size;++I)
            Rows.push_back({I+1,I,1,1,I+1,I*2,I*2+13,{0,9,10,99,100}});
        FSeries Data;
        Data.Build(Rows,(Size-1)*2,1,Read);
        assert(Data.Alive==7 && Data.Peak==7 && Data.PeakTick==12 && Data.Highest==Size);
        assert(Data.Bins[0][0]==7 && Data.Bins[1][0]==7 && Data.Bins[2][1]==7 && Data.Bins[4][9]==7);
        const auto Thin=Data.Columns(1280);
        assert(Thin.front()==0 && Thin.back()==int(Data.Changes.size())-1 && Thin.size()<=6*1281);
        assert(std::is_sorted(Thin.begin(),Thin.end()));
    }
}

int main()
{
    Replay(709,true,9600,8,3312381551u,3506400662u);
    Replay(70020,true,11520,7,2188438695u,2829674421u);
    Replay(71044,true,40789,5,3294524006u,2207751145u);
    Replay(306,false,11520,28,1634034152u,0);
    Stress(8193);Stress(150000);Stress(1000000);
    FSeries Axis;
    Axis.Through=0;
    assert(Axis.TimeStep(10)>0 && Axis.PopulationStep()>0);
    Axis.Through=7*24*3600*16;
    assert(Axis.TimeStep(10)==86400*16);
    Axis.Through=2000000000;
    assert(Axis.TimeStep(1)==Axis.Through && int64_t(Axis.TimeStep(10))*10>=Axis.Through);
    std::puts("PASS population and founder totals at every tick, peak, extinction, trait filters, history cutoffs and million-row chart");
}
