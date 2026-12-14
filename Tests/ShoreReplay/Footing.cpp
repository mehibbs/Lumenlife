// Headless checks for the disposable crossing projector.
#include "Standalone.h"
#include "../../Source/Lumenlife/LumeClock.cpp"
#include "../../Source/Lumenlife/LifeLedger.cpp"
#include "../../Source/Lumenlife/LessonMemory.cpp"
#include "../../Source/Lumenlife/SiteMemory.cpp"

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
}

int main()
{
    FCommandLine::Flags="-LumeProof";
    OriginalRule();
}
