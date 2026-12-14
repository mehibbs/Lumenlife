// Included inside the scratch stage Tick. Index 0 is the first draw.
// Scope exit sees the tick actually rendered even on paused early returns.
const bool Profiling=bLiveTrial&&FParse::Param(FCommandLine::Get(),TEXT("LumeProbe"));
enum EView97 { Quiet,Busy,Normal,Triple,Fast,Wall,Dawn,OldSea,Family,Siblings,Light,Route,Timeline,
    LocalTrip,RecordedTrip,Faces,Done };
struct FFrame97 {
    double WallMs,GameMs,RenderMs,RhiMs,GpuMs,ClockMs,AudioMs;
};
struct FSession97 {
    TArray<FFrame97> Rows;
    FString Frames,Operations;
    int32 View=0,Index=0,Wait=0,StartTick=0;
    uint32 World=0,Tide=0,Memory=0;
    int32 Focus=0;
    double Cursor=0.,Mark=0.,ReadStart=0.,Delta=0.;
    FGuid Run;
};
static FSession97 P97;
static const TCHAR* const Names97[]={TEXT("quiet"),TEXT("busy"),TEXT("normal"),TEXT("triple"),TEXT("fast"),TEXT("wall"),
    TEXT("dawn"),TEXT("old"),TEXT("family"),TEXT("siblings"),TEXT("light"),
    TEXT("route"),TEXT("timeline"),TEXT("journeys"),TEXT("recording"),TEXT("faces")};
