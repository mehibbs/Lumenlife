// DrawHUD supplies Fit, Box, Target and the same logical units as Worlds.
// Only seven isolated decisions were recorded. Never join them with a path.
using LumeHabit::EPage;
const auto& Study = *A->Habit;
const auto& Turn = Study.Current();
const auto Card = Study.Read();
const float Type = A->StudyTextScale();
const float OriginX = (W - 1440.f * K) * .5f;
const float OriginY = (H - 810.f * K) * .5f;
const FLinearColor Deep(.004f, .016f, .031f);
const FLinearColor Slate(.016f, .051f, .075f);
const FLinearColor Grid(.061f, .147f, .186f);
const auto XAt = [&](float U){ return OriginX + U * K; };
const auto YAt = [&](float V){ return OriginY + V * K; };
const auto Rect = [&](float U, float V, float Width, float Height, FLinearColor Ink)
{
    Box(XAt(U), YAt(V), Width, Height, Ink);
};
const auto Stroke = [&](float U, float V, float EndU, float EndV, FLinearColor Ink, float Size)
{
    DrawLine(XAt(U), YAt(V), XAt(EndU), YAt(EndV), Ink, Size * K);
};
const auto Line = [&](const FString& Caption, float U, float V, float Width, float Size,
                      FLinearColor Ink, float Align = 0.f)
{
    const float Pixels = FMath::Min(Size * Type, Size > 30.f ? 44.f : 34.f);
    const float Actual = FMath::Min(Pixels, Width * Pixels / FMath::Max(1.f, TextWidth(Caption, Pixels)));
    Fit(Caption, XAt(U), YAt(V - Actual * .56f), Actual, Width, Ink, Align);
};
const auto Control = [&](const TCHAR* Caption, const TCHAR* Hint, FKey Code, float U, float V,
                         float Width, bool Active = false)
{
    const bool Hot = Target(XAt(U), YAt(V), Width, 60, Code);
    Rect(U, V, Width, 60, Hot || Active ? Petrol : Slate);
    if (Active || Hot) Rect(U, V + 56, Width, 4, Mint);
    Line(Caption, U + 14, V + 29, Width - 80, 21, Hot || Active ? Mint : White);
    Rect(U + Width - 56, V + 12, 44, 34, Deep);
    Line(Hint, U + Width - 34, V + 29, 38, 16, Mint, .5f);
};

Target(0, 0, W / K, H / K, EKeys::AnyKey);
Box(0, 0, W / K, H / K, Deep);
Line(Card.Origin, 48, 36, 760, 19, Mint);
Line(TEXT("A Habit of Its Own?"), 48, 80, 750, 37, White);
Line(TEXT("Your world is paused"), 1134, 59, 302, 19, Gray, 1.f);
Control(TEXT("Worlds"), TEXT("Esc"), EKeys::Escape, 1160, 29, 232);

for (int Index = 0; Index < LumeHabit::Count; ++Index)
{
    const auto& Sample = LumeHabit::Turns[Index];
    const float U = 48.f + 193.f * Index;
    const bool Hot = Target(XAt(U), YAt(122), 186, 83, LumeHabit::ApproachKey(Index));
    const bool Active = Study.Index() == Index;
    const int Result = Sample.Score();
    Rect(U, 122, 186, 83, Active || Hot ? Petrol : Slate);
    if (Active) Rect(U, 122, 186, 4, Mint);
    if (Hot) Rect(U, 202, 186, 3, White);
    Line(FString::Printf(TEXT("Tick %d"), Sample.Tick), U + 93, 145, 166, 15, Active ? White : Gray, .5f);
    const TCHAR* Outcome = !Result ? TEXT("Straight") : Result > 0 ? TEXT("Towards") : TEXT("Away");
    Line(Outcome, U + 93, 180, 166, 22, Result > 0 ? Mint : White, .5f);
}

