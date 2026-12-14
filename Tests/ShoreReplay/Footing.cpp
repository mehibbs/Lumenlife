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

    void CheckActor(FLumeClock& Projector,const TArray<uint8>& World,const FFootingSample& S)
    {
        FCrossingSession::Show(Projector,World);
        const auto& A=S.Actor;
        assert(Projector.Frame.Tick==S.Scope.tick&&Projector.Frame.Rules==S.Scope.rules);
        const auto* B=Projector.Frame.Bodies.FindByPredicate([&](const auto& Body){return Body.Id==A.id;});
        if(A.died)assert(!B);
        else{
            assert(B&&B->Birth==A.birth&&B->Energy==A.energy1&&B->bHasShoreBody);
            assert(B->Position.X==10*A.x1&&B->Position.Y==10*A.y1&&B->ShoreBody.scope.tick==S.Scope.tick);
        }
    }

    void PairedProjection(uint32 Rule)
    {
        FLumeClock Projector;
        TArray<uint8> World,Plain,Other,Map;
        World.SetNumZeroed(ll_size());Map.SetNumZeroed(181*118);
        assert(ll_init_rules(World.GetData(),709,Rule)&&Projector.ResetStudy(709,Rule));
        ll_map(World.GetData(),Map.GetData());
        assert(Projector.Frame.Height==Map&&!Projector.IsWorkingShore());
        ll_step(World.GetData(),3450);
        Plain=World;
        auto Step=MakeUnique<LLFootingTick>();
        auto Shore=MakeUnique<LLShoreTick>();
        auto Mask=MakeUnique<LLFootingTick>();
        auto Paired=MakeUnique<LLShoreTick>();
        LLFootingOmit Omit{};
        int Deaths=0,Carriers=0,MaskedTicks=0;
        for(int T=3451;T<=4300;++T){
            assert(ll_footing_step(World.GetData(),Step.Get(),Shore.Get())&&!Step->masked);
            assert(Step->scope.tick==T&&Step->scope.rules==Rule&&Step->scope.seed==709);
            FFootingSample Actual;
            for(int I=0;I<Step->count;++I){
                const auto& A=Step->actor[I];
                FFootingSample S;
                assert(FLumeClock::ReadFootingSample(*Step,*Shore,A.id,A.birth,S)&&!S.bMasked);
                assert(!std::memcmp(&A,&S.Actor,sizeof A)&&S.Actor.shadeKnown);
                if(A.died&&++Deaths==1)CheckActor(Projector,World,S);
                if(A.held.slot&&A.support>0&&++Carriers==1)CheckActor(Projector,World,S);
                if(!Omit.id&&A.relief>0){
                    Omit={S.Scope,A.id,A.birth};
                    Other=Plain; // the exact pre-contact tick
                    FCrossingSession::Show(Projector,Other);
                }
                if(A.id==Omit.id&&A.birth==Omit.birth)Actual=S;
            }
            ll_step(Plain.GetData(),1);
            if(!Omit.id)continue;
            assert(ll_footing_masked_step(Other.GetData(),&Omit,Mask.Get(),Paired.Get()));
            assert(Mask->scope.tick==T&&Mask->masked==(T-Omit.scope.tick<LL_FOOTING_TICKS));
            FFootingSample Selected;
            int Bystanders=0;
            for(int I=0;I<Mask->count;++I){
                const auto& A=Mask->actor[I];
                FFootingSample S;
                assert(FLumeClock::ReadFootingSample(*Mask,*Paired,A.id,A.birth,S,&Omit));
                if(A.id==Omit.id&&A.birth==Omit.birth)Selected=S;
                else{
                    assert(!S.bMasked);
                    ++Bystanders;
                }
            }
            assert(Bystanders&&Selected.Scope.tick==T&&Selected.bMasked==bool(Mask->masked));
            if(Selected.bMasked){
                ++MaskedTicks;
                assert(!Selected.Actor.wear&&!Selected.Actor.relief&&Selected.Actor.speed==Selected.Actor.baseSpeed);
            }
            if(T==Omit.scope.tick){
                const auto& A=Actual.Actor;
                const auto& B=Selected.Actor;
                assert(World==Plain&&A.x0==B.x0&&A.y0==B.y0&&A.energy0==B.energy0);
                assert(A.contact>0&&A.contact==B.contact&&A.speed>B.speed&&(A.x1!=B.x1||A.y1!=B.y1));
                for(const auto& F:A.foot)if(F.piece){
                    const auto& P=Step->bearing[F.piece-1];
                    const auto& Q=Mask->bearing[F.piece-1];
                    assert(P.peer==Q.peer&&P.demand==Q.demand&&P.wearDemand>Q.wearDemand);
                }
                CheckActor(Projector,World,Actual);
                CheckActor(Projector,Other,Selected);
                CheckActor(Projector,World,Actual);
                std::printf("709 rule %u tick %d actor %d/%d relief %.8g speed %.8g vs %.8g shade %.8g wear %.8g\n",
                    Rule,T,A.id,A.birth,A.relief,A.speed,B.speed,A.shade,A.wear);
            }
            if(!Mask->masked)break;
        }
        assert(World==Plain&&Deaths&&Carriers&&MaskedTicks==LL_FOOTING_TICKS&&!Mask->masked);
        assert(ll_tick(World.GetData())==Omit.scope.tick+LL_FOOTING_TICKS);
        assert(ll_valid(World.GetData())&&ll_valid(Other.GetData())&&!FS::exists(*FPaths::ProjectSavedDir()));
        LLShoreHashes H{};
        assert(ll_shore_hashes(World.GetData(),&H));
        std::printf("PASS %u archive through %d, %d focal omissions, bystanders, death, carrier, world %u tide %u shore %u/%u/%u\n",
            Rule,ll_tick(World.GetData()),MaskedTicks,ll_hash(World.GetData()),ll_tide_hash(World.GetData()),H.rules,H.body,H.lights);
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
        A.foot[3]={490,476,.25f,132,0,0};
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
        const LLFootingOmit* Key=nullptr;
        auto Read=[&](){return FLumeClock::ReadFootingSample(*Step,*Shore,27,-8,S,Key);};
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
        Reject(); // masked without an associated omission key
        LLFootingOmit Omit{Step->scope,A.id,A.birth};
        Key=&Omit;
        ++Omit.scope.tick;Reject();--Omit.scope.tick;
        ++Omit.scope.seed;Reject();--Omit.scope.seed;
        ++Omit.birth;Reject();--Omit.birth;
        ++Omit.id;Reject();--Omit.id;
        Omit.scope.tick-=LL_FOOTING_TICKS;
        Reject();
        ++Omit.scope.tick;
        A.wear=.000009f;Reject();A.wear=0;
        A.relief=.01f;Reject();A.relief=0;
        assert(Read()&&S.Scope.rules==LL_RULE_FOOTING_FLOW&&S.bMasked&&S.Actor.contact==.25f);
        assert(!S.Actor.relief&&!S.Actor.wear&&P.demand==132&&S.Actor.foot[2].load==132);
        A.died=1;A.energy1=-.1f;
        assert(Read()&&S.Actor.died&&S.Actor.energy1==A.energy1&&S.Actor.x1==A.x1);
        Step->masked=Step->pieces=0;
        Key=nullptr;
        A={};A.id=27;A.birth=-8;A.pairs=2;A.radius=10;A.x0=A.x1=494;A.y0=A.y1=488;
        assert(Read()&&!S.Actor.contact&&!S.Actor.held.slot&&!S.Actor.died&&!S.bMasked&&!S.Pieces);
        std::printf("PASS synthetic support, held reed, paired ticks, shade, omission, death, %d rejections, %zu bytes/sample\n",Rejected,sizeof S);
    }
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    FCommandLine::Flags="-LumeProof";
    OriginalRule();
    Samples();
    PairedProjection(LL_RULE_FOOTING);
    PairedProjection(LL_RULE_FOOTING_FLOW);
}
