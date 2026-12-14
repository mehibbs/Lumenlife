// Standalone file/container adapter, real clock, ledger and native step.
#include "../ShoreReplay/Standalone.h"
#include "LumeClock.cpp"
#include "LifeLedger.cpp"
#include "LessonMemory.cpp"
#include "SiteMemory.cpp"

#ifdef NDEBUG
#error These checks require assertions
#endif
extern "C" unsigned review_rng(const void*);
extern "C" unsigned review_hash(const void*,unsigned);

// Use the same test access as the district fixture. No player API for raw saves.
struct FDistrictSession
{
    static const TArray<uint8>& Source(const FLumeClock& C){return C.Source();}
    static const TArray<uint8>& Active(const FLumeClock& C){return C.Active;}
    static size_t Stamps(const FLumeClock& C)
    {
        size_t Bytes=0;
        for(const auto& S:C.Rewind){
            assert(S.Notes&&S.Tick==S.Notes->tick&&S.Tick==ll_tick(S.Data.GetData()));
            assert(S.Data.size()==ll_size());
            Bytes+=S.Data.size()+sizeof(LLHistory);
        }
        return Bytes;
    }
};

namespace
{
void Visit(FLumeClock& C,double Cursor)
{
    C.Seek(Cursor);
    C.Render();
    const int Tick=int(Cursor);
    assert(C.Cursor()==Cursor&&C.Frame.Tick==Tick&&C.Sample().tick==Tick&&C.Record().tick==Tick);
    assert(C.Ledger.Complete()&&C.Record().count==C.Frame.Bodies.Num());
    assert(C.Frame.Epoch==C.Record().epoch&&C.Frame.Seed==C.Sample().seed);
}

struct FSnapshot
{
    FGuid Run;
    double Cursor;
    int Focus,Present;
    TArray<uint8> Data,Live;
    LLHistory Notes;
    TArray<FLifeRow> Rows;

