// Disposable Places and renewal projections. The tests own the native copy.
#include "Standalone.h"
#include "../../Source/Lumenlife/LumeClock.cpp"
#include "../../Source/Lumenlife/LifeLedger.cpp"
#include "../../Source/Lumenlife/LessonMemory.cpp"
#include "../../Source/Lumenlife/SiteMemory.cpp"
#include "../../Source/Lumenlife/PlaceHistory.h"

struct FRenewalSession
{
    static void Show(FLumeClock& Projector,const TArray<uint8>& Verified)
    {
        const int Tick=ll_tick(Verified.GetData());
        Projector.Active=Verified;Projector.At=Tick;Projector.LastTick=INDEX_NONE;
        Projector.Render();
        const auto& Frame=Projector.Frame;
        const auto& Picture=Projector.Sample();
        assert(Tick==Frame.Tick&&Frame.Time==Tick/16.f&&Picture.tick==Tick);
        assert(Frame.Seed==Picture.seed&&Frame.Epoch==Picture.epoch&&Frame.Rules==ll_rules(Verified.GetData()));
        assert(Frame.bWild&&!Projector.IsWorkingShore()&&Projector.HasSocialMemory()==(Frame.Rules==LL_RULE_SOCIAL));
        assert(Projector.Active==Verified&&Projector.Rewind.IsEmpty()&&Projector.Reel.IsEmpty());
        assert(!Projector.Next&&Projector.LookAhead.IsEmpty()&&Projector.Ledger.Num()==0);
        assert(!Projector.CanResume()&&Projector.Export().IsEmpty()&&Projector.Export(true).IsEmpty());
        assert(Projector.Library().IsEmpty()&&!Projector.ResumeLatest());
        assert(Frame.Bodies.Num()==Picture.count&&Frame.Fronds.Num()==Picture.materials.count);
        for(int I=0;I<Picture.count;++I){
            const auto& A=Picture.actors[I];
            const auto& B=Frame.Bodies[I];
            assert(B.Id==A.id&&B.Birth==A.birthTick&&B.Energy==A.energy&&B.Holding==A.holding);
            assert(B.Position.X==10*A.x&&B.Position.Y==10*A.y);
            assert(!B.bHasShoreBody&&!B.bHasShoreGrip&&!B.ShoreBody.scope.complete&&!B.ShoreGrip.activePair);
        }
        for(int I=0;I<Picture.materials.count;++I){
            const auto& A=Picture.materials.pieces[I];
            const auto& B=Frame.Fronds[I];
            assert(B.Id==I+1&&B.Born==A.born&&B.Owner==A.owner&&B.Maker==A.maker&&B.Placed==A.placed);
            assert(B.Revision==A.revision&&B.Position.X==10.*A.x&&B.Position.Y==10.*A.y);
        }
        Projector.Seek(Tick+1);
        assert(Projector.Oldest()==Tick&&Projector.Cursor()==Tick&&Projector.Active==Verified);
        TArray<uint8> Copy;
        assert(!Projector.CopyShore(Copy)&&!Projector.CopyShoreAt(Tick,Copy)&&Copy.IsEmpty());
    }
};

namespace
{
    using namespace LumePlaces;

    FSelection SelectVisit(const FBook& B,int Id,int Tick)
    {
        FSelection Choice;
        for(int I=0;I<int(B.Pages[0].size());++I){
            const auto& Site=B.Sites[B.Pages[0][I]];
            for(int J=0;J<int(Site.Uses.size());++J)if(Site.Uses[J].Tick==Tick&&Site.Uses[J].Id==Id){
                Choice.Select(B,0,I,J);
                return Choice;
            }
        }
        assert(false);
        return Choice;
    }

    void History()
    {
        constexpr int First=13894-Window;
        TArray<uint8> Stamp,Cursor;
        Stamp.SetNumZeroed(ll_size());
        ll_init_wild(Stamp.GetData(),71003);
        ll_step(Stamp.GetData(),First-First%160);
        Cursor=Stamp;
        const auto Original=Stamp;
        FHistory H;
        for(int T:{12584,12585,13893,13894}){
            ll_step(Cursor.GetData(),T-ll_tick(Cursor.GetData()));
            const auto At=Cursor;
            FReader R(Stamp.GetData(),Cursor.GetData(),71003,1,1,First);
            H.Build(R,{});
            assert(!H.Open&&H.Entries.empty()&&!H.Complete);
            while(!R.Failed&&!R.Book.Ready)R.Step(8);
            assert(!R.Failed&&R.Book.Ready&&R.Rules==LL_RULE_WILD&&Cursor==At&&Stamp==Original);
            const auto Choice=SelectVisit(R.Book,105,10132);
            H.Build(R,Choice);
            assert(H.Open&&H.Complete&&H.First==First&&H.Through==T);
            int Releases=0,Deaths=0,Guests=0;
            for(const auto& E:H.Entries){
                assert(E.Tick>=First&&E.Tick<=T&&E.Released<=E.Tick&&E.MoverDied<=E.Tick);
                assert(E.bCauseKnown==(E.Causes!=0));
                if(E.Kind==EEntry::Repair&&E.Id==105&&E.Piece==118&&E.Tick==12585){
                    assert(E.Other==115&&E.Released==E.Tick&&E.MoverDied==E.Tick);
                    ++Releases;
                }
                if(E.Kind==EEntry::Death&&E.Id==105){
                    assert(E.Tick==12585&&E.Released==12585&&E.MoverDied==12585);
                    ++Deaths;
                }
                if(E.Kind==EEntry::Visit&&E.Id==148&&E.Tick==13894){
                    assert(E.Other==105&&E.Piece==118&&E.Released==12585&&E.MoverDied==12585);
                    ++Guests;
                }
            }
            assert(Releases==(T>=12585)&&Deaths==Releases&&Guests==(T>=13894));
            R.MoveCauses.clear();
            H.Build(R,Choice);
            assert(H.Complete&&H.bCauseGap);
            for(const auto& E:H.Entries)assert(!E.bCauseKnown&&!E.Causes);
            R.Events.Complete=false;
            H.Build(R,Choice);
            assert(H.Open&&!H.Complete&&H.bCauseGap&&H.Entries.empty());
        }
        std::printf("PASS 71003 clipped release and death at 12585, guest at 13894, gaps, %zu bytes per history row\n",sizeof(FEntry));
    }

