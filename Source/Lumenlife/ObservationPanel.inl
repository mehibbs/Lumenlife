// Keep the subject in view above the card. At double text size use three
// columns and let the reading area grow up from the bottom edge.
using LumeObservation::EPanel;
const auto& Card = *A->Investigation;
const auto& Page = Card.Route.Page;
const auto& Record = Card.Shown();
const auto& Recent = A->JustNow->Clip;
const auto Choices = Card.Actions(Sim,Recent);
const float Scale = A->StudyTextScale();
const int32 Columns = Scale > 1.f ? 3 : 4;
const int32 Rows = (Choices.Num()+Columns-1)/Columns;
const float Width = 1270.f;
const float RowHeight = 33.f + 15.f*Scale;
const float Head = 32.f + 85.f*Scale;
const float Height = Head + RowHeight*Rows + 45.f;
const float X = (W-Width*K)*.5f;
const float Y = H-(Height+12)*K;
const auto Left = [&](float U){ return X+U*K; };
const auto Top = [&](float V){ return Y+V*K; };
const bool Playing = Page.Panel == EPanel::Replay && Recent.Playing;
const auto Accent = Page.Panel == EPanel::Replay || Page.Panel == EPanel::Timeline ? Gold : Mint;
const TCHAR* Heading = Page.Panel == EPanel::Evidence ? TEXT("What happened?")
    : Page.Panel == EPanel::Source ? TEXT("Why this caption?")
    : Page.Panel == EPanel::Replay ? (Playing ? TEXT("Just now   /   Playing") : TEXT("Just now   /   Paused"))
    : Page.Panel == EPanel::Tools ? TEXT("More tools")
    : Page.Panel == EPanel::Timeline ? TEXT("Earlier")
    : Page.Panel == EPanel::Kept ? TEXT("Kept this session") : TEXT("Look closer");
const auto LabelText = FString(Heading) + TEXT("    /    ") + Card.Title();
const auto Date = FString::Printf(TEXT("%s %u   /   Era %d   /   %s   /   Tick %d"),
    F.bWild ? TEXT("World") : TEXT("Classic"),Record.Seed,Record.Era,
    Record.Past ? TEXT("Replay") : A->JustNow->Paused ? TEXT("Paused") : TEXT("Live view"),Record.Tick);
Target(0,0,W/K,H/K,EKeys::AnyKey);
Box(X,Y,Width,Height,Panel);
Box(X,Y,Width,2,Accent);
Fit(LabelText,Left(22),Top(10),24*Scale,Width*.51f,Accent);
Fit(Date,Left(Width-22),Top(13),17*Scale,Width*.44f,White,1);
Fit(Card.Caption(),Left(22),Top(14+31*Scale),20*Scale,Width-44,White);
FString Detail = Card.Notice;
if (Detail.IsEmpty())
{
    if (Page.Panel == EPanel::Source || Page.Panel == EPanel::Kept)
        Detail = Card.Source();
    else if (Page.Panel == EPanel::Replay || Page.Panel == EPanel::Timeline)
        Detail = FString::Printf(TEXT("Ticks %d – %d    /    16 ticks per second"),Recent.First,Recent.Last);
    else if (Page.Panel == EPanel::Evidence && Record.Placement.Frond.Piece)
        Detail = FString::Printf(TEXT("Frond #%d    /    Revision %d    /    Born at tick %d"),
            Record.Placement.Frond.Piece,Record.Placement.Revision,Record.Placement.Frond.Born);
    else if (Recent.Last == Card.Route.Oldest)
        Detail = TEXT("No earlier tick is available in this era.");
    else
        Detail = TEXT("Time is paused. Return restores your original view and speed.");
}
Fit(Detail,Left(22),Top(18+58*Scale),17*Scale,Width-44,Gray);
if (Page.Panel == EPanel::Replay || Page.Panel == EPanel::Timeline)
{
    const float Track = Width-44;
    const double Duration = FMath::Max(1,Recent.Last-Recent.First);
    const float Progress = float((Recent.Position-Recent.First)/Duration);
    Box(Left(22),Top(Head-8),Track,3,Gray);
    Box(Left(22),Top(Head-8),Track*Progress,3,Mint);
    if (Recent.Marker.Kind)
        Box(Left(20+Track*float((Recent.Marker.Tick-Recent.First)/Duration)),Top(Head-12),4,11,Gold);
}
const float Span = (Width-36)/Columns;
for (int32 Index=0; Index<Choices.Num(); ++Index)
{
    const auto& Item = Choices[Index];
    const float U = 22+Span*(Index%Columns);
    const float V = Head+RowHeight*(Index/Columns);
    const bool Hover = Target(Left(U),Top(V),Span-8,RowHeight-6,Item.Key);
    const bool Chosen = Page.Focused == Index;
    Box(Left(U),Top(V),Span-8,RowHeight-6,Hover || Chosen ? Petrol : Navy);
    if (Chosen) Box(Left(U),Top(V),3,RowHeight-6,Mint);
    Fit(Item.Label,Left(U+(Span-8)*.5f),Top(V+(RowHeight-6-22*Scale)*.5f),18*Scale,Span-26,
        Hover || Chosen ? Mint : White,.5f);
}
Fit(TEXT("Tab selects    /    Enter opens    /    Esc goes back    /    H hides controls"),
    Left(22),Top(Height-33),16,Width-190,Gray);
Button(TEXT("F8   Photo"),Left(Width-148),Top(Height-43),126,EKeys::F8);