    explicit FSnapshot(const FLumeClock& C):Run(C.Ledger.RunId()),Cursor(C.Cursor()),Focus(C.Frame.Focus),
        Present(C.Present()),Data(FDistrictSession::Source(C)),Notes(C.Record())
    {
        if(C.InPast())Live=FDistrictSession::Active(C);
        C.Ledger.ReadAt(C.Frame.Tick,Rows);
        assert(Rows.Num()==Notes.serial);
    }
    void Check(const FLumeClock& C,bool Restored=false) const
    {
        assert(C.Ledger.Complete()&&C.Frame.Focus==Focus&&C.Frame.Tick==Notes.tick);
        assert(C.Ledger.RunId()!=FGuid{}&&(C.Ledger.RunId()!=Run)==Restored);
        assert(C.Present()==(Restored?Notes.tick:Present)&&C.Cursor()==(Restored?Notes.tick:Cursor));
        assert(FDistrictSession::Source(C)==Data&&!std::memcmp(&C.Record(),&Notes,sizeof Notes));
        if(!Restored&&!Live.IsEmpty())assert(FDistrictSession::Active(C)==Live);
        if(Restored)assert(C.Ledger.Num()==Rows.Num()&&!C.InPast());
        // The only padding in the released rows follows bHasBias.
        static_assert(offsetof(FLifeRow,bHasBias)==109);
        for(const auto& Original:Rows){
            FLifeRow Row;
            assert(C.Ledger.ReadOne(Original.Id,Notes.tick,Row));
            assert(!std::memcmp(&Original,&Row,offsetof(FLifeRow,bHasBias)+sizeof(bool)));
        }
    }
};

struct FManual
{
    FSeaSave Item;
    FString Json;
    explicit FManual(const FLumeClock& C)
    {
        const auto File=C.Export();
        assert(!File.IsEmpty()&&FFileHelper::LoadFileToString(Json,*File));
        const auto Saves=C.Library();
        const auto* S=Saves.FindByPredicate([&](const auto& V){return V.Leaf==FPaths::GetCleanFilename(File);});
        assert(S&&!S->bAuto&&S->Rules==C.Frame.Rules&&S->Seed==C.Frame.Seed);
        assert(S->Tick==C.Frame.Tick&&S->Focus==C.Frame.Focus);
        Item=*S;
    }
};

// Notes/Data/10.7/Review/Long.csv, first round at ten minutes.
struct FCheckpoint
{
    uint32 Rule;
    int Focus,Count,Lives;
    uint32 Rng,World,Tide,Social,Rules,Body,Lights,History,Json;
    int SaveBytes;
};
constexpr FCheckpoint Checks[]={
    {3,117,38,121,3048679091u,3312381551u,3506400662u,0,0,0,0,3103978507u,1838385545u,3476404},
    {4,91,44,111,742835356u,2582052840u,2560111041u,1353585997u,0,0,0,658826063u,4115791535u,3476413},
    {100,86,33,116,1686716323u,2052352365u,1098438677u,0,89986737u,2795842660u,695871555u,2399837836u,1405735773u,3476429},
    {101,110,34,118,3909561649u,2742885744u,2511509607u,0,3039877024u,3835386829u,2417644581u,1360921141u,562296616u,3476433}
};

void RoundTrip(uint32 Rule,int Tick,const FCheckpoint* Expected=nullptr)
{
    FCommandLine::Flags=Rule==LL_RULE_REFERENCE?"-LumeReference":"-LumeProof";
    FLumeClock C;
    const uint32 Seed=Expected?709:306;
    assert(C.ResetRules(Seed,Rule));
    Visit(C,Tick);
    C.Frame.Focus=C.Frame.Bodies[0].Id;
    const FSnapshot Original(C);
    const FManual First(C);
    const auto Rng=review_rng(Original.Data.GetData());
    const auto History=review_hash(&C.Record(),sizeof(LLHistory));
    const auto Json=review_hash(*First.Json,First.Json.Len());
    const auto Ring=FDistrictSession::Stamps(C);
    assert(Ring==size_t(std::min(32,Tick/160+1))*(ll_size()+sizeof(LLHistory)));
    LLShoreHashes H{};
    assert(C.ShoreHashes(H));
    if(Expected){
        const auto& X=*Expected;
        assert(C.Oldest()==4800&&C.Frame.Epoch==1&&C.Frame.Focus==X.Focus);
        assert(C.Frame.Bodies.Num()==X.Count&&C.Ledger.Num()==X.Lives&&Rng==X.Rng);
        assert(C.StateHash()==X.World&&C.TideHash()==X.Tide&&C.SocialHash()==X.Social);
        assert(H.rules==X.Rules&&H.body==X.Body&&H.lights==X.Lights&&History==X.History);
        // Serialized bytes have their own version, independent of the rule.
        if(First.Json.find("\"schema\":106001,")!=FString::npos)
            assert(Json==X.Json&&First.Json.Len()==X.SaveBytes);
    }else{
        assert(C.Export(true).IsEmpty()&&!C.TideHash()&&!C.SocialHash()&&!H.rules&&!H.body&&!H.lights);
        if(Rule==LL_RULE_REFERENCE)assert(C.StateHash()==961703361u&&History==2808782718u&&Rng==579224349u);
        else{
            FLifeRow Hal;
            assert(C.StateHash()==1634034152u&&C.Ledger.ReadOne(48,Tick,Hal)&&Hal.Parent==28&&Hal.Death==6178);
            assert(History==3113574357u&&Rng==1827548160u);
        }
    }
    // A cold clock has no ring, observer run or prior selection to inherit.
    FLumeClock Cold;
    assert(Cold.Restore(First.Item));
    Original.Check(Cold,true);
    assert(FDistrictSession::Stamps(Cold)==Ring&&Cold.Oldest()==C.Oldest());
    const FManual Again(Cold);
    assert(Again.Item.Leaf!=First.Item.Leaf&&Again.Json==First.Json);
    PROCESS_MEMORY_COUNTERS_EX Mem{};
    assert(GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&Mem),sizeof Mem));
    std::printf("PASS seed %u rule %u tick %d world %u tide %u memory %u rules %u body %u lights %u "
                "rng %u history %u lives %d ledger %zu ring %zu save %d json %u cold restore fixture peakWS %zu\n",
                Seed,Rule,Tick,C.StateHash(),C.TideHash(),C.SocialHash(),H.rules,H.body,H.lights,
                Rng,History,C.Ledger.Num(),C.Ledger.Num()*sizeof(FLifeRow),Ring,First.Json.Len(),Json,Mem.PeakWorkingSetSize);
    const int Oldest=Cold.Oldest();
    Visit(Cold,Oldest);
    Visit(Cold,Tick-1);
    Visit(Cold,Tick);
    Original.Check(Cold,true);
    Visit(Cold,Tick+1);
    Visit(C,Tick+1);
    assert(FDistrictSession::Source(Cold)==FDistrictSession::Source(C));
    assert(!std::memcmp(&Cold.Record(),&C.Record(),sizeof(LLHistory)));
}

