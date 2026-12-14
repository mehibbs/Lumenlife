// Compile the game clock as in Tests/ShoreReplay. Only the file, string,
// arithmetic and container adapters differ from the engine. No stage ticks.
#include "Standalone.h"
#include "LumeClock.cpp"
#include "LifeLedger.cpp"
#include "LessonMemory.cpp"
#include "SiteMemory.cpp"
#include "JourneyArchive.h"
#define MakeShared std::make_shared
#include "ReadPlaces.inl"
#undef MakeShared
#include "../Performance100/NativeApi.h"
extern "C" {
__declspec(dllimport) const NativeApi* native97();
__declspec(dllimport) const NativeApi* native105();
unsigned review_rng(const void*);
unsigned review_hash(const void*,unsigned);
}
#ifdef NDEBUG
#error Enable assertions
#endif

static double Scale;
static double NowUs(){
    if(!Scale)return 0;
    LARGE_INTEGER Value;
    assert(QueryPerformanceCounter(&Value));
    return double(Value.QuadPart)*Scale;
}
#include "Family.h"

static constexpr unsigned Rules[]={3,4,100,101};
static void Visit(FLumeClock& Live,int Tick){
    Live.Seek(Tick);
    Live.Render();
    assert(Live.Cursor()==Tick&&Live.Frame.Tick==Tick&&Live.Record().tick==Tick&&Live.Sample().tick==Tick);
    assert(Live.Frame.Seed==Live.Sample().seed&&Live.Frame.Epoch==Live.Record().epoch);
    assert(Live.Ledger.Complete()&&Live.Frame.Bodies.Num()==Live.Sample().count);
}

// An unobserved, independent history with no checkpoint, export or ledger.
// Compare against both historical ecologies and the preceding core. The
// legacy DLL only writes its own prefix. Disabled bytes must stay zero.
struct FControl
{
    const NativeApi* Api;
    TArray<uint8> State;
    TUniquePtr<LLHistory> Notes=MakeUnique<LLHistory>();
    FControl(unsigned Seed,int Mode,bool Legacy){
        Api=Legacy?native97():native105();
        assert(Api->historyBytes==sizeof(LLHistory)&&Api->contextBytes<=ll_size()&&(!Legacy||Mode<2));
        State.SetNumZeroed(ll_size());
        Api->start(State.GetData(),Notes.Get(),Seed,Mode);
    }
    void To(int Tick){
        assert(Tick>=Notes->tick);
        Api->history(State.GetData(),Notes.Get(),Tick-Notes->tick);
        assert(Tick==Notes->tick&&Api->valid(State.GetData()));
    }
};

static void EqualLives(const FLumeClock& Live,const TArray<FLifeRow>& First){
    TArray<FLifeRow> Rows;
    Live.Ledger.ReadAt(Live.Frame.Tick,Rows);
    assert(Rows.Num()==First.Num()&&Rows.Num()==Live.Record().serial);
    // Exclude tail padding. All preceding fields have 4-byte widths until the two flags.
    static_assert(offsetof(FLifeRow,bHasBody)==108&&offsetof(FLifeRow,bHasBias)==109);
    for(int I=0;I<Rows.Num();I++)assert(!std::memcmp(&Rows[I],&First[I],110));
}

struct FMeasures
{
    double Save=0,Restore=0,FamilyUs=0,PlacesUs=0,MapUs=0;
    unsigned Json=0,Branch=0;
    int Bytes=0,Slices=0,Tracks=0,Sites=0,Trips=0,Complete=0;
    size_t TrackCapacity=0;
};