const bool Social97=FParse::Param(FCommandLine::Get(),TEXT("LumeSocial"));
const bool Smoke97=FParse::Param(FCommandLine::Get(),TEXT("LumeProbeSmoke"));
const int32 Warm97=Smoke97?12:P97.View<=OldSea?90:30;
const int32 Count97=Smoke97?20:P97.View<=Wall?720:P97.View==Dawn?1170:P97.View==OldSea?240:120;
const auto Now97=[](){return FPlatformTime::Seconds();};
double Clock97=0.,Audio97=0.;
bool Sample97=Profiling;
const auto Fail97=[&](const TCHAR* Message){
    Sample97=false;
    FFileHelper::SaveStringToFile(FString::Printf(TEXT("%d,%d,%s"),P97.View,P97.Index,Message),
        *FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Failure.txt")));
    FPlatformMisc::RequestExitWithStatus(false,8);
};
const auto Note97=[&](const TCHAR* Event,double Elapsed){
    const auto Stats=FPlatformMemory::GetStats();
    P97.Operations+=FString::Printf(TEXT("%d,%s,%u,%d,%u,%u,%u,%d,%llu,%llu,%llu,%llu,%llu,%.4f\n"),
        int32(Simulation.HasSocialMemory()),Event,Simulation.Frame.Seed,Simulation.Frame.Tick,Simulation.StateHash(),
        Simulation.TideHash(),Simulation.SocialHash(),Simulation.Ledger.Num(),
        uint64(Simulation.RewindBytes()),uint64(Simulation.PortraitBytes()),uint64(Simulation.Ledger.LedgerBytes()),
        uint64(Stats.UsedPhysical),uint64(Stats.UsedVirtual),Elapsed);
};
const auto Remember97=[&](){
    P97.World=Simulation.StateHash();P97.Tide=Simulation.TideHash();P97.Memory=Simulation.SocialHash();
    P97.Focus=Simulation.Frame.Focus;P97.Cursor=Simulation.Cursor();P97.Run=Simulation.Ledger.RunId();
};
const auto Same97=[&](){
    return P97.World==Simulation.StateHash()&&P97.Tide==Simulation.TideHash()&&P97.Memory==Simulation.SocialHash()
        &&P97.Focus==Simulation.Frame.Focus&&P97.Cursor==Simulation.Cursor();
};
if(Profiling){
    const int32 View=P97.View;
    if(View>=Done)return;
    if(!P97.Index&&!P97.Wait){
        P97.Rows.Reset(1170);
        P97.Delta=0.;
        bBench=true;
        if(View==Quiet){
            int32 W=0,H=0;Observer->GetViewportSize(W,H);
            if(W!=1920||H!=1080||!bAudio||bShowcase||bNative)return Fail97(TEXT("profile"));
            P97.Frames=TEXT("social,scene,seed,scale,first,last,world,tide,memory,seconds,delta,metric,n,mean,p50,p95,p99,above33\n");
            P97.Operations=TEXT("social,event,seed,tick,world,tide,memory,lives,ringBytes,portraitBytes,ledgerBytes,workingSet,privateBytes,ms\n");
        }
        if(View<=Wall){
            Visit((View==Quiet||View==Triple)?91932u:91638u,9600,false,true,Social97);
            Shot=0;Rate=View<=Busy?.25:View==Normal?1.:View==Triple?3.:10.;bPanel=true;bAutoCamera=true;bFreeze=false;
            bBench=View!=Wall;
        }else if(View==Dawn){
            BeginTide(true,709u);
        }else if(View==OldSea){
            EndTide(false);
            Visit(709u,0,false,true,Social97);
            Note97(TEXT("start"),0.);
            for(int32 Target:{9600,28800,115200}){
                double Mark97=Now97();
                Simulation.Seek(Target);Simulation.Render();
                if(!Simulation.Ledger.Complete()||Simulation.Frame.Tick!=Target)return Fail97(TEXT("long seek"));
                Note97(TEXT("seek"),(Now97()-Mark97)*1000.);
                if(Target==28800)continue;
                if(!Simulation.Frame.Bodies.IsEmpty())Choose(Simulation.Frame.Bodies[0].Id);
                Remember97();
                Mark97=Now97();
                const FString Path=Simulation.Export(false);
                const double Saved97=(Now97()-Mark97)*1000.;
                if(Path.IsEmpty())return Fail97(TEXT("save"));
                Note97(TEXT("save"),Saved97);
                const auto Library=Simulation.Library();
                const auto* Item=Library.FindByPredicate([&](const FSeaSave& Entry){return Path.EndsWith(Entry.Leaf);});
                if(!Item)return Fail97(TEXT("library"));
                Mark97=Now97();
                if(!Simulation.Restore(*Item))return Fail97(TEXT("load"));
                const double Restored97=(Now97()-Mark97)*1000.;
                if(!Same97()||!Simulation.Ledger.Complete())return Fail97(TEXT("round trip"));
                Note97(TEXT("restore"),Restored97);
            }
            // Force a fresh copy from the ring and verify each return.
            Landing=Simulation.Frame.FirstLanding;Hero=Simulation.Frame.Pioneer;
            Remember97();
            for(int32 Repeat=0;Repeat<9;Repeat++){
                const double Mark97=Now97();
                Simulation.Seek(115199);Simulation.Render();
                const double Took97=(Now97()-Mark97)*1000.;
                if(!Simulation.InPast()||Simulation.Frame.Tick!=115199)return Fail97(TEXT("rewind"));
                Note97(Repeat?TEXT("rewind"):TEXT("firstRewind"),Took97);
                Simulation.Seek(115200);Simulation.Render();
                if(!Same97()||P97.Run!=Simulation.Ledger.RunId())return Fail97(TEXT("return"));
            }
            Shot=0;Rate=10.;bPanel=true;bAutoCamera=true;bFreeze=false;
        }else if(View==Family){
            Visit(709u,9600,false,true,Social97);Shot=0;ExplorerZoom=2;
            if(!Social97)Choose(83);
            Remember97();
            const double Mark97=Now97();
            Act(EKeys::F5);
            if(!Exploring()||Explorer->Model->Zoom!=2)return Fail97(TEXT("family"));
            Note97(TEXT("family"),(Now97()-Mark97)*1000.);
        }else if(View==Siblings){
            auto& Model=*Explorer->Model;
            int32 Child=Social97?0:104;
            for(const auto& A:Model.Rows){
                if(Child)break;
                if(A.Parent&&Model.Rows.ContainsByPredicate([&](const FLifeRow& B){
                    return A.Parent==B.Parent&&A.Id!=B.Id;
                }))Child=A.Id;
            }
            if(!Child)return Fail97(TEXT("missing siblings"));
            Model.Select(Child);UpdateExplorer();
            const double Mark97=Now97();
            Model.Push();Model.State.bSiblings=true;Model.Refresh();UpdateExplorer();
            if(!Model.Siblings||Model.Siblings->Members.size()<2||Model.Zoom!=2)return Fail97(TEXT("siblings"));
            Note97(TEXT("siblings"),(Now97()-Mark97)*1000.);
        }else if(View==Light){
            Remember97();
            const double Mark97=Now97();
            Act(EKeys::F12);Act(EKeys::Seven);Act(EKeys::SpaceBar);
            if(!Learning()||LightSample!=1||!bCompareLight)return Fail97(TEXT("light"));
            Note97(TEXT("light"),(Now97()-Mark97)*1000.);
        }else if(View==Route){
            Visit(Social97?71028u:71003u,Social97?9720:12584,false,true,Social97);Shot=0;
            Remember97();
            P97.ReadStart=Now97();Act(EKeys::F7);
            if(!Mapping())return Fail97(TEXT("map"));
        }else if(View==Timeline){
            const double Mark97=Now97();
            Act(EKeys::R);
            const double Took97=(Now97()-Mark97)*1000.;
            if(!Places->History.Open||!Places->History.Complete)return Fail97(TEXT("timeline"));
            Note97(TEXT("history"),Took97);
        }else if(View==LocalTrip){
            Visit(Social97?71002u:71014u,23203,false,true,Social97);Shot=0;
            Remember97();
            P97.ReadStart=Now97();Act(EKeys::F7);
            if(!Mapping())return Fail97(TEXT("journey book"));
        }else if(View==RecordedTrip){
            P97.ReadStart=Now97();Act(EKeys::Tab);
            if(!District)return Fail97(TEXT("journey example"));
        }else if(View==Faces){
            Visit(709u,1744,false,true,true);Choose(1);Shot=0;
            Remember97();
            const double Mark97=Now97();
            Act(EKeys::F10);
            const double Took97=(Now97()-Mark97)*1000.;
            if(!Exploring()||!Explorer->Model->Social||Explorer->Model->Zoom!=2)return Fail97(TEXT("faces"));
            Note97(TEXT("memory"),Took97);
            const double Before97=Now97();
            Explorer->Model->Send(ELifeAction::History);UpdateExplorer();
            if(!Explorer->Model->Faces||!Explorer->Model->bHistory)return Fail97(TEXT("encounters"));
            Note97(TEXT("encounters"),(Now97()-Before97)*1000.);
        }
        ApplyQuality();
    }
    if(View==Route&&!P97.Index){
        if(Places->Reader->Failed||P97.Wait>900)return Fail97(TEXT("readback"));
        if(!Places->Reader->Book.Ready){
            ++P97.Wait;
            Sample97=false;
        }else{
            Note97(TEXT("map"),(Now97()-P97.ReadStart)*1000.);
            Act(EKeys::Q);Act(FWildlife::RowKey(0));
            if(!Places->Selection.Current(Places->Reader->Book))return Fail97(TEXT("selection"));
        }
    }
    if((View==LocalTrip||View==RecordedTrip)&&!P97.Index){
        if(!Mapping()||Places->Reader->Failed||P97.Wait>1200)return Fail97(TEXT("journey timeout"));
        if(!District&&Places->Reader->Book.Ready){
            if(View!=LocalTrip)return Fail97(TEXT("example failed"));
            Note97(TEXT("journeyBook"),(Now97()-P97.ReadStart)*1000.);
            P97.ReadStart=Now97();Act(EKeys::J);
            if(!District)return Fail97(TEXT("map unavailable"));
        }
        if(!District||!District->HasFrame()){
            ++P97.Wait;Sample97=false;
        }else{
            if(!District->HasTrip()||District->Location().Archived!=(View==RecordedTrip))
                return Fail97(TEXT("wrong journey"));
            if(View==RecordedTrip&&(District->Id()!=312||District->Tick()!=22286))
                return Fail97(TEXT("wrong traveller"));
            Note97(View==LocalTrip?TEXT("liveTrip"):TEXT("exampleTrip"),(Now97()-P97.ReadStart)*1000.);
            // Time play on the same recorded path, with 30 warm frames.
            // Report the paused host hashes separately from the traveller.
            if(View==RecordedTrip)Act(EKeys::SpaceBar);
        }
    }
    if(View<=Fast||View==OldSea){
        const double Mark97=Now97();
        Advance(1.f/60.f);
        Clock97=(Now97()-Mark97)*1000.;
    }
    if(View==Dawn)SampleTide(OpeningLength*FMath::Max(0,P97.Index-Warm97+1)/Count97);
}
ON_SCOPE_EXIT {
    if(!Sample97)return;
    const double Stop=Now97();
    ++P97.Index;
    if(P97.Index==Warm97)P97.StartTick=Simulation.Frame.Tick;
    if(P97.Index>Warm97){
        P97.Delta+=Dt;
        P97.Rows.Add(FFrame97{1000.*(Stop-P97.Mark),FPlatformTime::ToMilliseconds(GGameThreadTime),
            FPlatformTime::ToMilliseconds(GRenderThreadTime),FPlatformTime::ToMilliseconds(GRHIThreadTime),
            FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),Clock97,Audio97});
    }
    P97.Mark=Stop;
    if(P97.Rows.Num()!=Count97)return;
    double Seconds97=0.;
    for(const auto& Row:P97.Rows)Seconds97+=Row.WallMs*.001;
    const auto Stats=[&](const TCHAR* Metric,double FFrame97::*Member){
        TArray<double> Values;
        double Total=0.;int32 Slow=0;
        for(const auto& Row:P97.Rows){
            const double Value=Row.*Member;
            Values.Add(Value);Total+=Value;Slow+=Value>33.;
        }
        Values.Sort();
        P97.Frames+=FString::Printf(TEXT("%d,%s,%u,%d,%d,%d,%u,%u,%u,%.6f,%.6f,%s,%d,%.5f,%.5f,%.5f,%.5f,%d\n"),
            int32(Simulation.HasSocialMemory()),Names97[P97.View],Simulation.Frame.Seed,RenderScale,
            P97.StartTick,Simulation.Frame.Tick,Simulation.StateHash(),Simulation.TideHash(),Simulation.SocialHash(),
            Seconds97,P97.Delta,Metric,Count97,Total/Count97,Values[Count97/2],Values[Count97*95/100],Values[Count97*99/100],Slow);
    };
    Stats(TEXT("frame"),&FFrame97::WallMs);
    Stats(TEXT("game"),&FFrame97::GameMs);
    Stats(TEXT("render"),&FFrame97::RenderMs);
    Stats(TEXT("rhi"),&FFrame97::RhiMs);
    Stats(TEXT("gpu"),&FFrame97::GpuMs);
    Stats(TEXT("advance"),&FFrame97::ClockMs);
    Stats(TEXT("sound"),&FFrame97::AudioMs);
    if(P97.View==Wall&&FMath::Abs(Simulation.Frame.Tick-P97.StartTick-160.*P97.Delta)>1.01)
        return Fail97(TEXT("wall clock"));
    if(P97.View==Siblings||P97.View==Faces)CloseExplorer();
    if(P97.View==Light||P97.View==Timeline)Act(EKeys::Escape);
    if(P97.View==RecordedTrip){
        if(!District||!District->HasFrame()||District->Id()!=312||District->Tick()<=District->First())
            return Fail97(TEXT("recorded playback"));
        CloseDistrict();Act(EKeys::Escape);
    }
    if(P97.View>=Family&&(!Same97()||P97.Run!=Simulation.Ledger.RunId()))return Fail97(TEXT("observer state"));
    if(P97.View==OldSea)Note97(TEXT("afterLive"),0.);
    if(!FFileHelper::SaveStringToFile(P97.Frames,*FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Frames.csv")))||
       !FFileHelper::SaveStringToFile(P97.Operations,*FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Operations.csv"))))
        return Fail97(TEXT("write"));
    P97.Index=0;P97.Wait=0;
    ++P97.View;
    if(P97.View==Done||(!Social97&&P97.View==Faces))FPlatformMisc::RequestExit(false);
};
