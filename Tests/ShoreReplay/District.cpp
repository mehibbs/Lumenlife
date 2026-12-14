// Headless checks of traveller observations and the disposable district camera.
#include "Standalone.h"
#include "../../Source/Lumenlife/LumeClock.h"

static int Steps;
static void CountHistory(void* World,LLHistory* History,int Ticks)
{
    Steps+=Ticks;
    ll_history_step(World,History,Ticks);
}
#define ll_history_step CountHistory
#include "../../Source/Lumenlife/LumeClock.cpp"
#undef ll_history_step
#include "../../Source/Lumenlife/LifeLedger.cpp"
#include "../../Source/Lumenlife/LessonMemory.cpp"
#include "../../Source/Lumenlife/SiteMemory.cpp"
#define MakeShared std::make_shared
#include "ReadPlaces.inl"
#undef MakeShared

struct FDistrictSession
{
    static TSharedPtr<FPlaceView> Observe(const FLumeClock& Live)
    {
        auto View=Live.ReadPlaces();
        assert(View&&View->Run==Live.Ledger.RunId());
        auto& R=*View->Reader;
        while(!R.Failed&&!R.Book.Ready)R.Step(8);
        assert(!R.Failed&&R.Book.Ready&&R.MatchesCursor(Live.Source().GetData(),ll_size()));
        return View;
    }

    static void Check(const FLumeClock& Live,const FPlaceView& View,int Id,int Tick,FLumeClock& Camera)
    {
        Steps=0;
        assert(Live.ProjectDistrict(View,Id,Tick,Camera));
        assert(Steps>=0&&Steps<160&&Camera.bStudy&&Camera.Frame.Focus==Id);
        assert(Camera.Cursor()==Tick&&Camera.Present()==Tick&&Camera.Oldest()==Tick);
        assert(Camera.Record().tick==Tick&&Camera.Record().epoch==View.Reader->Book.Epoch);
        assert(Camera.Sample().tick==Tick&&Camera.Frame.Tick==Tick&&Camera.Frame.Time==Tick/16.f);
        assert(Camera.Frame.Seed==Live.Frame.Seed&&Camera.Frame.Rules==Live.Frame.Rules);
        assert(Camera.Frame.Epoch==Live.Frame.Epoch&&Camera.Frame.Height==Live.Frame.Height);
        const auto& Track=View.Reader->Book.Tracks.at(Id);
        const auto* Body=Camera.Frame.Get(Id);
        assert(Body&&Body->Birth==Track.Birth&&Body->Generation==Track.Generation);
        assert(Body->Position.X==10*Track.At(Tick).X&&Body->Position.Y==10*Track.At(Tick).Y);
        assert(Body->bHasShoreBody==Live.IsWorkingShore());
        assert(Camera.Rewind.IsEmpty()&&Camera.Reel.IsEmpty()&&Camera.Preview.IsEmpty());
        assert(!Camera.Next&&Camera.LookAhead.IsEmpty()&&!Camera.Ledger.Num()&&!Camera.CanResume());
        Camera.Seek(Tick+1);
        assert(Camera.Cursor()==Tick&&Camera.Export().IsEmpty()&&Camera.Export(true).IsEmpty());
        assert(Camera.Library().IsEmpty()&&!Camera.ReadPlaces()&&!FS::exists(*FPaths::ProjectSavedDir()));
    }

