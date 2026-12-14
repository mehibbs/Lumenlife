// DrawHUD supplies the live type, target and keycap helpers. The original
// panels stay in memory beneath this modal strip and have no hit targets.
if (A->Investigation)
{
#include "ObservationPanel.inl"
    return;
}
const auto& Session = *A->JustNow;
const auto& Clip = Session.Clip;
const auto Actions = Session.Actions(F.Bodies.Num() > 1);
const float Size = FMath::Min(A->StudyTextScale(), 1.5f);
const float Width = Clip.Replay ? 1190.f : 980.f;
const float X = (W - Width * K) * .5f;
const float Y = H - (160.f + 45.f * (Size - 1.f)) * K;
const float ControlsY = H - 77 * K;
const TCHAR* Origin = Clip.FromPast ? (Session.Paused ? TEXT("Paused replay") : TEXT("Replay"))
    : Session.Paused ? TEXT("Paused live view") : TEXT("Live view");
const FString Heading = Clip.Replay ? (Clip.Playing ? TEXT("Just now   /   Replay  1×") : TEXT("Just now   /   Paused replay"))
    : TEXT("Look closer");
const FString Source = FString::Printf(TEXT("%s   /   %s at tick %.2f"), *A->WorldLabel, Origin, Clip.Origin);
Target(X, Y, Width, (H - Y) / K, EKeys::AnyKey);
Box(X, Y, Width, (H - Y) / K, Panel);
Box(X, Y, Width, 2, Clip.Replay ? Gold : Mint);
Fit(Heading, X + 20 * K, Y + 8 * K, 23 * Size, Width * .42f, Clip.Replay ? Gold : Mint);
Fit(Source, X + (Width - 20) * K, Y + 10 * K, 18 * Size, Width * .54f, White, 1.f);

const double Seconds = double(Clip.Last - Clip.First) / FJustNow::TicksPerSecond;
const FString Focus = Hero ? LumeName(Hero->Id, F.Seed) : TEXT("Open water");
FString Detail;
if (Clip.Last == Clip.First)
    Detail = TEXT("No earlier tick is available at this point.");
else if (Clip.Marker.Kind && (!Clip.Replay || Clip.Position >= Clip.Marker.Tick))
    Detail = FWildlife::Describe(Clip.Marker, F.Seed) + FString::Printf(TEXT(" at tick %d"), Clip.Marker.Tick);
else
    Detail = Clip.Marker.Kind ? TEXT("A recent encounter is marked.") : TEXT("No marked encounter in this interval.");
const float TextY = Y + (13.f + 26.f * Size) * K;
Fit(Focus + TEXT("    /    ") + Detail, X + 20 * K, TextY, 17 * Size, Width - 305, White);
Fit(FString::Printf(TEXT("%.2f s   /   Tick %d"), Seconds, F.Tick), X + (Width - 20) * K,
    TextY, 17 * Size, 260, Gray, 1.f);

if (Clip.Replay)
{
    const float Track = Width - 40.f;
    const double Interval = Clip.Last - Clip.First;
    const float Progress = float((Clip.Position - Clip.First) / Interval);
    Box(X + 20 * K, ControlsY - 14 * K, Track, 3, Gray);
    Box(X + 20 * K, ControlsY - 14 * K, Track * Progress, 3, Mint);
    if (Clip.Marker.Kind)
    {
        const float Mark = float((Clip.Marker.Tick - Clip.First) / Interval);
        Box(X + (18 + Track * Mark) * K, ControlsY - 18 * K, 4, 11, Gold);
    }
}
const float Span = (Width - 32) / Actions.Num();
for (int32 Index = 0; Index < Actions.Num(); ++Index)
{
    const auto& Item = Actions[Index];
    const float Left = X + (20 + Span * Index) * K;
    Button(Item.Text, Left, ControlsY, Span - 8, Item.Key, Session.Focused == Index);
    if (Session.Focused == Index)
        Box(Left, ControlsY, 3, 38, Mint);
}
Fit(Clip.Replay ? TEXT("Space plays or pauses    /    Arrows step    /    Esc goes back    /    H hides controls")
    : TEXT("Tab chooses an action    /    Enter opens it    /    Arrows change selection    /    Esc returns"),
    X + 20 * K, H - 30 * K, 16, Width - 316, Gray);
if (A->CanOpenGuide())
    Button(TEXT("0   Keep"), X + (Width - 266) * K, H - 38 * K, 128, EKeys::Zero);
Button(TEXT("F8   Photo"), X + (Width - 128) * K, H - 38 * K, 108, EKeys::F8);