void StudyBoundary()
{
    FCommandLine::Flags="-LumeProof";
    FLumeClock Player,Study;
    assert(Player.ResetRules(709,LL_RULE_WILD));
    Visit(Player,160);
    Player.Frame.Focus=Player.Frame.Bodies[0].Id;
    const FManual Save(Player);
    const FSnapshot Original(Player);
    for(uint32 R:{LL_RULE_SHORE_FIXED,LL_RULE_SHORE_MARKER,LL_RULE_FLOW,LL_RULE_FLOW_CURRENT,
                  LL_RULE_FLOW_UNTOUCHED,LL_RULE_FOOTING,LL_RULE_FOOTING_FLOW,LL_RULE_RENEWAL}){
        assert(!Player.ResetRules(709,R)&&!Player.ResetStudy(709,R));
        Original.Check(Player);
    }
    for(uint32 R:{LL_RULE_REFERENCE,LL_RULE_SHORE,LL_RULE_SHORE_FIXED,LL_RULE_SHORE_MARKER,
                  LL_RULE_WORKING_SHORE_V2,LL_RULE_RENEWAL,LL_RULE_UNKNOWN})
        assert(!Study.ResetStudy(709,R));
    for(uint32 R:{LL_RULE_WILD,LL_RULE_SOCIAL,LL_RULE_WORKING_SHORE_V1,LL_RULE_FLOW,LL_RULE_FLOW_CURRENT,
                  LL_RULE_FLOW_UNTOUCHED,LL_RULE_FOOTING,LL_RULE_FOOTING_FLOW}){
        assert(Study.ResetStudy(709,R)&&!Study.Ledger.Complete()&&!Study.CanResume()&&Study.Library().IsEmpty());
        assert(!Study.Restore(Save.Item)&&!Study.ResumeLatest()&&Study.Export().IsEmpty()&&Study.Export(true).IsEmpty());
        Study.Seek(160);
        assert(Study.Present()==0&&!Study.ResetRules(709,LL_RULE_WILD));
        TArray<uint8> Copy;
        assert(!Study.CopyShore(Copy)&&!Study.CopyShoreAt(0,Copy)&&Copy.IsEmpty());
    }
    Original.Check(Player);
    std::puts("PASS study whitelist, no ledger, player copy, restore or export");
}

