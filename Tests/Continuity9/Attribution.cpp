// Compare the public observer against an independent record from mat_bind
// in the isolated development census. Never inspect simulation-private data
// from the display code. Run once per seed and rule, in the census folder.
#include "../../Source/Lumenlife/PlaceEvents.h"
#include "LumeSocial.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <memory>
#ifdef NDEBUG
#error Assertions required
#endif

struct FRepair
{
    int Tick,Epoch,Id,Piece,Born,Revision,Peer;
};
int main(int argc,char** argv)
{
    assert(argc==3);
    const int Seed=std::atoi(argv[1]),Social=std::atoi(argv[2]);
    assert(Seed>=71001&&Seed<=71048&&(Social==0||Social==1));
    char Filename[80],Line[1024];
    sprintf_s(Filename,sizeof Filename,"joins-%d-%d-usual.csv",Seed,Social);
    FILE* Input=nullptr;
    assert(!fopen_s(&Input,Filename,"r")&&std::fgets(Line,sizeof Line,Input));
    std::vector<FRepair> Truth;
    while(std::fgets(Line,sizeof Line,Input)){
        FRepair T{};
        int Repair=0;
        assert(sscanf_s(Line,"%d,%d,%d,%d,%d,%d,%d,%*d,%*d,%d",
            &T.Tick,&T.Epoch,&T.Id,&T.Piece,&T.Born,&T.Revision,&T.Peer,&Repair)==8);
        if(Repair)Truth.push_back(T);
    }
    assert(!std::ferror(Input)&&!std::fclose(Input));
    std::vector<unsigned char> State(ll_size());
    if(Social)ll_init_social(State.data(),Seed);else ll_init_wild(State.data(),Seed);
    auto Frame=std::make_unique<LLPicture>();
    LumePlaces::FEvents Events;
    int Attributed=0,Placements=0,Deaths=0,First=1,Epoch=1;
    for(int Tick=1;Tick<=28800;Tick++){
        ll_step(State.data(),1);ll_view(State.data(),Frame.get());
        if(Frame->epoch!=Epoch){
            Epoch=Frame->epoch;
            assert(Frame->count==30);
            First=Frame->actors[0].id;
            for(int I=1;I<30;I++)First=std::min(First,Frame->actors[I].id);
            Events={};
        }
        const auto Before=Events.Moves.size(),Previous=Events.Deaths.size();
        Events.Observe(*Frame,First);
        assert(Events.Complete);
        for(size_t I=Before;I<Events.Moves.size();I++){
            const auto& M=Events.Moves[I];
            ++Placements;
            assert(M.Tick==Tick&&M.Id>=First);
            if(!M.Partner)continue;
            const auto Match=std::find_if(Truth.begin(),Truth.end(),[&](const FRepair& T){
                return T.Tick==Tick&&T.Epoch==Epoch&&T.Id==M.Id&&T.Piece==M.Piece&&
                    T.Born==M.Born&&T.Revision==M.Revision&&T.Peer==M.Partner;
            });
            assert(Match!=Truth.end());
            ++Attributed;
        }
        Deaths+=int(Events.Deaths.size()-Previous);
        assert(Deaths==Frame->deaths&&Placements==Frame->materials.placements);
        if(Tick%4800==0)Events={};
    }
    assert(Truth.size()==size_t(Frame->materials.repairs)&&ll_valid(State.data()));
    std::printf("%d,%d,%u,%u,%u,%d,%d,%zu,%d\n",Seed,Social,ll_hash(State.data()),ll_tide_hash(State.data()),
        ll_social_hash(State.data()),Placements,Deaths,Truth.size(),Attributed);
}