// Use the same test access point as the district regression, in this executable only.
struct FDistrictSession
{
    static void Equal(const FLumeClock& Live,const FControl& Ref){
        assert(Live.Source()==Ref.State&&Live.Frame.Tick==Ref.Notes->tick);
        assert(ll_rules(Ref.State.GetData())==Live.Frame.Rules);
        assert(!std::memcmp(&Live.Record(),Ref.Notes.Get(),sizeof(LLHistory)));
        for(const auto& Body:Live.Frame.Bodies){
            FLifeRow Row;
            assert(Live.Ledger.ReadOne(Body.Id,Live.Frame.Tick,Row));
            assert(Row.Era==Live.Frame.Epoch&&Body.Birth==Row.Birth&&Body.Generation==Row.Gen);
            assert(Body.Parent==Row.Parent&&Body.Pairs==Row.Pairs&&!Row.Death);
        }
    }

    static FMeasures RoundTrip(FLumeClock& Live,const FControl& Ref,int Focus=0){
        Equal(Live,Ref);
        if(!Focus&&!Live.Frame.Bodies.IsEmpty())Focus=Live.Frame.Bodies[0].Id;
        assert(!Focus||Live.Frame.Get(Focus));
        Live.Frame.Focus=Focus;
        const auto Original=Live.Ledger.RunId();
        FMeasures M;
        double Start=NowUs();
        const FString First=Live.Export();
        M.Save=NowUs()-Start;
        assert(!First.IsEmpty()&&FS::path(*First).parent_path().filename()=="ProofWorlds106");
        FString Before;
        assert(FFileHelper::LoadFileToString(Before,*First));
        M.Json=review_hash(*Before,Before.Len());
        M.Bytes=Before.Len();
        TArray<FLifeRow> Lives;
        Live.Ledger.ReadAt(Live.Frame.Tick,Lives);
        const auto List=Live.Library();
        const auto* Match=List.FindByPredicate([&](const FSeaSave& S){return S.Leaf==FPaths::GetCleanFilename(First);});
        assert(Match&&Match->Rules==Live.Frame.Rules&&Match->Seed==Live.Frame.Seed);
        assert(Match->Tick==Live.Frame.Tick&&Match->Focus==Focus&&!Match->bAuto);
        auto Wrong=*Match;
        Wrong.Rules=Wrong.Rules==3?4:3;
        assert(!Live.Restore(Wrong)&&Live.Ledger.RunId()==Original);
        Equal(Live,Ref);
        Start=NowUs();
        const bool OK=Live.Restore(*Match);
        M.Restore=NowUs()-Start;
        assert(OK&&Live.Ledger.RunId()!=Original&&Live.Cursor()==Match->Tick&&Live.Present()==Match->Tick);
        assert(Live.Frame.Focus==Focus&&!Live.InPast()&&Live.Frame.Seed==Match->Seed);
        Equal(Live,Ref);
        EqualLives(Live,Lives);
        const FString Second=Live.Export();
        FString After;
        assert(!Second.IsEmpty()&&Second!=First&&FFileHelper::LoadFileToString(After,*Second)&&Before==After);
        return M;
    }

    static TSharedPtr<FPlaceView> Observe(const FLumeClock& Live,FMeasures& M){
        const auto Token=Live.Ledger.RunId();
        const auto Focus=Live.Frame.Focus;
        const auto Cursor=Live.Cursor();
        const auto Tick=Live.Frame.Tick;
        const auto Start=NowUs();
        FLifeExplorer FamilyData;
        Live.Ledger.ReadAt(Tick,FamilyData.Rows);
        M.Branch=Family(FamilyData);
        M.FamilyUs=NowUs()-Start;
        assert(FamilyData.Rows.Num()==Live.Record().serial);
        const auto Begin=NowUs();
        auto View=Live.ReadPlaces();
        assert(View&&View->Reader&&View->Run==Token);
        auto& R=*View->Reader;
        while(!R.Failed&&!R.Book.Ready){R.Step(8);assert(++M.Slices<=640);}
        M.PlacesUs=NowUs()-Begin;
        assert(!R.Failed&&R.Book.Ready&&R.MatchesCursor(Live.Source().GetData(),ll_size()));
        assert(R.Book.Through==Tick&&R.Book.From==Live.Oldest()&&R.Book.Epoch==Live.Frame.Epoch);
        M.Tracks=int(R.Book.Tracks.size());
        for(const auto& Pair:R.Book.Tracks){
            const auto& T=Pair.second;
            M.TrackCapacity+=T.Points.capacity()*sizeof(LumePlaces::FPoint)+T.Holds.capacity()*sizeof(LumePlaces::FHold);
        }
        LumeDistrict::FMap Map;
        const auto MapStart=NowUs();
        const bool Built=Map.Build(R.Book);
        M.MapUs=NowUs()-MapStart;
        assert(Built==Map.Ready);
        M.Complete=Built?int(Map.Complete):-1;
        M.Sites=Map.SiteCount;
        M.Trips=Map.TotalTrips;
        assert(Live.Ledger.RunId()==Token&&Live.Frame.Focus==Focus&&Live.Cursor()==Cursor);
        return View;
    }

