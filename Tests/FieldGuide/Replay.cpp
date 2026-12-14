#include "../ShoreReplay/Standalone.h"
#include "LumeClock.cpp"
#include "LifeLedger.cpp"
#include "LessonMemory.cpp"
#include "SiteMemory.cpp"
#include "FieldGuideClock.cpp"

// The unmodified clock and game core run in an isolated proof profile.
struct FDistrictSession
{
    static const TArray<uint8>& Active(const FLumeClock& Clock) { return Clock.Active; }
    static const LLHistory& History(const FLumeClock& Clock) { return *Clock.LiveNotes; }
};

using namespace LumeGuide;

namespace
{
constexpr unsigned Schema = 125001;
const auto Saved = FS::absolute(*FPaths::ProjectSavedDir());

FView At(FLumeClock& Clock, const FGuide& Book, double Tick)
{
    Clock.Seek(Tick);
    Clock.Render();
    const auto Here = Book.View(Clock, Clock.Frame.Tick, Clock.Frame.Tick);
    assert(Here.Tick == int(Tick));
    return Here;
}

std::string ManualSave(const FLumeClock& Clock, FGuide& Book)
{
    const auto File = Clock.Export(false);
    assert(!File.IsEmpty());
    const auto Leaf = FPaths::GetCleanFilename(File);
    assert(Book.Bind(Clock, Leaf) == EResult::Ok);
    return Leaf;
}

void Modes()
{
    for (unsigned Rules : {LL_RULE_SHORE, LL_RULE_WILD, LL_RULE_SOCIAL, LL_RULE_WORKING_SHORE_V1,
                           LL_RULE_WORKING_SHORE_V2, LL_RULE_BLUEPRINT, LL_RULE_TASTE})
    {
        FLumeClock Clock;
        FGuide Book(Saved, true, Schema);
        assert(Clock.ResetRules(709, Rules));
        Book.Begin(Clock);
        const auto Here = At(Clock, Book, 277.25);
        const auto Native = FDistrictSession::Active(Clock);
        FId Page{};
        FId Entry{};
        const int Id = Clock.Sample().actors[0].id;
        assert(Book.Keep(Clock, Here, {ESubject::Life, Id}, {}, Page, Entry) == EResult::Ok);
        const auto Leaf = ManualSave(Clock, Book);
        for (const auto& Row : Clock.Library())
            if (Row.Leaf == Leaf)
                assert(Clock.Restore(Row));
        assert(Book.Restored(Clock, Leaf) == EResult::Ok);
        const auto Loaded = Book.View(Clock, 277, 277);
        assert(Here.Run != Loaded.Run && Here.World.Same(Loaded.World));
        assert(Here.Checkpoint == Loaded.Checkpoint && Native == FDistrictSession::Active(Clock));
        FPage Read;
        assert(Book.Read(Page, &Loaded, Read) == EResult::Ok && Read.Find(Entry)->Actor.Id == Id);
        assert(Book.Remove(Page, true) == EResult::Ok);
        FSave Link;
        assert(Book.Lookup(Leaf, Link) == EResult::Ok);
    }
    std::puts("PASS seven normal playable rules, 277-tick manual binding, restore, native bytes and deletion isolation");
}


void Questions()
{
    FGuide Book(Saved / "Questions", true, Schema);
    assert(Book.Prepare() == EResult::Ok);
    FLumeClock Clock;
    assert(Clock.Reset(709, true));
    Book.Begin(Clock);
    auto Here = At(Clock, Book, 0);
    FEdit Draft;
    Draft.Question = "Does anyone still come here?";
    FPage Read;
    FId Pages[4]{};
    FId Entry{};
    for (unsigned Index = 0; Index < 4; ++Index)
    {
        auto& Page = Pages[Index];
        assert(Book.Create(Here, Draft, Page) == EResult::Ok);
        assert(Book.Read(Page, &Here, Read) == EResult::Ok && Read.Entries.empty());
        FSubject Place{ESubject::Place, 0, Index * 100., 0.};
        assert(Book.Keep(Clock, Here, Place, {}, Page, Entry) == EResult::Ok);
        assert(Book.Watch(Page, Entry, Here) == (Index < 3 ? EResult::Ok : EResult::Full));
    }
    assert(Book.CheckNow(Clock, Here, {}, Pages[0], Entry) == EResult::Stale);
    Here = At(Clock, Book, 1);
    assert(Book.CheckNow(Clock, Here, {}, Pages[0], Entry) == EResult::Ok);
    assert(Book.Read(Pages[0], &Here, Read) == EResult::Ok && !Read.Find(Entry)->HasGap());
    Here = At(Clock, Book, 160);
    assert(Book.CheckNow(Clock, Here, {}, Pages[0], Entry) == EResult::Ok);
    assert(Book.Read(Pages[0], &Here, Read) == EResult::Ok && Read.Find(Entry)->HasGap());
    assert(Read.Find(Entry)->CheckedAfter == 1 && Read.Find(Entry)->Subject.Place == Read.Entries.front().Subject.Place);
    assert(Book.Watching(Pages[0], Here) == Entry);
    Draft.Closed = true;
    assert(Book.Edit(Pages[0], &Here, Draft) == EResult::Ok);
    assert(Book.CheckNow(Clock, Here, {}, Pages[0], Entry) == EResult::Cancelled);
    for (unsigned Index = 1; Index < PageLimit; ++Index)
    {
        Here = At(Clock, Book, 160 + Index);
        assert(Book.CheckNow(Clock, Here, {}, Pages[1], Entry) == EResult::Ok);
    }
    Here = At(Clock, Book, 225);
    assert(Book.CheckNow(Clock, Here, {}, Pages[1], Entry) == EResult::Full);
    assert(Book.Watching(Pages[1], Here) == FId{});
    assert(Book.Read(Pages[1], &Here, Read) == EResult::Ok && Read.Entries.size() == PageLimit);
    FQuery Query;
    Query.Questions = true;
    std::vector<FSummary> Shelf;
    assert(Book.Shelf(&Here, Query, Shelf) == EResult::Ok && Shelf.size() == 3);
    Book.Begin(Clock);
    assert(Book.Watching(Pages[2], Here) == FId{});
    std::puts("PASS three explicit watches, sampled place, gap across skipped ticks, question closure, page full and replacement");
}


void Events()
{
    FLumeClock Clock;
    FLumeClock Control;
    FGuide Book(Saved, true, Schema);
    assert(Clock.Reset(709, true) && Control.Reset(709, true));
    Book.Begin(Clock);
    const auto Birth = At(Clock, Book, 9465.125);
    int Ordinal = -1;
    for (int Index = 0; Index < Clock.Sample().numBeats; ++Index)
    {
        const auto& Beat = Clock.Sample().beats[Index];
        if (Beat.tick == 9465 && Beat.kind == LL_BUD && Beat.a == 121 && Beat.b == 111)
            Ordinal = Index;
    }
    assert(Ordinal >= 0);
    FId Page{};
    FId Entry{};
    FPage Read;
    assert(Book.Keep(Clock, Birth, {ESubject::Event, Ordinal}, {}, Page, Entry) == EResult::Ok);
    assert(Book.Read(Page, &Birth, Read) == EResult::Ok);
    assert(Read.Find(Entry)->Tick == 9465 && Read.Find(Entry)->Actor.Parent == 111);
    const auto Earlier = Book.View(Clock, 9465, 9464);
    assert(Book.Read(Page, &Earlier, Read) == EResult::Missing);
    assert(Book.Keep(Clock, Earlier, {ESubject::Event, Ordinal}, {}, Page, Entry) == EResult::Stale);
    assert(Book.Keep(Clock, Birth, {ESubject::Event, LL_BEATS}, {}, Page, Entry) == EResult::Invalid);
    const auto Present = At(Clock, Book, 9600.25);
    assert(Clock.StateHash() == 3312381551u && Clock.TideHash() == 3506400662u);
    const auto Past = At(Clock, Book, 9470.5);
    assert(Book.Keep(Clock, Past, {ESubject::Life, 121}, {}, Page, Entry) == EResult::Ok);
    assert(Book.Read(Page, &Past, Read) == EResult::Ok && Read.Entries.size() == 1);
    assert(Book.Read(Page, nullptr, Read) == EResult::Ok && Read.Entries.size() == 2);
    assert(Read.Find(Entry)->Known == 9600 && Read.Find(Entry)->Method == EMethod::Replay);
    At(Clock, Book, 9600.25);
    assert(Book.Move(Page, &Present, Entry, 0) == EResult::Ok);
    assert(Book.Read(Page, &Present, Read) == EResult::Ok && Read.Entries.front().Id == Entry);
    assert(Book.Detach(Page, &Present, Entry) == EResult::Ok);
    assert(Book.Read(Page, &Present, Read) == EResult::Ok && Read.Entries.size() == 1);
    auto Wrong = Present;
    Wrong.World.Era++;
    assert(Book.Read(Page, &Wrong, Read) == EResult::Missing);
    Wrong = Present;
    Wrong.World.Rules = LL_RULE_SOCIAL;
    assert(Book.Read(Page, &Wrong, Read) == EResult::Stale);
    Wrong = Birth;
    Wrong.Checkpoint.front() ^= 1;
    assert(Book.Read(Page, &Wrong, Read) == EResult::Incompatible);
    Control.Seek(9600.25);
    Control.Render();
    assert(FDistrictSession::Active(Clock) == FDistrictSession::Active(Control));
    assert(!std::memcmp(&FDistrictSession::History(Clock), &FDistrictSession::History(Control), sizeof(LLHistory)));
    Book.Begin(Clock, EOrigin::Example);
    auto Example = At(Clock, Book, 9600.25);
    assert(Book.Read(Page, &Example, Read) == EResult::Missing);
    assert(Book.Keep(Clock, Example, {ESubject::Life, 121}, {}, Page, Entry) == EResult::Incompatible);
    std::puts("PASS Sea 709 birth roles, rewind knowledge, edits, changed era and rule, example isolation, 9600 reference and continuation");
}


void Reclaim()
{
    const auto Fixture = Saved / "Reclaim";
    const auto Root = Fixture / "ProofFieldGuide1";
    constexpr unsigned OnePhoto = 54 + 8;
    FGuide Book(Fixture, true, Schema, OnePhoto);
    assert(Book.Prepare() == EResult::Ok);
    FLumeClock Clock;
    assert(Clock.Reset(709, true));
    Book.Begin(Clock);
    const auto Here = At(Clock, Book, 277.25);
    const FBytes First{13, 51, 72, 255, 88, 144, 177, 255};
    const FBytes Second{1, 2, 3, 255, 4, 5, 6, 255};
    const auto Capture = [&](FId& Page, FId& Entry, const FBytes& Colors)
    {
        if (Page == FId{})
        {
            FEdit Draft;
            Draft.Title = "Sea 709";
            assert(Book.Create(Here, Draft, Page) == EResult::Ok);
            assert(Book.Keep(Clock, Here, {ESubject::Life, 7}, {}, Page, Entry) == EResult::Ok);
        }
        FTicket Ticket;
        assert(Book.Pin(Page, Entry, Here, {}, Ticket) == EResult::Ok);
        return Book.Finish(Ticket, Here, {}, 2, 1, Colors.data(), Colors.size());
    };
    FId Page{};
    FId Entry{};
    FId Shared{};
    FId Other{};
    assert(Capture(Page, Entry, First) == EResult::Ok);
    assert(Capture(Shared, Other, First) == EResult::Ok);
    FPage Read;
    assert(Book.Read(Page, nullptr, Read) == EResult::Ok);
    const auto Photo = Root / (Storage::Hex(Read.Find(Entry)->Picture.Digest) + ".bmp");
    assert(FS::file_size(Photo) == OnePhoto);
    FPath Story;
    assert(Book.Export(Page, &Here, {Entry}, Story) == EResult::Ok);
    assert(Book.Detach(Shared, &Here, Other) == EResult::Ok);
    // The only remaining reference after removal is in the alternate slot.
    assert(Book.Remove(Page, true) == EResult::Ok && FS::exists(Photo));
    const auto Current = Root / (Storage::Hex(Shared) + ".page");
    FBytes Manifest;
    assert(Storage::ReadFileBytes(Current, Storage::MaxManifest, Manifest) == EResult::Ok);
    assert(Storage::Commit(Current, {1, 2, 3}, true) == EResult::Ok);
    FBytes Pixels;
    assert(Book.Pixels(Shared, Other, nullptr, Pixels) == EResult::Ok && Pixels == First);
    assert(Book.Remove(Shared, true) == EResult::Corrupt && FS::exists(Photo));
    assert(Storage::Commit(Current, Manifest, true) == EResult::Ok);
    Page = {};
    assert(Capture(Page, Entry, Second) == EResult::Full);
    assert(Book.Remove(Shared, false) == EResult::Cancelled && FS::exists(Photo));
    assert(Book.Remove(Shared, true) == EResult::Ok && !FS::exists(Photo));
    assert(Capture(Page, Entry, Second) == EResult::Ok);
    assert(Book.Pixels(Page, Entry, nullptr, Pixels) == EResult::Ok && Pixels == Second);
    assert(Book.Read(Page, nullptr, Read) == EResult::Ok);
    const auto Last = Root / (Storage::Hex(Read.Find(Entry)->Picture.Digest) + ".bmp");
    assert(Book.Remove(Page, false) == EResult::Cancelled && FS::exists(Last));
    assert(Book.Remove(Page, true) == EResult::Ok && !FS::exists(Last));
    assert(FS::exists(Story));
    std::puts("PASS shared recovery slot, corrupt target, cancellation, last current and fallback photo removal, quota reuse and export isolation");

    const auto Foreign = Root / (Storage::Hex(Storage::NewId()) + ".prior");
    const auto Ambiguous = [&](const FBytes& Untrusted)
    {
        Page = {};
        assert(Capture(Page, Entry, First) == EResult::Ok);
        assert(Storage::Commit(Foreign, Untrusted) == EResult::Ok);
        assert(Book.Remove(Page, true) == EResult::Ok && FS::exists(Photo));
        assert(FS::remove(Foreign));
    };
    Ambiguous({0, 1, 2});
    auto Unsupported = Manifest;
    Unsupported[4] = 2;
    Ambiguous(Unsupported);
    Ambiguous(Manifest); // wrong ID and parity
    std::puts("PASS conservative retention for unreadable, unsupported and misplaced slots");

    Page = {};
    assert(Capture(Page, Entry, First) == EResult::Ok);
    const auto Alias = Fixture / "Alias.bmp";
    std::error_code Error;
    FS::create_hard_link(Photo, Alias, Error);
    if (!Error)
    {
        assert(Book.Remove(Page, true) == EResult::Ok && FS::equivalent(Photo, Alias));
        assert(FS::remove(Alias));
        Page = {};
        assert(Capture(Page, Entry, First) == EResult::Ok);
        std::puts("PASS hard-linked photo retained");
    }
    else
        std::printf("SKIP hard link creation unavailable, error %d\n", Error.value());
    FS::copy_file(Photo, Alias);
    const auto Separate = Fixture / "Independent.bmp";
    FS::rename(Photo, Separate);
    FS::create_symlink(Alias, Photo, Error);
    if (!Error)
    {
        assert(Book.Remove(Page, true) == EResult::Ok);
        assert(FS::is_symlink(Photo) && FS::exists(Alias));
        assert(FS::remove(Photo));
        Page = {};
        std::puts("PASS symbolic link retained without touching its target");
    }
    else
        std::printf("SKIP symbolic link creation unavailable, error %d\n", Error.value());
    FS::rename(Separate, Photo);
    if (Page == FId{})
        assert(Capture(Page, Entry, First) == EResult::Ok);
    FBytes Changed;
    assert(Storage::ReadFileBytes(Photo, OnePhoto, Changed) == EResult::Ok);
    Changed[Changed.size() - 2] ^= 1;
    assert(Storage::Commit(Photo, Changed, true) == EResult::Ok);
    assert(Book.Remove(Page, true) == EResult::Ok && FS::exists(Photo));
    assert(FS::exists(Alias) && FS::exists(Story));
    std::puts("PASS same-size pixel corruption retained, independent copy and export intact");
}


void Pictures()
{
    FGuide Book(Saved, true, Schema);
    FLumeClock Clock;
    assert(Clock.Reset(709, true));
    Book.Begin(Clock);
    const auto Here = At(Clock, Book, 277.25);
    const auto Native = FDistrictSession::Active(Clock);
    const auto History = FDistrictSession::History(Clock);
    const FLens Lens;
    FId Page{};
    FId Entry{};
    FPage Read;
    const auto Life = FSubject{ESubject::Life, 7};
    assert(Book.Keep(Clock, Here, Life, Lens, Page, Entry) == EResult::Ok);
    FId DuplicatePage{};
    FId DuplicateEntry{};
    assert(Book.Keep(Clock, Here, Life, Lens, DuplicatePage, DuplicateEntry) == EResult::Ok);
    assert(Page == DuplicatePage && Entry == DuplicateEntry);
    FEdit Draft;
    Draft.Title = "Secret <title>";
    Draft.Note = "file:///private?x=<script>";
    Draft.Question = "Does anyone still come here?";
    assert(Book.Edit(Page, &Here, Draft) == EResult::Ok);
    FBytes Pixels;
    const FBytes Colors{13, 51, 72, 0, 88, 144, 177, 0};
    FTicket First;
    assert(Book.Pin(Page, Entry, Here, Lens, First) == EResult::Ok);
    Book.Cancel();
    assert(Book.Read(Page, &Here, Read) == EResult::Ok && Read.Find(Entry)->Picture.Interrupted);
    assert(Book.Finish(First, Here, Lens, 2, 1, Colors.data(), Colors.size()) == EResult::Cancelled);
    FTicket Ticket;
    assert(Book.Pin(Page, Entry, Here, Lens, Ticket) == EResult::Ok);
    assert(Book.Finish(First, Here, Lens, 2, 1, Colors.data(), Colors.size()) == EResult::Cancelled);
    FLens Moved = Lens;
    Moved.Position[0] += 1;
    assert(Book.Finish(Ticket, Here, Moved, 2, 1, Colors.data(), Colors.size()) == EResult::Stale);
    assert(Book.Pin(Page, Entry, Here, Lens, Ticket) == EResult::Ok);
    const auto Changed = At(Clock, Book, 277.375);
    assert(Book.Finish(Ticket, Changed, Lens, 2, 1, Colors.data(), Colors.size()) == EResult::Stale);
    At(Clock, Book, 277.25);
    assert(Book.Pin(Page, Entry, Here, Lens, Ticket) == EResult::Ok);
    assert(Book.Finish(Ticket, Here, Lens, 2, 1, Colors.data(), 7) == EResult::Invalid);
    assert(Book.Pixels(Page, Entry, nullptr, Pixels) == EResult::Missing && Pixels.empty());
    assert(Book.Pin(Page, Entry, Here, Lens, Ticket) == EResult::Ok);
    assert(Book.Finish(Ticket, Here, Lens, 2, 1, Colors.data(), Colors.size()) == EResult::Ok);
    assert(Book.Pixels(Page, Entry, &Here, Pixels) == EResult::Ok);
    assert(Pixels == FBytes({13, 51, 72, 255, 88, 144, 177, 255}));
    assert(Book.Read(Page, &Here, Read) == EResult::Ok);
    const auto Hash = Read.Find(Entry)->Picture.Digest;
    const auto File = Saved / "ProofFieldGuide1" / (Storage::Hex(Hash) + ".bmp");
    assert(FS::file_size(File) == 54 + Colors.size());

    FId OtherPage{};
    FId OtherEntry{};
    const FSubject Point{ESubject::Place, 0, 710.5, 100.25};
    assert(Book.Keep(Clock, Here, Point, Lens, OtherPage, OtherEntry) == EResult::Ok);
    assert(Book.Pin(OtherPage, OtherEntry, Here, Lens, Ticket) == EResult::Ok);
    assert(Book.Finish(Ticket, Here, Lens, 2, 1, Colors.data(), Colors.size()) == EResult::Ok);
    assert(Book.Read(OtherPage, &Here, Read) == EResult::Ok);
    assert(Read.Find(OtherEntry)->Picture.Digest == Hash);
    assert(Book.Remove(OtherPage, false) == EResult::Cancelled);
    assert(Book.Remove(OtherPage, true) == EResult::Ok);
    assert(Book.Pixels(Page, Entry, &Here, Pixels) == EResult::Ok);

    FPath Local;
    assert(Book.Export(Page, &Here, {Entry}, Local) == EResult::Ok);
    FBytes Story;
    assert(Storage::ReadFileBytes(Local, 4096, Story) == EResult::Ok);
    const std::string Html(Story.begin(), Story.end());
    assert(Html.find("data:image/bmp;base64,Qk") != std::string::npos);
    assert(Html.find("Secret") == std::string::npos && Html.find("private") == std::string::npos);
    assert(Html.find("709") == std::string::npos && Html.find("script") == std::string::npos);
    assert(Html.find("Does anyone") == std::string::npos);
    assert(Book.Export(Page, &Here, {Entry, Entry}, Local) == EResult::Invalid && Local.empty());
    const FBytes BadImage{0, 1, 2};
    assert(Storage::Commit(File, BadImage, true) == EResult::Ok);
    assert(Book.Pixels(Page, Entry, &Here, Pixels) == EResult::Corrupt && Pixels.empty());
    FS::remove(File);
    assert(Book.Pixels(Page, Entry, &Here, Pixels) == EResult::Missing);
    assert(Book.Read(Page, &Here, Read) == EResult::Ok && Read.Text.Title == Draft.Title);
    assert(Book.Export(Page, &Here, {Entry}, Local) == EResult::Ok);
    assert(Native == FDistrictSession::Active(Clock));
    assert(!std::memcmp(&History, &FDistrictSession::History(Clock), sizeof History));

    FGuide Tiny(Saved / "Quota", true, Schema, 61);
    assert(Tiny.Prepare() == EResult::Ok);
    Tiny.Begin(Clock);
    const auto Limited = Tiny.View(Clock, 277, 277);
    Page = {};
    assert(Tiny.Keep(Clock, Limited, Life, Lens, Page, Entry) == EResult::Ok);
    assert(Tiny.Pin(Page, Entry, Limited, Lens, Ticket) == EResult::Ok);
    assert(Tiny.Finish(Ticket, Limited, Lens, 2, 1, Colors.data(), Colors.size()) == EResult::Full);
    assert(Tiny.Read(Page, &Limited, Read) == EResult::Ok && Read.Entries.size() == 1);
    assert(Tiny.Pin(Page, Entry, Limited, Lens, Ticket) == EResult::Ok);
    assert(Clock.Reset(709, true));
    Tiny.Begin(Clock);
    const auto Restart = At(Clock, Tiny, 277.25);
    assert(Tiny.Finish(Ticket, Restart, Lens, 2, 1, Colors.data(), Colors.size()) == EResult::Cancelled);
    assert(Tiny.Read(Page, &Restart, Read) == EResult::Missing);
    assert(Tiny.Read(Page, nullptr, Read) == EResult::Ok);
    std::puts("PASS exact capture ticket, fractional cursor, cancellation, quota, sharing, media damage, privacy and native bytes");
}

void Saves()
{
    FGuide Book(Saved, true, Schema);
    FGuide Player(Saved, false, Schema);
    assert(Player.Prepare() == EResult::Ok);
    FLumeClock Clock;
    assert(Clock.Reset(709, true));
    Book.Begin(Clock);
    const auto Here = At(Clock, Book, 300);
    FId Page{};
    FId Entry{};
    assert(Book.Keep(Clock, Here, {ESubject::Life, 7}, {}, Page, Entry) == EResult::Ok);
    const auto Leaf = ManualSave(Clock, Book);
    FSave Link;
    assert(Book.Lookup(Leaf, Link) == EResult::Ok);
    const auto Digest = Link.Digest;
    const auto Original = Saved / ("ProofWorlds" + std::to_string(Schema / 1000)) / Leaf;
    assert(Player.Lookup(Leaf, Link) == EResult::Missing);
    FPage Read;
    assert(Player.Read(Page, nullptr, Read) == EResult::Missing);
    assert(Book.Lookup("../" + Leaf, Link) == EResult::Invalid);
    assert(Book.Bind(Clock, "Lumenlife-125Export-709-300-12345678.lumen") == EResult::Invalid);
    for (int i = 0; i < 6; ++i)
    {
        At(Clock, Book, 500 + 160 * i);
        const auto Auto = FPaths::GetCleanFilename(Clock.Export(true));
        assert(!Auto.IsEmpty() && Book.Bind(Clock, Auto) == EResult::Invalid);
        assert(Book.Lookup(Auto, Link) == EResult::Missing);
    }
    int Autos = 0;
    FSeaSave Row;
    for (const auto& Item : Clock.Library())
    {
        if (Item.bAuto && Item.Rules == LL_RULE_WILD)
            ++Autos;
        if (Item.Leaf == Leaf)
            Row = Item;
    }
    assert(Autos == 4 && Book.Lookup(Leaf, Link) == EResult::Ok && Link.Digest == Digest);
    assert(Clock.Reset(709, true, true));
    Clock.Seek(300);
    Clock.Render();
    assert(Book.View(Clock, 300, 300).Tick == -1);
    assert(Book.Restored(Clock, Leaf) == EResult::Incompatible);
    assert(Clock.Restore(Row));
    assert(Book.Restored(Clock, Leaf) == EResult::Ok);
    const auto Now = Book.View(Clock, 300, 300);
    assert(Now.World.Same(Here.World) && Now.Run != Here.Run);
    assert(Book.Read(Page, &Now, Read) == EResult::Ok);
    const auto Copy = "Copy-" + Leaf;
    FS::copy_file(Original, Original.parent_path() / Copy);
    assert(Book.Lookup(Copy, Link) == EResult::Missing);
    {
        std::ofstream Damage(Original, std::ios::binary | std::ios::app);
        Damage.put('!');
    }
    assert(Book.Lookup(Leaf, Link) == EResult::Corrupt);
    assert(Book.Bind(Clock, Leaf) == EResult::Incompatible);
    assert(!Clock.Restore(Row));
    FS::remove(Original);
    assert(Book.Lookup(Leaf, Link) == EResult::Missing);
    assert(Book.Read(Page, nullptr, Read) == EResult::Ok);
    const auto Fresh = ManualSave(Clock, Book);
    const auto Sidecar = Saved / "ProofFieldGuide1" / (Storage::Hex(Storage::Digest(Fresh.data(), Fresh.size())) + ".link");
    assert(Storage::Commit(Sidecar, {0, 1, 2}, true) == EResult::Ok);
    for (const auto& Save : Clock.Library())
        if (Save.Leaf == Fresh)
            assert(Clock.Restore(Save));
    assert(Book.Restored(Clock, Fresh) == EResult::Corrupt && Clock.Frame.Tick == 300);
    const auto Unlinked = Book.View(Clock, 300, 300);
    assert(Book.Read(Page, &Unlinked, Read) == EResult::Missing);
    std::puts("PASS proof isolation, four rolling autosaves, changed rule, verified manual restore, copied, corrupt and missing save");
}


void Placement()
{
    FLumeClock Clock;
    FGuide Book(Saved, true, Schema);
    assert(Book.Prepare() == EResult::Ok);
    assert(Clock.Reset(71003, true));
    Book.Begin(Clock);
    FId Page{};
    FId Entry{};
    FPage Read;
    FLens Lens;
    Lens.Position = {124.125, 45.5, 900};
    Lens.Orbit.Heading = 34.55;
    const FSubject Leaf{ESubject::Piece, 118};
    auto Keep = [&](int Tick)
    {
        const auto Here = At(Clock, Book, Tick);
        assert(Book.Keep(Clock, Here, Leaf, Lens, Page, Entry) == EResult::Ok);
        assert(Book.Read(Page, &Here, Read) == EResult::Ok);
        assert(Read.Find(Entry) && Read.Find(Entry)->Born == 4058);
        assert(Storage::SameLens(Read.Find(Entry)->Lens, Lens));
        return Here;
    };
    const auto First = Keep(12584);
    assert(Read.Find(Entry)->Actor.Id == 105 && !Read.Find(Entry)->Actor.Death);
    assert(Read.Find(Entry)->HeldSince == 9410);
    auto Duplicate = Read;
    Duplicate.Revision = 1;
    assert(Storage::ValidPage(Duplicate));
    Duplicate.Entries.push_back(Duplicate.Entries.front());
    assert(!Storage::ValidPage(Duplicate));
    const auto Early = ManualSave(Clock, Book);
    const auto Released = Keep(12585);
    assert(!Read.Find(Entry)->Actor.Id && Read.Find(Entry)->Mover.Id == 105);
    assert(Read.Find(Entry)->Mover.Death == 12585 && !Read.Find(Entry)->Other.Id);
    assert(Book.Keep(Clock, Released, {ESubject::Life, 148}, Lens, Page, Entry) == EResult::Invalid);
    Keep(13894);
    assert(Read.Find(Entry)->Other.Id == 148 && Read.Find(Entry)->Other.Entered == 12917);
    Keep(16045);
    assert(Read.Find(Entry)->Mover.Id == 184 && Read.Find(Entry)->Revision == 3);
    const auto Late = Keep(28570);
    const auto& Last = *Read.Find(Entry);
    assert(Last.Mover.Id == 253 && Last.Placed == 23284 && Last.Revision == 6);
    assert(Last.Other.Id == 328 && Last.Other.Root == 24 && Last.Other.Root == Read.Entries.front().Actor.Root);
    assert(Clock.Oldest() > First.Tick);
    FEdit Draft;
    Draft.Title = "The last revision";
    Draft.Starred = true;
    Draft.Question = "Who returned?";
    assert(Book.Edit(Page, &Late, Draft) == EResult::Ok);
    const auto Newer = ManualSave(Clock, Book);
    FSave Link;
    assert(Book.Lookup(Early, Link) == EResult::Ok && Link.World.Same(Late.World));
    assert(Book.Lookup(Newer, Link) == EResult::Ok && Link.World.Same(Late.World));
    const auto Clipped = Book.View(Clock, 13894, 20000);
    assert(Book.Read(Page, &Clipped, Read) == EResult::Ok && Read.Entries.size() == 3);
    assert(Read.Text.Title.empty() && !Read.Text.Starred && !Read.Find(Entry));
    std::vector<FSummary> Shelf;
    FQuery Search;
    Search.Search = "revision";
    assert(Book.Shelf(&Clipped, Search, Shelf) == EResult::Ok && Shelf.empty());
    assert(Book.Shelf(nullptr, Search, Shelf) == EResult::Ok && Shelf.size() == 1);
    assert(Shelf.front().Count == 5);
    FGuide Reopened(Saved, true, Schema);
    for (const auto& Row : Clock.Library())
        if (Row.Leaf == Early)
            assert(Clock.Restore(Row));
    assert(Clock.Frame.Tick == 12584 && Reopened.Restored(Clock, Early) == EResult::Ok);
    const auto Then = At(Clock, Reopened, 12584);
    assert(Reopened.Read(Page, &Then, Read) == EResult::Ok && Read.Entries.size() == 1);
    assert(!Read.Entries.front().Actor.Death && Read.Text.Question.empty() && !Read.Text.Starred);
    assert(Reopened.Read(Page, &Late, Read) == EResult::Stale);
    assert(Reopened.Read(Page, nullptr, Read) == EResult::Ok && Read.Entries.size() == 5);
    const auto Continued = At(Clock, Reopened, 12585);
    assert(Continued.Checkpoint == Released.Checkpoint);
    assert(Reopened.Read(Page, &Continued, Read) == EResult::Ok && Read.Entries.size() == 2);
    std::puts("PASS Sea 71003 #118 through Finn, Ivy, Nola and Kori, revision 6 moved by #253, manual restore and clipping");
}
}

int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    FCommandLine::Flags = "-LumeProof";
    Placement();
    Modes();
    Questions();
    Events();
    Pictures();
    Reclaim();
    Saves();
}
