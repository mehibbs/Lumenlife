// Included only in the exported ALumeStage::Tick. The measured path uses
// the ordinary live stage, including the real clamp, FastClock and autosaves.
const bool DeliveryProbe = FParse::Param(FCommandLine::Get(), TEXT("LumeLiveCheck"));
struct FReturnFrame
{
    double Raw, Display, Step, Wall, Cursor;
    int32 Tick, Population, Lives, Held;
    uint32 Rng;
    Live100Counts Counts;
};
struct FReturnWindow
{
    TArray<FReturnFrame> Frames;
    FString States;
    FGuid Run;
    int32 Warm = 0;
    double Speed = 0.;
    double Start = 0., Previous = 0., Display = 0., Raw = 0.;
    bool Done = false;
};
static FReturnWindow Delivery;
const auto WriteTrace = [](const TCHAR* Name, const FString& Data)
{
    return FFileHelper::SaveStringToFile(Data, *FPaths::Combine(FPaths::ProjectSavedDir(), Name),
        FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
};
const auto FailTrace = [&](const TCHAR* Reason)
{
    Delivery.Done = true;
    WriteTrace(TEXT("LiveFailure.txt"), Reason);
    FPlatformMisc::RequestExitWithStatus(false, 8);
};
const auto TraceState = [&](const TCHAR* Name, double Elapsed)
{
    LLShoreHashes Shore{};
    uint32 Gene = 0, Food = 0;
    int32 PixelsX = 0, PixelsY = 0;
    Observer->GetViewportSize(PixelsX, PixelsY);
    if (!Simulation.ShoreHashes(Shore) || !Simulation.BlueprintHash(Gene) || !Simulation.TasteHash(Food))
        return false;
    const auto& Scene = Simulation.Frame;
    const auto Memory = FPlatformMemory::GetStats();
    Delivery.States += FString::Printf(TEXT("%s,%u,%u,%.2f,%d,%d,%d,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,"),
        Name, Scene.Seed, Scene.Rules, Rate, Scene.Tick, Simulation.Sample().count, Simulation.Record().serial,
        live100_rng(Simulation.DeliverySource()), ll_size(), Simulation.StateHash(), Simulation.TideHash(),
        Simulation.SocialHash(), Shore.rules, Shore.body, Shore.lights, Gene, Food, live100_history(&Simulation.Record()));
    Delivery.States += FString::Printf(TEXT("%d,%d,%d,%d,%llu,%llu,%.12f\n"),
        PixelsX, PixelsY, RenderScale, QualityTier, uint64(Memory.UsedPhysical), uint64(Memory.UsedVirtual), Elapsed);
    return true;
};
const auto CurrentTrace = [&]()
{
    const int32 TickNow = Simulation.Present();
    const int32 ExpectedTier = Rate == 10. ? 2 : Rate == 3. ? 1 : 0;
    const int32 ExpectedScale = ExpectedTier == 2 ? 75 : ExpectedTier == 1 ? 87 : 100;
    return !bProof && !bWalkthrough && !bFreeze && !bAudio && !bNative && !bShowcase && bLiveTrial
        && QualityTier == ExpectedTier && RenderScale == ExpectedScale && (!Delivery.Warm || Rate == Delivery.Speed)
        && !Simulation.InPast() && !Simulation.Review && Simulation.Ledger.Complete()
        && Simulation.Frame.Tick == TickNow && Simulation.Sample().tick == TickNow
        && Simulation.Record().tick == TickNow && Simulation.Ledger.Num() == Simulation.Record().serial;
};
if (DeliveryProbe)
{
    if (Delivery.Done)
        return;
    if (!CurrentTrace())
        return FailTrace(TEXT("profile"));
    if (!Delivery.Warm)
    {
        if (!bBench || Simulation.Cursor() != ReturnFirst)
            return FailTrace(TEXT("opening"));
        Delivery.Frames.Reserve(ReturnSeconds > 30. ? 131072 : 16384);
        Delivery.States = TEXT("event,seed,rule,speed,tick,pop,lives,rng,contextBytes,world,tide,memory,rules,body,lights,blueprint,taste,history,width,height,scale,tier,workingSet,privateBytes,elapsed\n");
        Delivery.Run = Simulation.Ledger.RunId();
        Delivery.Speed = Rate;
        Delivery.Start = FrameStart;
        if (!TraceState(TEXT("start"), 0.))
            return FailTrace(TEXT("initial state"));
    }
}
ON_SCOPE_EXIT
{
    if (!DeliveryProbe || Delivery.Done)
        return;
    if (!CurrentTrace() || Simulation.Ledger.RunId() != Delivery.Run)
        return FailTrace(TEXT("continuity"));
    if (Delivery.Warm < 90)
    {
        if (!bBench || Simulation.Cursor() != ReturnFirst)
            return FailTrace(TEXT("warm clock"));
        ++Delivery.Warm;
        if (Delivery.Warm == 89 && !TraceState(TEXT("warm"), FrameStart - Delivery.Start))
            return FailTrace(TEXT("warm state"));
        if (Delivery.Warm == 90)
        {
            Delivery.Start = FrameStart;
            Delivery.Previous = FrameStart;
            live100_begin(Simulation.DeliverySource());
            bBench = false;
        }
        return;
    }

    const double Elapsed = FrameStart - Delivery.Start;
    if (bBench || Delivery.Frames.Num() >= 131072 || Elapsed > ReturnSeconds + 30.)
        return FailTrace(TEXT("window"));
    const auto& SampleNow = Simulation.Sample();
    int32 Carried = 0;
    for (int32 At = 0; At < SampleNow.count; ++At)
        Carried += SampleNow.actors[At].holding > 0;
    Delivery.Frames.Add(FReturnFrame{DeltaSeconds, Dt, SeaStep, FrameStart - Delivery.Previous, Simulation.Cursor(),
        SampleNow.tick, SampleNow.count, Simulation.Record().serial, Carried,
        live100_rng(Simulation.DeliverySource()), live100_counts()});
    Delivery.Previous = FrameStart;
    Delivery.Display += Dt;
    Delivery.Raw += DeltaSeconds;
    if (Delivery.Display < ReturnSeconds || Delivery.Raw < ReturnSeconds || Elapsed < ReturnSeconds)
        return;

    Delivery.Done = true;
    if (!TraceState(TEXT("finish"), Elapsed))
        return FailTrace(TEXT("final state"));
    FString Rows = TEXT("frame,raw,dt,step,wall,cursor,tick,pop,lives,held,rng,steps,decisions,decisionOrder,events,eventOrder\n");
    int32 RowIndex = 0;
    for (const auto& Row : Delivery.Frames)
    {
        Rows += FString::Printf(TEXT("%d,%.12f,%.12f,%.12f,%.12f,%.12f,%d,%d,%d,%d,%u,%u,%u,%u,%u,%u\n"),
            RowIndex++, Row.Raw, Row.Display, Row.Step, Row.Wall, Row.Cursor, Row.Tick,
            Row.Population, Row.Lives, Row.Held, Row.Rng, Row.Counts.ticks, Row.Counts.decisions,
            Row.Counts.sequence, Row.Counts.events, Row.Counts.eventOrder);
    }
    if (!WriteTrace(TEXT("LiveFrames.csv"), Rows) || !WriteTrace(TEXT("LiveState.csv"), Delivery.States)
        || !WriteTrace(TEXT("LiveDone.txt"), TEXT("LUMEN_RETURN_128")))
        return FailTrace(TEXT("write trace"));
    FPlatformMisc::RequestExit(false);
};