    static void Report(const FLumeClock& Live,int Round,int Order,int Repeat,double Seek,const FMeasures& M){
        if(!Scale)return;
        const int Tick=Live.Frame.Tick;
        LLShoreHashes H{};
        assert(Live.ShoreHashes(H)&&Live.Rewind.Num()==std::min(32,Live.Present()/160+1));
        const size_t Stamp=ll_size()+sizeof(LLHistory);
        size_t Ring=0,Reel=0;
        for(const auto& S:Live.Rewind){
            assert(S.Notes&&S.Tick==S.Notes->tick&&S.Data.size()==ll_size());
            Ring+=S.Data.size()+sizeof(LLHistory);
        }
        for(const auto& S:Live.Reel)Reel+=S.Data.size()+(S.Notes?sizeof(LLHistory):0);
        assert(Ring==Live.Rewind.size()*Stamp&&Live.Bookmarks.IsEmpty());
        const size_t Buffers=Live.Active.size()+Live.LookAhead.size()+Live.Preview.size()
            +2*sizeof(LLHistory)+2*sizeof(LLPicture);
        PROCESS_MEMORY_COUNTERS_EX Mem{};
        assert(GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&Mem),sizeof Mem));
        const auto& F=Live.Frame;
        std::printf("%d,%d,%u,%d,%d,%d,%d,%d,%d,%d,%d,%u,%u,%u,%u,%u,%u,%u,%u,",
            Round,Order,F.Rules,Tick,Repeat,Live.Present(),Live.Oldest(),F.Epoch,F.Focus,F.Bodies.Num(),
            Live.Record().serial,review_rng(Live.Source().GetData()),Live.StateHash(),Live.TideHash(),Live.SocialHash(),
            H.rules,H.body,H.lights,review_hash(&Live.Record(),sizeof(LLHistory)));
        std::printf("%u,%d,%u,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,",
            M.Json,M.Bytes,ll_size(),sizeof(LLHistory),sizeof(FLifeRow),Ring,Reel,Buffers,Live.Ledger.Num()*sizeof(FLifeRow),
            M.TrackCapacity,Mem.WorkingSetSize,Mem.PrivateUsage,Mem.PeakWorkingSetSize);
        std::printf("%u,%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f\n",
            M.Branch,M.Slices,M.Tracks,M.Sites,M.Trips,M.Complete,Seek,M.Save,M.Restore,M.FamilyUs,M.PlacesUs,M.MapUs);
        std::fflush(stdout);
    }
    static void Long(int Mode,int Round,int Order,bool Check){
        FLumeClock Live;
        assert(Live.ResetRules(709,Rules[Mode]));
        FControl Ref(709,Mode,Round==2&&Mode<2);
        const int Early=Check?160:9600,Middle=Check?277:28800,Late=Check?320:115200;
        for(int Tick:{0,Early,Middle,Late}){
            const auto Start=NowUs();
            Visit(Live,Tick);
            const double Seek=NowUs()-Start;
            if(Tick==Late)Ref.To(Late-1);
            if(Tick!=Late)Ref.To(Tick);
            FMeasures M;
            if(Tick==Late){
                auto Before=Ref.State;
                auto Notes=MakeUnique<LLHistory>(*Ref.Notes);
                Ref.To(Tick);
                M=RoundTrip(Live,Ref);
                if(!Check)Observe(Live,M);
                const auto Token=Live.Ledger.RunId();
                const auto Focus=Live.Frame.Focus;
                Report(Live,Round,Order,0,Seek,M);
                for(int I=1;I<=(Check?1:8);I++){
                    const auto RewindStart=NowUs();
                    Visit(Live,Late-1);
                    const double Us=NowUs()-RewindStart;
                    assert(Live.InPast()&&Live.Source()==Before&&Live.Present()==Late);
                    assert(!std::memcmp(&Live.Record(),Notes.Get(),sizeof(LLHistory)));
                    assert(Live.Active==Ref.State&&!std::memcmp(Live.LiveNotes.Get(),Ref.Notes.Get(),sizeof(LLHistory)));
                    Report(Live,Round,Order,I,Us,{});
                    Visit(Live,Late);
                    Equal(Live,Ref);
                    assert(Live.Frame.Focus==Focus&&Live.Ledger.RunId()==Token&&!Live.InPast());
                }
                if(!Check){
                    // Exercise the true lower bound too. Never time it as a 159-step jump.
                    Visit(Live,Late-4800);
                    assert(Live.InPast()&&Live.Source()==Live.Rewind[1].Data&&Live.Oldest()==Late-4800);
                    Visit(Live,Late);
                    Equal(Live,Ref);
                }
                continue;
            }
            Equal(Live,Ref);
            if(Tick==Early){
                M=RoundTrip(Live,Ref);
                if(!Check)Observe(Live,M);
            }
            Report(Live,Round,Order,0,Seek,M);
        }
        const int End=Check?480:116080;
        const auto Start=NowUs();
        Visit(Live,End);
        const double Seek=NowUs()-Start;
        Ref.To(End);
        Equal(Live,Ref);
        FMeasures M;
        const auto View=Observe(Live,M);
        assert(View->Run==Live.Ledger.RunId());
        Equal(Live,Ref);
        Report(Live,Round,Order,0,Seek,M);
    }
};
#include "Stories.h"

