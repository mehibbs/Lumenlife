// The HUD always uses the scoped page copy. No file reads on a draw.
using LumeGuide::EPane;
using LumeGuide::ESubject;
const auto& Host = *A->Guide;
const auto& Shelf = Host.Shelf;
const auto& Page = Shelf.Page;
const auto* Entry = Shelf.Entry();
const bool List = Shelf.Pane == EPane::List;
const bool Photo = Shelf.Pane == EPane::Photo;
const bool Visit = Shelf.Pane == EPane::Visit;
const bool Tools = Shelf.Pane == EPane::Tools;
const float Scale = A->StudyTextScale();
const float Normal = 18 * Scale;
const float Small = 16 * Scale;
const float Heading = 28 * Scale;
constexpr float Wide = 1260;
const float Left = (W - Wide * K) * .5f;
const float Top = (H - 780 * K) * .5f;
const auto Rect = [&](float X, float Y, float Width, float Height, FLinearColor Ink)
{
    Box(Left + X * K, Top + Y * K, Width, Height, Ink);
};
const auto Write = [&](const FString& Caption, float X, float Y, float Size, float Span, FLinearColor Ink, float Align = 0.f)
{
    Fit(Caption, Left + X * K, Top + (Y - Size * .6f) * K, Size, Span, Ink, Align);
};
const auto Short = [](const std::string& Value, unsigned Limit)
{
    const auto Caption = LumeGuide::Preview(Value, Limit);
    return FString(UTF8_TO_TCHAR(Caption.c_str()));
};
const auto SubjectName = [](const LumeGuide::FSubject& Item, uint32 Seed)
{
    if (Item.Kind == ESubject::Life)
        return FString::Printf(TEXT("%s #%d"), *LumeName(Item.Key, Seed), Item.Key);
    if (Item.Kind == ESubject::Piece)
        return FString::Printf(TEXT("Frond #%d"), Item.Key);
    if (Item.Kind == ESubject::Event)
        return FString(TEXT("Recorded event"));
    return FString::Printf(TEXT("Place at %.0f, %.0f"), Item.X, Item.Y);
};
const auto Title = [&](const LumeGuide::FEdit& Text)
{
    const FString Prefix = Text.Starred ? TEXT("★  ") : TEXT("");
    return Prefix + (Text.Title.empty() ? FString(TEXT("Untitled page")) : Short(Text.Title, 28));
};
Target(0, 0, W / K, H / K, EKeys::AnyKey);
if ((Photo || Visit) && Entry)
{
    if (Photo)
    {
        Box(0, 0, W / K, H / K, Panel);
        Picture(0, 0, W, H - 92 * K);
    }
    Rect(-32, 693, Wide + 64, 87, Panel);
    const auto Caption = FString::Printf(TEXT("%s    /    Sea %u    /    Tick %d"),
        Photo ? TEXT("Kept picture") : TEXT("Verified replay"), Page.World.Seed, Entry->Frame);
    Write(Caption, 0, 737, Normal, 866, White);
}
else
{
    Box(0, 0, W / K, H / K, Alpha(Navy, .72f));
    Rect(-32, 0, Wide + 64, 780, Panel);
    Rect(-32, 0, Wide + 64, 3, Mint);
    Write(TEXT("My field guide"), 0, 48, Heading, 515, White);
    const auto Scope = Shelf.All ? FString(TEXT("All pages    /    Personal library"))
        : FString::Printf(TEXT("%s %u    /    Tick %d"), Shelf.Here.Method == LumeGuide::EMethod::Replay
            ? TEXT("Replay") : TEXT("Sea"), Shelf.Here.World.Seed, Shelf.Here.Tick);
    Write(Shelf.All || Shelf.Here.Tick >= 0 ? Scope : FString(TEXT("Current sea unavailable")),
          Wide, 48, Normal, 730, Shelf.All ? Gold : Mint, 1);
    Rect(0, 92, Wide, 1, Petrol);

    if (List)
    {
        const auto& Query = Shelf.Query;
        FString Filters = Query.Questions ? TEXT("Open questions") : TEXT("Recent pages");
        if (Query.IncludeArchived)
            Filters += TEXT("   /   Archive included");
        if (!Query.Search.empty())
            Filters += FString(TEXT("   /   ")) + Short(Query.Search, 16);
        Write(Filters, 0, 129, Small, 786, Mint);
        if (!Shelf.All && Shelf.Here.Tick >= 0)
            Write(SubjectName(Shelf.Subject, Shelf.Here.World.Seed), Wide, 129, Small, 452, White, 1);
        if (!Shelf.Size())
        {
            Write(TEXT("No pages in this view"), Wide / 2, 265, Heading, 1140, White, .5f);
            const TCHAR* Help = Shelf.All ? TEXT("Try another search or include archived pages.")
                : TEXT("Choose New page to keep this moment, then add a photo or a question.");
            Write(Help, Wide / 2, 348, Normal, 1180, Gray, .5f);
        }
        const FKey Codes[] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four};
        for (int32 I = 0; I < LumeGuide::FShelf::RowsPerView; ++I)
        {
            const int32 At = Shelf.FirstRow() + I;
            if (At >= Shelf.Size())
                break;
            const auto& Row = Shelf.Rows[At];
            const float RowY = 164 + I * 84.f;
            const bool Over = Target(Left, Top + RowY * K, Wide, 76, Codes[I]);
            Rect(0, RowY, Wide, 76, Over || At == Shelf.Row ? Petrol : Navy);
            if (At == Shelf.Row)
                Rect(0, RowY, 5, 76, Mint);
            Write(FString::Printf(TEXT("%d"), I + 1), 32, RowY + 38, Small, 43, Gray, .5f);
            Write(Title(Row.Text), 68, RowY + 38, Normal, 472, White);
            const auto Kind = Row.Text.Archived ? TEXT("Archived")
                : !Row.Text.Question.empty() && !Row.Text.Closed ? TEXT("Open question") : TEXT("Observations");
            Write(Kind, 557, RowY + 38, Small, 237, Gold);
            Write(FString::Printf(TEXT("Sea %u"), Row.World.Seed), 813, RowY + 38, Small, 238, Mint);
            Write(SavedDate(Row.Saved), Wide - 16, RowY + 38, Small, 178, Gray, 1);
        }
    }
    else if (Shelf.Pane == EPane::Detail || Tools)
    {
        Write(Title(Page.Text), 0, 140, Heading, 836, White);
        Write(FString::Printf(TEXT("%d of %d"), Entry ? Shelf.Index + 1 : 0, Shelf.Entries()),
              Wide, 140, Normal, 400, Mint, 1);
        const float TextSpan = 698;
        if (Entry)
        {
            Write(SubjectName(Entry->Subject, Page.World.Seed), 0, 211, Normal, TextSpan, Mint);
            const TCHAR* Origin = Page.World.Origin == LumeGuide::EOrigin::Example ? TEXT("Example")
                : Entry->Method == LumeGuide::EMethod::Replay ? TEXT("Replay") : TEXT("Observed");
            Write(FString::Printf(TEXT("%s    /    Sea %u    /    Tick %d"), Origin, Page.World.Seed, Entry->Tick),
                  0, 257, Small, TextSpan, Gray);
            FString Evidence;
            if (Entry->Subject.Kind == ESubject::Piece)
            {
                Evidence = FString::Printf(TEXT("Piece since %d    /    Placement %d"), Entry->Born, Entry->Revision);
                if (Entry->Mover.Id)
                    Evidence += FString::Printf(TEXT("    /    Mover #%d"), Entry->Mover.Id);
            }
            else if (Entry->Subject.Kind == ESubject::Place)
                Evidence = FString::Printf(TEXT("%d present within 96 sea units"), Entry->Occupants);
            else if (Entry->Actor.Id && !Entry->Actor.Parent)
                Evidence = FString::Printf(TEXT("Founder    /    Entered at tick %d"), Entry->Actor.Entered);
            else if (Entry->Actor.Id)
                Evidence = FString::Printf(TEXT("Born %d    /    Founding line #%d"), Entry->Actor.Birth, Entry->Actor.Root);
            if (!Evidence.IsEmpty())
                Write(Evidence, 0, 301, Small, TextSpan, Gray);
        }
        else
            Write(TEXT("No observations attached"), 0, 221, Normal, TextSpan, Gray);
        const auto& Text = Page.Text;
        const auto Question = Text.Question.empty() ? FString(TEXT("Add a question")) : Short(Text.Question, 42);
        Write(Question, 0, 358, Normal, TextSpan, Text.Closed ? Gray : Gold);
        Write(Text.Note.empty() ? FString(TEXT("Add a private note")) : Short(Text.Note, 48), 0, 406, Small, TextSpan, White);
        Rect(728, 186, 532, 246, Navy);
        if (A->GuidePhoto)
            Picture(Left + 728 * K, Top + 186 * K, 532 * K, 246 * K);
        else
        {
            const TCHAR* Caption = Entry && (Entry->Picture.Width || Entry->Picture.Pending)
                ? TEXT("Picture unavailable") : TEXT("No photo attached");
            Write(Caption, 994, 308, Normal, 494, Gray, .5f);
        }
    }
    else
    {
        const bool Load = Shelf.Pane == EPane::Load;
        const bool Remove = Shelf.Pane == EPane::Remove;
        Write(Load ? TEXT("Open matching save?") : Remove ? TEXT("Delete this page?") : TEXT("Detach this observation?"),
              Wide / 2, 216, Heading, 1150, White, .5f);
        Write(Title(Page.Text), Wide / 2, 295, Normal, 1120, Mint, .5f);
        const auto Detail = Load ? FString::Printf(TEXT("Sea %u    /    Tick %d    /    Opens paused"), Page.World.Seed, Host.MatchedTick)
            : FString(TEXT("Your saved worlds and independent gallery photos will stay."));
        Write(Detail, Wide / 2, 375, Normal, 1140, Gold, .5f);
    }
    const float StatusY = Tools ? 474.f : 541.f;
    const TCHAR* Help = List ? TEXT("Open a page or start one with the current observation.")
        : Tools ? TEXT("Delete a page only from All pages. Saved worlds stay separate.")
        : Shelf.All ? TEXT("Personal library. Use More to find a matching save.")
        : TEXT("Use More for a matching save, a verified revisit or page options.");
    Write(Host.Status.IsEmpty() ? FString(Help) : Host.Status, 0, StatusY, Small, Wide, Host.Status.IsEmpty() ? Gray : Gold);
}