    void RuleIdentity()
    {
        TArray<uint8> A,B;
        A.SetNumZeroed(ll_size());B.SetNumZeroed(ll_size());
        assert(ll_init_rules(A.GetData(),709,LL_RULE_WILD));
        for(uint32 Rule:{LL_RULE_WORKING_SHORE_V1,LL_RULE_WORKING_SHORE_V2}){
            assert(ll_init_rules(B.GetData(),709,Rule));
            FReader Wrong(A.GetData(),B.GetData(),709,1,1,0);
            assert(Wrong.Failed&&!Wrong.Book.Ready);
            A=B;
            ll_step(B.GetData(),16);
            FReader R(A.GetData(),B.GetData(),709,1,1,0);
            R.Step(17);
            assert(!R.Failed&&R.Book.Ready&&R.Rules==Rule);
        }
        std::puts("PASS rejected mismatched rules and verified both Working Shore readers");
    }

    void Project()
    {
        FLumeClock Player,Camera;
        assert(Player.ResetRules(709,LL_RULE_WILD));
        Player.Seek(161);Player.Render();Player.Seek(160.25);Player.Render();
        const auto Run=Player.Ledger.RunId();
        const auto Hash=Player.StateHash();
        assert(Camera.ResetStudy(709,LL_RULE_WORKING_SHORE_V1));
        Camera.Render();
        assert(Camera.Frame.Bodies.Num()&&Camera.Frame.Bodies[0].bHasShoreBody);
        for(uint32 Rule:{LL_RULE_WILD,LL_RULE_SOCIAL}){
            const unsigned Seed=Rule==LL_RULE_WILD?71003:71012;
            const int Tick=Rule==LL_RULE_WILD?12585:13216;
            TArray<uint8> Before,After,Map;
            Before.SetNumZeroed(ll_size());Map.SetNumZeroed(181*118);
            assert(ll_init_rules(Before.GetData(),Seed,Rule));
            ll_map(Before.GetData(),Map.GetData());
            assert(!Player.ResetStudy(Seed,Rule)&&Camera.ResetStudy(Seed,Rule));
            assert(Camera.Frame.Height==Map&&!Camera.ResetRules(Seed,Rule));
            ll_step(Before.GetData(),Tick-1);
            After=Before;
            ll_step(After.GetData(),1);
            for(const auto* Image:{&Before,&After,&Before}){
                FRenewalSession::Show(Camera,*Image);
                if(Rule==LL_RULE_WILD){
                    const auto& Reed=Camera.Frame.Fronds[117];
                    if(Image==&Before)assert(Camera.Frame.Get(105)&&Reed.Owner==105&&Reed.Placed<Tick);
                    else assert(!Camera.Frame.Get(105)&&!Reed.Owner&&Reed.Maker==105&&Reed.Placed==Tick);
                }
            }
            assert(ll_valid(Before.GetData())&&ll_valid(After.GetData()));
            std::printf("PASS archive %u rule %u ticks %d/%d/%d hashes %u %u %u, no Working Shore data\n",
                Seed,Rule,Tick-1,Tick,Tick-1,ll_hash(After.GetData()),ll_tide_hash(After.GetData()),ll_social_hash(After.GetData()));
        }
        assert(!Camera.ResetStudy(709,LL_RULE_SHORE)&&!Camera.ResetStudy(709,LL_RULE_REFERENCE));
        assert(Player.StateHash()==Hash&&Player.Ledger.RunId()==Run&&Player.InPast()&&Player.Cursor()==160.25);
        assert(Player.Present()==161&&!FS::exists(*FPaths::ProjectSavedDir()));
    }
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    FCommandLine::Flags="-LumeProof";
    Project();
    History();
    RuleIdentity();
}
