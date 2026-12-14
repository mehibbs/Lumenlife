// Scratch ALumeStage::Tick, immediately after the normal Dt clamp.
// Keep the 90 warm draws at the chosen start, then leave benchmark mode.
// The regular Tick path below advances the live clock using the real Dt.
const bool LiveProbe100=FParse::Param(FCommandLine::Get(),TEXT("LumeLiveCheck"));
struct FLiveRow100 {
    double Raw,Dt,Step,Wall,Cursor;
    int32 Tick,Population,Held;
    uint32 RNG;
    Live100Counts Counts;
};
struct FLiveRun100 {
    TArray<FLiveRow100> Rows;
    FString States;
    int32 Warm=0;
    double Start=0.,Previous=0.,Seconds=0.,Raw=0.;
    FGuid Run;
    bool Done=false;
};
static FLiveRun100 Probe100;
const double Enter100=FrameStart;
const auto File100=[](const TCHAR* Name){return FPaths::Combine(FPaths::ProjectSavedDir(),Name);};
const auto Fail100=[&](const TCHAR* Message){
    Probe100.Done=true;
    FFileHelper::SaveStringToFile(Message,*File100(TEXT("LiveFailure.txt")));
    FPlatformMisc::RequestExitWithStatus(false,8);
};
const auto Write100=[&](const TCHAR* Name,const FString& Data){
    return FFileHelper::SaveStringToFile(Data,*File100(Name),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
};
const auto State100=[&](const TCHAR* Operation,double Milliseconds){
    LLShoreHashes Extra{};
    if(!Simulation.ShoreHashes(Extra)||!Simulation.Ledger.Complete()||
       Simulation.Record().tick!=Simulation.Frame.Tick||Simulation.Sample().tick!=Simulation.Frame.Tick)return false;
    const auto Stats=FPlatformMemory::GetStats();
    Probe100.States+=FString::Printf(TEXT("%s,%u,%u,%d,%d,%d,%u,%u,%u,%u,%u,%u,%u,%u,%llu,%llu,%llu,%u,%u,%llu,%llu,%.6f\n"),
        Operation,Simulation.Frame.Seed,Simulation.Frame.Rules,Simulation.Frame.Tick,Simulation.Sample().count,
        Simulation.Record().serial,live100_rng(Simulation.ProbeSource100()),Simulation.StateHash(),Simulation.TideHash(),
        Simulation.SocialHash(),Extra.rules,Extra.body,Extra.lights,live100_history(&Simulation.Record()),
        uint64(Simulation.ProbeRewind100()),uint64(Simulation.Ledger.ProbeBytes100()),uint64(Simulation.ProbePortraits100()),
        ll_size(),uint32(sizeof(FLifeRow)),uint64(Stats.UsedPhysical),uint64(Stats.UsedVirtual),Milliseconds);
    return true;
};
const auto Finish100=[&](){
    Probe100.Done=true;
    if(!Write100(TEXT("LiveState.csv"),Probe100.States)||!Write100(TEXT("LiveDone.txt"),TEXT("LUMEN_LIVE_100")))
        return Fail100(TEXT("write state"));
    FPlatformMisc::RequestExit(false);
};
if(LiveProbe100){
    if(Probe100.Done)return;
    if(!bLiveTrial||bProof||bWalkthrough||bFreeze||bAudio||bNative||bShowcase||Rate!=10.||
       !Simulation.Frame.bWild||RenderScale!=75||QualityTier!=2||Simulation.InPast()||Simulation.Review||
       !Simulation.Ledger.Complete()||Simulation.Frame.Tick!=Simulation.Present())return Fail100(TEXT("live profile"));
    if(Probe100.Warm==0){
        int32 Width100=0,Height100=0;
        Observer->GetViewportSize(Width100,Height100);
        if(Width100!=1920||Height100!=1080||!FParse::Param(FCommandLine::Get(),TEXT("LumeBench")))
            return Fail100(TEXT("viewport or profile"));
        Probe100.Rows.Reserve(8192);
        Probe100.States=TEXT("event,seed,rule,tick,pop,lives,rng,world,tide,memory,rules,body,lights,history,ringBytes,ledgerBytes,portraitBytes,contextBytes,rowBytes,workingSet,privateBytes,ms\n");
        Probe100.Run=Simulation.Ledger.RunId();
        Probe100.Start=Enter100;
        if(!State100(TEXT("start"),0.))return Fail100(TEXT("initial state"));
    }
    if(Probe100.Warm==90&&FParse::Param(FCommandLine::Get(),TEXT("LumeReadback100"))){
        // A separate process and user directory. No operation enters live intervals.
        const auto Time100=[](){return FPlatformTime::Seconds();};
        const auto Cost100=[&](double Mark100){return (Time100()-Mark100)*1000.;};
        if(Simulation.Frame.Seed!=709u||Simulation.Present()!=9600)return Fail100(TEXT("readback start"));
        for(int32 Target100:{9600,115200}){
            if(Target100!=9600){
                const double StartSeek100=Time100();
                Simulation.Seek(Target100);Simulation.Render();
                if(!State100(TEXT("seek"),Cost100(StartSeek100)))return Fail100(TEXT("seek"));
            }
            if(!Simulation.Frame.Bodies.IsEmpty())Simulation.Frame.Focus=Simulation.Frame.Bodies[0].Id;
            const int32 Subject100=Simulation.Frame.Focus;
            const FGuid Before100=Simulation.Ledger.RunId();
            const double StartSave100=Time100();
            const FString Path100=Simulation.Export(false);
            if(!Path100.Contains(TEXT("ProofWorlds112"))||!State100(TEXT("save"),Cost100(StartSave100)))
                return Fail100(TEXT("isolated save"));
            const auto Library100=Simulation.Library();
            const auto* Item100=Library100.FindByPredicate([&](const FSeaSave& Row){return Path100.EndsWith(Row.Leaf);});
            if(!Item100||Item100->bAuto||Item100->Rules!=Simulation.Frame.Rules)return Fail100(TEXT("library"));
            const double StartRestore100=Time100();
            if(!Simulation.Restore(*Item100)||!State100(TEXT("restore"),Cost100(StartRestore100))||
               Simulation.Present()!=Target100||Simulation.Frame.Focus!=Subject100||Simulation.Ledger.RunId()==Before100)
                return Fail100(TEXT("restore"));
        }
        const auto Restored100=Simulation.Ledger.RunId();
        for(int32 Repeat100=0;Repeat100<9;++Repeat100){
            const double StartRewind100=Time100();
            Simulation.Seek(115199);Simulation.Render();
            if(!State100(Repeat100?TEXT("rewind"):TEXT("firstRewind"),Cost100(StartRewind100))||
               !Simulation.InPast()||Simulation.Present()!=115200)return Fail100(TEXT("rewind"));
            const double StartReturn100=Time100();
            Simulation.Seek(115200);Simulation.Render();
            if(!State100(TEXT("return"),Cost100(StartReturn100))||Simulation.InPast()||
               Simulation.Ledger.RunId()!=Restored100)return Fail100(TEXT("return"));
        }
        if(Simulation.IsWorkingShore()){
            TArray<uint8> Read100;
            const double StartCopy100=Time100();
            if(!Simulation.CopyShoreAt(115199,Read100))return Fail100(TEXT("copy"));
            const double CopyCost100=Cost100(StartCopy100);
            ll_step(Read100.GetData(),1);
            if(FMemory::Memcmp(Read100.GetData(),Simulation.ProbeSource100(),ll_size())||
               !State100(TEXT("copy159"),CopyCost100))return Fail100(TEXT("private replay"));
        }
        const double StartContinue100=Time100();
        Simulation.Seek(116080);Simulation.Render();
        if(!State100(TEXT("continue"),Cost100(StartContinue100)))return Fail100(TEXT("continue"));
        return Finish100();
    }
}
ON_SCOPE_EXIT {
    if(!LiveProbe100||Probe100.Done)return;
    if(Probe100.Warm<90){
        ++Probe100.Warm;
        // Finish the initial hash read before the first wall-clock boundary.
        if(Probe100.Warm==89&&!State100(TEXT("warm"),1000.*(Enter100-Probe100.Start)))return Fail100(TEXT("warm"));
        if(Probe100.Warm==90){
            Probe100.Start=Probe100.Previous=Enter100;
            if(!FParse::Param(FCommandLine::Get(),TEXT("LumeReadback100"))){
                live100_begin(Simulation.ProbeSource100());
                bBench=false;
            }
        }
        return;
    }
    if(bBench||bFreeze||Simulation.InPast()||Simulation.Ledger.RunId()!=Probe100.Run||
       Simulation.Frame.Tick!=Simulation.Present()||Simulation.Record().tick!=Simulation.Frame.Tick||
       Probe100.Rows.Num()>=8192||Enter100-Probe100.Start>45.)return Fail100(TEXT("live continuity"));
    int32 Held100=0;
    for(const auto& Body100:Simulation.Frame.Bodies)Held100+=Body100.Holding>0;
    Probe100.Rows.Add(FLiveRow100{DeltaSeconds,Dt,SeaStep,Enter100-Probe100.Previous,Simulation.Cursor(),
        Simulation.Frame.Tick,Simulation.Frame.Bodies.Num(),Held100,live100_rng(Simulation.ProbeSource100()),live100_counts()});
    Probe100.Previous=Enter100;
    Probe100.Seconds+=Dt;Probe100.Raw+=DeltaSeconds;
    if(Probe100.Seconds<30.||Probe100.Raw<30.||Enter100-Probe100.Start<30.)return;
    bBench=true;
    if(!State100(TEXT("finish"),1000.*(Enter100-Probe100.Start)))return Fail100(TEXT("end state"));
    FString Times100=TEXT("frame,raw,dt,step,wall,cursor,tick,pop,held,rng,steps,decisions,sequence\n");
    int32 Index100=0;
    for(const auto& R100:Probe100.Rows)
        Times100+=FString::Printf(TEXT("%d,%.12f,%.12f,%.12f,%.12f,%.12f,%d,%d,%d,%u,%u,%u,%u\n"),
            Index100++,R100.Raw,R100.Dt,R100.Step,R100.Wall,R100.Cursor,R100.Tick,R100.Population,R100.Held,R100.RNG,
            R100.Counts.ticks,R100.Counts.decisions,R100.Counts.sequence);
    if(!Write100(TEXT("LiveFrames.csv"),Times100))return Fail100(TEXT("write trace"));
    Finish100();
};