    static void Modes()
    {
        FLumeClock Camera;
        for(uint32 Rule:{LL_RULE_WILD,LL_RULE_SOCIAL,LL_RULE_WORKING_SHORE_V1,LL_RULE_WORKING_SHORE_V2}){
            FLumeClock Live;
            assert(Live.ResetRules(709,Rule));
            auto Control=Live.Active;
            auto Expected=MakeUnique<LLHistory>(Live.Record());
            // A retained input cannot be recovered by starting a clean seed.
            assert(ll_nudge(Live.Active.GetData(),1,326,514));
            Live.Rewind[0].Data=Live.Active;
            assert(ll_nudge(Control.GetData(),1,326,514));
            Live.Seek(339.5);Live.Render();
            const int Id=Live.Frame.Bodies[0].Id;
            Live.Frame.Focus=Id;
            const auto Before=Live.Active;
            const auto PlayerNotes=MakeUnique<LLHistory>(Live.Record());
            const auto Run=Live.Ledger.RunId();
            const auto View=Observe(Live);
            assert(!Live.ProjectDistrict(*View,Id,159,Live));
            for(int Tick:{0,159,160,161,339}){
                ll_history_step(Control.GetData(),Expected.Get(),Tick-Expected->tick);
                Check(Live,*View,Id,Tick,Camera);
                assert(Camera.Active==Control&&!std::memcmp(&Camera.Record(),Expected.Get(),sizeof *Expected));
                if(Tick==161)assert(Steps==1);
            }
            Check(Live,*View,Id,159,Camera);
            assert(Steps==159);
            const auto At=Camera.Active;
            const auto Reject=[&](){
                assert(!Live.ProjectDistrict(*View,Id,160,Camera));
                assert(Camera.Active==At&&Camera.Cursor()==159&&Camera.Frame.Tick==159&&Camera.Frame.Focus==Id);
            };
            auto& R=*View->Reader;
            auto& Track=R.Book.Tracks.at(Id);
            assert(!Live.ProjectDistrict(*View,Id,-1,Camera)&&!Live.ProjectDistrict(*View,Id,340,Camera));
            assert(!Live.ProjectDistrict(*View,-1,160,Camera)&&!Camera.ProjectDistrict(*View,Id,159,Live));
            const auto Position=Track.At(160);
            Track.Points[160-Track.First].X=0;
            Reject();Track.Points[160-Track.First]=Position;
            ++Track.Birth;Reject();--Track.Birth;
            ++Live.Frame.Epoch;Reject();--Live.Frame.Epoch;
            ++Live.Frame.Seed;Reject();--Live.Frame.Seed;
            ++Live.Frame.Rules;Reject();--Live.Frame.Rules;
            R.Failed=true;Reject();R.Failed=false;
            View->Run=FGuid::NewGuid();Reject();View->Run=Run;
            assert(Live.Active==Before&&Live.Cursor()==339.5&&Live.Frame.Focus==Id&&Live.Ledger.RunId()==Run);
            assert(!std::memcmp(PlayerNotes.Get(),&Live.Record(),sizeof *PlayerNotes));
            assert(ll_nudge(Live.Active.GetData(),1,350,506));
            Reject(); // identical tick and run, changed world
            assert(Live.ResetRules(709,Rule));
            Live.Seek(339.5);Live.Render();Reject();
            std::printf("PASS rule %u nudged checkpoint, history, 159-step jump, single-step reuse, invalidation\n",Rule);
        }
        assert(Camera.ResetStudy(709,LL_RULE_WORKING_SHORE_V1));
        assert(!Camera.Record().tick&&!Camera.Sample().count);
        Camera.Render();
        assert(Camera.Frame.Tick==0&&Camera.Frame.Rules==LL_RULE_WORKING_SHORE_V1);
    }

    static void RewindLimit()
    {
        FLumeClock Live,Camera;
        assert(Live.ResetRules(709,LL_RULE_WILD));
        Live.Seek(4819.5);Live.Render();
        const auto View=Observe(Live);
        const auto& B=View->Reader->Book;
        assert(B.Start==19&&B.Through-B.Start==4800);
        for(const auto& Row:B.Tracks)if(Row.second.First==B.Start){
            Check(Live,*View,Row.first,B.Start,Camera);
            assert(!Live.ProjectDistrict(*View,Row.first,B.Start-1,Camera));
            Live.Seek(4818.75);Live.Render();
            assert(!Live.ProjectDistrict(*View,Row.first,B.Start,Camera));
            assert(Camera.Cursor()==B.Start&&Camera.Record().tick==B.Start);
            std::puts("PASS oldest tick at 4800, hidden checkpoint prefix and moved cursor rejected");
            return;
        }
        assert(false);
    }