const auto Actions = LumeGuide::Choices(Shelf, Host.CanLoad, A->GuidePhoto != nullptr);
const int32 Columns = Tools ? 4 : Actions.Num() > 2 ? 5 : Actions.Num();
const float StartY = Tools ? 518.f : Actions.Num() > 2 ? 597.f : 700.f;
const float Column = Columns == 1 ? 310.f : Wide / Columns;
for (int32 Index = 0; Index < Actions.Num(); ++Index)
{
    const auto& Item = Actions[Index];
    const float X = Columns == 1 ? Wide - Column : (Index % Columns) * Column;
    const float Y = StartY + (Index / Columns) * 83.f;
    const float Span = Column - 10;
    const bool Hot = Item.Enabled && Target(Left + X * K, Top + Y * K, Span, 68, Item.Key);
    const bool Primary = Item.Key == EKeys::Enter || (List && Item.Key == EKeys::N);
    Rect(X, Y, Span, 68, Item.Enabled && (Primary || Hot) ? Petrol : Navy);
    if (Hot)
        Rect(X, Y + 65, Span, 3, Mint);
    const float KeySize = Small * .9f;
    const float Cap = Item.Enabled ? TextWidth(Item.Hint, KeySize) + 16 : 0.f;
    Write(Item.Label, X + (Span - Cap) * .5f, Y + 34, Small, Span - Cap - 19,
          !Item.Enabled ? Gray : Primary || Hot ? Mint : White, .5f);
    if (Item.Enabled)
    {
        Rect(X + Span - Cap - 8, Y + 13, Cap, 42, Alpha(Gray, .15f));
        Write(Item.Hint, X + Span - Cap * .5f - 8, Y + 34, KeySize, Cap - 6, White, .5f);
    }
}