void Damage()
{
    // All damaged files are new files, even when testing a truncated payload.
    FCommandLine::Flags="-LumeProof";
    FLumeClock C;
    assert(C.ResetRules(709,LL_RULE_WORKING_SHORE_V1));
    Visit(C,160);
    C.Frame.Focus=C.Frame.Bodies[0].Id;
    const FManual Save(C);
    assert(C.ResetRules(709,LL_RULE_WORKING_SHORE_V2));
    Visit(C,4200);
    Visit(C,4116.75);
    C.Frame.Focus=51;
    assert(C.Frame.Get(51)->Holding==18);
    const FSnapshot Held(C);
    int Rejected=0;
    const auto Reject=[&](const FSeaSave& Item){
        assert(!C.Restore(Item));
        Held.Check(C);
        ++Rejected;
    };
    const auto Alter=[&](const FString& Json){
        auto Bad=Save.Item;
        const auto Nonce=FGuid::NewGuid().ToString().Left(8);
        Bad.Leaf=SaveLeaf(SaveFormat(Bad.Rules)->Manual,Bad.Seed,Bad.Tick,Bad.Focus,Nonce,Json);
        const FString Path=FPaths::Combine(SaveFolder(),Bad.Leaf);
        assert(!FS::exists(*Path)&&FFileHelper::SaveStringToFile(Json,*Path,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));
        Reject(Bad);
    };
    FSeaSave Bad=Save.Item;
    Bad.Rules=LL_RULE_WORKING_SHORE_V2;Reject(Bad);
    Bad=Save.Item;Bad.Focus=0;Reject(Bad);
    Bad=Save.Item;Bad.Tick=FLumeClock::MaxReplayTicks+1;Reject(Bad);
    Bad=Save.Item;Bad.Leaf="../"+Bad.Leaf;Reject(Bad);
    Alter(Save.Json.Left(Save.Json.Len()-1));
    for(const char* Key:{"\"rules\":","\"checksum\":","\"tide\":","\"rulesHash\":","\"bodyHash\":","\"lightsHash\":","\"origin\":\""}){
        FString Text=Save.Json;
        const auto At=Text.find(Key);
        assert(At!=FString::npos);
        char& Ch=Text[At+std::strlen(Key)];
        Ch=Ch=='1'?'0':'1';
        Alter(Text);
    }
    FString Wrong=Save.Json;
    const bool Old=Wrong.find("\"schema\":106001,")!=FString::npos;
    Wrong.replace(Wrong.find(Old?"106001":"110001"),6,Old?"110001":"106001");
    Wrong.replace(Wrong.find(Old?"lumen-10.6":"lumen-11.0"),10,Old?"lumen-11.0":"lumen-10.6");
    Alter(Wrong);
    FString Pins=Save.Json;
    Pins.insert(Pins.find("\"pins\":\"")+8,"161.1,");
    Alter(Pins);
    assert(C.Export(true).IsEmpty());
    const FManual Past(C);
    Held.Check(C);
    assert(C.Restore(Past.Item));
    Held.Check(C,true);
    assert(C.Frame.Get(51)->Holding==18&&C.Frame.Get(51)->ShoreGrip.activePair==2);
    Visit(C,4153);
    assert(C.Frame.Get(51)->Holding==18);
    Visit(C,4154);
    assert(C.Frame.Get(51)&&!C.Frame.Get(51)->Holding);
    Visit(C,5562);
    FLifeRow Child;
    assert(C.Ledger.ReadOne(66,5562,Child)&&Child.Birth==5562&&Child.Parent==51);
    std::printf("PASS %d rejected records, preserved fractional cursor, saved pair 2 at 4116, release 4154, child 66 at 5562\n",Rejected);
}

// Read the native haul stream independently of the ledger. A hold passing
// through maturity is still one event. Count only successful new starts.
struct FSubject
{
    int Id,Birth,Mature,Young,Adult;
    int Held=0,FirstYoung=0,FirstAdult=0;
};

