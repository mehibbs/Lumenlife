// Exercise the production input and command handlers with a real book and
// clock. Engine widgets and capture requests are represented by counters.
struct FTestHost
{
    FGuide& Book;
    FGuid Run;
    FShelf Shelf;
    FCapture Capture;
    FId Preferred{};
    int Focus = 7;
    bool Editor = false;
    int Films = 0;
    FFilm Player;
    template<class Stage, class Controller>
    void StartFilm(Stage&, Controller&)
    {
        assert(Player.Open(Book, Shelf.Page.Id, Shelf.Scope(), FS::absolute("Film"), true) == Ok);
        assert(Player.Show(0) == Ok);
        ++Films;
        Editor = true;
        Shelf.Pane = EPane::Detail;
    }
    bool CanLoad = true;
    struct FStatus
    {
        std::string Text;
        void Reset() { Text.clear(); }
        void operator=(const char* Message) { Text = Message; }
    } Status;
    bool Check(EResult Result) { return Result == Ok; }
    bool OpenPage(FId Id, FId Selected = {}) { return Check(Shelf.Read(Book, Id, Selected)); }
    void List(FId Id = {}) { assert(Check(Shelf.List(Book, Id))); }
};

struct FGuideHost
{
    static FLens ReadLens(int, const LumeWatch::FView&, float) { return {}; }
};

struct ALumeStage
{
    FLumeClock Simulation;
    LumeWatch::TCamera<int> PlayerView;
    int CameraToken = 0;
    int* Lens = &CameraToken;
    float DisplayGain = 1.f;
    void CheckGuideQuestion();
    FTestHost* Guide = nullptr;
    struct FController
    {
        FKey Pressed;
        bool WasInputKeyJustPressed(FKey Key) const { return Key == Pressed; }
    } Input;
    FController* Observer = &Input;
    void* GuidePhoto = nullptr;
    TArray<FKey> Hits;
    TArray<FSeaSave> Seas;
    int LastKeep = -1, SeaIndex = 0, Pictures = 0, Gallery = 0, Matches = 0;
    bool bLibrary = false, Closed = false;
    void CancelGuideCapture() { Guide->Capture = {}; }
    void Photograph() { ++Gallery; }
    void StartGuideEdit() { Guide->Editor = true; }
    void CloseGuide() { Closed = true; }
    void ShowGuidePage() {}
    void RevisitGuide(bool) {}
    void FindGuideSave() { ++Matches; }
    void LoadGuideSave() {}
    bool BindGuideSave(const FString&) { return false; }
    void BeginGuideCapture() { ++Pictures; }
    void GuideInput(FKey Button);
    void GuideAction(FKey Key);
    void Press(FKey Key)
    {
        Input.Pressed = Key;
        GuideInput({});
        Input.Pressed = {};
    }
};

#include "GuideDispatch.inl"

