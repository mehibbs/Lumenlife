#include "FieldGuide.h"
#include "FieldGuideStorage.h"
#include "WorldFolders.h"
#include <chrono>
#include <map>
#if defined(_WIN32)
#if __has_include("Windows/WindowsHWrapper.h")
#include "Windows/WindowsHWrapper.h"
#else
#define NOMINMAX
#include <windows.h>
#endif
#endif

namespace LumeGuide
{
using namespace Storage;
namespace fs = std::filesystem;

namespace
{
FPath Slot(const FPath& Root, FId Id, std::uint64_t Revision)
{
    return Root / (Hex(Id) + (Revision % 2 ? ".page" : ".prior"));
}

std::uint64_t Stamp()
{
    using namespace std::chrono;
    return duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
}

void Clip(FPage& Page, int Through)
{
    auto& Entries = Page.Entries;
    const auto Count = Entries.size();
    Entries.erase(std::remove_if(Entries.begin(), Entries.end(), [Through](const FEntry& Entry)
    {
        return Entry.Known > Through;
    }), Entries.end());
    Page.Revision = 0;
    bool Redacted = Count != Entries.size() || Page.Edited > Through;
    std::uint64_t VisibleDate = 0;
    for (auto& Entry : Entries)
    {
        if (Entry.Picture.Known > Through)
        {
            Redacted = true;
            Entry.Picture = {};
        }
        VisibleDate = std::max(VisibleDate, Entry.Saved);
    }
    if (Redacted)
        Page.Saved = VisibleDate;
    if (Page.Edited > Through)
    {
        Page.Text = {};
        Page.Edited = 0;
        std::sort(Entries.begin(), Entries.end(), [](const FEntry& A, const FEntry& B)
        {
            return A.Saved < B.Saved;
        });
    }
}

std::string Fold(std::string Text)
{
    for (char& Letter : Text)
        if (Letter >= 'A' && Letter <= 'Z')
            Letter += 'a' - 'A';
    return Text;
}

bool Matches(const FPage& Page, const FQuery& Query)
{
    const auto& Text = Page.Text;
    if ((!Query.IncludeArchived && Text.Archived) || (Query.Questions && (Text.Question.empty() || Text.Closed)))
        return false;
    if (Query.Search.empty())
        return true;
    const auto Needle = Fold(Query.Search);
    const auto Has = [&](const std::string& Value) { return Fold(Value).find(Needle) != std::string::npos; };
    if (Has(Text.Title) || Has(Text.Question) || Has(Text.Note) || Has(std::to_string(Page.World.Seed)))
        return true;
    for (const auto& Entry : Page.Entries)
    {
        if (Entry.Subject.Kind == ESubject::Piece && Has("#" + std::to_string(Entry.Subject.Key)))
            return true;
        for (int Serial : {Entry.Actor.Id, Entry.Other.Id, Entry.Mover.Id})
            if (Serial && (Has("#" + std::to_string(Serial)) || (Query.Name && Has(Query.Name(Serial, Page.World.Seed)))))
                return true;
    }
    return false;
}

// Reject aliases before deletion. Windows can open a different spelling
// of a leaf and has reparse points other than ordinary symbolic links.
bool ManagedPath(const FPath& Path)
{
#if defined(_WIN32)
    WIN32_FIND_DATAW Data{};
    const auto Handle = FindFirstFileW(Path.c_str(), &Data);
    if (Handle == INVALID_HANDLE_VALUE)
        return false;
    FindClose(Handle);
    return !(Data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) && Path.filename() == Data.cFileName;
#else
    std::error_code Error;
    return !fs::is_symlink(fs::symlink_status(Path, Error)) && !Error;
#endif
}

EResult RemovalSlot(const FPath& Path, unsigned Schema, FPage& Page)
{
    std::error_code Error;
    const auto Status = fs::symlink_status(Path, Error);
    if (Status.type() == fs::file_type::not_found)
        return EResult::Missing;
    if (Error || !fs::is_regular_file(Status) || !ManagedPath(Path))
        return EResult::Corrupt;
    FBytes Bytes;
    auto Result = ReadFileBytes(Path, MaxManifest, Bytes);
    if (Result != EResult::Ok)
        return Result;
    Result = DecodePage(Bytes, Page);
    if (Result != EResult::Ok)
        return Result;
    if (Path != Slot(Path.parent_path(), Page.Id, Page.Revision))
        return EResult::Corrupt;
    return Page.World.Schema == Schema ? EResult::Ok : EResult::Incompatible;
}

void ReclaimPhotos(const FPath& Root, const FPage& Latest, const FPage& Earlier)
{
    // At most two pages of candidates. Never collect unreferenced files
    // by listing images, which could include unrelated or imported photos.
    std::map<FHash, FPicture> Candidates;
    for (const auto* Page : {&Latest, &Earlier})
    {
        for (const auto& Entry : Page->Entries)
        {
            const auto& Image = Entry.Picture;
            if (Image.Digest == FHash{})
                continue;
            const auto& Known = Candidates.emplace(Image.Digest, Image).first->second;
            if (Known.Width != Image.Width || Known.Height != Image.Height)
                return;
        }
    }
    if (Candidates.empty() || !Directory(Root) || !ManagedPath(Root))
        return;

    // Load() would hide a damaged generation or a recoverable older
    // reference. Inspect every slot, including archived and hidden pages.
    std::error_code Error;
    for (fs::directory_iterator It(Root, Error), End; !Error && It != End; It.increment(Error))
    {
        const auto& Path = It->path();
        auto Extension = Path.extension().native();
        for (auto& Letter : Extension)
            if (Letter >= 'A' && Letter <= 'Z')
                Letter += 'a' - 'A';
        if (Extension != FPath(".page").native() && Extension != FPath(".prior").native())
            continue;
        FPage Page;
        if (RemovalSlot(Path, Latest.World.Schema, Page) != EResult::Ok)
            return;
        for (const auto& Entry : Page.Entries)
            Candidates.erase(Entry.Picture.Digest);
        if (Candidates.empty())
            return;
    }
    if (Error)
        return;
    for (const auto& Candidate : Candidates)
    {
        const auto Path = Root / (Hex(Candidate.first) + ".bmp");
        if (ManagedPath(Path) && VerifiedPhoto(Root, Candidate.second))
            fs::remove(Path, Error);
    }
}
}

bool FWorld::Same(const FWorld& Other) const
{
    return Lineage != FId{} && Lineage == Other.Lineage && Schema == Other.Schema
        && Rules == Other.Rules && Seed == Other.Seed && Era == Other.Era && Origin == Other.Origin;
}

const FEntry* FPage::Find(FId Entry) const
{
    for (const auto& Item : Entries)
        if (Item.Id == Entry)
            return &Item;
    return nullptr;
}

FGuide::FGuide(FPath Saved, bool Proof, unsigned Schema, std::uint64_t MaxMedia)
    : Root(Saved / (Proof ? "ProofFieldGuide1" : "FieldGuide1")),
      Worlds(Saved / ((Proof ? "ProofWorlds" : "Worlds") + std::to_string(LumeWorlds::FolderVersion))),
      Version(Schema), Budget(std::min(MediaLimit, MaxMedia))
{
}

EResult FGuide::Prepare() const
{
    if (!Version || Root.parent_path().empty() || !Root.is_absolute())
        return EResult::Invalid;
    std::error_code Error;
    fs::create_directories(Root, Error);
    return !Error && Directory(Root) ? EResult::Ok : EResult::Unsaved;
}

// Alternate immutable generations. Opening a damaged page never writes a
// repair over its good slot. An unknown version must survive a downgrade.
EResult FGuide::Load(FId Id, FPage& Out) const
{
    Out = {};
    if (Id == FId{})
        return EResult::Invalid;
    EResult Failure = EResult::Missing;
    for (unsigned Parity : {1u, 0u})
    {
        FBytes Bytes;
        auto Result = ReadFileBytes(Slot(Root, Id, Parity), MaxManifest, Bytes);
        if (Result == EResult::Missing)
            continue;
        FPage Candidate;
        if (Result == EResult::Ok)
            Result = DecodePage(Bytes, Candidate);
        if (Result == EResult::Incompatible)
        {
            Out = {};
            return Result;
        }
        if (Result != EResult::Ok || Candidate.Id != Id || Candidate.Revision % 2 != Parity)
            Failure = EResult::Corrupt;
        else if (Candidate.Revision > Out.Revision)
            Out = std::move(Candidate);
    }
    return Out.Revision ? EResult::Ok : Failure;
}

EResult FGuide::Save(FPage& Page) const
{
    ++Page.Revision;
    Page.Saved = Stamp();
    if (!ValidPage(Page))
        return EResult::Invalid;
    auto Bytes = EncodePage(Page);
    FPage RoundTrip;
    if (DecodePage(Bytes, RoundTrip) != EResult::Ok)
        return EResult::Invalid;
    return Commit(Slot(Root, Page.Id, Page.Revision), Bytes, Page.Revision > 1);
}

bool FGuide::Accept(const FView& Scope) const
{
    auto Expected = Current;
    Expected.Era = Scope.World.Era;
    return Scope.Run != FId{} && Scope.Run == ActiveRun && Expected.Same(Scope.World) && Expected.Era > 0
        && Scope.Cutoff >= 0 && Scope.Cutoff <= Scope.Tick && Scope.Tick <= Scope.Present
        && Scope.Checkpoint != FHash{};
}

EResult FGuide::Read(FId Id, const FView* Scope, FPage& Out) const
{
    Out = {};
    if (Scope && !Accept(*Scope))
        return EResult::Stale;
    FPage Page;
    auto Result = Load(Id, Page);
    if (Result != EResult::Ok)
        return Result;
    const auto Revision = Page.Revision;
    if (Scope)
    {
        if (!Page.World.Same(Scope->World))
            return EResult::Missing;
        Clip(Page, Scope->Cutoff);
        if (Page.Entries.empty() && !Page.Edited && Page.Text.Title.empty()
            && Page.Text.Question.empty() && Page.Text.Note.empty())
            return EResult::Missing;
        for (const auto& Entry : Page.Entries)
            if (Entry.Frame == Scope->Tick && Entry.Checkpoint != Scope->Checkpoint)
                return EResult::Incompatible;
    }
    for (auto& Entry : Page.Entries)
    {
        if (Entry.Picture.Pending && (Pending.Page != Id || Pending.Entry != Entry.Id
            || Revision != Pending.Revision))
        {
            Entry.Picture.Pending = false;
            Entry.Picture.Interrupted = true;
        }
    }
    Out = std::move(Page);
    return EResult::Ok;
}

EResult FGuide::Writable(FId Id, const FView* Scope, FPage& Out) const
{
    if (!Scope)
        return Load(Id, Out);
    FPage Visible;
    const auto Result = Read(Id, Scope, Visible);
    if (Result != EResult::Ok)
        return Result;
    if (Load(Id, Out) != EResult::Ok || Out.Entries.size() != Visible.Entries.size()
        || Out.Edited > Scope->Cutoff || Scope->Present != Scope->Cutoff)
        return EResult::Stale;
    return EResult::Ok;
}

EResult FGuide::Shelf(const FView* Scope, const FQuery& Query, std::vector<FSummary>& Out) const
{
    Out.clear();
    if (!ValidText(Query.Search, 4096))
        return EResult::Invalid;
    if (Scope && !Accept(*Scope))
        return EResult::Stale;
    if (!Directory(Root))
        return EResult::Missing;
    // Sort only compact identifiers. Materialise at most one window of text.
    std::vector<std::pair<std::uint64_t, FId>> Order;
    std::error_code Error;
    for (fs::directory_iterator It(Root, Error), End; !Error && It != End; It.increment(Error))
    {
        const auto& Path = It->path();
        FId Id{};
        if ((Path.extension() != ".page" && Path.extension() != ".prior") || !ParseId(Path, Id))
            continue;
        if (Path.extension() == ".prior" && fs::exists(Slot(Root, Id, 1), Error))
            continue;
        FPage Page;
        if (Read(Id, Scope, Page) != EResult::Ok || !Matches(Page, Query))
            continue;
        if (Order.size() >= MaxRecords)
            return EResult::Full;
        Order.emplace_back(Page.Saved, Id);
    }
    if (Error)
        return EResult::Unsaved;
    std::sort(Order.rbegin(), Order.rend());
    for (auto Index = Query.Offset; Index < Order.size() && Out.size() < ShelfLimit; ++Index)
    {
        FPage Page;
        if (Read(Order[Index].second, Scope, Page) != EResult::Ok)
            continue;
        int Last = 0;
        for (const auto& Entry : Page.Entries)
            Last = std::max(Last, Entry.Tick);
        Out.push_back({Page.Id, Page.World, std::move(Page.Text), Page.Saved, Last, unsigned(Page.Entries.size())});
    }
    return EResult::Ok;
}

EResult FGuide::Create(const FView& Scope, const FEdit& Draft, FId& Id)
{
    if (!Accept(Scope) || Scope.Cutoff != Scope.Tick)
        return EResult::Stale;
    if (Id != FId{} || (Draft.Title.empty() && Draft.Question.empty() && Draft.Note.empty()))
        return EResult::Invalid;
    FPage Page;
    Page.Id = NewId();
    Page.World = Scope.World;
    Page.Text = Draft;
    Page.Edited = Scope.Present;
    const auto Result = Save(Page);
    if (Result == EResult::Ok)
        Id = Page.Id;
    return Result;
}

EResult FGuide::Edit(FId Id, const FView* Scope, const FEdit& Draft)
{
    FPage Page;
    const auto Result = Writable(Id, Scope, Page);
    if (Result != EResult::Ok)
        return Result;
    Page.Text = Draft;
    Page.Edited = Scope ? Scope->Present : INT32_MAX;
    const auto Written = Save(Page);
    if (Written == EResult::Ok && (Draft.Closed || Draft.Archived || Draft.Question.empty()))
        Stop(Id);
    return Written;
}

EResult FGuide::Move(FId Id, const FView* Scope, FId Entry, unsigned Position)
{
    FPage Page;
    const auto Result = Writable(Id, Scope, Page);
    if (Result != EResult::Ok)
        return Result;
    auto& Items = Page.Entries;
    const auto* Item = Page.Find(Entry);
    if (!Item || Position >= Items.size())
        return EResult::Invalid;
    const auto Copy = *Item;
    Items.erase(Items.begin() + (Item - Items.data()));
    Items.insert(Items.begin() + Position, Copy);
    Page.Edited = Scope ? Scope->Present : INT32_MAX;
    return Save(Page);
}

EResult FGuide::Detach(FId Id, const FView* Scope, FId Entry)
{
    FPage Page;
    const auto Result = Writable(Id, Scope, Page);
    if (Result != EResult::Ok)
        return Result;
    auto& Items = Page.Entries;
    const auto* Item = Page.Find(Entry);
    if (!Item)
        return EResult::Missing;
    Items.erase(Items.begin() + (Item - Items.data()));
    Page.Edited = Scope ? Scope->Present : INT32_MAX;
    const auto Written = Save(Page);
    if (Written == EResult::Ok)
        Stop(Id);
    return Written;
}

EResult FGuide::Remove(FId Id, bool Confirmed)
{
    if (!Confirmed)
        return EResult::Cancelled;
    if (Id == FId{})
        return EResult::Invalid;
    if (!ManagedPath(Root.parent_path()) || !Directory(Root) || !ManagedPath(Root))
        return EResult::Missing;
    FPage Page;
    FPage Fallback;
    const auto Odd = RemovalSlot(Slot(Root, Id, 1), Version, Page);
    const auto Even = RemovalSlot(Slot(Root, Id, 0), Version, Fallback);
    for (const auto Result : {Odd, Even})
        if (Result != EResult::Ok && Result != EResult::Missing)
            return Result;
    if (Fallback.Revision > Page.Revision)
        std::swap(Page, Fallback);
    if (!Page.Revision)
        return EResult::Missing;
    if (Fallback.Revision && (!Fallback.World.Same(Page.World) || Fallback.Revision != Page.Revision - 1))
        return EResult::Corrupt;
    std::error_code Error;
    // Remove the fallback first, so interruption cannot revive an old page.
    if (Fallback.Revision && !fs::remove(Slot(Root, Id, Fallback.Revision), Error))
        return EResult::Unsaved;
    if (!fs::remove(Slot(Root, Id, Page.Revision), Error))
        return EResult::Unsaved;
    if (Pending.Page == Id)
        Cancel();
    Stop(Id);
    ReclaimPhotos(Root, Page, Fallback);
    return EResult::Ok;
}

void FGuide::Stop(FId Id)
{
    for (auto& Question : Questions)
        if (Question.Page == Id)
            Question = {};
}

FId FGuide::Watching(FId Id, const FView& Scope) const
{
    if (Accept(Scope) && Scope.World.Origin == EOrigin::Sea && Scope.Cutoff == Scope.Present)
        for (const auto& Question : Questions)
            if (Question.Page == Id && Question.Era == Scope.World.Era && Question.Through <= Scope.Cutoff)
                return Question.Entry;
    return {};
}

EResult FGuide::Watch(FId Id, FId Entry, const FView& Scope)
{
    FPage Page;
    const auto Result = Read(Id, &Scope, Page);
    if (Result != EResult::Ok)
        return Result;
    const auto* Start = Page.Find(Entry);
    if (Scope.World.Origin != EOrigin::Sea || Scope.Cutoff != Scope.Present || Page.Text.Question.empty()
        || Page.Text.Closed || Page.Text.Archived || !Start || Start->Subject.Kind == ESubject::Event
        || (Start->Subject.Kind == ESubject::Life && Start->Actor.Death))
        return EResult::Invalid;
    Stop(Id);
    for (auto& Question : Questions)
    {
        if (Question.Page == FId{} || Question.Era != Scope.World.Era)
        {
            Question = {Id, Entry, Scope.World.Era, Start->Tick};
            return EResult::Ok;
        }
    }
    return EResult::Full;
}
}
