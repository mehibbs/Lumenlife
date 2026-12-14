// A frozen list. Preview the highlighted candidate without changing the
// current subject or moving the lens. A row click commits only inspection.
const auto& Choices = A->FrondPicker->Choices;
const float Scale = FMath::Min(A->StudyTextScale(), 1.4f);
const float Span = 430 * Scale;
const float RowHeight = 48 * Scale;
const float Tall = 213 + LumeFrond::FChoices::Rows * RowHeight;
const float X = W - (Span + 28) * K;
const float Y = (H - Tall * K) * .5f;
Target(0, 0, W / K, H / K, EKeys::Escape);
Target(X, Y, Span, Tall, EKeys::AnyKey);
Box(X, Y, Span, Tall, Panel);
Box(X, Y, Span, 2, Mint);
Label(Choices.Overlap ? TEXT("What’s here?") : TEXT("Fronds"), X + 18 * K, Y + 14 * K, 26 * Scale, White);
Button(TEXT("Esc   Cancel"), X + (Span - 144) * K, Y + 12 * K, 128, EKeys::Escape);
if (Choices.Overlap)
    Fit(TEXT("Choose one to inspect. The camera stays here."), X + 18 * K, Y + 66 * K, 18 * Scale, Span - 36, Gray);
else
{
    using EFilter = LumeFrond::FChoices::EFilter;
    const TCHAR* Category = Choices.Filter == EFilter::Held ? TEXT("Held")
        : Choices.Filter == EFilter::Loose ? TEXT("Loose")
        : Choices.Filter == EFilter::Joined ? TEXT("Joined") : TEXT("All fronds");
    Button(FString(Category) + TEXT("    ›"), X + 16 * K, Y + 60 * K, 149, EKeys::Right, true);
    Fit(TEXT("←  →    Change group"), X + 182 * K, Y + 68 * K, 17 * Scale, Span - 194, Gray);
}
int32 Preview = Choices.Index;
for (int32 Row = 0; Row < LumeFrond::FChoices::Rows; ++Row)
{
    const int32 Index = Choices.Top() + Row;
    if (Index >= Choices.Count())
        break;
    const auto& Candidate = Choices.Items[Index];
    const float Top = Y + (109 + Row * RowHeight) * K;
    const auto* Piece = LumeFrond::Find(F, A->FrondPicker->Run, Candidate.Material);
    const FString Text = Piece ? FString::Printf(TEXT("Frond #%d     /     %s"), Piece->Id, *A->FrondStatus(*Piece))
        : FString::Printf(TEXT("Lume     /     %s  #%d"), *LumeName(Candidate.Life, F.Seed), Candidate.Life);
    const bool Hover = Target(X + 16 * K, Top, Span - 32, RowHeight - 4, FWildlife::RowKey(Row));
    if (Hover)
        Preview = Index;
    Box(X + 16 * K, Top, Span - 32, RowHeight - 4, Hover || Index == Choices.Index ? Petrol : Navy);
    if (Index == Choices.Index)
        Box(X + 16 * K, Top, 3, RowHeight - 4, Mint);
    Fit(Text, X + 29 * K, Top + 10 * Scale * K, 19 * Scale, Span - 54, Hover ? Mint : White);
}
const float Foot = Y + (Tall - 92) * K;
if (Choices.Count())
{
    const auto& Candidate = Choices.Items[Preview];
    const auto* Piece = LumeFrond::Find(F, A->FrondPicker->Run, Candidate.Material);
    const auto* Animal = F.Get(Candidate.Life);
    if (Piece || Animal)
    {
        FVector2D Previous(0., 0.);
        bool Prior = false;
        for (int32 I = 0; I <= 24; ++I)
        {
            const float U = float(I) / 24.f;
            FVector Point;
            if (Piece)
                Point = FLumeWorks::SpinePoint(F, *Piece, U);
            else
            {
                const double Angle = 2. * UE_DOUBLE_PI * U;
                Point = Animal->Position + FVector(FMath::Cos(Angle), FMath::Sin(Angle), .5) * Animal->Radius;
            }
            FVector2D Pixel;
            const bool Show = PC->ProjectWorldLocationToScreen(Point, Pixel) && Pixel.X < X - 5 * K
                && Pixel.X >= 0. && Pixel.Y >= 0. && Pixel.Y <= H;
            if (Show && Prior)
                DrawLine(float(Previous.X), float(Previous.Y), float(Pixel.X), float(Pixel.Y), Mint, 2.5f * K);
            if (Show)
                Previous = Pixel;
            Prior = Show;
        }
    }
    if (Choices.Count() > LumeFrond::FChoices::Rows)
    {
        Button(TEXT("Previous"), X + 16 * K, Foot, 106, EKeys::PageUp);
        Button(TEXT("Next"), X + 130 * K, Foot, 78, EKeys::PageDown);
    }
    Button(TEXT("Enter   Select"), X + (Span - 186) * K, Foot, 170, EKeys::Enter, true);
    Fit(FString::Printf(TEXT("%d of %d     /     ↑  ↓ or scroll to browse"), Choices.Index + 1, Choices.Count()),
        X + 18 * K, Foot + 52 * K, 17 * Scale, Span - 36, Gray);
}
else
    Label(TEXT("No matches at this moment"), X + 20 * K, Y + 127 * K, 19 * Scale, Gray);
