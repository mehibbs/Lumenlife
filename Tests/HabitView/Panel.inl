// Compile the same HUD code under a small geometry recorder. Character
// widths are estimates. The offscreen proof owns actual font rendering.
struct FLinearColor
{
    float R = 0, G = 0, B = 0;
    FLinearColor(float Red, float Green, float Blue) : R(Red), G(Green), B(Blue) {}
};

struct FBounds
{
    float X, Y, Width, Height;
    bool Intersects(const FBounds& Other) const
    {
        return X < Other.X + Other.Width && X + Width > Other.X &&
            Y < Other.Y + Other.Height && Y + Height > Other.Y;
    }
};

struct FHost
{
    FView* Habit;
    float Scale;
    float StudyTextScale() const { return Scale; }
};

static void DrawStudy(FHost* A, float W, float H)
{
    const FLinearColor Mint(0,1,1), Gold(1,1,0), Gray(.5f,.5f,.5f), White(1,1,1), Petrol(0,.5f,.5f);
    const float K = std::min(W / 1440.f, H / 810.f);
    std::vector<FBounds> Actions, Labels;
    std::vector<FKey> Keys;
    const auto Inside = [&](float X, float Y)
    {
        assert(X >= -.01f && Y >= -.01f && X <= W + .01f && Y <= H + .01f);
    };
    const auto Box = [&](float X, float Y, float Wide, float Tall, FLinearColor)
    {
        assert(Wide > 0 && Tall > 0);
        Inside(X, Y);
        Inside(X + Wide * K, Y + Tall * K);
    };
    const auto DrawLine = [&](float X, float Y, float EndX, float EndY, FLinearColor, float Weight)
    {
        assert(Weight > 0);
        Inside(X, Y);
        Inside(EndX, EndY);
    };
    const auto Target = [&](float X, float Y, float Wide, float Tall, FKey Key)
    {
        Box(X, Y, Wide, Tall, Petrol);
        if (Key == EKeys::AnyKey) return false;
        assert(Tall * K >= 44);
        FBounds Bounds{X, Y, Wide * K, Tall * K};
        for (const auto& Other : Actions) assert(!Bounds.Intersects(Other));
        assert(std::find(Keys.begin(), Keys.end(), Key) == Keys.end());
        Keys.push_back(Key);
        Actions.push_back(Bounds);
        return Key == EKeys::F6;
    };
    const auto TextWidth = [](const FString& Caption, float Size)
    {
        return float(Caption.Text.size()) * Size * .5f;
    };
    const auto Fit = [&](const FString& Caption, float X, float Y, float Size, float Max, FLinearColor, float Align)
    {
        const float Wide = std::min(Max, TextWidth(Caption, Size));
        assert(!Caption.Text.empty() && Size >= 14.f);
        const FBounds Bounds{X - Align * Wide * K, Y, Wide * K, Size * K};
        Inside(Bounds.X, Bounds.Y);
        Inside(Bounds.X + Bounds.Width, Bounds.Y + Bounds.Height);
        for (const auto& Other : Labels)
        {
            if (Bounds.Intersects(Other))
                std::fprintf(stderr, "Overlap at %.1f,%.1f with %.1f,%.1f to %.1f,%.1f\n", Bounds.X, Bounds.Y,
                    Other.X, Other.Y, Other.X + Other.Width, Other.Y + Other.Height);
            assert(!Bounds.Intersects(Other));
        }
        Labels.push_back(Bounds);
    };
    {
#include "HabitPanel.inl"
    }
    assert(Keys.size() == Count + 7 && Labels.size() >= 30);
    for (int I = 0; I < Count; ++I)
        assert(std::find(Keys.begin(), Keys.end(), ApproachKey(I)) != Keys.end());
}

static void CheckPanel()
{
    FView View;
    const auto Press = [&](FKey Key)
    {
        return HandleInput(View, [Key](FKey Candidate){ return Key == Candidate; });
    };
    for (int Index = 0; Index < Count; ++Index)
    {
        assert(!Press(ApproachKey(Index)) && View.Index() == Index);
        assert(!Press(EKeys::R) && View.Page() == EPage::Recording);
        for (int Page = 0; Page < 4; ++Page)
        {
            assert(int(View.Page()) == Page);
            for (float Scale : {1.f, 1.5f, 2.f})
            {
                FHost Host{&View, Scale};
                DrawStudy(&Host, 1280, 720);
                DrawStudy(&Host, 1920, 1080);
                DrawStudy(&Host, 2560, 1080);
            }
            assert(!Press(EKeys::Tab));
        }
    }
    assert(!Press(EKeys::Right) && !View.Index());
    assert(!Press(EKeys::Left) && View.Index() == Count - 1);
    assert(!Press(EKeys::MouseScrollDown) && !View.Index());
    assert(!Press(EKeys::MouseScrollUp) && View.Index() == Count - 1);
    assert(!Press(EKeys::W) && View.Page() == EPage::Weights);
    assert(!Press(EKeys::C) && View.Page() == EPage::Cue);
    assert(!Press(EKeys::D) && View.Page() == EPage::Delay);
    for (FKey Key : {EKeys::S, EKeys::N, EKeys::Eight, EKeys::AnyKey})
        assert(!Press(Key) && View.Index() == Count - 1 && View.Page() == EPage::Delay);
    assert(Press(EKeys::Escape) && Press(EKeys::Home) && Press(EKeys::BackSpace));
    std::puts("PASS 252 HUD layouts with estimated font metrics, 14 distinct targets, navigation and return");
}
