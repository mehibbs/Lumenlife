// Headless checks for the disposable crossing projector.
#include "Standalone.h"
#include "../../Source/Lumenlife/LumeClock.cpp"
#include "../../Source/Lumenlife/LifeLedger.cpp"
#include "../../Source/Lumenlife/LessonMemory.cpp"
#include "../../Source/Lumenlife/SiteMemory.cpp"
#include <limits>

struct FCrossingSession
{
    static void Show(FLumeClock& Projector,const TArray<uint8>& Snapshot)
    {
        const int Tick=ll_tick(Snapshot.GetData());
        Projector.Active=Snapshot;
        Projector.At=Tick;
        Projector.LastTick=INDEX_NONE;
        Projector.Render();
        assert(Projector.Frame.Tick==Tick&&Projector.Frame.Rules==ll_rules(Snapshot.GetData()));
        assert(Projector.Sample().tick==Tick&&Projector.Frame.Time==Tick/16.f);
        assert(Projector.Frame.Height.Num()==181*118&&Projector.Frame.Epoch==Projector.Sample().epoch);
        assert(Projector.Active==Snapshot&&Projector.Rewind.IsEmpty()&&Projector.Reel.IsEmpty());
        assert(!Projector.Next&&Projector.LookAhead.IsEmpty()&&Projector.Ledger.Num()==0);
        assert(!Projector.CanResume()&&Projector.Export().IsEmpty()&&Projector.Export(true).IsEmpty());
        assert(Projector.Library().IsEmpty()&&!Projector.ResumeLatest());
        Projector.Seek(Tick+10);
        assert(Projector.Cursor()==Tick&&Projector.Oldest()==Tick&&Projector.Active==Snapshot);
    }
};

namespace
{
    void OriginalRule()
    {
        FLumeClock Player,Projector;
        assert(Player.ResetRules(709,LL_RULE_WORKING_SHORE_V1));
        Player.Seek(161);Player.Render();
        const auto Run=Player.Ledger.RunId();
        TArray<uint8> Live,Before,Check;
        assert(Player.CopyShore(Live)&&Player.CopyShoreAt(160,Before));
        for(uint32 Rule:{LL_RULE_FOOTING,LL_RULE_FOOTING_FLOW}){
            assert(!Player.ResetRules(709,Rule)&&!Player.ResetStudy(709,Rule));
        }
        assert(!Player.ResetStudy(709,LL_RULE_WORKING_SHORE_V1));
        assert(Projector.ResetStudy(709,LL_RULE_WORKING_SHORE_V1));
        assert(Projector.Frame.Height==Player.Frame.Height);
        FCrossingSession::Show(Projector,Before);
        FCrossingSession::Show(Projector,Live);
        assert(Projector.StateHash()==Player.StateHash()&&Projector.TideHash()==Player.TideHash());
        assert(!Projector.ResetRules(709,LL_RULE_WORKING_SHORE_V1));
        FCrossingSession::Show(Projector,Before);
        assert(Player.CopyShore(Check)&&Check==Live&&Player.Cursor()==161&&Player.Ledger.RunId()==Run);
        assert(!FS::exists(*FPaths::ProjectSavedDir()));
        std::puts("PASS rule 100 archive held at 160, 161, 160, no saves, independent live state");
    }

