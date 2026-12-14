#pragma once
#include "DistrictRoutes.h"

namespace JourneyArchive
{
constexpr unsigned Seed=71014;
constexpr int Epoch=2,Founder=51,First=18500,Through=23203,Stride=320;
struct FStamp {int Tick;unsigned World,Tide;};
constexpr FStamp Checks[]={
    {18679,1896942090u,2598009444u},{20445,2462852509u,3451287295u},
    {22017,908631804u,552554427u},{22151,2490772682u,1359482424u},
    {22198,1685277817u,66173584u},{22270,1306306965u,3726853840u},
    {22334,2395640556u,1187011495u},{22364,3978030630u,1883991688u},
    {23122,3061247491u,3201469943u},{23187,2038626480u,3264848044u},
    {23203,1378572696u,3795883976u}
};

// Keys into the 9.6 presence and use tables. Verify the threshold, guest,
// position and placement against native steps before showing the map.
struct FUse
{
    int Site,Id,Birth,Tick,Piece,Maker,Start,Born,Revision;
};
constexpr FUse Credits[]={
    {3,245,17356,18679,113,167,18662,3887,14},
    {3,247,17443,18752,166,206,18732,3887,5},
    {3,247,17443,19063,115,207,19036,3887,1},
    {3,274,18978,19110,22,232,19097,3887,2},
    {3,274,18978,19157,176,203,19131,3887,2},
    {3,247,17443,19829,23,239,19813,3887,1},
    {4,286,19833,20445,182,269,20429,3887,4},
    {4,251,17568,20779,182,269,20754,3887,4},
    {4,286,19833,20902,89,228,20886,3887,3},
    {3,258,18064,20919,1,92,20903,3887,2},
    {4,312,21331,21350,182,269,21332,3887,4},
    {3,291,20180,21527,115,207,21504,3887,1},
    {3,291,20180,21601,100,247,21585,3887,1},
    {3,291,20180,21659,115,207,21640,3887,1},
    {3,291,20180,21794,115,207,21771,3887,1},
    {3,291,20180,21933,176,203,21898,3887,2},
    {3,320,21974,22001,166,206,21989,3887,5},
    {4,312,21331,22017,182,269,22001,3887,4},
    {3,320,21974,22051,115,207,22036,3887,1},
    {3,312,21331,22270,176,203,22252,3887,2},
    {3,324,22165,22334,166,206,22321,3887,5},
    {3,312,21331,22400,115,207,22361,3887,1},
    {4,325,22182,22594,50,225,22571,3887,2},
    {4,325,22182,22641,38,171,22626,3887,5},
    {3,292,20217,22789,115,207,22778,3887,1},
    {3,295,20269,22833,1,92,22815,3887,2},
    {3,295,20269,23144,166,206,23124,3887,5},
    {4,324,22165,23187,50,225,23178,3887,2}
};

struct FRecording
{
    LumePlaces::FBook Book{Seed,Epoch,Founder,First,Through};
    LumeDistrict::FArchive Evidence{Seed,Epoch,{{3,18679,{1463.7804f,353.706787f}},
                                               {4,20445,{1591.83997f,532.197144f}}},{}};
    std::unique_ptr<LLPicture> Frame=std::make_unique<LLPicture>();
    std::unique_ptr<LLRenewalTick> Step=std::make_unique<LLRenewalTick>();
    std::vector<unsigned char> State;
    std::vector<std::vector<unsigned char>> Stamps;
    int Checked=0;

    bool Begin()
    {
        if(!State.empty())return false;
        State.resize(ll_size());
        return ll_init_rules(State.data(),Seed,LL_RULE_WILD)!=0;
    }
    bool Observe(const FUse& Key) const
    {
        if(Key.Piece<1||Key.Piece>Frame->materials.count||Key.Tick!=Frame->tick)return false;
        const auto& P=Frame->materials.pieces[Key.Piece-1];
        const auto& Pin=Evidence.Centres[Key.Site-3].Pin;
        const auto It=Book.Tracks.find(Key.Id);
        if(It==Book.Tracks.end()||It->second.Last()!=Key.Tick||It->second.Birth!=Key.Birth||
           Pin.Squared(It->second.At(Key.Tick))>96*96||Pin.Squared({P.x,P.y})>96*96||
           P.born!=Key.Born||P.revision!=Key.Revision||P.maker!=Key.Maker||P.owner)return false;
        for(int I=0;I<Step->shades;++I){
            const auto& G=Step->shade[I];
            if(G.guest&&G.qualified&&G.accumulated>=.056f&&G.user==Key.Id&&G.birth==Key.Birth&&
               G.reed.slot==Key.Piece&&G.reed.born==Key.Born&&G.revision==Key.Revision&&
               G.maker==Key.Maker)return true;
        }
        return false;
    }
    // Batch the reconstruction on the game thread. The original host and
    // its rewind history remain paused and can be restored at any batch.
    bool Advance()
    {
        if(State.empty()||Book.Ready)return false;
        auto* Data=State.data();
        if(ll_tick(Data)<First-1){
            ll_step(Data,std::min(96,First-1-ll_tick(Data)));
            return true;
        }
        const int End=std::min(Through,ll_tick(Data)+64);
        while(ll_tick(Data)<End){
            if(!ll_renewal_step(Data,Step.get()))return false;
            const int T=ll_tick(Data);
            const auto& S=Step->scope;
            if(!S.complete||S.version!=LL_RENEWAL_ABI||S.rules!=LL_RULE_WILD||S.seed!=Seed||
               S.epoch!=Epoch||S.tick!=T||Step->shades<0||Step->shades>256)return false;
            ll_view(Data,Frame.get());
            if(!Book.Observe(*Frame))return false;
            if((T-First)%Stride==0)Stamps.push_back(State);
            if(Checks[Checked].Tick==T){
                const auto& Mark=Checks[Checked++];
                if(ll_hash(Data)!=Mark.World||ll_tide_hash(Data)!=Mark.Tide||ll_social_hash(Data))return false;
            }
            while(Evidence.Guests.size()<std::size(Credits)){
                const auto& Key=Credits[Evidence.Guests.size()];
                if(Key.Tick!=T)break;
                if(!Observe(Key))return false;
                Evidence.Guests.push_back({Key.Site,Key.Id,Key.Birth,T,Key.Piece,Key.Maker,Key.Start});
            }
        }
        return End<Through||(Checked==int(std::size(Checks))&&
            Evidence.Guests.size()==std::size(Credits)&&ll_valid(Data)&&Book.Finish());
    }
    bool Restore(void* Dest,int Tick) const
    {
        if(!Dest||!Book.Ready||Tick<First||Tick>Through)return false;
        const auto& Copy=Stamps[(Tick-First)/Stride];
        std::memcpy(Dest,Copy.data(),Copy.size());
        ll_step(Dest,Tick-ll_tick(Dest));
        return ll_tick(Dest)==Tick;
    }
};
}