int main(int argc,char** argv){
    if(argc!=2)return 2;
    const std::string Action=argv[1];
    const bool Check=Action=="check";
    if(!Check){
        LARGE_INTEGER Hz;
        assert(QueryPerformanceFrequency(&Hz)&&Hz.QuadPart>0);
        Scale=1e6/double(Hz.QuadPart);
    }
    FCommandLine::Flags="-LumeProof";
    assert(!FS::exists(*FPaths::ProjectSavedDir()));
    if(Action=="family")Synthetic(false);
    else if(Action=="stories")Stories();
    else if(Check||Action=="long"){
        if(!Check)puts("round,order,rule,tick,repeat,present,oldest,epoch,focus,pop,lives,rng,world,tide,memory,rules,body,lights,history,json,saveBytes,contextBytes,historyBytes,rowBytes,ringBytes,reelBytes,bufferBytes,ledgerPayload,trackCapacity,workingSet,privateBytes,peakWS,branch,slices,tracks,sites,trips,complete,advanceUs,saveUs,restoreUs,familyUs,placesUs,mapUs");
        for(int Round=1;Round<=(Check?1:2);Round++)for(int Order=1;Order<=4;Order++)
            FDistrictSession::Long(Round==1?Order-1:4-Order,Round,Order,Check);
        if(Check)puts("PASS four untimed rule saves, independent history, 159-tick replay, family, Places and continuation");
    }else return 2;
    return std::ferror(stdout)!=0;
}