void CheckDispatch(const FPath& Saved)
{
    ALumeStage Stage;
    auto& Clock = Stage.Simulation;
    assert(Clock.ResetRules(709, LL_RULE_WILD));
    Clock.Seek(277.25);
    Clock.Render();
    const auto State = Clock.StateHash();
    FGuide Book(Saved / "Dispatch", true, Schema);
    assert(Book.Prepare() == Ok);
    Book.Begin(Clock);
    FTestHost Host{Book, Clock.Ledger.RunId()};
    Stage.Guide = &Host;
    auto& Shelf = Host.Shelf;
    Shelf.Here = Book.View(Clock, 277, 277);
    Shelf.Subject = {ESubject::Life, 7};
    Stage.Press(EKeys::N);
    assert(Shelf.Pane == EPane::Detail && Shelf.Entries() == 1);
    Stage.GuideInput(EKeys::P);
    Stage.Press(EKeys::F8);
    assert(Stage.Pictures == 1 && Stage.Gallery == 1);
    Stage.Press(EKeys::Q);
    assert(Host.Editor && Shelf.Field == EField::Question);
    Stage.Press(EKeys::Zero);
    Stage.GuideInput(EKeys::Escape);
    Stage.Press(EKeys::F8);
    assert(!Stage.Closed && Stage.Gallery == 1 && Shelf.Pane == EPane::Detail);
    Shelf.Draft = "What happened to this life?";
    assert(Shelf.Apply(Book) == Ok);
    Host.Editor = false;
    Stage.Press(EKeys::Escape);
    Stage.Press(EKeys::Q);
    assert(Shelf.Query.Questions && Shelf.Size() == 1);
    Stage.GuideInput(EKeys::One);
    const FId Kept = Shelf.Entry()->Id;
    Stage.Press(EKeys::I);
    assert(!Host.Editor && !Host.Films);
    Stage.Press(EKeys::M);
    Stage.Press(EKeys::L);
    assert(Stage.Matches == 1);
    Host.Capture.Ticket.Request[0] = 1;
    Stage.GuideInput(EKeys::I);
    assert(!Host.Editor && !Host.Films);
    Stage.Press(EKeys::Escape);
    Stage.GuideInput(EKeys::I);
    assert(Host.Editor && Host.Films == 1);
    Stage.Press(EKeys::F8);
    Stage.Press(EKeys::Escape);
    Stage.Press(EKeys::I);
    Stage.Press(EKeys::L);
    Stage.Press(EKeys::K);
    assert(Stage.Matches == 1 && Shelf.Entries() == 1);
    assert(Host.Films == 1 && Host.Editor && !Stage.Closed && Stage.Gallery == 1);
    assert(Shelf.Pane == EPane::Detail && Shelf.Entry()->Id == Kept);
    Host.Editor = false;
    Stage.Press(EKeys::M);
    Stage.Press(EKeys::I);
    assert(Host.Editor && Host.Films == 2 && Shelf.Entry()->Id == Kept);
    Host.Editor = false;
    Stage.Press(EKeys::M);
    std::puts("PASS Tools I via key and pointer, capture and editor exclusion, same selected entry");
    Stage.Press(EKeys::F);
    assert(Shelf.Page.Text.Starred);
    Stage.Press(EKeys::Delete);
    assert(Shelf.Pane == EPane::Tools);
    Stage.Press(EKeys::Escape);
    Stage.Press(EKeys::Escape);
    Stage.Press(EKeys::A);
    assert(Shelf.All);
    Stage.GuideInput(EKeys::One);
    Stage.GuideInput(EKeys::M);
    Stage.GuideInput(EKeys::Delete);
    assert(Shelf.Pane == EPane::Remove);
    Stage.Press(EKeys::Escape);
    assert(Shelf.Page.Id != FId{} && Shelf.Pane == EPane::Detail);
    Stage.Press(EKeys::Escape);
    Stage.Press(EKeys::Escape);
    assert(Stage.Closed && Clock.Cursor() == 277.25 && Clock.StateHash() == State);
    Stage.Closed = false;
    Stage.Press(EKeys::A);
    Stage.Press(EKeys::T);
    assert(Host.Editor && Shelf.Field == EField::Ask);
    Shelf.Draft = "Does anyone still come here?";
    assert(Shelf.Apply(Book) == Ok && !Shelf.Entry());
    Host.Editor = false;
    Stage.Press(EKeys::M);
    Stage.Press(EKeys::I);
    assert(!Host.Editor && Host.Films == 2 && Shelf.Pane == EPane::Tools);
    Stage.Press(EKeys::Escape);
    Shelf.Life = 7;
    Shelf.Subject = Shelf.NextSubject();
    assert(Shelf.Subject.Kind == ESubject::Place);
    Stage.Press(EKeys::K);
    Stage.Press(EKeys::Q);
    Stage.Press(EKeys::W);
    assert(Shelf.Watched != FId{} && Shelf.Pane == EPane::Checks);
    Stage.Press(EKeys::C);
    assert(Shelf.Entries() == 1);
    Clock.Seek(300);
    Clock.Render();
    Shelf.Here = Book.View(Clock, 300, 300);
    Stage.Press(EKeys::C);
    assert(Shelf.Entries() == 2 && Shelf.Entry()->HasGap() && Shelf.Entry()->CheckedAfter == 277);
    assert(Shelf.Entry()->Subject.Place == Shelf.Page.Entries.front().Subject.Place);
    const auto Watch = Shelf.Watched;
    const auto Answer = Shelf.Entry()->Id;
    Stage.Press(EKeys::I);
    assert(!Host.Editor && Shelf.Pane == EPane::Checks);
    Stage.Press(EKeys::Escape);
    Stage.Press(EKeys::M);
    Host.CanLoad = false;
    Stage.Press(EKeys::L);
    assert(Stage.Matches == 1);
    Stage.Press(EKeys::I);
    assert(Host.Editor && Host.Player.Shots().size() == 2 && Host.Player.Review() == Ok);
    const auto Text = Host.Player.Transcript();
    assert(Text.find("Checked at ticks 277 and 300 only") != std::string::npos);
    assert(Text.find("Does anyone") == std::string::npos);
    Stage.Press(EKeys::C);
    Stage.Press(EKeys::W);
    Host.Player.Close();
    Host.Editor = false;
    assert(Shelf.Watched == Watch && Shelf.Entry()->Id == Answer && Shelf.Entries() == 2);
    Stage.Press(EKeys::Q);
    Stage.Press(EKeys::W);
    assert(Shelf.Watched == FId{});
    std::puts("PASS question-first page, explicit watch, same-date guard, check gap and stop");
    std::puts("PASS actual key and pointer dispatch, editor ownership, independent F8 and delete cancellation");
}