void Captures()
{
    TArray<uint8> Data;
    Data.SetNumZeroed(ll_size());
    auto Step=MakeUnique<LLShoreTick>();
    for(uint32 Seed:{71038u,71013u}){
        FSubject Family[]={{46,2263,2782,0,3854},{51,3978,4495,3992,4665},{56,4978,5496,5303,5505}};
        assert(ll_init_rules(Data.GetData(),Seed,LL_RULE_WORKING_SHORE_V1));
        for(int Tick=1;Tick<=(Seed==71038?5505:7864);++Tick){
            assert(ll_shore_step(Data.GetData(),Step.Get())&&Step->scope.complete&&Step->scope.tick==Tick);
            assert(Step->scope.rules==LL_RULE_WORKING_SHORE_V1&&Step->scope.seed==Seed&&Step->scope.version==LL_SHORE_ABI);
            if(Seed==71038)for(auto& S:Family){
                if(Tick<S.Birth||Tick>S.Adult)continue;
                LLShoreBody Sample{};
                assert(ll_shore_body(Data.GetData(),S.Id,&Sample)&&Sample.grip.birth==S.Birth&&Sample.grip.pairs==4);
                assert((Sample.growth==1)==(Tick>=S.Mature));
                int Held=0;
                for(int I=0;I<Step->hauls;++I){
                    const auto& H=Step->haul[I];
                    if(H.holder!=S.Id||H.release!=LL_SHORE_HELD)continue;
                    assert(!Held&&H.pair==1&&H.reed.slot==Sample.grip.reed.slot);
                    Held=H.reed.slot;
                }
                assert(Held==Sample.grip.reed.slot);
                if(Held&&!S.Held){
                    int& First=Tick<S.Mature?S.FirstYoung:S.FirstAdult;
                    if(!First)First=Tick;
                }
                S.Held=Held;
            }
            if(Seed==71013&&Tick==7863)assert(Step->scope.epoch==1&&!Step->mouths);
            if(Seed==71038?(Tick!=3853&&Tick!=3854&&Tick!=3991&&Tick!=3992&&Tick!=4664&&Tick!=4665&&
                            Tick!=5302&&Tick!=5303&&Tick!=5504&&Tick!=5505):Tick!=7864)continue;
            const int Id=Seed==71013?67:Tick<3991?46:Tick<5302?51:56;
            LLShoreBody B{};
            LLShoreHashes H{};
            assert(ll_shore_body(Data.GetData(),Id,&B)&&ll_shore_hashes(Data.GetData(),&H));
            const auto& G=B.grip;
            const auto* Frond=G.reed.slot?ll_materials(Data.GetData())->pieces+G.reed.slot-1:nullptr;
            const int Reed=Tick==3854?76:Tick==3992?81:Tick==4665?87:Tick==5303?68:Tick==5505?55:Tick==7864?136:0;
            assert(G.reed.slot==Reed&&G.activePair==int(Reed!=0));
            if(Reed){
                assert(Frond&&Frond->owner==Id&&Frond->grabTick==Tick&&!Frond->revision);
                assert(G.reed.born==(Seed==71038?3852:3937));
            }
            if(Seed==71013)assert(B.scope.epoch==2&&G.birth==7745&&ll_hash(Data.GetData())==2189717740u);
            std::printf("seed %u era %d #%d birth %d tick %d reach %.9g power %.9g stage %.9g pair %d reed %d born %d "
                        "rev %d grab %d world %u tide %u rules %u body %u lights %u\n",
                        Seed,B.scope.epoch,G.id,G.birth,Tick,B.birth.reach,B.birth.power,B.growth,G.activePair,G.reed.slot,
                        G.reed.born,Frond?Frond->revision:0,Frond?Frond->grabTick:0,ll_hash(Data.GetData()),
                        ll_tide_hash(Data.GetData()),H.rules,H.body,H.lights);
        }
        if(Seed==71038)for(const auto& S:Family)assert(S.FirstYoung==S.Young&&S.FirstAdult==S.Adult);
    }
}
}

int main(int argc,char** argv)
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    assert(argc==2&&!FS::exists(*FPaths::ProjectSavedDir()));
    const std::string Phase=argv[1];
    std::printf("bytes context %u history %zu stamp %zu life %zu\n",ll_size(),sizeof(LLHistory),
                ll_size()+sizeof(LLHistory),sizeof(FLifeRow));
    if(Phase!="Family"){
        RoundTrip(LL_RULE_REFERENCE,4800);
        RoundTrip(LL_RULE_SHORE,11520);
        for(const auto& Expected:Checks)RoundTrip(Expected.Rule,9600,&Expected);
        StudyBoundary();
        Damage();
    }
    if(Phase!="Saves")Captures();
}