    static void Traveller()
    {
        constexpr int Id=312,First=22017,Last=22270;
        FLumeClock Live,Camera;
        assert(Live.ResetRules(71014,LL_RULE_WILD));
        Live.Seek(22384.5);Live.Render();Live.Seek(Last+.25);Live.Render();
        assert(Live.InPast()&&Live.Frame.Epoch==2);
        Live.Frame.Focus=Live.Frame.Bodies[0].Id;
        const int Focus=Live.Frame.Focus;
        const auto Active=Live.Active,Preview=Live.Preview,LookAhead=Live.LookAhead;
        const auto Run=Live.Ledger.RunId();
        const auto Notes=MakeUnique<LLHistory>(Live.Record());
        const auto View=Observe(Live);
        auto& Book=View->Reader->Book;
        assert(Book.Epoch==2&&Book.Through==Last&&Book.Start<=First&&Book.FirstId>1);
        const auto& Path=Book.Tracks.at(Id);
        assert(Path.First<=First&&Path.Last()>=Last&&Path.HoldsKnown);
        TArray<uint8> Reference;
        Reference.SetNumZeroed(ll_size());
        ll_init_wild(Reference.GetData(),71014);
        auto Expected=MakeUnique<LLHistory>();
        ll_history_init(Reference.GetData(),Expected.Get());
        int Held=0;
        for(int T=First;T<=Last;++T){
            ll_history_step(Reference.GetData(),Expected.Get(),T-Expected->tick);
            Check(Live,*View,Id,T,Camera);
            assert(T==First||Steps<=1);
            assert(Camera.Active==Reference&&!std::memcmp(&Camera.Record(),Expected.Get(),sizeof *Expected));
            Held+=Camera.Frame.Get(Id)->Holding!=0;
        }
        assert(Reference==Preview);
        assert(!Live.ProjectDistrict(*View,Id,Last+1,Camera)&&!Live.ProjectDistrict(*View,Id,Book.Start-1,Camera));
        assert(!Live.ProjectDistrict(*View,Book.FirstId-1,Last,Camera));
        Check(Live,*View,Id,First,Camera);
        const uint32 FirstHash=Camera.StateHash();
        Check(Live,*View,Id,Last,Camera);
        assert(Camera.Active==Preview);
        Check(Live,*View,Id,First,Camera);
        assert(Camera.StateHash()==FirstHash);

        // Validate real reciprocal grips, including the clipped edges of
        // an interval. Reject the same material under a different pickup.
        int Spans=0;
        for(auto& Row:Book.Tracks){
            const auto Who=Row.first;
            auto& Track=Row.second;
            assert(Track.HoldsKnown);
            int End=Track.First-1;
            for(auto& Hold:Track.Holds){
                assert(Hold.First>End&&Hold.First<=Hold.Last&&Hold.Last<=Track.Last());
                assert(Hold.Piece>=1&&Hold.Piece<=MAT_MAX&&Hold.Born<=Hold.Grab&&Hold.Grab<=Hold.First);
                End=Hold.Last;
                if(!Spans){
                    Check(Live,*View,Who,Hold.First,Camera);
                    const auto& P=Camera.Sample().materials.pieces[Hold.Piece-1];
                    assert(P.owner==Who&&P.born==Hold.Born&&P.grabTick==Hold.Grab);
                    ++Hold.Grab;
                    assert(!Live.ProjectDistrict(*View,Who,Hold.Last,Camera));
                    --Hold.Grab;
                    Check(Live,*View,Who,Hold.Last,Camera);
                }
                ++Spans;
            }
        }
        assert(Spans>0&&Live.Active==Active&&Live.Preview==Preview&&Live.LookAhead==LookAhead);
        assert(Live.Cursor()==Last+.25&&Live.Present()==22384&&Live.Frame.Focus==Focus&&Live.Ledger.RunId()==Run);
        assert(!std::memcmp(&Live.Record(),Notes.Get(),sizeof *Notes));
        std::printf("PASS 71014 era 2 actor %d born %d ticks %d..%d, %d exact poses, %d held, %d spans, world %u -> %u, live %d cursor %.2f\n",
            Id,Path.Birth,First,Last,Last-First+1,Held,Spans,FirstHash,Live.StateHash(),Live.Present(),Live.Cursor());
    }
};

namespace
{
    void Holds()
    {
        using namespace LumePlaces;
        assert(!FTrack{}.HoldsKnown);
        auto P=MakeUnique<LLPicture>();
        P->seed=709;P->epoch=1;P->wild=1;P->count=2;P->materials.count=1;
        P->actors[0].id=1;P->actors[1].id=2;
        auto& Reed=P->materials.pieces[0];
        Reed.born=2;Reed.grabTick=7;
        FBook B(709,1,1,10,16);
        for(int T=10;T<=16;++T){
            P->tick=T;
            Reed.owner=T==12?0:1;
            P->actors[0].holding=Reed.owner?1:0;
            if(T==13||T==14)Reed.grabTick=T;
            if(T==15)Reed.born=Reed.grabTick=T;
            assert(B.Observe(*P));
        }
        assert(B.Finish());
        const auto& A=B.Tracks.at(1);
        assert(A.HoldsKnown&&A.Holds.size()==4);
        assert(A.Holds[0].First==10&&A.Holds[0].Last==11&&A.Holds[0].Grab==7&&A.Holds[0].Piece==1);
        assert(A.Holds[1].First==13&&A.Holds[1].Last==13&&A.Holds[1].Grab==13);
        assert(A.Holds[2].First==14&&A.Holds[2].Last==14&&A.Holds[2].Born==2);
        assert(A.Holds[3].First==15&&A.Holds[3].Last==16&&A.Holds[3].Born==15);
        assert(B.Tracks.at(2).HoldsKnown&&B.Tracks.at(2).Holds.empty());
        FBook Bad(709,1,1,16,16);
        Reed.owner=2;
        assert(Bad.Observe(*P)&&Bad.Finish()&&!Bad.Tracks.at(1).HoldsKnown);
        assert(!Bad.Tracks.at(2).HoldsKnown);
        std::puts("PASS clipped pickups, release, immediate regrip, slot reuse, free and inconsistent hands");
    }
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    FCommandLine::Flags="-LumeProof";
    Holds();
    FDistrictSession::Modes();
    FDistrictSession::RewindLimit();
    FDistrictSession::Traveller();
}
