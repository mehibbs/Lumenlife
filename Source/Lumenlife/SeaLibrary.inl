if(A->bLibrary){
    const bool Confirm = A->ReplaceAction.IsValid();
    const float Width = Confirm ? 808.f : 1280.f;
    const float Height = Confirm ? 630.f : 700.f;
    const float X = (W - Width * K) * .5f;
    const float Y = (H - Height * K) * .5f;
    DrawRect(Alpha(Navy,.48f),0,0,W,H);
    Target(0,0,W/K,H/K,EKeys::Home);
    Target(X, Y, Width, Height, EKeys::AnyKey);
    Box(X, Y, Width, Height, Panel);
    Box(X, Y, Width, 2, Mint);
    if(Confirm){
        const FKey Action=A->ReplaceAction;
        const TCHAR* Goal=Action==EKeys::J?TEXT("start an experimental Two Lights world"):
            Action==EKeys::E?TEXT("start an experimental Endless Forms world"):
            Action==EKeys::P?TEXT("start an experimental body study"):
            Action==EKeys::W?TEXT("start a new Working Shore world"):
            Action==EKeys::B?TEXT("start a new Second Nature world"):
            Action==EKeys::Enter?TEXT("load the selected world"):Action==EKeys::N?TEXT("start a new world"):
            Action==EKeys::R?TEXT("restart this seed"):Action==EKeys::T?TEXT("start a classic world with First Tide"):TEXT("start a classic world with Civilisation");
        Label(TEXT("Keep this moment?"),X+32*K,Y+64*K,36,White);
        Fit(FString::Printf(TEXT("%s    /    %s    /    %d alive"),*A->WorldLabel,*Clock(F.Tick/16),F.Bodies.Num()),
            X+32*K,Y+149*K,25,734,Mint);
        Fit(FString::Printf(TEXT("You are about to %s."),Goal),X+32*K,Y+201*K,21,734,White);
        Fit(TEXT("Progress since your last save may be lost."),X+32*K,Y+237*K,21,734,White);
        const FString Last=A->LastKeep>=0?TEXT("Last saved or restored at  ")+Clock(A->LastKeep/16):TEXT("No permanent save in this session.");
        Fit(Last,X+32*K,Y+300*K,19,735,Gray);
        if(!Sim.CanResume())Fit(TEXT("Archive only. This world is beyond the seven-day resume limit."),X+32*K,Y+338*K,19,735,Gold);
        else if(Sim.InPast())Fit(TEXT("Saving keeps the viewed moment. Later live time will be lost."),X+32*K,Y+338*K,19,735,Gold);
        if(!A->SaveError.IsEmpty())Fit(A->SaveError,X+32*K,Y+395*K,19,735,Gold);
        Button(Sim.CanResume()?TEXT("S   Save and continue"):TEXT("S   Archive and continue"),X+32*K,Y+478*K,244,EKeys::S,true);
        Button(TEXT("Enter   Continue without saving"),X+286*K,Y+478*K,314,EKeys::Enter);
        Button(TEXT("Esc   Cancel"),X+610*K,Y+478*K,166,EKeys::Escape);
        return;
    }
    // Controls remain visible together so players can compare what each route does.
    constexpr float Margin = 32.f;
    constexpr float ColumnWidth = 373.f;
    constexpr float ColumnGap = 24.f;
    const float NewX = X + Margin * K;
    const float RecordX = NewX + (ColumnWidth + ColumnGap) * K;
    const float SaveX = RecordX + (ColumnWidth + ColumnGap) * K;
    const float SaveWidth = Width - 2.f * Margin - 2.f * (ColumnWidth + ColumnGap);
    const auto AtY = [&](float Offset){ return Y + Offset * K; };

    const auto RuleName = [](uint32 Rules, bool Social, bool WildSea) -> const TCHAR* {
        switch(Rules){
        case LL_RULE_TASTE: return TEXT("Two Lights");
        case LL_RULE_BLUEPRINT: return TEXT("Endless Forms");
        case LL_RULE_WORKING_SHORE_V2: return TEXT("Body study");
        case LL_RULE_WORKING_SHORE_V1: return TEXT("Working Shore");
        default: return Social ? TEXT("Second Nature") : WildSea ? TEXT("Wild") : TEXT("Classic");
        }
    };
    const TCHAR* CurrentRules = RuleName(F.Rules, Sim.HasSocialMemory(), F.bWild);
    Label(TEXT("Worlds"), NewX, AtY(19), 35, White);
    Fit(A->WorldLabel + TEXT("    /    ") + CurrentRules + TEXT("    /    ") + Clock(F.Tick / 16), NewX + 164 * K, AtY(31), 19, 610, Gray);
    if (A->CanOpenGuide())
        Button(TEXT("0   My field guide"), SaveX, AtY(22), 200, EKeys::Zero);
    Button(TEXT("Home   Continue"), SaveX + (SaveWidth - 204) * K, AtY(22), 204, EKeys::Home, true);
    Box(NewX, AtY(80), Width - 2 * Margin, 1, Alpha(Gray, .25f));

    const auto Choice = [&](float Left, float Top, FKey Key, const TCHAR* Title, const TCHAR* Description){
        const float RowTop = AtY(Top);
        const bool Hover = Target(Left, RowTop, ColumnWidth, 57, Key);
        Box(Left, RowTop, ColumnWidth, 57, Hover ? Petrol : Navy);
        if(Hover) Box(Left, RowTop, 3, 57, Mint);
        Fit(Title, Left + 13 * K, RowTop + 4 * K, 20, ColumnWidth - 66, Hover ? Mint : White);
        Fit(Description, Left + 13 * K, RowTop + 30 * K, 16, ColumnWidth - 26, Gray);
        Box(Left + (ColumnWidth - 37) * K, RowTop + 6 * K, 25, 21, Alpha(Mint, .13f));
        Label(Key.GetFName().ToString(), Left + (ColumnWidth - 24.5f) * K, RowTop + 8 * K, 14, Mint, .5f);
    };

    Label(TEXT("New world"), NewX, AtY(96), 24, Mint);
    Choice(NewX, 137, EKeys::N, TEXT("Wild world"), TEXT("Start a fresh world with the usual rules."));
    Choice(NewX, 199, EKeys::R, TEXT("Restart this seed"), TEXT("Begin this world again from the start."));
    Label(TEXT("Experiments"), NewX, AtY(274), 24, Mint);
    Label(TEXT("Each starts a new world"), NewX, AtY(305), 16, Gray);
    Choice(NewX, 337, EKeys::B, TEXT("Second Nature"), TEXT("Lumes remember familiar neighbours."));
    Choice(NewX, 399, EKeys::W, TEXT("Working Shore"), TEXT("Reeds can push food within reach."));
    Choice(NewX, 461, EKeys::P, TEXT("Body study"), TEXT("Limb pairs share the work of gripping."));
    Choice(NewX, 523, EKeys::E, TEXT("Endless Forms"), TEXT("Families pass on how their hands grow."));
    Choice(NewX, 585, EKeys::J, TEXT("Two Lights"), TEXT("Two foods suit different Lumes."));

    Label(TEXT("Recordings"), RecordX, AtY(96), 24, Mint);
    Label(TEXT("Your own world stays paused"), RecordX, AtY(127), 16, Gray);
    Choice(RecordX, 159, EKeys::V, TEXT("Follow a reed"), TEXT("Trace a push from the reed to the meal."));
    Choice(RecordX, 221, EKeys::G, TEXT("Drift study"), TEXT("See how currents move food past reeds."));
    Choice(RecordX, 283, EKeys::H, TEXT("Crossing study"), TEXT("Compare two routes onto land."));
    Choice(RecordX, 345, EKeys::U, TEXT("Living Blueprint"), TEXT("Compare three generations of hands."));
    Choice(RecordX, 407, EKeys::K, TEXT("Happy Accidents"), TEXT("Try a split fingertip on a family copy."));
    Choice(RecordX, 469, EKeys::F, TEXT("A Taste for Light"), TEXT("Replay six meals and compare their yields."));
    Choice(RecordX, 531, EKeys::A, TEXT("A Habit of Its Own?"), TEXT("Compare Nico’s turns with and without light."));
    Fit(TEXT("Classic openings   /   Start a world with a film"), RecordX, AtY(591), 17, ColumnWidth, Mint);
    Button(TEXT("T   First Tide"), RecordX, AtY(615), 179, EKeys::T);
    Button(TEXT("D   Civilisation"), RecordX + 187 * K, AtY(615), 186, EKeys::D);

    Label(TEXT("Saved worlds"), SaveX, AtY(96), 24, Mint);
    const int32 Count = A->Seas.Num();
    const int32 FirstRow = A->SeaIndex / A->SeaRows * A->SeaRows;
    if(!Count){
        Label(TEXT("No saves yet"), SaveX, AtY(167), 22, White);
        Fit(TEXT("Choose Save in the live view to keep this moment."), SaveX, AtY(205), 17, SaveWidth, Gray);
    }else{
        Fit(FString::Printf(TEXT("%d to %d of %d"), FirstRow + 1, FMath::Min(Count, FirstRow + A->SeaRows), Count),
            SaveX, AtY(133), 16, SaveWidth - 177, Gray);
        Button(TEXT("Up"), SaveX + (SaveWidth - 157) * K, AtY(104), 74, EKeys::Up);
        Button(TEXT("Down"), SaveX + (SaveWidth - 77) * K, AtY(104), 77, EKeys::Down);
    }
    for(int32 Row = 0; Row < A->SeaRows && FirstRow + Row < Count; ++Row){
        const FSeaSave& Sea = A->Seas[FirstRow + Row];
        const float Top = AtY(159.f + 73.f * Row);
        const bool Hover = Target(SaveX, Top, SaveWidth, 68, FWildlife::RowKey(Row));
        const bool Selected = FirstRow + Row == A->SeaIndex;
        Box(SaveX, Top, SaveWidth, 68, Selected || Hover ? Petrol : Navy);
        if(Selected) Box(SaveX, Top, 3, 68, Mint);
        const TCHAR* Rules = RuleName(Sea.Rules, Sea.bSocial, Sea.bWild);
        const float Right = SaveX + (SaveWidth - 12) * K;
        Fit(FString::Printf(TEXT("%s   %u"), Rules, Sea.Seed), SaveX + 12 * K, Top + 7 * K, 18, SaveWidth - 131, White);
        Fit(Clock(Sea.Tick / 16), Right, Top + 7 * K, 18, 101, Mint, 1);
        const FString Subject = Sea.Focus ? FString::Printf(TEXT("%s #%d"), *LumeName(Sea.Focus, Sea.Seed), Sea.Focus) : FString(TEXT("Open water"));
        Fit(Subject + (Sea.bAuto ? TEXT("  /  Auto") : TEXT("  /  Manual")), SaveX + 12 * K, Top + 37 * K, 16, SaveWidth - 207, Gray);
        Fit(Sea.When.ToString(TEXT("%d/%m/%Y   %H:%M UTC")), Right, Top + 37 * K, 16, 175, Gray, 1);
    }
    if(Count){
        Fit(TEXT("Opens on pause"), SaveX, AtY(546), 16, SaveWidth - 176, Gray);
        Button(TEXT("Enter   Load selected"), SaveX + (SaveWidth - 164) * K, AtY(536), 164, EKeys::Enter, true);
    }
    Fit(TEXT("Wild worlds autosave every two minutes."), SaveX, AtY(593), 16, SaveWidth, Gray);
    Fit(TEXT("Each rule set keeps its four latest autosaves."), SaveX, AtY(618), 16, SaveWidth, Gray);
    if(!A->SaveError.IsEmpty()) Fit(A->SaveError, NewX, AtY(657), 18, Width - 2 * Margin, Gold);
    return;
}
