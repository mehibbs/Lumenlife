// Standalone software canvas, using the production HUD include. A hit
// must own enough space at 720p and must not overlap any other control.
struct FTravelCanvas : BlueprintCanvas::FCanvas
{
    using FCanvas::FCanvas;
    struct FControl
    {
        Bounds Area;
        FKey Code;
    };
    std::vector<FControl> Controls;
    int Shields = 0;

    bool Target(float X, float Y, float Width, float Height, FKey Key)
    {
        const Bounds Area(X, Y, Width * K, Height * K);
        Inside(Area);
        if (Key == EKeys::AnyKey)
        {
            assert(!X && !Y && std::abs(W - Area.Width) < .01f && std::abs(H - Area.Height) < .01f);
            assert(Controls.empty());
            ++Shields;
            return false;
        }
        assert(Area.Width >= 38 && Area.Height >= 38);
        for (const auto& Control : Controls)
            assert(!Area.IntersectsWith(Control.Area) && Control.Code != Key);
        Controls.push_back({Area, Key});
        return false;
    }

    void Fit(const FString& Text, float X, float Y, float Size, float Limit, Ink Colour, float Align)
    {
        const float Width = TextWidth(Text, Size);
        if (Width > Limit * 1.03f)
            std::printf("Fit %.3f %s\n", Limit / Width, *Text);
        FCanvas::Fit(Text, X, Y, Size, Limit, Colour, Align);
    }

    template<class TView>
    void Paint(const TView& Session, float ReadingScale)
    {
        struct FStage
        {
            const TView& FastTravel;
            float Size;
            float StudyTextScale() const { return Size; }
        };
        FStage Host{Session, ReadingScale};
        const auto* A = &Host;
        Controls.clear();
        Labels.clear();
        Captions.clear();
        Shields = 0;
        Draw.Clear(Ink(12, 39, 52));
#define FLinearColor Gdiplus::Color
#include "FastForwardPanel.inl"
#undef FLinearColor
    }

    EAction Click(FDriver& Test, FKey Wanted) const
    {
        assert(Shields == 1);
        for (const auto& Control : Controls)
        {
            if (Control.Code != Wanted)
                continue;
            const auto& Area = Control.Area;
            for (const auto& Hit : Controls)
                if (Hit.Area.Contains(Area.X + Area.Width * .5f, Area.Y + Area.Height * .5f))
                    return Test.Key(Hit.Code);
        }
        assert(false);
        return EAction::None;
    }
};

// Width and visibility fixtures only. The controls below run on a real
// clock. No seven-day trajectory is needed to exercise the warning layout.
struct FLongReport : FSession
{
    FReport Data;
    bool Active() const { return true; }
    bool Running() const { return Data.Page == EPage::Running; }
    int SelectedId() const { return 123456; }
    const FReport& Report() const { return Data; }
};

void CheckLimits(FTravelCanvas& Canvas, float Scale)
{
    FLongReport Long;
    auto& Data = Long.Data;
    Data.Seed = ~0u;
    Data.Page = FSession::EPage::Setup;
    Data.Before.Tick = FLumeClock::MaxReplayTicks - 1;
    Data.Current.Tick = Data.Before.Tick;
    Canvas.Paint(Long, Scale);
    assert(!Data.Fits() && Canvas.Has("seven-day limit"));
    for (const auto& Control : Canvas.Controls)
        assert(Control.Code != EKeys::Enter);
    Data.Duration = EDuration::Continuous;
    Canvas.Paint(Long, Scale);
    assert(Data.Fits() && Data.Span() == 1 && Canvas.Has("to the limit"));
    Data.Page = FSession::EPage::Refusal;
    Data.Reason = EReason::Limit;
    Canvas.Paint(Long, Scale);
    assert(Canvas.Has("seven-day save limit") && Canvas.Controls.size() == 1);

    Data.Before = {1, 1, 256, 0, 0, 256, 0};
    Data.Current = {FLumeClock::MaxReplayTicks, 1234, 0, 123456, 160702, 0, 1234567};
    Data.Page = FSession::EPage::Summary;
    Data.ActiveSeconds = 2016.;
    Data.Speed = 300;
    Canvas.Paint(Long, Scale);
    assert(Canvas.Has("New era") && Canvas.Has("died at") && Canvas.Has("limit reached"));
    Data.Reason = EReason::AutoSaveFailed;
    Canvas.Paint(Long, Scale);
    assert(Canvas.Has("Autosave failed"));
    Data.Reason = EReason::Unavailable;
    Canvas.Paint(Long, Scale);
    assert(Canvas.Has("incomplete") && !Canvas.Has("Births") && Canvas.Controls.size() == 1);
}

