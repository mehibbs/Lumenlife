// Only compare the two chosen dates. On the earlier picture suppress
// differences, later occupancy and later placement text.
const auto& Session = *A->Revisit;
const auto& Then = Session.Site->Then;
const auto& Now = Session.Pair.Now;
const auto& Visible = Session.Earlier ? Then : Now;
const float Scale = FMath::Min(A->StudyTextScale(), 1.4f);
const float Width = 1190.f;
const float X = (W - Width * K) * .5f;
const float Y = H - (77.f + 103.f * Scale) * K;
const float Buttons = H - 66 * K;
const auto Date = [&](const LumeRevisit::FObservation& At)
{
    return FString::Printf(TEXT("%s    /    tick %d    /    era %d"), *Clock(At.Tick / 16), At.Tick, At.Place.Era);
};
const auto Counts = [](const LumeRevisit::FObservation& At)
{
    return FString::Printf(TEXT("%d %s    ·    %d %s"), At.Occupants, At.Occupants == 1 ? TEXT("Lume") : TEXT("Lumes"),
        int32(At.Pieces.size()), At.Pieces.size() == 1 ? TEXT("frond") : TEXT("fronds"));
};
const TCHAR* Phase = Session.Earlier ? TEXT("Then") : Session.Past ? TEXT("Revisit in replay") : TEXT("Now");
Target(0, 0, W / K, H / K, EKeys::AnyKey);
Box(X, 20 * K, Width, 50, Panel);
Fit(FString::Printf(TEXT("%s    /    %s    /    %s"), Phase, *A->WorldLabel, *Date(Visible)),
    X + 18 * K, 31 * K, 21 * Scale, 656, Session.Earlier ? Gold : Mint);
const FString Circle = FString::Printf(TEXT("Within 96 units of (%.1f, %.1f)"), Then.Area.X, Then.Area.Y);
Fit(Circle, X + 683 * K, 34 * K, 17 * Scale, 368, White);
Button(TEXT("F8   Photo"), X + 1069 * K, 26 * K, 110, EKeys::F8);

Box(X, Y, Width, (H - Y) / K, Panel);
Box(X, Y, Width, 2, Session.Earlier ? Gold : Mint);
const auto RowY = [&](int32 I) { return Y + (9 + 33 * I * Scale) * K; };
Fit(TEXT("Then    ") + Date(Then) + TEXT("    /    ") + Counts(Then), X + 18 * K, RowY(0), 18 * Scale, 553, Gold);
if (!Session.Earlier)
{
    const FString Later = Session.Past ? TEXT("Viewed    ") : TEXT("Now    ");
    Fit(Later + Date(Now) + TEXT("    /    ") + Counts(Now), X + 602 * K, RowY(0), 18 * Scale, 570, Mint);
    Fit(Session.DifferenceText(), X + 18 * K, RowY(1), 19 * Scale, Width - 36, White);
    const int32 Since = Session.Site->Vacancy.EmptySince(Now.Tick);
    const FString Coverage = Since >= 0
        ? FString::Printf(TEXT("No Lume centre inside at any tick from %d to %d."), Since, Now.Tick)
        : TEXT("Counts describe these two dates only.");
    Fit(Coverage, X + 18 * K, RowY(2), 17 * Scale, 650, Gray);
}
else
    Fit(TEXT("Earlier view from this world’s rewind. Choose Later to compare."), X + 18 * K, RowY(1), 19 * Scale, 900, White);
const FString LensNote = Session.Lift > 0.
    ? FString::Printf(TEXT("Both views raised %.1f cm for clearance"), Session.Lift)
    : TEXT("Same position, bearing and lens");
Fit(LensNote, X + (Width - 18) * K, RowY(2), 17 * Scale, 480, Gray, 1.f);

if (Session.Available)
    Button(TEXT("Left   Then"), X + 18 * K, Buttons, 133, EKeys::Left, Session.Earlier);
else
    Fit(TEXT("Outside rewind"), X + 18 * K, Buttons + 9 * K, 17, 133, Gray);
Button(TEXT("Right   Later"), X + 159 * K, Buttons, 143, EKeys::Right, !Session.Earlier);
if (!Session.Earlier && Session.Pair.Differences.size() > 1)
{
    Button(TEXT("Up   Previous"), X + 320 * K, Buttons, 154, EKeys::Up);
    Button(TEXT("Down   Next"), X + 482 * K, Buttons, 137, EKeys::Down);
}
Button(TEXT("H   Hide"), X + 634 * K, Buttons, 98, EKeys::H);
Button(TEXT("Enter   Stay at this place"), X + 756 * K, Buttons, 216, EKeys::Enter);
Button(TEXT("Esc   Return to view"), X + 980 * K, Buttons, 192, EKeys::Escape);
