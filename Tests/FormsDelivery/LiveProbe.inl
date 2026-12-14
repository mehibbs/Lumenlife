// Included in the scratch ALumeStage::Tick only, after the real Dt clamp.
// Hold still for 90 draws, skip fixed TestFrame and then use the ordinary
// live stage, including FastClock recovery, drawing and periodic autosaves.
const bool DeliveryProbe=FParse::Param(FCommandLine::Get(),TEXT("LumeLiveCheck"));
const double DeliveryWindow=FParse::Param(FCommandLine::Get(),TEXT("LumeSustained110"))?300.:30.;
struct FDeliveryFrame {
    double Raw,Dt,Step,Wall,Cursor;
    int32 Tick,Population,Held;
    uint32 RNG;
    Live100Counts Counts;
};
struct FDeliveryProbe {
    TArray<FDeliveryFrame> Frames;
    FString States;
    int32 Warm=0;
    double Start=0.,Previous=0.,Seconds=0.,Raw=0.;
    FGuid Run;
    bool Done=false;
};
static FDeliveryProbe Delivery;
const auto WriteDelivery=[](const TCHAR* Name,const FString& Data){
    return FFileHelper::SaveStringToFile(Data,*FPaths::Combine(FPaths::ProjectSavedDir(),Name),
        FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
};
const auto FailDelivery=[&](const TCHAR* Message){
    Delivery.Done=true;
    WriteDelivery(TEXT("LiveFailure.txt"),Message);
    FPlatformMisc::RequestExitWithStatus(false,8);
};
const auto DeliveryState=[&](const TCHAR* Operation,double Milliseconds){
    LLShoreHashes Extra{};
    uint32 GeneHash=0;
    int32 Width110=0,Height110=0;
    Observer->GetViewportSize(Width110,Height110);
    if(!Simulation.ShoreHashes(Extra)||!Simulation.BlueprintHash(GeneHash)||!GeneHash||
       Simulation.Record().tick!=Simulation.Frame.Tick||Simulation.Sample().tick!=Simulation.Frame.Tick||
       Simulation.Ledger.Num()!=Simulation.Record().serial||Width110!=1920||Height110!=1080)return false;
    const auto Stats=FPlatformMemory::GetStats();
    Delivery.States+=FString::Printf(TEXT("%s,%u,%u,%d,%d,%d,%u,%u,%u,%u,%u,%u,%u,%u,%u,%d,%d,%d,%d,%u,%llu,%llu,%.6f\n"),
        Operation,Simulation.Frame.Seed,Simulation.Frame.Rules,Simulation.Frame.Tick,Simulation.Sample().count,
        Simulation.Record().serial,live100_rng(Simulation.DeliverySource()),Simulation.StateHash(),Simulation.TideHash(),
        Simulation.SocialHash(),Extra.rules,Extra.body,Extra.lights,GeneHash,live100_history(&Simulation.Record()),
        Width110,Height110,RenderScale,QualityTier,ll_size(),uint64(Stats.UsedPhysical),uint64(Stats.UsedVirtual),Milliseconds);
    return true;
};
if(DeliveryProbe){
    if(Delivery.Done)return;
    if(!bLiveTrial||bProof||bWalkthrough||bFreeze||bAudio||bNative||bShowcase||Rate!=10.||
       !Simulation.Frame.bWild||RenderScale!=75||QualityTier!=2||Simulation.InPast()||Simulation.Review||
       Simulation.Frame.Seed!=91638u||Simulation.Frame.Rules!=LL_RULE_BLUEPRINT||
       !Simulation.Ledger.Complete()||Simulation.Frame.Tick!=Simulation.Present())return FailDelivery(TEXT("profile"));
    if(!Delivery.Warm){
        if(!bBench||Simulation.Present()!=9600)return FailDelivery(TEXT("opening"));
        Delivery.Frames.Reserve(DeliveryWindow>30.?131072:16384);
        Delivery.States=TEXT("event,seed,rule,tick,pop,lives,rng,world,tide,memory,rules,body,lights,blueprint,history,width,height,scale,tier,contextBytes,workingSet,privateBytes,ms\n");
        Delivery.Run=Simulation.Ledger.RunId();
        Delivery.Start=FrameStart;
        if(!DeliveryState(TEXT("start"),0.))return FailDelivery(TEXT("initial state"));
    }
}
ON_SCOPE_EXIT {
    if(!DeliveryProbe||Delivery.Done)return;
    if(Simulation.Ledger.RunId()!=Delivery.Run||Simulation.InPast()||!Simulation.Ledger.Complete()||
       Simulation.Frame.Tick!=Simulation.Present()||Simulation.Record().tick!=Simulation.Present()||
       bFreeze||Rate!=10.||RenderScale!=75||QualityTier!=2)return FailDelivery(TEXT("continuity"));
    if(Delivery.Warm<90){
        if(!bBench||Simulation.Present()!=9600)return FailDelivery(TEXT("warm clock"));
        ++Delivery.Warm;
        if(Delivery.Warm==89&&!DeliveryState(TEXT("warm"),1000.*(FrameStart-Delivery.Start)))
            return FailDelivery(TEXT("warm state"));
        if(Delivery.Warm==90){
            Delivery.Start=Delivery.Previous=FrameStart;
            live100_begin(Simulation.DeliverySource());
            bBench=false;
        }
        return;
    }
    const double Wall110=FrameStart-Delivery.Start;
    if(bBench||Delivery.Frames.Num()>=131072||Wall110>DeliveryWindow+30.)return FailDelivery(TEXT("window"));
    int32 Held110=0;
    for(const auto& Body110:Simulation.Frame.Bodies)Held110+=Body110.Holding>0;
    Delivery.Frames.Add(FDeliveryFrame{DeltaSeconds,Dt,SeaStep,FrameStart-Delivery.Previous,Simulation.Cursor(),
        Simulation.Frame.Tick,Simulation.Frame.Bodies.Num(),Held110,live100_rng(Simulation.DeliverySource()),live100_counts()});
    Delivery.Previous=FrameStart;
    Delivery.Seconds+=Dt;Delivery.Raw+=DeltaSeconds;
    if(Delivery.Seconds<DeliveryWindow||Delivery.Raw<DeliveryWindow||Wall110<DeliveryWindow)return;
    bBench=true;
    Delivery.Done=true;
    if(!DeliveryState(TEXT("finish"),1000.*Wall110))return FailDelivery(TEXT("final state"));
    FString Times110=TEXT("frame,raw,dt,step,wall,cursor,tick,pop,held,rng,steps,decisions,sequence\n");
    int32 Index110=0;
    for(const auto& R110:Delivery.Frames)
        Times110+=FString::Printf(TEXT("%d,%.12f,%.12f,%.12f,%.12f,%.12f,%d,%d,%d,%u,%u,%u,%u\n"),
            Index110++,R110.Raw,R110.Dt,R110.Step,R110.Wall,R110.Cursor,R110.Tick,R110.Population,R110.Held,R110.RNG,
            R110.Counts.ticks,R110.Counts.decisions,R110.Counts.sequence);
    if(!WriteDelivery(TEXT("LiveFrames.csv"),Times110)||!WriteDelivery(TEXT("LiveState.csv"),Delivery.States)||
       !WriteDelivery(TEXT("LiveDone.txt"),TEXT("LUMEN_FORMS_110")))return FailDelivery(TEXT("write trace"));
    FPlatformMisc::RequestExit(false);
};
