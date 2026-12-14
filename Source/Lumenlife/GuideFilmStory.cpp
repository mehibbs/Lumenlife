#include "GuideFilm.h"
#include "FieldGuideStorage.h"

namespace LumeGuide
{
namespace
{
using std::to_string;
constexpr std::size_t StoryLimit = 24 << 20;
constexpr int MaxWidth = 1280;
constexpr int MaxHeight = 720;

std::string Escape(const std::string& Text)
{
    std::string Result;
    for (char Letter : Text)
    {
        switch (Letter)
        {
        case '&': Result += "&amp;"; break;
        case '<': Result += "&lt;"; break;
        case '>': Result += "&gt;"; break;
        case '"': Result += "&quot;"; break;
        case '\'': Result += "&#39;"; break;
        default: Result += Letter;
        }
    }
    return Result;
}

// Build a fresh, top-down BMP with no original filename or metadata.
// Average source pixels within each destination cell, never across frames.
FBytes PictureCopy(const FFilmFrame& Frame)
{
    const double Scale = std::min({1., double(MaxWidth) / Frame.Width, double(MaxHeight) / Frame.Height});
    const int Width = std::max(1, int(std::round(Scale * Frame.Width)));
    const int Height = std::max(1, int(std::round(Scale * Frame.Height)));
    constexpr int Header = 54;
    FBytes Bytes(Header + Width * Height * 4);
    const auto Put = [&](int Offset, unsigned Value)
    {
        for (int i = 0; i < 4; ++i)
            Bytes[Offset + i] = std::uint8_t(Value >> (8 * i));
    };
    Bytes[0] = 'B';
    Bytes[1] = 'M';
    Put(2, unsigned(Bytes.size()));
    Put(10, Header);
    Put(14, 40);
    Put(18, Width);
    Put(22, unsigned(-Height));
    Bytes[26] = 1;
    Bytes[28] = 32;
    auto* Dest = Bytes.data() + Header;
    for (int Row = 0; Row < Height; ++Row)
    {
        const int Top = Row * Frame.Height / Height;
        const int Bottom = (Row + 1) * Frame.Height / Height;
        for (int Col = 0; Col < Width; ++Col)
        {
            const int Left = Col * Frame.Width / Width;
            const int Right = (Col + 1) * Frame.Width / Width;
            const int Count = (Bottom - Top) * (Right - Left);
            int Sum[3]{};
            for (int y = Top; y < Bottom; ++y)
                for (int x = Left; x < Right; ++x)
                {
                    const auto* Pixel = Frame.Bgra.data() + 4 * (y * Frame.Width + x);
                    for (int Channel = 0; Channel < 3; ++Channel)
                        Sum[Channel] += Pixel[Channel];
                }
            for (int Color : Sum)
                *Dest++ = std::uint8_t((Color + Count / 2) / Count);
            *Dest++ = 255;
        }
    }
    return Bytes;
}

bool Embed(FBytes& Html, const FBytes& Image)
{
    constexpr char Alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    if (Html.size() + 4 * ((Image.size() + 2) / 3) > StoryLimit)
        return false;
    for (std::size_t i = 0; i < Image.size(); i += 3)
    {
        const bool Second = i + 1 < Image.size();
        const bool Third = i + 2 < Image.size();
        unsigned Word = unsigned(Image[i]) << 16;
        if (Second)
            Word |= Image[i + 1] << 8;
        if (Third)
            Word |= Image[i + 2];
        Html.push_back(Alphabet[Word >> 18]);
        Html.push_back(Alphabet[(Word >> 12) & 63]);
        Html.push_back(Second ? Alphabet[(Word >> 6) & 63] : '=');
        Html.push_back(Third ? Alphabet[Word & 63] : '=');
    }
    return true;
}

constexpr char Start[] = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; img-src data:; style-src 'unsafe-inline'; base-uri 'none'; form-action 'none'">
<meta name="viewport" content="width=device-width,initial-scale=1">
<style>
:root{background:#09232c;color:#ecf6f0;font:1.125rem/1.55 system-ui,sans-serif}
body{max-width:60rem;margin:auto;padding:1.5rem;overflow-wrap:anywhere}
h1,h2{font-family:Georgia,serif;font-weight:400;line-height:1.15}
h1{font-size:clamp(2.3rem,6vw,4rem);margin:.4em 0}
h2{font-size:clamp(1.5rem,4vw,2.2rem);margin:.4em 0}
article{padding:1.5rem 0 3rem;border-top:1px solid #527781}
small,header p{color:#a2dccc}strong{color:#ffdb9b}
img{display:block;width:100%;max-height:65vh;object-fit:contain;background:#061c25}
a{display:inline-block;color:#b4ece2;padding:.5rem .9rem .5rem 0}
a:focus{outline:3px solid #ffdb9b}
aside{border-left:3px solid #ffdb9b;padding-left:1rem;margin:1rem 0}
summary{cursor:pointer;color:#b4ece2;padding:.75rem 0}
pre{white-space:pre-wrap;font:inherit}
@media print{article{break-inside:avoid}nav{display:none}*{color:black!important;background:white!important}}
</style><title>)HTML";
}

void FFilm::CancelReview()
{
    Recipe = false;
    Summary.clear();
    FBytes{}.swap(Story);
    Written = 0;
}

// One text equivalent for the read-only viewer and the offline story.
// Use the reviewed cards so a missing photograph has the same explanation.
std::string FFilm::Transcript() const
{
    if (Summary.empty() || Summary.size() != Cut.size())
        return {};
    std::string Text = Heading;
    for (std::size_t i = 0; i < Cut.size(); ++i)
    {
        const auto& Card = Summary[i];
        Text += "\n\nShot " + to_string(i + 1) + " of " + to_string(Cut.size())
            + " · Hold for " + to_string(Cut[i].Seconds) + " s\n";
        Text += Card.Source + "\n" + Card.Date + "\n" + Card.Subject + "\n" + Card.Status;
        if (!Card.Caption.empty())
            Text += "\nPersonal caption · " + Card.Caption;
    }
    return Text;
}

EResult FFilm::Review(bool IncludeRecipe)
{
    ResetPreview();
    do
    {
        const auto Result = ReviewNext(IncludeRecipe);
        if (Result != EResult::Ok)
            return Result;
    }
    while (Summary.size() < Cut.size());
    return EResult::Ok;
}

EResult FFilm::ReviewNext(bool IncludeRecipe)
{
    if (Cut.empty())
        return EResult::Invalid;
    if (Summary.empty() || Summary.size() == Cut.size() || IncludeRecipe != Recipe)
        ResetPreview();
    Recipe = IncludeRecipe;
    FFilmFrame Card;
    const auto Result = ReadFrame(int(Summary.size()), Card);
    if (Result != EResult::Ok)
    {
        CancelReview();
        return Result;
    }
    FBytes{}.swap(Card.Bgra);
    Summary.push_back(std::move(Card));
    return EResult::Ok;
}

EResult FFilm::Export(FPath& File)
{
    do
    {
        const auto Result = ExportNext(File);
        if (Result != EResult::Ok)
            return Result;
    }
    while (File.empty());
    return EResult::Ok;
}

EResult FFilm::ExportNext(FPath& File)
{
    File.clear();
    if (Summary.empty() || Summary.size() != Cut.size())
        return EResult::Stale;
    auto& Html = Story;
    const auto Append = [&](const std::string& Text) { Html.insert(Html.end(), Text.begin(), Text.end()); };
    if (!Written)
    {
        Stop();
        Append(Start);
        Append(Escape(Heading) + "</title></head><body><header id=\"top\"><p>LUMENLIFE · PICTURE STORY</p>");
        Append("<h1 dir=\"auto\">" + Escape(Heading) + "</h1><p>" + to_string(Cut.size())
            + (Cut.size() == 1 ? " moment" : " moments") + " · 16 ticks per simulated second</p>");
        Append("Photographs and dated records only. Gaps show time outside this cut. "
               "The title and personal captions are the editor’s words.<nav>");
        for (int i = 0; i < int(Cut.size()); ++i)
            if (Cut[i].Entry == Front)
                Append("<a href=\"#s" + to_string(i + 1) + "\">Cover · " + to_string(i + 1) + "</a>");
        Append("<a href=\"#s1\">Start at the beginning</a></nav>");
        Append("<details><summary>Read as text</summary><pre dir=\"auto\">" + Escape(Transcript())
            + "</pre></details></header><main>");
    }
    if (Written < int(Cut.size()))
    {
        const int i = Written;
        FFilmFrame Card;
        const auto Result = ReadFrame(i, Card);
        if (Result != EResult::Ok || Card.Status != Summary[i].Status)
        {
            CancelReview();
            return Result == EResult::Ok ? EResult::Stale : Result;
        }
        const auto Number = to_string(i + 1);
        Append("<article id=\"s" + Number + "\"><small>" + Number + " / " + to_string(Cut.size())
            + " · " + Escape(Card.Source) + "</small><h2>" + Escape(Card.Date) + "</h2>");
        Append("<p>" + Escape(Card.Subject) + "</p><strong>" + Escape(Card.Status) + "</strong>");
        if (!Card.Bgra.empty())
        {
            Append("<img alt=\"" + Escape(Card.Status + " · Record for " + Card.Subject)
                + "\" src=\"data:image/bmp;base64,");
            if (!Embed(Html, PictureCopy(Card)))
            {
                CancelReview();
                return EResult::Full;
            }
            Append("\">");
        }
        if (!Card.Caption.empty())
            Append("<aside><small>Personal caption</small><p dir=\"auto\">" + Escape(Card.Caption) + "</p></aside>");
        Append("<nav>");
        if (i > 0)
            Append("<a href=\"#s" + to_string(i) + "\">Previous</a>");
        if (i + 1 < int(Cut.size()))
            Append("<a href=\"#s" + to_string(i + 2) + "\">Next</a>");
        Append("<a href=\"#top\">Title</a></nav></article>\n");
        ++Written;
        return EResult::Ok;
    }
    Append("</main></body></html>");
    if (Html.size() > StoryLimit)
    {
        CancelReview();
        return EResult::Full;
    }
    const auto Check = CheckSource();
    if (Check != EResult::Ok)
    {
        CancelReview();
        return Check;
    }
    std::error_code Error;
    std::filesystem::create_directories(Root, Error);
    const auto Destination = Root / ("Story-" + Storage::Hex(Storage::NewId()) + ".html");
    const auto Result = Error ? EResult::Unsaved : Storage::Commit(Destination, Html);
    CancelReview();
    if (Result == EResult::Ok)
        File = Destination;
    return Result;
}
}
