#include "../ShoreReplay/Standalone.h"
#include "LumeClock.cpp"
#include "LifeLedger.cpp"
#include "LessonMemory.cpp"
#include "SiteMemory.cpp"
#include "FieldGuideClock.cpp"
#include "GuideFilm.h"

struct FDistrictSession
{
    static const TArray<uint8>& Active(const FLumeClock& Clock) { return Clock.Active; }
    static const LLHistory& History(const FLumeClock& Clock) { return *Clock.LiveNotes; }
};

namespace
{
using namespace LumeGuide;
constexpr auto Ok = EResult::Ok;
constexpr unsigned Schema = TEST_GUIDE_SCHEMA;
const auto Saved = FS::absolute(*FPaths::ProjectSavedDir());

FView Sample(FLumeClock& Clock, FGuide& Book, double Tick)
{
    Clock.Seek(Tick);
    Clock.Render();
    const auto Here = Book.View(Clock, int(Tick), int(Tick));
    assert(Here.Tick == int(Tick) && Here.Cursor == Tick);
    return Here;
}

void CheckIntervals(FFilm& Film, FId First, FId Second, FView A, FView B)
{
    assert(Film.VerifiedInterval(First, Second, {A, B}));
    assert(!Film.VerifiedInterval(Second, First, {B, A}));
    assert(!Film.VerifiedInterval(First, Second, {A}));
    auto Bad = B;
    Bad.Checkpoint.back() ^= 1;
    assert(!Film.VerifiedInterval(First, Second, {A, Bad}));
    Bad = B;
    Bad.World.Lineage.front() ^= 1;
    assert(!Film.VerifiedInterval(First, Second, {A, Bad}));
    Bad = B;
    Bad.World.Rules++;
    assert(!Film.VerifiedInterval(First, Second, {A, Bad}));
    Bad = B;
    Bad.World.Origin = EOrigin::Example;
    assert(!Film.VerifiedInterval(First, Second, {A, Bad}));
    Bad = B;
    Bad.Run.back() ^= 1;
    assert(!Film.VerifiedInterval(First, Second, {A, Bad}));
    Bad = B;
    Bad.Cursor += .25;
    assert(!Film.VerifiedInterval(First, Second, {A, Bad}));
    Bad = B;
    Bad.Cutoff--;
    assert(!Film.VerifiedInterval(First, Second, {A, Bad}));
}

void CheckText(FFilm& Film, FId Entry)
{
    assert(Film.SetTitle(std::string(FFilm::TitleBytes, 't')) == Ok);
    assert(Film.SetCaption(Entry, std::string(FFilm::CaptionBytes, 'c')) == Ok);
    for (const std::string& Bad : std::vector<std::string>{
        "a\nb", "a\tb", "D:\\private", "file:///private", "/tmp/private", "\\\\host",
        "\xc0\x80", "\xed\xa0\x80", "\xe2\x80\xae", std::string("a\0b", 3), std::string(513, 'z')})
    {
        assert(Film.SetTitle(Bad) == EResult::Invalid);
        assert(Film.SetCaption(Entry, Bad) == EResult::Invalid);
    }
    assert(Film.SetTitle("   ") == EResult::Invalid);
    assert(Film.SetTitle("Test colours · 浪 & <sun>") == Ok);
    assert(Film.SetCaption(Entry, "</aside><script>unsafe()</script> \"🌊\"") == Ok);
}

void Example()
{
    FGuide Book(Saved, true, Schema);
    FLumeClock Clock;
    assert(Book.Prepare() == Ok && Clock.Reset(709, true));
    Book.Begin(Clock, EOrigin::Example);
    FId Page{};
    FId Event{};
    const auto Here = Sample(Clock, Book, 277.25);
    const auto& Picture = Clock.Sample();
    assert(Picture.numBeats > 0 && Picture.beats[0].tick < Here.Tick);
    assert(Book.Keep(Clock, Here, {ESubject::Event, 0}, {}, Page, Event) == Ok);
    FTicket Ticket;
    assert(Book.Pin(Page, Event, Here, {}, Ticket) == Ok);
    const FBytes Colors(1440 * 810 * 4, 17);
    assert(Book.Finish(Ticket, Here, {}, 1440, 810, Colors.data(), Colors.size()) == Ok);
    FFilm Film;
    assert(Film.Open(Book, Page, nullptr, Saved, true) == Ok);
    assert(Film.Play() == Ok && Film.Frame().Source.find("Recorded example") == 0);
    assert(Film.Frame().Status == "Later photo at tick 277.25");
    assert(Film.Frame().Date.find("Tick " + std::to_string(Picture.beats[0].tick)) == 0);
    assert(Film.Advance(7) == Ok && !Film.Playing());
    FPath File;
    assert(Film.Review(true) == Ok && Film.Export(File) == Ok);
    FBytes Html;
    assert(Storage::ReadFileBytes(File, 5 << 20, Html) == Ok);
    const std::string StoryText(Html.begin(), Html.end());
    assert(StoryText.find("Seed 709 · Rule 3") != std::string::npos);
    assert(StoryText.find("Recorded example") != std::string::npos);
    assert(StoryText.find("Later photo at tick 277.25") != std::string::npos);
    assert(Film.Save() == Ok && Film.Load() == Ok);
    assert(Film.Open(Book, Page, &Here, Saved, true) == Ok);
    assert(Film.Load() == EResult::Missing && Film.Save() == EResult::Stale);
    assert(Film.Open(Book, Page, nullptr, Saved / "Blocked", true) == Ok);
    FS::create_directories(Saved / "Blocked");
    assert(Storage::Commit(Saved / "Blocked" / "ProofFilms1", {1}) == Ok);
    assert(Film.Review() == Ok && Film.Export(File) == EResult::Unsaved && File.empty());
    std::puts("PASS example, dated beat with later photo, single hold, scaled export, seed opt-in, blocked output");
}

void WholePage()
{
    FLumeClock Clock;
    FGuide Book(Saved, true, Schema);
    assert(Book.Prepare() == Ok && Clock.Reset(709, true));
    Book.Begin(Clock);
    FId Page{}, Last{};
    constexpr int Count = FFilm::MaxShots + 1;
    for (int Index = 0; Index < Count; ++Index)
    {
        const auto Here = Sample(Clock, Book, 277 + Index);
        assert(Book.Keep(Clock, Here, {ESubject::Place, 0, 700, 400}, {}, Page, Last) == Ok);
    }
    assert(Book.Move(Page, nullptr, Last, 0) == Ok);
    FFilm Film;
    assert(Film.Open(Book, Page, nullptr, Saved, true) == Ok);
    assert(Film.Entries().front().Id == Last && Film.Shots().size() == 5);
    assert(Film.Show(3) == Ok && Film.PlayPage() == Ok && Film.PlaybackCount() == Count);
    for (int Index = 0; Index < Count; ++Index)
    {
        assert(Film.Playing() && Film.Index() == Index);
        assert(Film.Frame().Date.find("Tick " + std::to_string(277 + Index)) == 0);
        assert(Film.Frame().Bgra.empty() && Film.Frame().Status.find("Record only") == 0);
        assert(Film.Advance(11.) == Ok && Film.Index() == Index);
        assert(Film.Advance(1.) == Ok);
    }
    assert(!Film.Playing() && Film.Frame().Date.find("Last record on this page") != std::string::npos);
    assert(Film.BackToEdit() == Ok && Film.Index() == 3 && !Film.InPage() && Film.Shots().size() == 5);
    assert(Film.PlayPage() == Ok && Book.Detach(Page, nullptr, Last) == Ok);
    assert(Film.Advance(12.) == EResult::Stale && !Film.Playing() && !Film.InPage());
    std::puts("PASS every kept record beyond the film limit, date order, place holds, edit return and stale page stop");
}

void Story()
{
    FLumeClock Clock;
    FGuide Book(Saved, true, Schema);
    assert(Book.Prepare() == Ok && Clock.Reset(71003, true));
    Book.Begin(Clock);
    FId Page{};
    const FSubject Leaf{ESubject::Piece, 118};
    const FLens Lens;
    const auto Keep = [&](const FView& Here, FSubject Key, const FBytes& Pixels = {})
    {
        FId Entry{};
        assert(Book.Keep(Clock, Here, Key, Lens, Page, Entry) == Ok);
        if (!Pixels.empty())
        {
            FTicket Ticket;
            assert(Book.Pin(Page, Entry, Here, Lens, Ticket) == Ok);
            assert(Book.Finish(Ticket, Here, Lens, 2, 1, Pixels.data(), Pixels.size()) == Ok);
        }
        return Entry;
    };
    const auto Early = Sample(Clock, Book, 12584);
    // Synthetic pixel probes exercise the real guide capture and digest.
    const auto Grip = Keep(Early, Leaf, {13, 51, 72, 0, 88, 144, 177, 0});
    const auto Release = Sample(Clock, Book, 12585);
    const auto Join = Keep(Release, Leaf);
    const auto Late = Sample(Clock, Book, 13894.25);
    const auto Visitor = Keep(Late, Leaf, {51, 1, 99, 0, 15, 16, 17, 0});
    const auto Spot = Keep(Late, {ESubject::Place, 0, 700, 400});
    FEdit Private;
    Private.Title = "private heading";
    Private.Note = "private note";
    Private.Question = "private question";
    assert(Book.Edit(Page, &Late, Private) == Ok);
    assert(Book.Move(Page, &Late, Visitor, 0) == Ok);
    const auto Native = FDistrictSession::Active(Clock);
    const auto History = FDistrictSession::History(Clock);
    FPage Original;
    assert(Book.Read(Page, nullptr, Original) == Ok);
    assert(Original.Entries.front().Id == Visitor);
    FFilm Film;
    assert(Film.Open(Book, Page, &Late, Saved, true) == Ok);
    assert(Film.Shots().size() == 4 && Film.Shots().front().Entry == Grip);
    CheckIntervals(Film, Grip, Join, Early, Release);
    assert(!Film.VerifiedInterval(Join, Visitor, {Release, Late}));
    assert(Film.Remember(Grip) == Ok && Film.Shots().size() == 1);
    assert(Film.Drop(Grip) == EResult::Invalid);
    assert(Film.Add(Grip) == EResult::Invalid);
    assert(Film.Add({}) == EResult::Invalid);
    assert(Film.Add(Spot) == Ok && Film.Add(Join) == Ok);
    assert(Film.SetCaption(Spot, "Discarded text") == Ok && Film.SetCover(Spot) == Ok);
    assert(Film.Replace(Spot, Visitor) == Ok && Film.Cover() == Visitor);
    assert(Film.Shots().back().Entry == Visitor && Film.Shots().back().Caption.empty());
    assert(Film.Add(Spot) == Ok && Film.Drop(Spot) == Ok);
    assert(Film.Hold(Grip, 0) == EResult::Invalid && Film.Hold(Grip, 21) == EResult::Invalid);
    for (auto Id : {Grip, Join, Visitor})
        assert(Film.Hold(Id, 20) == Ok);
    assert(Film.Add(Spot) == EResult::Full);
    assert(Film.Hold(Grip, 3) == Ok);
    CheckText(Film, Grip);
    assert(Film.Save() == Ok);
    Film.Close();
    assert(Film.Frame().Bgra.empty() && Film.Shots().empty());
    assert(Film.Open(Book, Page, &Early, Saved, true) == Ok);
    assert(Film.Shots().size() == 1 && Film.Load() == EResult::Missing);
    assert(Film.PlayPage() == Ok && Film.PlaybackCount() == 1);
    assert(Film.Advance(99) == Ok && !Film.Playing() && Film.BackToEdit() == Ok);
    assert(Film.Save() == EResult::Stale);
    assert(Film.Open(Book, Page, &Late, Saved, true) == Ok && Film.Load() == Ok);
    assert(Film.Cover() == Visitor && Film.Shots().front().Seconds == 3);
    assert(Film.Play() == Ok && Film.Frame().Bgra[0] == 13);
    assert(Film.Advance(-1) == EResult::Invalid && Film.Index() == 0);
    assert(Film.Advance(2.75) == Ok && Film.Index() == 0);
    assert(Film.Advance(.25) == Ok && Film.Index() == 1);
    assert(Film.Frame().Bgra.empty() && Film.Frame().Status.find("Record only") == 0);
    assert(Film.Advance(60) == Ok && Film.Index() == 2 && Film.Playing());
    assert(Film.Frame().Bgra[0] == 51 && Film.Frame().Status == "Photo at tick 13894.25");
    assert(Film.Advance(20) == Ok && !Film.Playing() && Film.Index() == 2);
    assert(Film.Play(1) == Ok);
    Film.Stop();
    assert(Film.Advance(90) == Ok && Film.Index() == 1);
    assert(Film.PlayPage() == Ok && Film.PlaybackCount() == 4 && Film.Shots().size() == 3);
    assert(Film.Index() == 0 && Film.Frame().Caption.empty() && Film.Frame().Bgra.front() == 13);
    assert(Film.Advance(90.) == Ok && Film.Index() == 1 && Film.Frame().Bgra.empty());
    Film.Stop();
    assert(Film.Advance(60.) == Ok && Film.Index() == 1);
    assert(Film.Show(2) == Ok && Film.Frame().Date.find("Gap of 1308") != std::string::npos);
    assert(Film.Show(3) == Ok && Film.Frame().Date.find("Same tick") != std::string::npos);
    assert(Film.BackToEdit() == Ok && !Film.Playing() && !Film.InPage() && Film.Index() == 1);
    assert(Film.Cover() == Visitor && Film.Shots().front().Seconds == 3);
    std::puts("PASS 71003 frond #118, real clock samples, placement, checkpoints, chronological edit and playback");

    FPath File;
    assert(Film.Export(File) == EResult::Stale && File.empty());
    assert(Film.Review(true) == Ok && Film.Reviewed()[0].Source.find("Seed 71003") != std::string::npos);
    Film.CancelReview();
    assert(Film.Export(File) == EResult::Stale);
    assert(Film.Review() == Ok && Film.SetCaption(Join, "One tick later") == Ok);
    assert(Film.Export(File) == EResult::Stale);
    assert(Film.ReviewNext(false) == Ok && Film.Reviewed().size() == 1);
    assert(Film.Transcript().empty());
    assert(Film.ExportNext(File) == EResult::Stale && File.empty());
    Film.CancelReview();
    assert(Film.Review() == Ok);
    for (int Shot = 0; Shot < 3; ++Shot)
        assert(Film.ExportNext(File) == Ok && File.empty());
    Film.CancelReview();
    assert(Film.ExportNext(File) == EResult::Stale && File.empty());
    for (const auto& Item : FS::directory_iterator(Saved / "ProofFilms1"))
        assert(Item.path().extension() == ".film");
    std::puts("PASS incomplete review and cancellation after the final picture, no partial files");
    assert(Film.Review() == Ok && Film.Reviewed().size() == 3);
    assert(Film.Transcript().find("Shot 2 of 3") != std::string::npos);
    assert(Film.Transcript().find("private") == std::string::npos);
    assert(Film.Reviewed()[0].Bgra.empty() && Film.Reviewed()[0].Width == 2);
    assert(Film.Export(File) == Ok && File.extension() == ".html");
    assert(Film.Transcript().empty());
    FS::create_directory("Offline");
    FS::copy_file(File, "Offline/Story.html");
    const auto First = File;
    assert(Film.Review() == Ok && Film.Export(File) == Ok && First != File);
    FPage After;
    assert(Book.Read(Page, nullptr, After) == Ok);
    assert(Storage::EncodePage(After) == Storage::EncodePage(Original));
    assert(Native == FDistrictSession::Active(Clock));
    assert(!std::memcmp(&History, &FDistrictSession::History(Clock), sizeof History));
    assert(Clock.Cursor() == Late.Cursor);
    std::puts("PASS bounded UTF-8, privacy, separate confirmation, private edit, earlier cutoff and unchanged page/world");

    const auto Photo = Saved / "ProofFieldGuide1" / (Storage::Hex(Original.Find(Grip)->Picture.Digest) + ".bmp");
    assert(Film.Review() == Ok && Storage::Commit(Photo, {1, 2, 3}, true) == Ok);
    assert(Film.Export(File) == EResult::Stale && File.empty());
    assert(Film.Show(0) == Ok && Film.Frame().Status.find("damaged") != std::string::npos);
    FS::remove(Photo);
    assert(Film.Show(0) == Ok && Film.Frame().Status.find("missing") != std::string::npos);
    assert(Film.Frame().Bgra.empty() && Film.Review() == Ok && Film.Export(File) == Ok);
    const auto Edit = Saved / "ProofFilms1" / (Storage::Hex(Page) + ".film");
    assert(Storage::Commit(Edit, {0}, true) == Ok);
    assert(Film.Load() == EResult::Corrupt && Film.Shots().size() == 3);
    assert(Film.Review() == Ok);
    Book.Begin(Clock);
    assert(Film.Export(File) == EResult::Stale && Film.Reviewed().empty());
    assert(Film.Play() == EResult::Stale && Film.Frame().Bgra.empty());
    FGuide Reopened(Saved, true, Schema);
    assert(Film.Open(Reopened, Page, nullptr, Saved, true) == Ok);
    assert(Film.Show(2) == Ok && !Film.Frame().Bgra.empty());
    assert(Reopened.Detach(Page, nullptr, Visitor) == Ok);
    assert(Film.Show(2) == EResult::Stale && Film.Frame().Bgra.empty());
    assert(!FS::exists(Saved / "Films1"));
    std::puts("PASS damaged and missing photo, corrupt edit, same-seed restart, no world, detached entry and proof isolation");
}
}

int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    FCommandLine::Flags = "-LumeProof";
    Story();
    Example();
    WholePage();
}