    void Samples()
    {
        // Constructed boundary cases for the reader, independent of the study.
        auto Step=MakeUnique<LLFootingTick>();
        auto Shore=MakeUnique<LLShoreTick>();
        Step->scope={LL_FOOTING_ABI,LL_RULE_FOOTING,709,1,4608,1};
        Shore->scope={LL_SHORE_ABI,LL_RULE_FOOTING,709,1,4608,1};
        Step->level=169;Step->count=2;Step->pieces=3;
        auto& A=Step->actor[1];
        A.id=27;A.birth=-8;A.pairs=2;A.heldPair=1;A.held={3,3600};
        A.x0=494;A.x1=496;A.y0=A.y1=488;A.radius=10;A.dry=.5f;
        A.energy0=33;A.cost=.125f;A.energy1=A.energy0-A.cost;
        A.weight=264;A.support=.5f;A.contact=.25f;A.edge=.5f;A.relief=.0625f;A.slip=.5f;
        A.baseSpeed=32;A.speed=34;A.wear=.000009f;
        A.foot[2]={490,500,.25f,132,1,2};
        A.foot[3]={490,476,.25f,0,0,0};
        for(int I=0;I<3;++I){
            auto& B=Step->bearing[I];
            B.reed={I+1,I==2?3600:0};B.pose={490.f+30*I,500,0};
            B.half=16;B.width=8;B.wet=.5f;
        }
        auto& P=Step->bearing[0];
        auto& Q=Step->bearing[1];
        P.links[0]=P.peer=2;Q.links[0]=Q.peer=1;
        P.joined=Q.joined=4550;P.strength=Q.strength=.5f;
        P.demand=P.wearDemand=132;P.wear=A.wear;
        auto& Held=Step->bearing[2];
        Held.owner=A.id;Held.grabTick=4577;
        FFootingSample S;
        auto Read=[&](){return FLumeClock::ReadFootingSample(*Step,*Shore,27,-8,S);};
        int Rejected=0;
        auto Reject=[&](){
            S.Scope.complete=S.Actor.id=S.Pieces=S.Level=1;S.bMasked=true;
            assert(!Read()&&!S.Scope.complete&&!S.Actor.id&&!S.Level&&!S.Pieces&&!S.bMasked);
            ++Rejected;
        };
        assert(Read()&&S.Scope.tick==4608&&S.Level==169&&S.Pieces==3&&!S.bMasked);
        assert(S.Actor.id==27&&S.Actor.birth==-8&&S.Actor.held.slot==3&&S.Actor.heldPair==1);
        assert(S.Actor.foot[2].piece==1&&S.Actor.foot[2].peer==2&&S.Actor.foot[2].load==132);
        assert(!S.Actor.shadeKnown&&S.Actor.cost==A.cost&&S.Actor.energy1==A.energy1);
        A.shadeKnown=1;
        assert(Read()&&S.Actor.shadeKnown&&!S.Actor.shade);
        A.shade=.01f;
        assert(Read()&&S.Actor.shade==A.shade&&S.Actor.wear==P.wear);
        for(uint32 Rule:{LL_RULE_WORKING_SHORE_V1,LL_RULE_FLOW,LL_RULE_FLOW_CURRENT}){
            Step->scope.rules=Shore->scope.rules=Rule;
            Reject();
        }
        Step->scope.rules=Shore->scope.rules=LL_RULE_FOOTING_FLOW;
        ++Shore->scope.version;Reject();--Shore->scope.version;
        ++Step->scope.version;Reject();--Step->scope.version;
        ++Shore->scope.epoch;Reject();--Shore->scope.epoch;
        ++Shore->scope.tick;Reject();--Shore->scope.tick;
        ++Shore->scope.seed;Reject();--Shore->scope.seed;
        ++Shore->scope.rules;Reject();--Shore->scope.rules;
        Step->scope.complete=0;Reject();Step->scope.complete=1;
        Shore->scope.complete=0;Reject();Shore->scope.complete=1;
        Step->count=257;Reject();Step->count=1;Reject();Step->count=2;
        Step->pieces=193;Reject();Step->pieces=3;
        Step->level=257;Reject();Step->level=169;
        Step->masked=2;Reject();Step->masked=0;
        Step->actor[0]=A;Reject();Step->actor[0]={};
        ++A.birth;Reject();--A.birth;
        ++Held.owner;Reject();--Held.owner;
        ++Held.reed.born;Reject();--Held.reed.born;
        A.heldPair=2;Reject();A.heldPair=1;
        Q.owner=27;Reject();Q.owner=0;
        Q.links[0]=0;Reject();Q.links[0]=1;
        Q.links[1]=1;Reject();Q.links[1]=0;
        P.peer=3;Reject();P.peer=2;
        ++Q.reed.slot;Reject();--Q.reed.slot;
        P.joined=4609;Reject();P.joined=4550;
        Q.wear0=1;Reject();Q.wear0=0;
        A.foot[2].peer=4;Reject();A.foot[2].peer=2;
        A.foot[2].piece=-1;Reject();A.foot[2].piece=1;
        A.foot[2].load=0;Reject();A.foot[2].load=132;
        A.contact=.5f;Reject();A.contact=.25f;
        A.cost=std::numeric_limits<float>::quiet_NaN();Reject();A.cost=.125f;
        Step->masked=1;
        A.wear=P.wear=P.wearDemand=A.relief=0;A.speed=A.baseSpeed;
        assert(Read()&&S.Scope.rules==LL_RULE_FOOTING_FLOW&&S.bMasked&&S.Actor.contact==.25f);
        assert(!S.Actor.relief&&!S.Actor.wear&&P.demand==132&&S.Actor.foot[2].load==132);
        A.died=1;A.energy1=-.1f;
        assert(Read()&&S.Actor.died&&S.Actor.energy1==A.energy1&&S.Actor.x1==A.x1);
        Step->masked=Step->pieces=0;
        A={};A.id=27;A.birth=-8;A.pairs=2;A.radius=10;A.x0=A.x1=494;A.y0=A.y1=488;
        assert(Read()&&!S.Actor.contact&&!S.Actor.held.slot&&!S.Actor.died&&!S.bMasked&&!S.Pieces);
        std::printf("PASS synthetic support, held reed, paired ticks, shade, omission, death, %d rejections, %zu bytes/sample\n",Rejected,sizeof S);
    }
}

int main()
{
    FCommandLine::Flags="-LumeProof";
    OriginalRule();
    Samples();
}
