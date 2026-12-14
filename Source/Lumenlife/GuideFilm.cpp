#include "GuideFilm.h"
#include "FieldGuideStorage.h"
#include <tuple>

namespace LumeGuide
{
namespace
{
bool Earlier(const FEntry& A, const FEntry& B)
{
    // Keep the observed date first, even for a beat found in a later frame.
    return std::tie(A.Tick, A.Cursor, A.Subject.Kind, A.Subject.Key, A.Id)
        < std::tie(B.Tick, B.Cursor, B.Subject.Kind, B.Subject.Key, B.Id);
}

bool SameLife(const FLife& A, const FLife& B)
{
    return A.Id && A.Id == B.Id && A.Birth == B.Birth && A.Entered == B.Entered
        && A.Root == B.Root && A.Parent == B.Parent;
}

bool FilmText(const std::string& Text, unsigned Limit)
{
    if (!Storage::ValidText(Text, Limit) || Text.find_first_of("\r\n\t\\") != std::string::npos)
        return false;
    // Keep filesystem paths and directional overrides out of titles.
    for (std::size_t i = 0; i < Text.size(); ++i)
    {
        if (Text[i] == '/' && (!i || Text[i - 1] != '<' || Text.find('>', i) == std::string::npos))
            return false;
        if (Text[i] == '\xe2' && i + 2 < Text.size())
        {
            const auto Last = static_cast<unsigned char>(Text[i + 2]);
            if ((Text[i + 1] == '\x80' && Last >= 0xaa && Last <= 0xae)
                || (Text[i + 1] == '\x81' && Last >= 0xa6 && Last <= 0xa9))
                return false;
        }
    }
    return true;
}

void RemoveNotes(FPage& Page)
{
    Page.Text = {};
    Page.Edited = 0;
}
}

EResult FFilm::Open(const FGuide& Guide, FId Page, const FView* View, const FPath& Saved, bool Proof)
{
    Close();
    if (!Saved.is_absolute())
        return EResult::Invalid;
    FPage Read;
    const auto Result = Guide.Read(Page, View, Read);
    if (Result != EResult::Ok)
        return Result;
    if (Read.Entries.empty())
        return EResult::Missing;
    RemoveNotes(Read);
    Source = std::move(Read);
    Book = &Guide;
    Library = View == nullptr;
    if (View)
        Here = *View;
    Root = Saved / (Proof ? "ProofFilms1" : "Films1");
    Heading = "A life in moments";
    Suggest(nullptr);
    return EResult::Ok;
}

void FFilm::Close()
{
    *this = FFilm{};
}

EResult FFilm::CheckSource() const
{
    if (!Book)
        return EResult::Invalid;
    FPage Read;
    const auto Result = Book->Read(Source.Id, Scope(), Read);
    if (Result != EResult::Ok)
        return Result;
    // Scoped reads omit the private revision. Compare the entire visible
    // projection, including lens, media digest, exact time and checkpoint.
    RemoveNotes(Read);
    auto Expected = Source;
    return Storage::EncodePage(Read) == Storage::EncodePage(Expected) ? EResult::Ok : EResult::Stale;
}

void FFilm::ResetPreview()
{
    Stop();
    PageOrder.clear();
    Current = {};
    Position = -1;
    Elapsed = 0;
    CancelReview();
}

EResult FFilm::PlayPage()
{
    if (!Book || Source.Entries.empty() || InPage() || !Summary.empty())
        return EResult::Invalid;
    EditPosition = std::max(Position, 0);
    ResetPreview();
    // Read only the scoped projection captured by Open. Show revalidates
    // that projection before each card, including after a long pause.
    for (const auto& Entry : Source.Entries)
    {
        const int Seconds = Entry.Subject.Kind == ESubject::Place ? 12 : 7;
        PageOrder.push_back({Entry.Id, Seconds, {}});
    }
    std::sort(PageOrder.begin(), PageOrder.end(), [this](const auto& A, const auto& B)
    {
        return Earlier(*Source.Find(A.Entry), *Source.Find(B.Entry));
    });
    return Play();
}

EResult FFilm::BackToEdit()
{
    if (!InPage()) return EResult::Invalid;
    PageOrder.clear();
    return Show(EditPosition);
}

void FFilm::Suggest(const FLife* Life)
{
    ResetPreview();
    std::vector<const FEntry*> Choices;
    for (const auto& Entry : Source.Entries)
        if (!Life || SameLife(Entry.Actor, *Life) || SameLife(Entry.Other, *Life))
            Choices.push_back(&Entry);
    std::sort(Choices.begin(), Choices.end(), [](auto* A, auto* B) { return Earlier(*A, *B); });

    Cut.clear();
    constexpr std::size_t Suggested = 5;
    const auto Include = [&](const FEntry* Entry)
    {
        if (Cut.size() < Suggested && !FindShot(Entry->Id))
            Cut.push_back({Entry->Id});
    };
    Include(Choices.front());
    Include(Choices.back());
    // Prefer one encounter, one ordinary picture and a related observation
    // before filling remaining spaces from the rest of the page.
    for (auto Kind : {ESubject::Event, ESubject::Life, ESubject::Piece, ESubject::Place})
    {
        for (const auto* Choice : Choices)
            if (Choice->Subject.Kind == Kind && !FindShot(Choice->Id))
            {
                Include(Choice);
                break;
            }
    }
    for (const auto* Choice : Choices)
        if (Choice->Picture.Digest != FHash{})
            Include(Choice);
    for (const auto* Choice : Choices)
        Include(Choice);
    Sort();
    Front = Cut.front().Entry;
    for (const auto& Shot : Cut)
        if (Source.Find(Shot.Entry)->Picture.Digest != FHash{})
        {
            Front = Shot.Entry;
            break;
        }
}

EResult FFilm::Remember(FId Entry)
{
    const auto* Item = Source.Find(Entry);
    if (!Item || !Item->Actor.Id)
        return EResult::Invalid;
    Suggest(&Item->Actor);
    Heading = "Remember Lume #" + std::to_string(Item->Actor.Id);
    return EResult::Ok;
}

FFilmShot* FFilm::FindShot(FId Entry)
{
    for (auto& Shot : Cut)
        if (Shot.Entry == Entry)
            return &Shot;
    return nullptr;
}

void FFilm::Sort()
{
    std::sort(Cut.begin(), Cut.end(), [this](const auto& A, const auto& B)
    {
        return Earlier(*Source.Find(A.Entry), *Source.Find(B.Entry));
    });
}

EResult FFilm::Add(FId Entry)
{
    if (!Source.Find(Entry) || FindShot(Entry))
        return EResult::Invalid;
    int Available = MaxSeconds;
    for (const auto& Shot : Cut)
        Available -= Shot.Seconds;
    if (Cut.size() >= MaxShots || !Available)
        return EResult::Full;
    ResetPreview();
    Cut.push_back({Entry, std::min(Available, FFilmShot{}.Seconds), {}});
    Sort();
    return EResult::Ok;
}

EResult FFilm::Drop(FId Entry)
{
    auto* Shot = FindShot(Entry);
    if (!Shot || Cut.size() == 1)
        return EResult::Invalid;
    ResetPreview();
    Cut.erase(Cut.begin() + (Shot - Cut.data()));
    if (Front == Entry)
        Front = Cut.front().Entry;
    return EResult::Ok;
}

EResult FFilm::Replace(FId Old, FId Entry)
{
    auto* Shot = FindShot(Old);
    if (!Shot || !Source.Find(Entry) || FindShot(Entry))
        return EResult::Invalid;
    ResetPreview();
    Shot->Entry = Entry;
    Shot->Caption.clear();
    if (Front == Old)
        Front = Entry;
    Sort();
    return EResult::Ok;
}

EResult FFilm::Hold(FId Entry, int Seconds)
{
    auto* Target = FindShot(Entry);
    if (!Target || Seconds < 1 || Seconds > MaxHold)
        return EResult::Invalid;
    int Total = Seconds - Target->Seconds;
    for (const auto& Shot : Cut)
        Total += Shot.Seconds;
    if (Total > MaxSeconds)
        return EResult::Full;
    ResetPreview();
    Target->Seconds = Seconds;
    return EResult::Ok;
}

EResult FFilm::SetCover(FId Entry)
{
    if (!FindShot(Entry))
        return EResult::Invalid;
    ResetPreview();
    Front = Entry;
    return EResult::Ok;
}

EResult FFilm::SetTitle(const std::string& Text)
{
    if (!Book || !FilmText(Text, TitleBytes) || Text.find_first_not_of(' ') == std::string::npos)
        return EResult::Invalid;
    Heading = Text;
    ResetPreview();
    return EResult::Ok;
}

EResult FFilm::SetCaption(FId Entry, const std::string& Text)
{
    auto* Shot = FindShot(Entry);
    if (!Shot || !FilmText(Text, CaptionBytes))
        return EResult::Invalid;
    Shot->Caption = Text;
    ResetPreview();
    return EResult::Ok;
}
}
