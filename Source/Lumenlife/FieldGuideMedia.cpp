#include "FieldGuide.h"
#include "FieldGuideStorage.h"

namespace LumeGuide
{
using namespace Storage;
namespace fs = std::filesystem;
namespace
{
// A single uncompressed, top-down BGRA bitmap form. Rebuild and check the
// entire header instead of invoking an image decoder on guide data.
constexpr std::size_t HeaderBytes = 54;
constexpr std::size_t ExportLimit = 48 << 20;

FBytes Header(int Width, int Height)
{
    FBytes Bytes(HeaderBytes);
    const auto Put = [&](unsigned Offset, unsigned Value)
    {
        for (int i = 0; i < 4; ++i)
            Bytes[Offset + i] = std::uint8_t(Value >> (8 * i));
    };
    Bytes[0] = 'B';
    Bytes[1] = 'M';
    Put(2, unsigned(HeaderBytes) + 4 * Width * Height);
    Put(10, unsigned(HeaderBytes));
    Put(14, 40);
    Put(18, Width);
    Put(22, unsigned(-Height));
    Bytes[26] = 1;
    Bytes[28] = 32;
    return Bytes;
}

EResult Photo(const FPath& Root, const FPicture& Image, FBytes& Bytes)
{
    if (Image.Digest == FHash{})
        return EResult::Missing;
    if (!ValidImage(Image.Width, Image.Height))
        return EResult::Corrupt;
    const auto Expected = Header(Image.Width, Image.Height);
    const auto Result = ReadFileBytes(Root / (Hex(Image.Digest) + ".bmp"), MaxImage + HeaderBytes, Bytes);
    if (Result != EResult::Ok)
        return Result;
    return Bytes.size() == HeaderBytes + 4 * Image.Width * Image.Height
        && std::equal(Expected.begin(), Expected.end(), Bytes.begin())
        && Digest(Bytes.data(), Bytes.size()) == Image.Digest ? EResult::Ok : EResult::Corrupt;
}

EResult StorePhoto(const FPath& Root, const FBytes& Bytes, const FHash& Hash, std::uint64_t Limit)
{
    const auto File = Root / (Hex(Hash) + ".bmp");
    std::error_code Error;
    if (fs::exists(File, Error))
    {
        FBytes Previous;
        if (ReadFileBytes(File, MaxImage + HeaderBytes, Previous) != EResult::Ok || Previous != Bytes)
            return EResult::Corrupt;
        return EResult::Ok;
    }
    if (Error || !Directory(Root))
        return EResult::Unsaved;
    std::uint64_t Used = Bytes.size();
    for (fs::directory_iterator It(Root, Error), End; !Error && It != End; It.increment(Error))
    {
        if (It->path().extension() != ".bmp")
            continue;
        const auto Size = It->file_size(Error);
        if (Error || Size > Limit)
            return EResult::Full;
        Used += Size;
        if (Used > Limit)
            return EResult::Full;
    }
    if (Error)
        return EResult::Unsaved;
    return Used > Limit ? EResult::Full : Commit(File, Bytes);
}

void Base64(const FBytes& Input, FBytes& Output)
{
    constexpr char Alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    for (std::size_t i = 0; i < Input.size(); i += 3)
    {
        const bool Second = i + 1 < Input.size();
        const bool Third = i + 2 < Input.size();
        const unsigned Bits = (unsigned(Input[i]) << 16) | (Second ? Input[i + 1] << 8 : 0) | (Third ? Input[i + 2] : 0);
        Output.push_back(Alphabet[Bits >> 18]);
        Output.push_back(Alphabet[(Bits >> 12) & 63]);
        Output.push_back(Second ? Alphabet[(Bits >> 6) & 63] : '=');
        Output.push_back(Third ? Alphabet[Bits & 63] : '=');
    }
}
}

bool Storage::VerifiedPhoto(const FPath& Root, const FPicture& Image)
{
    FBytes Bytes;
    return Photo(Root, Image, Bytes) == EResult::Ok;
}

void FGuide::Cancel()
{
    Pending = {};
    Pinned = {};
}

EResult FGuide::Pin(FId Id, FId EntryId, const FView& Here, const FLens& Lens, FTicket& Out)
{
    Out = {};
    Cancel();
    if (!Accept(Here) || Here.Tick != Here.Cutoff)
        return EResult::Stale;
    FPage Page;
    const auto Result = Load(Id, Page);
    if (Result != EResult::Ok)
        return Result;
    const auto* Entry = Page.Find(EntryId);
    if (!Page.World.Same(Here.World) || !Entry || Entry->Frame != Here.Tick || Entry->Cursor != Here.Cursor
        || Entry->Known > Here.Present || Entry->Checkpoint != Here.Checkpoint || !SameLens(Entry->Lens, Lens))
        return EResult::Stale;
    if (Entry->Picture.Digest != FHash{})
        return EResult::Invalid;
    auto& Picture = Page.Entries[Entry - Page.Entries.data()].Picture;
    Picture.Known = Here.Present;
    Picture.Pending = true;
    const auto Written = Save(Page);
    if (Written != EResult::Ok)
        return Written;
    Pending = {Id, EntryId, NewId(), ActiveRun, Page.Revision};
    Pinned = Here;
    Out = Pending;
    return EResult::Ok;
}

EResult FGuide::Finish(const FTicket& Ticket, const FView& Delivered, const FLens& Lens,
                       int Width, int Height, const void* Bgra, std::size_t Bytes)
{
    if (Pending.Request == FId{} || Ticket.Request != Pending.Request || Ticket.Run != ActiveRun
        || Ticket.Page != Pending.Page || Ticket.Entry != Pending.Entry || Ticket.Revision != Pending.Revision)
        return EResult::Cancelled;
    const auto Expected = Pinned;
    Cancel();
    if (!SameFrame(Expected, Delivered) || !Accept(Delivered))
        return EResult::Stale;
    if (!Bgra || !ValidImage(Width, Height) || Bytes != std::size_t(Width * Height * 4))
        return EResult::Invalid;
    FPage Page;
    const auto Result = Load(Ticket.Page, Page);
    if (Result != EResult::Ok)
        return Result;
    const auto* Entry = Page.Find(Ticket.Entry);
    if (!Entry || !Page.World.Same(Delivered.World) || Ticket.Revision != Page.Revision
        || !Entry->Picture.Pending || !SameLens(Entry->Lens, Lens))
        return EResult::Stale;
    auto Image = Header(Width, Height);
    const auto* PixelsIn = static_cast<const std::uint8_t*>(Bgra);
    Image.insert(Image.end(), PixelsIn, PixelsIn + Bytes);
    for (std::size_t i = HeaderBytes + 3; i < Image.size(); i += 4)
        Image[i] = 255;
    auto& Picture = Page.Entries[Entry - Page.Entries.data()].Picture;
    Picture = {Digest(Image.data(), Image.size()), Width, Height, Delivered.Present, false};
    const auto Stored = StorePhoto(Root, Image, Picture.Digest, Budget);
    return Stored == EResult::Ok ? Save(Page) : Stored;
}

EResult FGuide::Pixels(FId Id, FId EntryId, const FView* Scope, FBytes& Bgra) const
{
    Bgra.clear();
    FPage Page;
    const auto Result = Read(Id, Scope, Page);
    if (Result != EResult::Ok)
        return Result;
    const auto* Entry = Page.Find(EntryId);
    if (!Entry)
        return EResult::Missing;
    const auto Loaded = Photo(Root, Entry->Picture, Bgra);
    if (Loaded == EResult::Ok)
        Bgra.erase(Bgra.begin(), Bgra.begin() + HeaderBytes);
    else
        Bgra.clear();
    return Loaded;
}

// A local copy of explicitly selected observations. The portable reader gets
// dates and checked pixels only. No free text, identity keys or paths.
EResult FGuide::Export(FId Id, const FView* Scope, const std::vector<FId>& Entries, FPath& File) const
{
    File.clear();
    if (Entries.empty() || Entries.size() > PageLimit)
        return EResult::Invalid;
    FPage Page;
    const auto Result = Read(Id, Scope, Page);
    if (Result != EResult::Ok)
        return Result;
    FBytes Html;
    const auto Append = [&](const std::string& Text) { Html.insert(Html.end(), Text.begin(), Text.end()); };
    Append("<!doctype html><html lang=en><meta charset=utf-8><title>Lumenlife field guide</title>"
           "<style>body{margin:auto;padding:2rem;max-width:64rem;background:#102a33;color:#f0eee4;"
           "font:1.2rem system-ui}img{width:100%}article{margin:3rem 0}a{color:#92ebd9}</style>"
           "<h1>Lumenlife field guide</h1>");
    Append(Page.World.Origin == EOrigin::Example ? "<p>Recorded example</p>" : "<p>Personal observations</p>");
    for (std::size_t Index = 0; Index < Entries.size(); ++Index)
    {
        const auto* Entry = Page.Find(Entries[Index]);
        if (!Entry || std::count(Entries.begin(), Entries.end(), Entry->Id) != 1)
            return EResult::Invalid;
        const auto Number = std::to_string(Index + 1);
        const auto Date = std::to_string(Entry->Tick);
        const char* Subject = Entry->Subject.Kind == ESubject::Piece ? "Frond" :
            Entry->Subject.Kind == ESubject::Life ? "Life" : Entry->Subject.Kind == ESubject::Place ? "Place" : "Encounter";
        Append("<article id=m" + Number + "><h2>" + Subject + " at tick " + Date + "</h2>");
        Append(Entry->Method == EMethod::Replay ? "<p>Replay</p>" : "<p>Observed</p>");
        FBytes Image;
        const auto Loaded = Photo(Root, Entry->Picture, Image);
        if (Loaded == EResult::Ok)
        {
            if (Html.size() + 4 * ((Image.size() + 2) / 3) + 512 > ExportLimit)
                return EResult::Full;
            Append("<p>Photograph at tick " + std::to_string(Entry->Frame) + "</p><img alt=\"" + Subject
                + " observation " + Number + "\" src=\"data:image/bmp;base64,");
            Base64(Image, Html);
            Append("\">");
        }
        else
            Append("<p>Record only. No photograph available.</p>");
        if (Index)
            Append("<a href=#m" + std::to_string(Index) + ">Previous</a> ");
        if (Index + 1 < Entries.size())
            Append("<a href=#m" + std::to_string(Index + 2) + ">Next</a>");
        Append("</article>");
    }
    Append("</html>");
    if (Html.size() > ExportLimit)
        return EResult::Full;
    const auto Destination = Root / ("Observations-" + Hex(NewId()) + ".html");
    const auto Written = Commit(Destination, Html);
    if (Written == EResult::Ok)
        File = Destination;
    return Written;
}
}
