// Standalone file/container adapter, real clock, ledger and native step.
#include "../ShoreReplay/Standalone.h"
#include "LumeClock.cpp"
#include "LifeLedger.cpp"
#include "LessonMemory.cpp"
#include "SiteMemory.cpp"
#include "BlueprintRecord.cpp"
#include "BlueprintLine.h"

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
    static const LLHistory& LiveRecord(const FLumeClock& C){return *C.LiveNotes;}
    static void InterruptFixture(FLumeClock& C){assert(ll_nudge(C.Active.GetData(),1,326,514));}
    static void Project(FLumeClock& Camera,const LumeBlueprint::FRecord& R,int Tick,const FLumeClock& Player)
    {
        assert(Camera.bStudy&&R.CopyAt(Tick,Camera.Active,&Player));
        Camera.At=Tick;Camera.LastTick=INDEX_NONE;
        Camera.Render();
    }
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
using LumeBlueprint::ECoverage;
using LumeBlueprint::FMember;
using LumeBlueprint::FReceipt;
using LumeBlueprint::FRecord;
using LumeBlueprint::FView;

void Finish(FRecord& R,const FLumeClock* C=nullptr)
{
    FView Hidden;
    TArray<uint8> Copy;
    int Slices=0;
    while(!R.Ready()){
        const auto Before=R.ScannedTick();
        assert(!R.ReadAt(Before,Hidden,C)&&!Hidden.Count&&!R.CopyAt(Before,Copy,C)&&Copy.IsEmpty());
        assert(R.Advance(C)&&R.ScannedTick()>=Before&&R.ScannedTick()<=Before+FRecord::SliceTicks);
        assert(++Slices<100);
    }
}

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
    int Focus,Present,TotalRows;
    TArray<uint8> Data,Live;
    LLHistory Notes;
    TUniquePtr<LLHistory> LiveNotes;
    TArray<FLifeRow> Rows;

    explicit FSnapshot(const FLumeClock& C):Run(C.Ledger.RunId()),Cursor(C.Cursor()),Focus(C.Frame.Focus),
        Present(C.Present()),TotalRows(C.Ledger.Num()),Data(FDistrictSession::Source(C)),Notes(C.Record())
    {
        if(C.InPast()){
            Live=FDistrictSession::Active(C);
            LiveNotes=MakeUnique<LLHistory>(FDistrictSession::LiveRecord(C));
        }
        C.Ledger.ReadAt(C.Frame.Tick,Rows);
        assert(Rows.Num()==Notes.serial);
    }
    void Check(const FLumeClock& C,bool Restored=false) const
    {
        assert(C.Ledger.Complete()&&C.Frame.Focus==Focus&&C.Frame.Tick==Notes.tick);
        assert(C.Ledger.RunId()!=FGuid{}&&(C.Ledger.RunId()!=Run)==Restored);
        assert(C.Present()==(Restored?Notes.tick:Present)&&C.Cursor()==(Restored?Notes.tick:Cursor));
        assert(FDistrictSession::Source(C)==Data&&!std::memcmp(&C.Record(),&Notes,sizeof Notes));
        assert(C.Ledger.Num()==(Restored?Rows.Num():TotalRows));
        if(!Restored&&LiveNotes){
            assert(FDistrictSession::Active(C)==Live);
            assert(!std::memcmp(&FDistrictSession::LiveRecord(C),LiveNotes.Get(),sizeof(LLHistory)));
        }
        if(Restored)assert(!C.InPast());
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

// Notes/Data/10.7/Review/Long.csv, first round at ten minutes. Only the
// format string and schema change in the new encoding of the same save.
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
    if(!C.IsWorkingShore()){
        FRecord Reader;
        FView View;
        TArray<uint8> Copy;
        assert(Reader.Begin(C,C.Frame.Focus)&&Reader.Ready()&&Reader.FirstCopyTick()==INDEX_NONE);
        assert(Reader.ReadAt(Tick,View,&C)&&View.Members[0].Life.Id==C.Frame.Focus&&View.Rules==Rule);
        assert(!Reader.CopyAt(Tick,Copy,&C)&&Copy.IsEmpty());
        for(int I=0;I<View.Count;++I){
            const auto& M=View.Members[I];
            assert(M.Coverage==ECoverage::RecordOnly&&!M.Juvenile.Tick&&!M.Adult.Tick);
        }
        Original.Check(C);
    }
    const FManual First(C);
    LLBlueprintBirth Missing{};
    Missing.id=1;
    uint32 Disabled=1;
    assert(!C.IsBlueprint()&&C.BlueprintHash(Disabled)&&!Disabled);
    assert(!C.Ledger.ReadInstruction(1,Tick,Missing)&&!Missing.id&&!Missing.version);
    assert(First.Json.find("blueprintHash")==FString::npos);
    const auto Rng=review_rng(Original.Data.GetData());
    const auto History=review_hash(&C.Record(),sizeof(LLHistory));
    const auto Json=review_hash(*First.Json,First.Json.Len());
    const auto Ring=FDistrictSession::Stamps(C);
    assert(Ring==size_t(std::min(32,Tick/160+1))*(ll_size()+sizeof(LLHistory)));
    LLShoreHashes H{};
    assert(C.ShoreHashes(H));
    assert(First.Json.StartsWith("{\"format\":\"lumen-12.9\",\"schema\":129001,"));
    FString Historical=First.Json;
    Historical.replace(Historical.find("lumen-12.9"),10,"lumen-10.6");
    Historical.replace(Historical.find("129001"),6,"106001");
    if(Expected){
        const auto& X=*Expected;
        assert(C.Oldest()==4800&&C.Frame.Epoch==1&&C.Frame.Focus==X.Focus);
        assert(C.Frame.Bodies.Num()==X.Count&&C.Ledger.Num()==X.Lives&&Rng==X.Rng);
        assert(C.StateHash()==X.World&&C.TideHash()==X.Tide&&C.SocialHash()==X.Social);
        assert(H.rules==X.Rules&&H.body==X.Body&&H.lights==X.Lights&&History==X.History);
        // Serialized bytes have their own version, independent of the rule.
        assert(First.Json.Len()==X.SaveBytes&&review_hash(*Historical,Historical.Len())==X.Json);
    }else{
        assert(review_hash(*Historical,Historical.Len())==(Rule==LL_RULE_REFERENCE?4130978398u:2970717726u));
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
    FRecord Reader;
    assert(Player.ResetRules(709,LL_RULE_WILD));
    Visit(Player,160);
    Player.Frame.Focus=Player.Frame.Bodies[0].Id;
    const FManual Save(Player);
    const FSnapshot Original(Player);
    for(uint32 R:{LL_RULE_BLUEPRINT_FIXED,LL_RULE_BLUEPRINT_MARKER,LL_RULE_SHORE_FIXED,LL_RULE_SHORE_MARKER,LL_RULE_FLOW,LL_RULE_FLOW_CURRENT,
                  LL_RULE_FLOW_UNTOUCHED,LL_RULE_FOOTING,LL_RULE_FOOTING_FLOW,LL_RULE_RENEWAL}){
        assert(!Player.ResetRules(709,R)&&!Player.ResetStudy(709,R));
        Original.Check(Player);
    }
    for(uint32 R:{LL_RULE_REFERENCE,LL_RULE_SHORE,LL_RULE_SHORE_FIXED,LL_RULE_SHORE_MARKER,LL_RULE_BLUEPRINT_FIXED,LL_RULE_BLUEPRINT_MARKER,
                  LL_RULE_WORKING_SHORE_V2,LL_RULE_RENEWAL,LL_RULE_UNKNOWN})
        assert(!Study.ResetStudy(709,R));
    for(uint32 R:{LL_RULE_WILD,LL_RULE_SOCIAL,LL_RULE_WORKING_SHORE_V1,LL_RULE_BLUEPRINT,LL_RULE_FLOW,LL_RULE_FLOW_CURRENT,
                  LL_RULE_FLOW_UNTOUCHED,LL_RULE_FOOTING,LL_RULE_FOOTING_FLOW}){
        assert(Study.ResetStudy(709,R)&&!Study.Ledger.Complete()&&!Study.CanResume()&&Study.Library().IsEmpty());
        assert(!Reader.Begin(Study,1)&&!Reader.Ready());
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
    Wrong.replace(Wrong.find("129001"),6,"106001");
    Wrong.replace(Wrong.find("lumen-12.9"),10,"lumen-10.6");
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
    FRecord Home;
    assert(Home.BeginRecording()&&Home.Advance()&&!Home.Ready());
    Home.Cancel();
    assert(!Home.Ready()&&!Home.Advance()&&Home.FirstCopyTick()==INDEX_NONE);
    assert(Home.BeginRecording());
    Finish(Home);
    assert(Home.FirstCopyTick()==3853&&Home.ScannedTick()==5507);
    TArray<uint8> Copy;
    assert(!Home.CopyAt(3852,Copy)&&!Home.CopyAt(5508,Copy)&&Copy.IsEmpty());
    TArray<uint8> Data;
    Data.SetNumZeroed(ll_size());
    auto Step=MakeUnique<LLShoreTick>();
    for(uint32 Seed:{71038u,71013u}){
        FSubject Family[]={{46,2263,2782,0,3854},{51,3978,4495,3992,4665},{56,4978,5496,5303,5505}};
        assert(ll_init_rules(Data.GetData(),Seed,LL_RULE_WORKING_SHORE_V1));
        for(int Tick=1;Tick<=(Seed==71038?5507:7864);++Tick){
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
            if(Seed==71038&&(Tick==3932||Tick==4017||Tick==4743||Tick==5351||Tick==5507)){
                assert(Home.CopyAt(Tick,Copy)&&Copy==Data);
                continue;
            }
            if(Seed==71038?(Tick!=3853&&Tick!=3854&&Tick!=3991&&Tick!=3992&&Tick!=4664&&Tick!=4665&&
                            Tick!=5302&&Tick!=5303&&Tick!=5504&&Tick!=5505):Tick!=7864)continue;
            const int Id=Seed==71013?67:Tick<3991?46:Tick<5302?51:56;
            if(Seed==71038)assert(Home.CopyAt(Tick,Copy)&&Copy==Data);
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
    FView View;
    assert(!Home.ReadAt(2262,View)&&!View.Count&&Home.ReadAt(2263,View)&&View.Count==1);
    assert(View.Members[0].Life.Id==46&&!View.Members[0].Life.Death);
    assert(Home.ReadAt(3977,View)&&View.Count==1&&Home.ReadAt(3978,View)&&View.Count==2);
    assert(Home.ReadAt(4977,View)&&View.Count==2&&Home.ReadAt(4978,View)&&View.Count==3);
    assert(View.Members[0].Life.Parent==51&&View.Members[1].Life.Parent==46);
    assert(Home.ReadAt(5507,View)&&View.Count==3&&!View.Members[2].Juvenile.Tick);
    struct FEvent {int Id,Birth,Tick,Piece,Released;bool Adult;};
    const FEvent Events[]={{46,2263,3854,76,3932,true},{51,3978,3992,81,4017,false},{51,3978,4665,87,4743,true},
                           {56,4978,5303,68,5351,false},{56,4978,5505,55,5507,true}};
    for(const auto& Event:Events){
        const auto Read=[&](int Tick){
            assert(Home.ReadAt(Tick,View)&&View.Members[0].Life.Id==Event.Id);
            const auto& M=View.Members[0];
            assert(M.Coverage==ECoverage::Complete&&M.From==M.Life.Entered&&M.Through==Tick);
            return Event.Adult?M.Adult:M.Juvenile;
        };
        assert(!Read(Event.Tick-1).Tick);
        const FReceipt Start=Read(Event.Tick);
        assert(Start.Run==View.Run&&Start.Id==Event.Id&&Start.Birth==Event.Birth&&Start.Piece==Event.Piece);
        assert(Start.Tick==Event.Tick&&Start.GrabTick==Event.Tick&&Start.Pair==1&&Start.Tip==1);
        assert(Start.Born==3852&&!Start.Revision&&Start.Seed==71038&&Start.Rules==100&&Start.Era==1);
        assert(!Start.Released&&!Start.Cause&&Home.Resolve(Start,Event.Tick)&&!Home.Resolve(Start,Event.Tick-1));
        assert(!Read(Event.Released-1).Released);
        const FReceipt Released=Read(Event.Released);
        assert(Released.Released==Event.Released&&Released.Cause==LL_SHORE_RELEASE_GRIP);
        assert(Home.Resolve(Released,Event.Released)&&!Home.Resolve(Released,Event.Released-1));
        for(auto Field:{&FReceipt::Era,&FReceipt::Id,&FReceipt::Birth,&FReceipt::Tick,&FReceipt::Piece,&FReceipt::Born,
                        &FReceipt::Revision,&FReceipt::GrabTick,&FReceipt::Pair,&FReceipt::Tip,&FReceipt::Released,&FReceipt::Cause}){
            auto Bad=Released;
            ++(Bad.*Field);
            assert(!Home.Resolve(Bad,Event.Released));
        }
        auto Bad=Released;Bad.Seed=709;assert(!Home.Resolve(Bad,Event.Released));
        Bad=Released;Bad.Rules=101;assert(!Home.Resolve(Bad,Event.Released));
        Bad=Released;Bad.Run=FGuid::NewGuid();assert(!Home.Resolve(Bad,Event.Released));
        std::printf("PASS #%d pickup %d reed %d release %d cause %d\n",Event.Id,Event.Tick,Event.Piece,Event.Released,Released.Cause);
    }
    const FReceipt Last=View.Members[0].Adult;
    assert(!Home.ReadAt(5508,View)&&!View.Count&&View.Run==FGuid{});
    assert(Home.CopyAt(5302,Copy)&&ll_nudge(Copy.GetData(),1,326,514));
    assert(Home.CopyAt(5302,Copy)&&ll_hash(Copy.GetData())==1977446537u);
    assert(Home.BeginRecording());
    Finish(Home);
    assert(!Home.Resolve(Last,5507));
    Home.Cancel();
    assert(!Home.ReadAt(5505,View)&&!Home.CopyAt(5505,Copy)&&!View.Count&&Copy.IsEmpty());
    std::printf("PASS 71038 first pickups, 15 byte comparisons, five stamps %zu, two scan worlds %zu, "
                "haul %zu, adapter receipt %zu view %zu\n",
                size_t(5)*ll_size(),size_t(2)*ll_size(),sizeof(LLShoreTick),sizeof(FReceipt),sizeof(FView));
}

void LiveFamily()
{
    FCommandLine::Flags="-LumeProof";
    FLumeClock C;
    assert(C.ResetRules(71038,LL_RULE_WORKING_SHORE_V1));
    Visit(C,5507);
    C.Frame.Focus=56;
    const FSnapshot Original(C);
    FRecord R;
    FView V;
    TArray<uint8> Copy;
    assert(!R.Begin(C,0)&&!R.Begin(C,C.Record().serial+1));
    assert(R.Begin(C,56)&&R.Advance(&C));
    R.Cancel();
    assert(!R.Ready()&&!R.ReadAt(5507,V,&C)&&!R.CopyAt(5507,Copy,&C));
    Original.Check(C);
    assert(R.Begin(C,56)&&R.Advance(&C));
    C.Seek(5506);
    assert(!R.Advance(&C)&&!R.Ready()&&!R.Begin(C,56));
    Visit(C,5507);
    assert(R.Begin(C,56));
    Finish(R,&C);
    assert(R.FirstCopyTick()==707&&!R.CopyAt(706,Copy,&C)&&R.CopyAt(707,Copy,&C));
    assert(!R.ReadAt(5507,V)&&!R.CopyAt(5302,Copy)&&Copy.IsEmpty());
    assert(R.ReadAt(5302,V,&C)&&V.Count==3&&!V.Members[0].Juvenile.Tick&&!V.Members[0].Adult.Tick);
    assert(R.ReadAt(5303,V,&C)&&V.Members[0].Juvenile.Tick==5303&&!V.Members[0].Juvenile.Released);
    assert(R.ReadAt(5504,V,&C)&&!V.Members[0].Adult.Tick&&V.Members[0].Juvenile.Released==5351);
    assert(R.ReadAt(5507,V,&C)&&V.Members[0].Adult.Tick==5505&&V.Members[0].Adult.Released==5507);
    const FReceipt Key=V.Members[0].Adult;
    assert(R.Resolve(Key,5507,&C)&&R.CopyAt(Key.Tick-1,Copy,&C));
    LLShoreBody Body{};
    assert(ll_shore_body(Copy.GetData(),56,&Body)&&!Body.grip.activePair);
    assert(ll_nudge(Copy.GetData(),1,326,514));
    assert(R.CopyAt(5504,Copy,&C)&&ll_hash(Copy.GetData())==3714509751u);
    Original.Check(C);

    // Save while still holding the first reed, then play through the second release.
    Visit(C,5312.75);
    assert(!R.ReadAt(5303,V,&C)&&!R.CopyAt(5303,Copy,&C)&&Copy.IsEmpty());
    assert(C.Frame.Get(56)->Holding==68&&C.Frame.Get(56)->ShoreBody.growth<1);
    const FSnapshot Held(C);
    const FManual Past(C);
    assert(R.Begin(C,56));
    Finish(R,&C);
    assert(R.ReadAt(5312,V,&C)&&V.Members[0].Juvenile.Tick==5303&&!V.Members[0].Juvenile.Released);
    assert(!R.ReadAt(5351,V,&C)&&!R.CopyAt(5351,Copy,&C));
    Held.Check(C);
    assert(C.Restore(Past.Item));
    Held.Check(C,true);
    assert(!R.ReadAt(5312,V,&C)&&!R.Advance(&C));
    Visit(C,5350);
    assert(C.Frame.Get(56)->Holding==68&&C.Frame.Get(56)->ShoreBody.growth>.7f);
    Visit(C,5351);
    assert(!C.Frame.Get(56)->Holding);
    Visit(C,5507);
    Original.Check(C,true);
    assert(R.Begin(C,56));
    Finish(R,&C);
    assert(!R.Resolve(Key,5507,&C)&&R.ReadAt(5507,V,&C));
    assert(V.Members[0].Adult.Tick==Key.Tick&&V.Members[0].Adult.Released==Key.Released);
    assert(V.Members[0].Adult.Run!=Key.Run&&R.Resolve(V.Members[0].Adult,5507,&C));

    // A start on the first retained tick is dated, but lacks a preceding copy.
    Visit(C,10103);
    assert(C.Oldest()==5303&&R.Begin(C,56));
    Finish(R,&C);
    assert(!R.CopyAt(5302,Copy,&C)&&R.CopyAt(5303,Copy,&C));
    assert(R.ReadAt(5302,V,&C)&&V.Members[0].Coverage==ECoverage::RecordOnly);
    assert(R.ReadAt(5303,V,&C)&&V.Members[0].Coverage==ECoverage::Clipped);
    assert(V.Members[0].Juvenile.Tick==5303&&!V.Members[0].Juvenile.Released);
    assert(R.ReadAt(5351,V,&C)&&V.Members[0].Juvenile.Released==5351);
    Visit(C,10104);
    assert(C.Oldest()==5304&&R.Begin(C,56));
    Finish(R,&C);
    assert(R.ReadAt(5351,V,&C)&&V.Members[0].From==5304&&!V.Members[0].Juvenile.Tick);
    assert(R.ReadAt(5507,V,&C)&&V.Members[0].Adult.Tick==5505);
    const FReceipt Older=V.Members[0].Adult;
    assert(C.ResetRules(71038,LL_RULE_WORKING_SHORE_V1));
    assert(!R.Resolve(Older,5507,&C)&&!R.ReadAt(5507,V,&C)&&!V.Count);
    // An unlogged intervention on a disposable clock changes its bytes but
    // keeps the same seed, run and tick. Never publish the diverging scan.
    Visit(C,320);
    assert(R.Begin(C,1)&&R.Advance(&C)&&!R.Ready());
    FDistrictSession::InterruptFixture(C);
    while(R.Advance(&C))assert(!R.Ready());
    assert(!R.Ready()&&!R.ReadAt(320,V,&C)&&!R.CopyAt(320,Copy,&C));
    std::puts("PASS live selection, interrupted work, young hold restore at 5312, release at 5351, oldest 5303 and 5304");
}

void EraChange()
{
    FLumeClock C;
    assert(C.ResetRules(71013,LL_RULE_WORKING_SHORE_V1));
    Visit(C,7864);
    const FSnapshot Frozen(C);
    FRecord R;
    FView V;
    TArray<uint8> Before;
    assert(R.Begin(C,67));
    Finish(R,&C);
    assert(!R.ReadAt(7863,V,&C)&&!V.Count&&R.CopyAt(7863,Before,&C));
    LLShoreBody Missing{};
    assert(!ll_shore_body(Before.GetData(),67,&Missing));
    assert(R.ReadAt(7864,V,&C)&&V.Count==1);
    const auto& M=V.Members[0];
    assert(M.Life.Era==2&&M.Life.Birth==7745&&M.Life.Entered==7864&&!M.Life.Parent&&M.Life.Root==67);
    assert(M.Coverage==ECoverage::Complete&&M.From==7864&&M.Through==7864&&M.Living==1);
    assert(M.Juvenile.Tick==7864&&M.Juvenile.Piece==136&&M.Juvenile.Born==3937&&M.Juvenile.Era==2);
    assert(R.Resolve(M.Juvenile,7864,&C)&&!M.Juvenile.Released&&!M.Adult.Tick);
    auto Step=MakeUnique<LLShoreTick>();
    assert(ll_shore_step(Before.GetData(),Step.Get())&&Step->scope.complete&&Before==Frozen.Data);

    // Follow the last surviving original line through extinction. Recount
    // directly by founder in the full ledger, including the empty interval.
    int Last=0,Root=0,Old=0;
    for(const auto& Life:Frozen.Rows){
        if(Life.Era!=1)continue;
        assert(Life.Death&&Life.Death<7864);
        if(Life.Death>Last){Last=Life.Death;Root=Life.Root;}
        if(!Life.Parent&&Life.Death<C.Oldest())Old=Life.Id;
    }
    assert(Last>C.Oldest()&&Root&&Old&&R.Begin(C,Root));
    Finish(R,&C);
    for(int Tick:{Last-1,Last,7863,7864}){
        int Living=0,Children=0;
        for(const auto& Life:Frozen.Rows)if(Life.Root==Root&&Life.Entered<=Tick){
            Living+=Life.Death>Tick;
            Children+=Life.Parent==Root;
        }
        assert(R.ReadAt(Tick,V,&C)&&V.Count==1&&M.Life.Era==1&&M.Children==Children);
        assert(M.Living==Living&&M.LostAt==(Tick<Last?0:Last));
    }
    assert(R.Begin(C,Old));
    Finish(R,&C);
    assert(R.ReadAt(7864,V,&C)&&M.Life.Id==Old&&M.Life.Death&&M.Coverage==ECoverage::RecordOnly);
    assert(!M.Juvenile.Tick&&!M.Adult.Tick&&!R.CopyAt(M.Life.Death-1,Before,&C));
    Frozen.Check(C);
    Visit(C,7863);
    assert(C.Frame.Bodies.IsEmpty()&&!R.Begin(C,67)&&!R.ReadAt(7863,V,&C));
    std::printf("PASS 71013 line #%d ended %d, #%d ledger only, empty 7863, era 2 founder #67 born 7745 entered gripping 136 at 7864\n",
                Root,Last,Old);
}

void DeathAndBirth()
{
    FLumeClock C;
    assert(C.ResetRules(709,LL_RULE_WORKING_SHORE_V2));
    Visit(C,7119);
    const FSnapshot Frozen(C);
    FRecord R;
    FView V;
    assert(!C.Frame.Get(51)&&R.Begin(C,51));
    Finish(R,&C);
    assert(R.ReadAt(5561,V,&C));
    const int Earlier=V.Members[0].Children;
    assert(R.ReadAt(5562,V,&C)&&V.Members[0].Children==Earlier+1);
    assert(R.ReadAt(7094,V,&C)&&!V.Members[0].Life.Death);
    assert(R.ReadAt(7095,V,&C)&&V.Members[0].Life.Death==7095&&V.Members[0].Through==7094);
    assert(V.Members[0].Life.bHasBias);
    assert(R.Begin(C,88));
    Finish(R,&C);
    assert(R.ReadAt(7118,V,&C)&&V.Members[0].Life.Id==71);
    assert(R.ReadAt(7119,V,&C)&&V.Members[0].Life.Id==88&&V.Members[0].Life.Parent==71);
    assert(!V.Members[0].Juvenile.Tick&&!V.Members[0].Adult.Tick);
    Frozen.Check(C);
    std::puts("PASS 709 rule 101 earlier family, child 66 at 5562, exclusive death 7095, later birth 88 at 7119");
}
}

#include "Line.inl"
#include "Forms.inl"
#include "Long.inl"

int main(int argc,char** argv)
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    assert(argc==2&&!FS::exists(*FPaths::ProjectSavedDir()));
    const std::string Phase=argv[1];
    std::printf("bytes context %u history %zu stamp %zu life %zu\n",ll_size(),sizeof(LLHistory),
                ll_size()+sizeof(LLHistory),sizeof(FLifeRow));
    if(Phase=="All"||Phase=="Saves"){
        RoundTrip(LL_RULE_REFERENCE,4800);
        RoundTrip(LL_RULE_SHORE,11520);
        for(const auto& Expected:Checks)RoundTrip(Expected.Rule,9600,&Expected);
        StudyBoundary();
        Damage();
    }
    if(Phase=="All"||Phase=="Family"){
        Captures();
        LiveFamily();
        EraChange();
        DeathAndBirth();
    }
    if(Phase=="All"||Phase=="Line")CheckLine::Run();
    if(Phase=="All"||Phase=="Forms")CheckForms::Run();
    // The two-hour native run is deliberately outside the normal suite.
    if(Phase=="Long")CheckForms::Long();
}
