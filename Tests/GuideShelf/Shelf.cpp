#include "../ShoreReplay/Standalone.h"
#include "LumeClock.cpp"
#include "LifeLedger.cpp"
#include "LessonMemory.cpp"
#include "SiteMemory.cpp"
#include "GuideCapture.h"
#include "GuideObservation.h"
#include "GuideFilm.h"

enum class EKeys
{
    Invalid, AnyKey, Zero, One, Two, Three, Four, Up, Down, Right, Left, Enter, Escape, Delete, F8,
    A, B, C, D, F, I, K, L, M, N, O, P, Q, R, S, T, V, W, X
};
struct FKey
{
    EKeys Code;
    FKey(EKeys In = EKeys::Invalid) : Code(In) {}
    bool IsValid() const { return Code != EKeys::Invalid; }
    bool operator==(FKey Other) const { return Code == Other.Code; }
    bool operator!=(FKey Other) const { return Code != Other.Code; }
};
#include "GuideShelfActions.h"
#include "Wildlife.h"
#include "EventName.inl"
#define UE_ARRAY_COUNT(A) std::size(A)
#include "LumeNames.h"
#include "BlueprintView.h"
#include "../BlueprintView/Canvas.h"

#ifdef NDEBUG
#error Assertions required
#endif

namespace
{
using namespace LumeGuide;
#include "Canvas.inl"
constexpr auto Ok = EResult::Ok;
constexpr unsigned Schema = 129001;
#include "Stage.inl"

FView Visit(FLumeClock& Clock, FGuide& Book, double Cursor)
{
    Clock.Seek(Cursor);
    Clock.Render();
    const auto View = Book.View(Clock, Clock.Frame.Tick, Clock.Frame.Tick);
    assert(View.Cursor == Cursor);
    return View;
}

bool Enabled(const FShelf& Shelf, FKey Key, bool CanLoad = true)
{
    for (const auto& Item : Choices(Shelf, CanLoad, false))
        if (Item.Key == Key)
            return Item.Enabled;
    return false;
}

#include "Observation.inl"

void CheckCapture(FGuide& Book, FShelf& Shelf)
{
    const auto Page = Shelf.Page.Id;
    const auto Id = Shelf.Entry()->Id;
    FCapture Shot;
    Shot.Pinned = Shelf.Here;
    Shot.Lens = Shelf.Lens;
    Shot.Frame = 8;
    Shot.Width = 24;
    Shot.Height = 12;
    assert(Book.Pin(Page, Id, Shelf.Here, Shelf.Lens, Shot.Ticket) == Ok);
    assert(Shot.Matches(Shelf.Here, Shelf.Lens, 8, 24, 12));
    assert(!Shot.Matches(Shelf.Here, Shelf.Lens, 9, 24, 12));
    assert(!Shot.Matches(Shelf.Here, Shelf.Lens, 8, 12, 24));
    auto Other = Shelf.Here;
    Other.Cursor += .25;
    assert(!Shot.Matches(Other, Shelf.Lens, 8, 24, 12));
    Other = Shelf.Here;
    ++Other.Run[1];
    assert(!Shot.Matches(Other, Shelf.Lens, 8, 24, 12));
    auto Moved = Shelf.Lens;
    Moved.Position[2] += 1.;
    assert(!Shot.Matches(Shelf.Here, Moved, 8, 24, 12));
    FBytes Pixels(24 * 12 * 4, 255);
    Pixels.front() = 7;
    assert(Book.Finish(Shot.Ticket, Shelf.Here, Moved, 24, 12, Pixels.data(), Pixels.size()) == EResult::Stale);
    FBytes Read;
    assert(Book.Pixels(Page, Id, Shelf.Scope(), Read) != Ok);
    assert(Book.Pin(Page, Id, Shelf.Here, Shelf.Lens, Shot.Ticket) == Ok);
    assert(Book.Finish(Shot.Ticket, Shelf.Here, Shelf.Lens, 24, 12, Pixels.data(), Pixels.size()) == Ok);
    assert(Book.Pixels(Page, Id, Shelf.Scope(), Read) == Ok && Read == Pixels);
    assert(Shelf.Read(Book, Page, Id) == Ok && Shelf.Entry()->Picture.Width == 24);
    std::puts("PASS exact ticket and pixels, later frame, shifted cursor, run, resize and changed lens refusals");
}

void CheckShelf()
{
    const auto Saved = FS::absolute(*FPaths::ProjectSavedDir());
    assert(!FS::exists(Saved));
    FCommandLine::Flags = "-LumeProof";
    CheckDispatch(Saved);
    CheckEncounter(Saved);
    CheckFrond(Saved);
    FLumeClock Clock;
    assert(Clock.ResetRules(709, LL_RULE_WILD));
    FGuide Book(Saved, true, Schema);
    assert(Book.Prepare() == Ok);
    Book.Begin(Clock);
    FShelf Shelf;
    Shelf.Here = Visit(Clock, Book, 277.25);
    const auto Hash = Clock.StateHash();
    Shelf.Subject = {ESubject::Life, 7};
    assert(Shelf.List(Book) == Ok && !Shelf.Size() && !Enabled(Shelf, EKeys::Enter));
    FId Page{}, First{}, Again{}, Duplicate{};
    assert(Shelf.Keep(Book, Clock, true, Page, First) == Ok);
    assert(Shelf.Keep(Book, Clock, true, Again, Duplicate) == Ok && Page == Again && First == Duplicate);
    assert(Shelf.Read(Book, Page, First) == Ok && Shelf.Entries() == 1);
    assert(Enabled(Shelf, EKeys::P));
    CheckCapture(Book, Shelf);
    Shelf.BeginEdit(EField::Title);
    Shelf.Draft = "Low tide · 港";
    assert(Shelf.Apply(Book) == Ok);
    Shelf.BeginEdit(EField::Note);
    Shelf.Draft = std::string(4097, 'x');
    assert(Shelf.Apply(Book) != Ok && Shelf.Draft.size() == 4097 && Shelf.Page.Text.Note.empty());
    Shelf.Draft = "held here";
    assert(Shelf.Apply(Book) == Ok);
    Shelf.BeginEdit(EField::Question);
    Shelf.Draft = "What happened to this life?";
    assert(Shelf.Apply(Book) == Ok);
    Shelf.Query.Questions = true;
    Shelf.BeginEdit(EField::Search);
    Shelf.Draft = "HELD";
    assert(Shelf.Apply(Book) == Ok && Shelf.Size() == 1);
    Shelf.Draft = "absent";
    assert(Shelf.Apply(Book) == Ok && Shelf.Size() == 0);
    Shelf.Draft = "#7";
    assert(Shelf.Apply(Book) == Ok && Shelf.Size() == 1);
    assert(Clock.StateHash() == Hash && Clock.Cursor() == 277.25);
    assert(Shelf.Read(Book, Page) == Ok);
    CheckCanvas(Shelf);
    Shelf.Here = Visit(Clock, Book, 323.);
    Shelf.Subject = {ESubject::Place, 0, 900., 590.};
    FId Second{};
    assert(Shelf.Keep(Book, Clock, false, Again, Second) == Ok && Again == Page && Second != First);
    assert(Shelf.Read(Book, Page, Second) == Ok && Shelf.Index == 1);
    assert(Book.Move(Page, Shelf.Scope(), Second, 0) == Ok);
    assert(Shelf.Read(Book, Page, Second) == Ok && Shelf.Index == 0);
    assert(Book.Remove(Page, false) == EResult::Cancelled);
    const auto Leaf = FPaths::GetCleanFilename(Clock.Export());
    assert(Book.Bind(Clock, Leaf) == Ok);
    FSave Link;
    assert(Book.Lookup(Leaf, Link) == Ok && Link.World.Same(Shelf.Page.World));
    const auto Items = Clock.Library();
    assert(Items.Num() == 1);
    Shelf.Here = Visit(Clock, Book, 276.);
    assert(Shelf.List(Book) == Ok && !Shelf.Size());
    assert(!Enabled(Shelf, EKeys::A, false));
    Shelf.All = true;
    assert(!Shelf.Scope() && Shelf.List(Book) == Ok && Shelf.Size() == 1);
    assert(!Enabled(Shelf, EKeys::N));
    Shelf.All = false;
    assert(Clock.ResetRules(709, LL_RULE_WILD));
    Book.Begin(Clock);
    Shelf.Here = Visit(Clock, Book, 323.);
    assert(Book.Lookup(Leaf, Link) == Ok && !Link.World.Same(Shelf.Here.World));
    assert(Shelf.List(Book) == Ok && !Shelf.Size());
    FGuide Cold(Saved, true, Schema);
    assert(Clock.Restore(Items[0]) && Cold.Restored(Clock, Leaf) == Ok);
    Shelf.Here = Cold.View(Clock, 323, 323);
    assert(Shelf.List(Cold, Page) == Ok && Shelf.Size() == 1);
    assert(Shelf.Read(Cold, Page, First) == Ok && Shelf.Page.Text.Title == "Low tide · 港");
    assert(Shelf.CanVisit(*Shelf.Entry(), Clock.Oldest()) && !Shelf.CanVisit(*Shelf.Entry(), 278));
    FBytes Pixels;
    assert(Cold.Pixels(Page, First, Shelf.Scope(), Pixels) == Ok && Pixels.front() == 7);
    assert(!FS::exists(Saved / "FieldGuide1") && !FS::exists(Saved / "Worlds140"));
    assert(FS::remove(Saved / "ProofWorlds140" / Leaf.c_str()));
    assert(Cold.Lookup(Leaf, Link) != Ok && Cold.Read(Page, Shelf.Scope(), Shelf.Page) == Ok);
    assert(Cold.Detach(Page, Shelf.Scope(), Second) == Ok && Cold.Remove(Page, true) == Ok);
    std::puts("PASS keep, duplicate, Unicode, retry, search, question, reorder, clipping, restart, cold restore and missing save");
}
}

int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    Gdiplus::GdiplusStartupInput Setup;
    ULONG_PTR Token = 0;
    assert(Gdiplus::GdiplusStartup(&Token, &Setup, nullptr) == Gdiplus::Ok);
    CheckShelf();
    Gdiplus::GdiplusShutdown(Token);
}