// Top down, forward up. Ring radii are fractions of Nico's visual range.
// The arrow is the measured one-tick heading, including very small changes.
Rect(48, 224, 524, 462, Slate);
Line(Card.Moment, 310, 254, 475, 19, White, .5f);
constexpr float Centre = 310.f;
constexpr float Base = 510.f;
constexpr float Sight = 200.f;
constexpr float Radians = .01745329252f;
const auto Arc = [&](float U, float V, float Radius, int HalfSweep, FLinearColor Ink, float Thickness)
{
    float PriorU = U - Radius * FMath::Sin(HalfSweep * Radians);
    float PriorV = V - Radius * FMath::Cos(HalfSweep * Radians);
    for (int Degree = 5 - HalfSweep; Degree <= HalfSweep; Degree += 5)
    {
        const float EndU = U + Radius * FMath::Sin(Degree * Radians);
        const float EndV = V - Radius * FMath::Cos(Degree * Radians);
        Stroke(PriorU, PriorV, EndU, EndV, Ink, Thickness);
        PriorU = EndU;
        PriorV = EndV;
    }
};
for (int Quarter = 1; Quarter <= 4; ++Quarter)
{
    const float Radius = Sight * .25f * Quarter;
    Arc(Centre, Base, Radius, 90, Grid, 1.5f);
}
Line(TEXT("Ahead"), Centre, 290, 120, 16, Gray, .5f);
Stroke(Centre - Sight, Base, Centre + Sight, Base, Grid, 1.5f);
for (int Mark = 0; Mark < 12; ++Mark)
    Stroke(Centre, Base - Sight + 16 * Mark, Centre, Base - Sight + 16 * Mark + 7, Gray, 2);
const float Range = Sight * Turn.Distance / Turn.Vision;
const float LightX = Centre + FMath::Sin(Turn.Bearing * Radians) * Range;
const float LightY = Base - FMath::Cos(Turn.Bearing * Radians) * Range;
Stroke(Centre, Base, LightX, LightY, Gold, 2);
Arc(LightX, LightY, 14, 180, Gold, 2);
Stroke(LightX - 5, LightY, LightX, LightY - 5, Gold, 7);
Stroke(LightX, LightY + 5, LightX + 5, LightY, Gold, 7);
const float AimX = Centre + FMath::Sin(Turn.HeadingChange) * 134;
const float AimY = Base - FMath::Cos(Turn.HeadingChange) * 134;
Stroke(Centre, Base, AimX, AimY, Mint, 4);
Stroke(AimX, AimY, AimX - 9, AimY + 14, Mint, 4);
Stroke(AimX, AimY, AimX + 9, AimY + 14, Mint, 4);
for (int Side : {-1, 1})
{
    Stroke(Centre + Side * 12, Base, Centre + Side * 25, Base + 17, Mint, 4);
    Stroke(Centre + Side * 8, Base + 9, Centre + Side * 13, Base + 29, Mint, 3);
}
Arc(Centre, Base, 10, 180, Mint, 11);
Stroke(Centre - 6, Base - 5, Centre - 6, Base - 2, Deep, 4);
Stroke(Centre + 6, Base - 5, Centre + 6, Base - 2, Deep, 4);
Line(TEXT("Left"), 110, 539, 96, 17, Gray, .5f);
Line(TEXT("Right"), 510, 539, 96, 17, Gray, .5f);
// At a fraction of a degree the heading shift can be subpixel. Mark
// the direction beside Nico without changing the angle on the dial.
if (Turn.Command != 0.f)
{
    const float Sign = Turn.Command > 0.f ? 1.f : -1.f;
    const float Tip = Centre + Sign * 89;
    Stroke(Centre + Sign * 38, 539, Tip, 539, Mint, 3);
    Stroke(Tip, 539, Tip - Sign * 11, 531, Mint, 3);
    Stroke(Tip, 539, Tip - Sign * 11, 547, Mint, 3);
}
Line(Card.Light, Centre, 591, 480, 20, Gold, .5f);
Line(Card.Action, Centre, 645, 480, 22, Mint, .5f);

