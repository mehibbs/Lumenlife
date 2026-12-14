#include "../ShoreReplay/Standalone.h"
#include "LumeClock.cpp"
#include "LifeLedger.cpp"
#include "LessonMemory.cpp"
#include "SiteMemory.cpp"
#include "ObservationRoute.h"
#include "ObservationPlace.h"
#include "PlaceView.h"
#include "Controls.inl"

#ifdef NDEBUG
#error Assertions required
#endif

struct FDistrictSession
{
    static const auto& Active(const FLumeClock& Clock) { return Clock.Active; }
    static const auto& History(const FLumeClock& Clock) { return *Clock.LiveNotes; }
};

namespace
{
using namespace LumeObservation;

void At(FLumeClock& Clock,double Tick)
{
    Clock.Seek(Tick);
    Clock.Render();
}

void Family()
{
    FLumeClock Clock;
    assert(Clock.Reset(709,true));
    At(Clock,9600.25);
    const auto Live = FDistrictSession::Active(Clock);
    const auto Notes = MakeUnique<LLHistory>(FDistrictSession::History(Clock));
    At(Clock,9465.375);
    Clock.Frame.Focus = 121;
    FJustNow Clip;
    FRoute Route;
    assert(Clip.Open(Clock) && Route.Begin(Clock,Clip,Animal(Clock,121)));
    const auto& Fact = Route.Record;
    assert(Fact.Past && Fact.Beat.Kind == LL_BUD && Fact.Beat.Tick == 9465);
    assert(Fact.Subject.Life == 121 && Fact.OtherLife() == 111 && Fact.Ordinal >= 0);
    CheckCards(Clock,Clip,Route);
    TBook<int> Book;
    assert(Book.Keep(Fact,Clip.Position,7) && !Book.Keep(Fact,Clip.Position,7));
    Route.Page.Focused = 2;
    Route.Push(EPanel::Evidence,Clock,Clip);
    assert(Route.Replay(Clock,Clip) && Clock.Cursor() == 9369.);
    assert(!Fact.Present && !Fact.Subject.Life && !Fact.Beat.Kind && !Book.At(Fact,0));
    assert(Clip.Advance(Clock,6.) && Route.Refresh(Clock,Clip) && Fact.Beat.Kind == LL_BUD);
    assert(Route.Back(Clock,Clip) && Clock.Cursor() == 9465.375 && Book.At(Fact,0)->Camera == 7);
    assert(Route.Timeline(Clock,Clip,9307) && !Fact.Subject.Life);
    assert(!Route.Timeline(Clock,Clip,9308) && !Route.Timeline(Clock,Clip,4799));
    assert(Route.Back(Clock,Clip) && Route.Back(Clock,Clip) && Route.Page.Focused == 2);
    assert(Clip.Back(Clock) && Clock.Frame.Focus == 121 && Clock.Cursor() == 9465.375);
    assert(Live == FDistrictSession::Active(Clock));
    assert(!std::memcmp(Notes.Get(),&FDistrictSession::History(Clock),sizeof(LLHistory)));
    At(Clock,9600.25);
    assert(Clock.StateHash() == 3312381551u && Clock.TideHash() == 3506400662u);
    assert(Clip.Open(Clock) && Route.Begin(Clock,Clip,Animal(Clock,111)) && !Fact.Beat.Kind);
    Route.Push(EPanel::Source,Clock,Clip);
    assert(Clock.Reset(709,true));
    At(Clock,9600.25);
    assert(!Route.Back(Clock,Clip) && !Route.Refresh(Clock,Clip) && !Clip.Back(Clock));
    Book.Bind(Clock.Ledger.RunId());
    assert(Book.Entries.empty());
    std::puts("PASS birth, quiet life, hidden future, nested replay, exact return, unchanged native bytes and same-seed replacement");
}

void Shelter()
{
    FLumeClock Clock;
    assert(Clock.Reset(71003,true));
    At(Clock,13894.25);
    const auto Live = FDistrictSession::Active(Clock);
    const FSubject Leaf{0,118,Clock.Sample().materials.pieces[117].born};
    FRoute Route;
    FJustNow Clip;
    assert(Clip.Open(Clock) && Route.Begin(Clock,Clip,Leaf));
    const auto& Match = Route.Record.Placement;
    std::printf("71003 frond 118 born %d revision %d placed %d maker %d visitor %d tick %d\n",
        Leaf.Born,Match.Revision,Match.Placed,Match.Maker,Match.Visitor,Match.Visit);
    assert(Leaf.Born == 4058 && Match.Revision == 2 && Match.Maker == 105);
    assert(Match.Placed == 12585 && Match.Visitor == 148 && Match.Visit == 13894);
    CheckCards(Clock,Clip,Route);
    auto Places = Clock.ReadPlaces();
    assert(Places);
    auto& Reader = *Places->Reader;
    assert(!SelectVisit(Route.Record,Reader.Book,Places->Selection));
    while (!Reader.Book.Ready && !Reader.Failed) Reader.Step(8);
    assert(!Reader.Failed && SelectVisit(Route.Record,Reader.Book,Places->Selection));
    const auto& Selection = Places->Selection;
    const auto& Use = Selection.Current(Reader.Book)->Uses.at(Selection.Visit);
    assert(Use.Piece == 118 && Use.Id == 148 && Use.Maker == 105 && Use.Tick == 13894);
    auto Wrong = Route.Record;
    ++Wrong.Placement.Revision;
    assert(!SelectVisit(Wrong,Reader.Book,Places->Selection));
    std::puts("PASS exact site and visit, no result during loading or for another revision");
    const int32 Maker = Match.Maker;
    const auto Visitor = Animal(Clock,Match.Visitor);
    assert(Visitor.Life && RelatedFrond(Clock,Visitor.Life).Frond.Piece == 118);
    assert(!MaterialAt(Clock,{0,118,Leaf.Born+1}).Frond.Piece);
    assert(Route.Timeline(Clock,Clip,12585) && Match.Maker == Maker && !Match.Visitor);
    assert(!Animal(Clock,Visitor.Life).Life);
    assert(Clip.PauseAt(Clock,12584) && Route.Refresh(Clock,Clip));
    std::printf("12584 revision %d holder %d visitor %d tick %d\n",Match.Revision,Match.Holder,Match.Visitor,Match.Visit);
    assert(Match.Holder == Maker && Match.Revision == 1 && Match.Visitor == 66 && Match.Visit == 9284);
    assert(Route.Back(Clock,Clip) && Match.Visit == 13894 && Clock.Cursor() == 13894.25);
    assert(Clip.Back(Clock) && Live == FDistrictSession::Active(Clock));
    std::puts("PASS reciprocal grip, placement, later visitor and rejected replacement");
}

void NewEra()
{
    FLumeClock Clock;
    assert(Clock.Reset(70020,true));
    At(Clock,7930.25);
    FJustNow Clip;
    FRoute Route;
    assert(Clip.Open(Clock) && Route.Begin(Clock,Clip,Animal(Clock,54)));
    assert(Route.Oldest == 7930 && Clip.First == Clip.Last && !Route.Replay(Clock,Clip));
    assert(!Route.Timeline(Clock,Clip,7929) && !Animal(Clock,1).Life);
    assert(Route.Record.Life.Entered == 7930 && Route.Record.Life.Birth == 7576);
    std::puts("PASS reseed cutoff at admission, no prior-era life or motion");
}
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Family();
    Shelter();
    NewEra();
}
