// Include after the HUD button helpers. Only the session's completed
// snapshot is current during a run. The 3D frame may be many ticks older.
if (A->FastTravel.Active())
{
    const auto DrawFastTravel = [&]()
    {
        using FTravel = FLumeFastForwardSession;
        using EPage = FTravel::EPage;
        using EReason = FTravel::EReason;
        using EDuration = FTravel::EDuration;
        const auto& Travel = A->FastTravel;
        const auto& Report = Travel.Report();
        const auto& Before = Report.Before;
        const auto& Current = Report.Current;
        const bool Summary = Report.Page == EPage::Summary;
        const bool Refusal = Report.Page == EPage::Refusal;
        const bool Continuous = Report.Duration == EDuration::Continuous;
        const float Scale = A->StudyTextScale();
        // Expand the layout with the type. The summary leaves more of the
        // restored view exposed at normal size, with 49 px targets at 720p.
        const float Layout = .5f + .25f * Scale;
        const float Unit = Layout * K;
        const float Body = 20.f * Scale;
        const float Small = 17.f * Scale;
        const float Title = 30.f * Scale;
        constexpr float Wide = 1200.f;
        const float High = Summary ? 430.f : Refusal ? 330.f : 732.f;
        const float Left = (W - Wide * Unit) * .5f;
        const float Top = Summary ? H - (High + 24.f) * Unit : (H - High * Unit) * .5f;
        Target(0, 0, W / K, H / K, EKeys::AnyKey);
        if (Travel.Running())
            Box(0, 0, W / K, H / K, Navy);
        else if (!Summary)
            Box(0, 0, W / K, H / K, Alpha(Navy, .7f));
        const auto Rect = [&](float X, float Y, float Span, float Height, FLinearColor Ink)
        {
            Box(Left + X * Unit, Top + Y * Unit, Span * Layout, Height * Layout, Ink);
        };
        Rect(-40, 0, Wide + 80, High, Panel);
        Rect(-40, 0, Wide + 80, 3, Mint);

        const auto Line = [&](const FString& Caption, float X, float Centre, float Size,
                              float Width, FLinearColor Ink, float Align = 0.f)
        {
            Fit(Caption, Left + X * Unit, Top + Centre * Unit - .6f * Size * K, Size, Width * Layout, Ink, Align);
        };
        const auto Control = [&](const TCHAR* Caption, const TCHAR* Hint, FKey Code, float X,
                                 float Y, float Width, bool Chosen = false, bool Enabled = true)
        {
            constexpr float Height = 74.f;
            const bool Hot = Enabled && Target(Left + X * Unit, Top + Y * Unit, Width * Layout, Height * Layout, Code);
            const auto Ink = !Enabled ? Gray : Chosen || Hot ? Mint : White;
            Rect(X, Y, Width, Height, Chosen || Hot ? Petrol : Navy);
            if (Chosen)
                Rect(X, Y + Height - 4, Width, 4, Mint);
            const float Cap = Enabled ? TextWidth(Hint, Small) / Layout + 24 : 0.f;
            const float Centre = Y + Height * .5f;
            Line(Caption, X + (Width - Cap) * .5f, Centre, Body, Width - Cap - 28, Ink, .5f);
            if (Enabled)
            {
                const float KeyX = X + Width - Cap - 12;
                Rect(KeyX, Centre - 23, Cap, 46, Alpha(Gray, .17f));
                Line(Hint, KeyX + Cap * .5f, Centre, Small, Cap - 10, White, .5f);
            }
        };
        const auto SeaTime = [](int32 Tick)
        {
            const int32 Seconds = Tick / FLumeFastForward::TicksPerSecond;
            return FString::Printf(TEXT("%02d:%02d:%02d"), Seconds / 3600, Seconds / 60 % 60, Seconds % 60);
        };

        if (Refusal)
        {
            Line(TEXT("Fast-forward unavailable"), 0, 60, Title, Wide, White);
            const TCHAR* Reason = Report.Reason == EReason::Past ? TEXT("Return to live with End before advancing.")
                : Report.Reason == EReason::Limit ? TEXT("This world has reached the seven-day save limit.")
                : TEXT("Open a live world with a complete family record.");
            Line(Reason, 0, 142, Body, Wide, Gold);
            Control(TEXT("Back"), TEXT("Esc"), EKeys::Escape, 800, 220, 400);
            return;
        }

        const auto Date = FString::Printf(TEXT("World %u    %s"), Report.Seed, *SeaTime(Current.Tick));
        Line(Summary ? TEXT("Paused at 1×") : TEXT("Fast-forward"), 0, 59, Title, 542, White);
        Line(Date, Wide, 59, Body, 644, Mint, 1);
        Rect(0, 104, Wide, 2, Petrol);

        if (Report.Page == EPage::Setup)
        {
            Line(TEXT("This changes your live world. Rewind keeps up to five minutes of world time."),
                 0, 146, Body, Wide, Gold);
            Line(TEXT("Speed"), 0, 237, Body, 235, White);
            Control(TEXT("100×"), TEXT("Left"), EKeys::Left, 266, 200, 458, Report.Speed == 100);
            Control(TEXT("300×"), TEXT("Right"), EKeys::Right, 742, 200, 458, Report.Speed == 300);
            Line(TEXT("Advance by"), 0, 325, Body, 400, White);
            Line(TEXT("Up and Down change the interval"), Wide, 325, Small, 782, Gray, 1);
            Control(TEXT("10 min"), TEXT("T"), EKeys::T, 0, 371, 266, Report.Duration == EDuration::TenMinutes);
            Control(TEXT("1 hour"), TEXT("H"), EKeys::H, 282, 371, 266, Report.Duration == EDuration::Hour);
            Control(TEXT("6 hours"), TEXT("D"), EKeys::D, 564, 371, 266, Report.Duration == EDuration::SixHours);
            Control(TEXT("Continuous"), TEXT("C"), EKeys::C, 846, 371, 354, Continuous);
            if (Report.Fits())
            {
                const auto End = SeaTime(Before.Tick + Report.Span());
                const double Seconds = double(Report.Span()) / (Report.Speed * FLumeFastForward::TicksPerSecond);
                Line(Continuous ? TEXT("Seven-day limit at ") + End : TEXT("Pause at ") + End,
                     0, 503, Body, 585, Mint);
                const auto Estimate = Seconds < 1. ? FString(TEXT("Under 1 s to the limit"))
                    : Continuous ? FString::Printf(TEXT("About %.1f s to the limit"), Seconds)
                    : FString::Printf(TEXT("About %.1f s at %d×"), Seconds, Report.Speed);
                Line(Estimate, Wide, 503, Body, 592, White, 1);
            }
            else
                Line(TEXT("Past the seven-day limit. Choose less time or Continuous."), 0, 503, Body, Wide, Gold);
            const bool Failed = Report.Save == FTravel::ESave::Failed;
            const TCHAR* SaveLine = Failed ? TEXT("Save failed. Retry or go back to this world.")
                : Report.Save == FTravel::ESave::Saved ? TEXT("Saved. You can return to this moment from Worlds.")
                : TEXT("Save first to keep this moment. Fast-forward stops at seven days.");
            Line(SaveLine, 0, 568, Small, Wide, Failed ? Gold : Gray);
            Control(TEXT("Save world"), TEXT("S"), EKeys::S, 0, 620, 365);
            Control(TEXT("Back"), TEXT("Esc"), EKeys::Escape, 381, 620, 323);
            Control(TEXT("Start"), TEXT("Enter"), EKeys::Enter, 720, 620, 480, Report.Fits(), Report.Fits());
            return;
        }

        if (Report.Reason == EReason::Unavailable)
        {
            Line(TEXT("Record incomplete. Population changes are unavailable."), 0, 195, Body, Wide, Gold);
            Control(TEXT("Inspect world"), TEXT("Enter"), EKeys::Enter, 640, 320, 560);
            return;
        }
        const auto Elapsed = FString::Printf(TEXT("Advanced %s"), *SeaTime(Report.ElapsedTicks()));
        const auto Pace = Report.ActiveSeconds > 0.
            ? FString::Printf(TEXT("%.1f× actual   /   %d× requested"), Report.ActualSpeed(), Report.Speed)
            : FString::Printf(TEXT("%d× requested"), Report.Speed);
        Line(Elapsed, 0, 144, Body, 527, White);
        Line(Pace, Wide, 144, Body, 654, Mint, 1);

        if (!Summary)
        {
            const float Progress = float(Report.ElapsedTicks()) / Report.Span();
            Rect(0, 187, Wide, 9, Petrol);
            if (Progress > 0.f)
                Rect(0, 187, Wide * Progress, 9, Mint);
            const auto Goal = SeaTime(Before.Tick + Report.Span());
            Line(Continuous ? TEXT("Seven-day limit at ") + Goal : TEXT("Pause at ") + Goal,
                 0, 238, Small, 588, Gray);
            Line(TEXT("Population samples"), Wide, 238, Small, 588, Gray, 1);
            // Discrete readings, oldest on the left. No invented samples
            // between polls. A zero population has no bar above the baseline.
            int32 Peak = 1;
            for (int32 Index = 0; Index < Travel.SampleCount(); ++Index)
                Peak = FMath::Max(Peak, Travel.Sample(Index));
            constexpr float Step = Wide / FTravel::Capacity;
            for (int32 Index = 0; Index < Travel.SampleCount(); ++Index)
            {
                const float Height = 104.f * Travel.Sample(Index) / Peak;
                const float X = (FTravel::Capacity - Travel.SampleCount() + Index) * Step;
                if (Height > 0.f)
                    Rect(X, 388 - Height, Step - 4, Height, Alpha(Mint, .76f));
            }
            Rect(0, 388, Wide, 2, Gray);
        }

        const float StatsY = Summary ? 201.f : 444.f;
        Line(FString::Printf(TEXT("Alive   %d → %d"), Before.Alive, Current.Alive), 0, StatsY, Body, 404, White);
        Line(FString::Printf(TEXT("Births   %d"), Current.Births - Before.Births), 433, StatsY, Body, 364, Mint);
        Line(FString::Printf(TEXT("Deaths   %d"), Current.Deaths - Before.Deaths), Wide, StatsY, Body, 376, Gold, 1);

        const int32 Id = Travel.SelectedId();
        if (Id)
        {
            const FString Status = Current.DeathTick ? TEXT("died at ") + SeaTime(Current.DeathTick) : TEXT("alive");
            Line(FString::Printf(TEXT("%s #%d   %s"), *LumeName(Id, Report.Seed), Id, *Status),
                 0, StatsY + 54, Small, 670, White);
            Line(FString::Printf(TEXT("Line alive   %d → %d"), Before.InLine, Current.InLine),
                 Wide, StatsY + 54, Small, 516, Mint, 1);
        }
        else
            Line(TEXT("No selected life on record"), 0, StatsY + 54, Small, Wide, Gray);
        const bool NewEra = Before.Era != Current.Era;
        const auto Era = NewEra ? FString::Printf(TEXT("New era   %d → %d"), Before.Era, Current.Era)
                                : FString::Printf(TEXT("Era %d"), Current.Era);
        if (Summary)
        {
            const TCHAR* Why = Report.Reason == EReason::Limit ? TEXT("Seven-day limit reached")
                : Report.Reason == EReason::AutoSaveFailed ? TEXT("Autosave failed. Save manually.")
                : Report.Reason == EReason::Finished ? TEXT("Destination reached") : TEXT("Stopped");
            Line(Why, 0, 306, Small, 687, Gold);
            Line(Era, Wide, 306, Small, 500, NewEra ? Gold : Gray, 1);
            if (Id)
                Control(TEXT("Family"), TEXT("F5"), EKeys::F5, 0, 340, 465);
            Control(TEXT("Inspect world"), TEXT("Enter"), EKeys::Enter, 640, 340, 560, true);
        }
        else
        {
            Line(Era, 0, 555, Small, 526, NewEra ? Gold : Gray);
            Line(TEXT("Rewind available   ") + SeaTime(Current.RewindTicks), Wide, 555, Small, 664, Gray, 1);
            Control(TEXT("Stop and inspect"), TEXT("Space"), EKeys::SpaceBar, 268, 620, 664, true);
        }
    };
    DrawFastTravel();
    return;
}