Rect(592, 224, 800, 462, Slate);
const auto Page = Study.Page();
const auto TextRow = [&](const FString& Text, float V, float Size, FLinearColor Ink)
{
    Line(Text, 624, V, 736, Size, Ink);
};
TextRow(Page == EPage::Recording ? TEXT("Recorded approaches") : TEXT("Test on copies"), 258, 20, Gold);
Rect(624, 287, 736, 1, Grid);
if (Page == EPage::Recording)
{
    TextRow(Card.Summary, 325, 27, White);
    TextRow(Card.Sides, 372, 19, Gray);
    TextRow(Card.Control, 436, 23, Mint);
    TextRow(TEXT("What happened on copies at ticks 1792 and 1870?"), 481, 21, White);
    TextRow(TEXT("Nico turned the same way with his birth weights."), 530, 21, White);
    TextRow(TEXT("Each turn also kept its direction without the light signal."), 573, 21, White);
    TextRow(TEXT("That leaves learning uncertain. Try each test below."), 642, 21, Gold);
}
else if (Page == EPage::Delay)
{
    TextRow(TEXT("Did the change last?"), 325, 27, White);
    const auto& Test = LumeHabit::Delayed;
    TextRow(FString::Printf(TEXT("After %d decisions without light, we tested %d starts."), Test.Delay, Test.Starts), 375, 21, Gray);
    TextRow(TEXT("The light appeared equally often on each side."), 419, 21, White);
    TextRow(FString::Printf(TEXT("Before the first four approaches    %d of %d towards"), Test.Before, Test.Starts), 477, 23, Mint);
    TextRow(FString::Printf(TEXT("After those four approaches           %d of %d towards"), Test.After, Test.Starts), 522, 23, Mint);
    TextRow(Card.Control, 576, 21, White);
    TextRow(Card.Limit, 642, 21, Gold);
}
else
{
    const bool Weights = Page == EPage::Weights;
    TextRow(Weights ? TEXT("Did different weights change the turn?") : TEXT("Did the light change the turn?"), 325, 26, White);
    TextRow(Weights ? TEXT("Same scene, memory and random draw.") :
        TEXT("Same weights, memory and random draw."), 374, 20, Gray);
    const auto Steering = [&](const TCHAR* LabelText, float Value, float V)
    {
        Line(LabelText, 624, V, 238, 21, White);
        Rect(884, V - 3, 250, 6, Grid);
        Rect(1008, V - 12, 2, 24, Gray);
        const float Offset = 125.f * Value;
        if (Offset != 0.f)
            Rect(1009 + FMath::Min(0.f, Offset), V - 4, FMath::Abs(Offset), 8, Mint);
        Line(FString::Printf(TEXT("%.4f %s"), FMath::Abs(Value),
            Value < 0 ? TEXT("left") : Value > 0 ? TEXT("right") : TEXT("straight")), 1360, V, 202, 21, Mint, 1.f);
    };
    Steering(TEXT("Recorded turn"), Turn.Command, 433);
    Steering(Weights ? TEXT("Birth weights") : TEXT("Signal removed"), Weights ? Turn.Birth : Turn.WithoutLight, 487);
    Steering(Weights ? TEXT("Before tick 1060") : TEXT("Signal mirrored"), Weights ? Turn.Before : Turn.Mirrored, 541);
    TextRow(TEXT("Steering strength runs from 0 to 1 in each direction."), 591, 17, Gray);
    TextRow(Card.Limit, 642, 21, Gold);
}

Control(TEXT("Previous"), TEXT("←"), EKeys::Left, 48, 710, 256);
Control(TEXT("Next"), TEXT("→"), EKeys::Right, 316, 710, 256);
Control(TEXT("Record"), TEXT("R"), EKeys::R, 592, 710, 191, Page == EPage::Recording);
Control(TEXT("Weights"), TEXT("W"), EKeys::W, 795, 710, 191, Page == EPage::Weights);
Control(TEXT("Light"), TEXT("C"), EKeys::C, 998, 710, 191, Page == EPage::Cue);
Control(TEXT("Delay"), TEXT("D"), EKeys::D, 1201, 710, 191, Page == EPage::Delay);
