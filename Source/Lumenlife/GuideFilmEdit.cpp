#include "GuideFilm.h"
#include "FieldGuideStorage.h"
#include <charconv>
#include <sstream>

namespace LumeGuide
{
namespace
{
using Storage::Hex;

std::string Link(const FPage& Page, const FEntry& Entry)
{
    // Bind each edit to this exact dated source independently of later
    // appends, shelf order, favourites, private text or unrelated photos.
    FPage Single;
    Single.Id = Page.Id;
    Single.World = Page.World;
    Single.Entries.push_back(Entry);
    const auto Bytes = Storage::EncodePage(Single);
    return Hex(Storage::Digest(Bytes.data(), Bytes.size()));
}

bool Number(std::istream& Lines, int& Value)
{
    std::string Text;
    if (!std::getline(Lines, Text))
        return false;
    const auto Parsed = std::from_chars(Text.data(), Text.data() + Text.size(), Value);
    return Parsed.ec == std::errc{} && Parsed.ptr == Text.data() + Text.size();
}

EResult ReadEdit(const FPath& File, std::istringstream& Lines, int& Known)
{
    constexpr unsigned EditLimit = 16 * 1024;
    FBytes Bytes;
    const auto Result = Storage::ReadFileBytes(File, EditLimit, Bytes);
    if (Result != EResult::Ok)
        return Result;
    if (Bytes.size() <= sizeof(FHash))
        return EResult::Corrupt;
    const auto Size = Bytes.size() - sizeof(FHash);
    const auto Hash = Storage::Digest(Bytes.data(), Size);
    if (!std::equal(Hash.begin(), Hash.end(), Bytes.begin() + Size))
        return EResult::Corrupt;
    Lines.str(std::string(Bytes.begin(), Bytes.begin() + Size));
    std::string Header;
    if (!std::getline(Lines, Header) || Header != "Lumenlife film 1")
        return EResult::Incompatible;
    return Number(Lines, Known) && Known >= -1 ? EResult::Ok : EResult::Corrupt;
}
}

FPath FFilm::EditFile() const
{
    return Root / (Hex(Source.Id) + ".film");
}

EResult FFilm::Save() const
{
    const auto Check = CheckSource();
    if (Check != EResult::Ok)
        return Check;
    if (!Library && Here.Present != Here.Cutoff)
        return EResult::Stale;
    std::error_code Error;
    std::filesystem::create_directories(Root, Error);
    if (Error || !Storage::Directory(Root))
        return EResult::Unsaved;
    std::istringstream Existing;
    int Known = 0;
    const auto Previous = ReadEdit(EditFile(), Existing, Known);
    if (Previous != EResult::Ok && Previous != EResult::Missing)
        return Previous;
    if (!Library && Previous == EResult::Ok && (Known < 0 || Known > Here.Cutoff))
        return EResult::Stale;

    // Library edits may refer to any date. Never show them in a past sea.
    std::string Text = "Lumenlife film 1\n" + std::to_string(Library ? -1 : Here.Present)
        + "\n" + Heading + "\n" + Hex(Front) + "\n" + std::to_string(Cut.size()) + "\n";
    for (const auto& Shot : Cut)
    {
        Text += Hex(Shot.Entry) + "\n" + Link(Source, *Source.Find(Shot.Entry)) + "\n";
        Text += std::to_string(Shot.Seconds) + "\n" + Shot.Caption + "\n";
    }
    FBytes Bytes(Text.begin(), Text.end());
    const auto Hash = Storage::Digest(Bytes.data(), Bytes.size());
    Bytes.insert(Bytes.end(), Hash.begin(), Hash.end());
    return Storage::Commit(EditFile(), Bytes, Previous == EResult::Ok);
}

EResult FFilm::Load()
{
    const auto Check = CheckSource();
    if (Check != EResult::Ok)
        return Check;
    std::istringstream Lines;
    int Known = 0;
    const auto Result = ReadEdit(EditFile(), Lines, Known);
    if (Result != EResult::Ok)
        return Result;
    if (!Library && (Known < 0 || Known > Here.Cutoff))
        return EResult::Missing;

    // Validate off to the side so a bad link cannot replace a working cut.
    FFilm Draft;
    Draft.Book = Book;
    Draft.Source = Source;
    std::string TitleText;
    std::string CoverId;
    int Count = 0;
    if (!std::getline(Lines, TitleText) || Draft.SetTitle(TitleText) != EResult::Ok
        || !std::getline(Lines, CoverId) || !Number(Lines, Count) || Count < 1 || Count > MaxShots)
        return EResult::Corrupt;
    int Total = 0;
    for (int Index = 0; Index < Count; ++Index)
    {
        std::string Id;
        std::string Signature;
        std::string Caption;
        int Seconds = 0;
        if (!std::getline(Lines, Id) || !std::getline(Lines, Signature) || !Number(Lines, Seconds)
            || Seconds < 1 || Seconds > MaxHold || !std::getline(Lines, Caption))
            return EResult::Corrupt;
        const auto Entry = std::find_if(Source.Entries.begin(), Source.Entries.end(),
            [&](const FEntry& Item) { return Hex(Item.Id) == Id; });
        if (Entry == Source.Entries.end() || Link(Source, *Entry) != Signature)
            return EResult::Stale;
        Total += Seconds;
        if (Total > MaxSeconds || Draft.FindShot(Entry->Id))
            return EResult::Corrupt;
        Draft.Cut.push_back({Entry->Id, Seconds});
        if (Draft.SetCaption(Entry->Id, Caption) != EResult::Ok)
            return EResult::Corrupt;
        if (CoverId == Id)
            Draft.Front = Entry->Id;
    }
    if (Draft.Front == FId{} || Lines.peek() != EOF)
        return EResult::Corrupt;
    ResetPreview();
    Heading = std::move(Draft.Heading);
    Cut = std::move(Draft.Cut);
    Front = Draft.Front;
    Sort();
    return EResult::Ok;
}
}
