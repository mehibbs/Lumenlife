#pragma once

#include "FieldGuide.h"

namespace LumeGuide
{
struct FFilmShot
{
    FId Entry{};
    int Seconds = 7;
    std::string Caption;
};

struct FFilmFrame
{
    std::string Source;
    std::string Date;
    std::string Subject;
    std::string Status;
    std::string Caption;
    int Width = 0;
    int Height = 0;
    FBytes Bgra;
};

// One observer-thread editor per open shelf. The film owns its cut and
// borrows the guide until Close. It cannot drive a clock or change the page.
class FFilm
{
public:
    static constexpr int MaxSeconds = 60;
    static constexpr int MaxShots = 12;
    static constexpr int MaxHold = 20;
    static constexpr int TitleBytes = 128;
    static constexpr int CaptionBytes = 512;

    EResult Open(const FGuide& Guide, FId Page, const FView* Scope, const FPath& Saved, bool Proof);
    void Close();

    const std::vector<FFilmShot>& Shots() const { return Cut; }
    const std::vector<FEntry>& Entries() const { return Source.Entries; }
    const FEntry* Entry(FId Id) const { return Source.Find(Id); }
    const std::string& Title() const { return Heading; }
    FId Cover() const { return Front; }
    EResult Add(FId Entry);
    EResult Drop(FId Entry);
    EResult Replace(FId Old, FId Entry);
    EResult Hold(FId Entry, int Seconds);
    EResult SetCover(FId Entry);
    EResult SetTitle(const std::string& Text);
    EResult SetCaption(FId Entry, const std::string& Text);
    EResult Remember(FId Entry);
    EResult Save() const;
    EResult Load();

    const FFilmFrame& Frame() const { return Current; }
    int Index() const { return Position; }
    bool Playing() const { return Running; }
    EResult Show(int Index);
    EResult Play(int Index = 0);
    EResult Advance(double DeltaSeconds);
    void Stop() { Running = false; }

    // The retrospective uses all visible entries. Shots(), save and export
    // keep using the player's edit, including its durations and captions.
    bool InPage() const { return !PageOrder.empty(); }
    int PlaybackCount() const { return int(Program().size()); }
    EResult PlayPage();
    EResult BackToEdit();

    // Optional projector gate. Requires a completed sample at every
    // native tick between the two kept frames, including both endpoints.
    bool VerifiedInterval(FId First, FId Last, const std::vector<FView>& Samples) const;

    const std::vector<FFilmFrame>& Reviewed() const { return Summary; }
    std::string Transcript() const;
    EResult Review(bool IncludeRecipe = false);
    EResult Export(FPath& File);
    // UI variants do at most one photo per call. Stop at a full review
    // or a nonempty filename. CancelReview discards all partial work.
    EResult ReviewNext(bool IncludeRecipe);
    EResult ExportNext(FPath& File);
    void CancelReview();

private:
    const FGuide* Book = nullptr;
    bool Library = false;
    FView Here;
    FPage Source;
    FPath Root;
    std::vector<FFilmShot> Cut;
    std::vector<FFilmShot> PageOrder;
    int EditPosition = 0;
    FId Front{};
    std::string Heading;
    int Position = -1;
    double Elapsed = 0;
    bool Running = false;
    FFilmFrame Current;
    bool Recipe = false;
    std::vector<FFilmFrame> Summary;
    FBytes Story;
    int Written = 0;

    const FView* Scope() const { return Library ? nullptr : &Here; }
    const std::vector<FFilmShot>& Program() const { return InPage() ? PageOrder : Cut; }
    EResult CheckSource() const;
    void ResetPreview();
    void Suggest(const FLife* Life);
    FFilmShot* FindShot(FId Entry);
    void Sort();
    EResult ReadFrame(int Index, FFilmFrame& Out, bool FromPage = false) const;
    FPath EditFile() const;
};
}
