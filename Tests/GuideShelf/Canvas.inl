struct FGuideCanvas : BlueprintCanvas::FCanvas
{
    using FCanvas::FCanvas;
    struct FHitArea
    {
        Bounds Area;
        FKey Key;
    };
    std::vector<FHitArea> Controls;
    int Shields = 0;
    int Pictures = 0;

    bool Target(float X, float Y, float Width, float Height, FKey Key)
    {
        const Bounds Area(X, Y, Width * K, Height * K);
        Inside(Area);
        if (Key == EKeys::AnyKey)
        {
            assert(Controls.empty() && Area.Width >= W - .1f && Area.Height >= H - .1f);
            ++Shields;
            return false;
        }
        assert(Area.Width >= 38 && Area.Height >= 38);
        for (const auto& Other : Controls)
            assert(Key != Other.Key && !Area.IntersectsWith(Other.Area));
        Controls.push_back({Area, Key});
        return false;
    }

    void Picture(float X, float Y, float Width, float Height)
    {
        Inside({X, Y, Width, Height});
        Box(X, Y, Width / K, Height / K, Petrol);
        ++Pictures;
    }

    static FString SavedDate(uint64_t) { return "2026-12-14"; }

    void Paint(const FShelf& Model, float ReadingScale, bool WithPhoto)
    {
        struct FHost
        {
            const FShelf& Shelf;
            FString Status;
            bool CanLoad = true;
            int MatchedTick = 323;
        } State{Model, ""};
        struct FStage
        {
            FHost* Guide;
            void* GuidePhoto;
            float Size;
            float StudyTextScale() const { return Size; }
        } Stage{&State, WithPhoto ? &State : nullptr, ReadingScale};
        const auto* A = &Stage;
        Controls.clear();
        Labels.clear();
        Captions.clear();
        Shields = 0;
        Pictures = 0;
        Draw.Clear(Ink(10, 40, 55));
#define FLinearColor Gdiplus::Color
#define UTF8_TO_TCHAR(Text) Text
#include "GuideShelf.inl"
#undef UTF8_TO_TCHAR
#undef FLinearColor
        assert(Shields == 1);
        if (Tools)
            assert(Actions.Num() == 12 && Actions.back().Key == EKeys::Escape);
        for (const auto& Choice : Actions)
        {
            const auto Count = std::count_if(Controls.begin(), Controls.end(), [&](const auto& Item)
            {
                return Choice.Key == Item.Key;
            });
            assert(Count == int(Choice.Enabled));
        }
    }
};

void CheckCanvas(FShelf Shelf)
{
    assert(Preview("港湾 ABC", 2) == "港湾…");
    for (const auto* Caption : {"An untitled encounter", "Where the tide turns", "The first visitors"})
    {
        auto Row = Shelf.Rows.front();
        Row.Text.Title = Caption;
        Shelf.Rows.push_back(Row);
    }
    for (float Scale : {1.f, 1.5f, 2.f})
    {
        for (const auto Width : {1280, 1920, 2560})
        {
            FGuideCanvas Canvas(Width, Width == 1280 ? 720 : 1080);
            for (auto Pane : {EPane::List, EPane::Detail, EPane::Tools, EPane::Photo, EPane::Visit,
                              EPane::Remove, EPane::Load, EPane::Detach, EPane::Checks})
            {
                Shelf.Pane = Pane;
                Canvas.Paint(Shelf, Scale, true);
                if (Pane == EPane::Photo)
                    assert(Canvas.Pictures == 1);
                if (Pane == EPane::Detail)
                    assert(Canvas.Has("Founder") && !Canvas.Has("Born -"));
                if (Width == 1280 && Scale == 2.f && Pane == EPane::List)
                    Canvas.Save(L"Shelf.png");
                if (Width == 1280 && Scale == 2.f && Pane == EPane::Detail)
                    Canvas.Save(L"Detail.png");
            }
            Shelf.Pane = EPane::Detail;
            Canvas.Paint(Shelf, Scale, false);
            assert(Canvas.Has("Picture unavailable"));
            Shelf.All = true;
            Shelf.Pane = EPane::Tools;
            Canvas.Paint(Shelf, Scale, false);
            Shelf.All = false;
            std::printf("PASS %d px, %.0f%%, 11 layouts, smallest label fit %.2f%%\n",
                        Width, Scale * 100., Canvas.MinFit * 100.);
        }
    }
}
