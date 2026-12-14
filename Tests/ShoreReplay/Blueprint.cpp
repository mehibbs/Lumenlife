// Exercise the same reader, pickup comparisons, projector and panel as Home
// and the live Bodies sheet. Only containers and file APIs are substituted.
#include "Standalone.h"
#include "../../Source/Lumenlife/LumeClock.cpp"
#include "../../Source/Lumenlife/LifeLedger.cpp"
#include "../../Source/Lumenlife/LessonMemory.cpp"
#include "../../Source/Lumenlife/SiteMemory.cpp"
#include "../../Source/Lumenlife/BlueprintRecord.cpp"
#include "../../Source/Lumenlife/BlueprintView.cpp"
#include "../../Source/Lumenlife/BlueprintSession.h"

namespace
{
using namespace LumeBlueprint;

void Ready(FBlueprintSession& S,FPanel& P,const FLumeClock* Live)
{
    int Calls=0;
    while(!P.Active()){
        assert(++Calls<110&&S.Advance(P,Live));
    }
    assert(S.Project(P,Live));
}

void Recording()
{
    FPanel P;
    FBlueprintSession S;
    assert(S.Begin(nullptr,0,0));
    Ready(S,P,nullptr);
    assert(P.Archived()&&P.Tick()==5302&&P.Id()==56&&!P.Piece()&&!P.Grip().Tick);
    const auto First=P.Attempt();
    assert(First.Piece==68&&First.Pressure<0&&First.Test.Original.Gap<0&&First.Carry==0);
    assert(!P.Observed(0,false)&&!P.Observed(0,true));
    P.Handle(EKey::Right);
    assert(S.Project(P,nullptr)&&P.Piece()==68&&P.Grip().Tick==5303&&!P.Grip().Released);
    P.Handle(EKey::R);
    assert(S.Project(P,nullptr)&&P.Tick()==5351&&P.Grip().Cause==LL_SHORE_RELEASE_GRIP);
    P.Handle(EKey::A);P.Handle(EKey::Left);
    assert(S.Project(P,nullptr)&&P.Tick()==5504&&!P.Piece()&&!P.Observed(0,true));
    const auto Last=P.Attempt();
    assert(Last.Piece==55&&Last.Pressure>.15f&&Last.Grasp>0&&Last.Carry==0);
    assert(Last.Test.Original.Result==EResult::Miss&&Last.Test.Copy.Result==EResult::SameReed);
    assert(Last.Test.Donor==51&&Last.Growth.Copy.Result==EResult::SameReed);
    assert(std::abs(Last.Test.Original.Gap-.00261306763)<1e-6);
    assert(std::abs(Last.Test.Copy.Gap+.166284561)<1e-6);
    assert(std::abs(Last.Growth.Copy.Gap+.185711861)<1e-6);
    P.Handle(EKey::C);assert(P.Comparing()&&!P.Growing());
    P.Handle(EKey::G);assert(P.Growing()&&!P.Piece());
    P.Handle(EKey::Right);
    assert(S.Project(P,nullptr)&&P.Tick()==5505&&P.Piece()==55&&!P.Comparing());
    assert(P.Grip().Test.Copy.Result==EResult::SameReed&&P.Grip().Carry>0);
    P.Handle(EKey::R);
    assert(S.Project(P,nullptr)&&P.Tick()==5507&&P.Grip().Released==5507);
    P.Handle(EKey::B);P.Handle(EKey::Three);
    assert(S.Project(P,nullptr)&&P.Id()==46&&P.Tick()==3854&&P.Piece()==76);
    assert(P.Family().Count==1&&!P.Enabled(EKey::C)&&P.Enabled(EKey::G));
    P.Handle(EKey::Escape);S.Record.Cancel();
    assert(P.Returning()&&!S.Record.Ready());
    puts("PASS recorded attempts, matched gains and ties, two releases and grandparent");
}

void LiveCut()
{
    FLumeClock Sea;
    assert(Sea.ResetRules(71038,100));
    Sea.Seek(5507);Sea.Seek(5505.375);Sea.Render();Sea.Frame.Focus=56;
    TArray<uint8> Before,After;
    assert(Sea.CopyShore(Before));
    const auto Notes=MakeUnique<LLHistory>(Sea.Record());
    const auto Run=Sea.Ledger.RunId();
    FBlueprintSession S;
    FPanel P;
    assert(S.Begin(&Sea,56,5505));
    Ready(S,P,&Sea);
    assert(!P.Archived()&&P.Bodies()&&P.Family().Count==3);
    P.Handle(EKey::A);
    assert(S.Project(P,&Sea)&&P.Piece()==55&&!P.Grip().Released&&!P.Enabled(EKey::Right));
    P.Handle(EKey::R);
    assert(P.Tick()==5505&&!P.Grip().Cause);
    assert(Sea.CopyShore(After)&&Before==After&&Sea.Ledger.RunId()==Run&&Sea.Frame.Focus==56);
    assert(!std::memcmp(Notes.Get(),&Sea.Record(),sizeof(LLHistory)));
    assert(Sea.Cursor()==5505.375&&Sea.Present()==5507);
    FBlueprintSession Quiet;
    FPanel Empty;
    assert(Quiet.Begin(&Sea,56,5290));
    Ready(Quiet,Empty,&Sea);
    Empty.Handle(EKey::J);
    assert(Empty.Missing()==EKey::J&&Empty.Tick()==5290&&!Empty.Observed(0,false));
    assert(Sea.ResetRules(71038,100)&&!S.Record.CopyAt(5505,After,&Sea));
    puts("PASS player cursor, empty history, hidden future, same-seed restart and host bytes");
}
}

int main()
{
    Recording();
    LiveCut();
}