void CheckLayout(int Width, int Height, float Scale)
{
    FTravelCanvas Canvas(Width, Height);
    FDriver Test;
    auto& Session = Test.Session;
    assert(Test.Clock.ResetRules(709, LL_RULE_WILD));
    Test.Clock.Seek(32);
    Test.Clock.Render();
    Session.Open(Test.Clock, 1);
    Canvas.Paint(Session, Scale);
    assert(Canvas.Controls.size() == 9 && Canvas.Has("Rewind") && Canvas.Has("6.0 s at 100"));
    if (Width == 1920 && Scale == 1)
        Canvas.Save(L"Setup1080.png");
    for (FKey Code : {EKeys::Right, EKeys::C, EKeys::H, EKeys::T, EKeys::Left, EKeys::D})
    {
        assert(Canvas.Click(Test, Code) == EAction::None);
        Canvas.Paint(Session, Scale);
    }
    assert(Canvas.Has("216.0 s at 100") && Canvas.Has("06:00:02"));
    assert(Canvas.Click(Test, EKeys::Escape) == EAction::Cancelled);
    Session.Open(Test.Clock, 1);
    Canvas.Paint(Session, Scale);
    IFileManager::Get().FailMove = true;
    assert(Canvas.Click(Test, EKeys::S) == EAction::None);
    IFileManager::Get().FailMove = false;
    Canvas.Paint(Session, Scale);
    assert(Canvas.Has("Save failed"));
    assert(Canvas.Click(Test, EKeys::S) == EAction::Saved);
    Canvas.Paint(Session, Scale);
    assert(Canvas.Has("Saved."));
    if (Width == 1280 && Scale == 2)
        Canvas.Save(L"Setup.png");
    assert(Canvas.Click(Test, EKeys::Enter) == EAction::Started);
    for (int Index = 0; Index < 25; ++Index)
        assert(Test.Step(20000) == EAction::None);
    Canvas.Paint(Session, Scale);
    assert(Canvas.Has("Stop and inspect") && Canvas.Has("actual") && Canvas.Controls.size() == 1);
    assert(Canvas.Has("Rewind available   00:00:52") && Test.Clock.Frame.Tick == 32);
    if (Width == 1280 && Scale == 2)
        Canvas.Save(L"Running.png");
    if (Width == 1920 && Scale == 1)
        Canvas.Save(L"Running1080.png");
    assert(Canvas.Click(Test, EKeys::SpaceBar) == EAction::Stopped);
    Canvas.Paint(Session, Scale);
    assert(Canvas.Has("Paused at") && Canvas.Has("Family") && Canvas.Controls.size() == 2);
    if (Width == 1280 && Scale == 2)
        Canvas.Save(L"Summary.png");
    assert(Canvas.Click(Test, EKeys::F5) == EAction::Family);
    assert(!Session.Active() && Test.Clock.Frame.Tick == 832);
    Test.Clock.Seek(800);
    Session.Open(Test.Clock, 1);
    Canvas.Paint(Session, Scale);
    assert(Canvas.Has("Return to live") && Canvas.Controls.size() == 1);
    assert(Canvas.Click(Test, EKeys::Escape) == EAction::Cancelled);
    CheckLimits(Canvas, Scale);
    std::printf("Layout %dx%d, %.0f%%, minimum fit %.2f%%\n", Width, Height, Scale * 100., Canvas.MinFit * 100.);
    assert(Canvas.MinFit >= .97f);
}

void CheckPanel()
{
    Gdiplus::GdiplusStartupInput Setup;
    ULONG_PTR Token = 0;
    assert(Gdiplus::GdiplusStartup(&Token, &Setup, nullptr) == Gdiplus::Ok);
    for (float Scale : {1.f, 1.5f, 2.f})
    {
        CheckLayout(1280, 720, Scale);
        CheckLayout(1920, 1080, Scale);
        CheckLayout(2560, 1080, Scale);
    }
    Gdiplus::GdiplusShutdown(Token);
    std::puts("PASS modal shield, pointer routes, labels, refusal, new era and missing records");
}
