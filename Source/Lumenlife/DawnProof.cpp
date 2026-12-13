// Exercise the opening on the live wild simulation. Only the elapsed time
// between observations is synthetic. Advance and Act are the player's paths.
#include "Landfall.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

void ALumeStage::DawnTest()
{
    if(FScreenshotRequest::IsScreenshotRequested()){Draws=0;return;}
    const FString Dir=FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Dawn")));
    const auto Fail=[&](const TCHAR* Reason){
        const FString Message=FString::Printf(TEXT("LUMEN_DAWN_FAILED frame=%d %s"),Capture,Reason);
        UE_LOG(LogTemp,Error,TEXT("%s"),*Message);
        FFileHelper::SaveStringToFile(Message,*FPaths::Combine(Dir,TEXT("Failure.txt")));
        FPlatformMisc::RequestExitWithStatus(false,8);
    };
    struct FShot { double Second; bool Clean=false,Paused=false; };
    static constexpr FShot Shots[]={
        {.8},{2.7},{2.7,true},{4.82},{6.4},{8.3},{8.3,true},{9.5},{10.4},{11.5},
        {12.75},{14.8},{14.8,true},{14.8,false,true},{16.35},{18.5},{18.5,true},{19.7},{22.1},{23.7},{24.},{25.5}
    };
    const FLumeFrame& F=Simulation.Frame;
    static uint32 Seed=0,World=0,Tide=0;
    static int32 Founder=0,Focus=0,Decisions=0;
    const auto Live=[&](){
        return Genesis<0.&&Film<0.&&AgeFilm<0.&&!bFreeze&&!Simulation.InPast()&&F.bWild&&F.Seed==Seed&&
            F.Tick==277&&FMath::Abs(Simulation.Cursor()-277.2)<.0001&&F.Get(F.Focus);
    };
    if(Capture==UE_ARRAY_COUNT(Shots)){
        if(Hits.IsEmpty()||F.Tick!=301||bFreeze||Simulation.InPast())return Fail(TEXT("missing live controls or clock"));
        const uint32 LaterWorld=Simulation.StateHash(),LaterTide=Simulation.TideHash();
        // Enter at the first frame, then Escape from a paused neural view.
        for(const FKey& Key:{EKeys::Enter,EKeys::Escape}){
            BeginTide(true,Seed);
            if(F.Focus!=Founder||Genesis!=0.)return Fail(TEXT("restart changed the opening"));
            if(Key==EKeys::Escape){
                for(int32 I=0;I<60;++I)Advance(.25f);
                Act(EKeys::SpaceBar);
                if(!bFreeze||Genesis!=15.)return Fail(TEXT("pause before skip"));
            }
            Act(Key);
            if(!Live()||F.Focus!=Focus||Simulation.StateHash()!=World||Simulation.TideHash()!=Tide)
                return Fail(TEXT("skip and natural handoff differ"));
            for(int32 I=0;I<6;++I)Advance(.25f);
            if(F.Tick!=301||Simulation.StateHash()!=LaterWorld||Simulation.TideHash()!=LaterTide)
                return Fail(TEXT("live continuation after skip diverged"));
        }
        const FString Report=FString::Printf(TEXT("LUMEN_DAWN_DONE seed=%u focus=%d decisions=%d tick=277 world=%u tide=%u frames=%d"),
            Seed,Focus,Decisions,World,Tide,Capture);
        if(!FFileHelper::SaveStringToFile(Report,*FPaths::Combine(Dir,TEXT("Verified.txt"))))return Fail(TEXT("write verification record"));
        UE_LOG(LogTemp,Display,TEXT("%s"),*Report);
        FPlatformMisc::RequestExit(false);
        return;
    }

    const FShot& View=Shots[Capture];
    const double T=View.Second;
    if(Draws==1){
        if(Capture==0){
            if(!IFileManager::Get().MakeDirectory(*Dir,true))return Fail(TEXT("create capture directory"));
            Seed=F.Seed;Founder=F.Focus;
            if(Genesis!=0.||F.Tick!=0||!F.bWild||F.Bodies.Num()!=30||!F.Get(Founder)||bHiddenUI||bFreeze)
                return Fail(TEXT("expected the wild opening at launch"));
        }
        if(bFreeze&&!View.Paused)Act(EKeys::SpaceBar);
        if(bFreeze)return Fail(TEXT("resume"));
        if(bHiddenUI!=View.Clean)Act(EKeys::H);
        if(bHiddenUI!=View.Clean)return Fail(TEXT("hide or restore the opening art"));
        if(T<24.){
            for(int32 I=0;I<80&&Genesis>=0.&&Genesis<T-.000001;++I)Advance(float(FMath::Min(.125,T-Genesis)));
            if(FMath::Abs(Genesis-T)>.00001||!F.bWild||F.Seed!=Seed||!F.Get(F.Focus)||Simulation.InPast())
                return Fail(TEXT("film clock or subject"));
            if(View.Paused){
                const double FilmTime=Genesis,Cursor=Simulation.Cursor();
                const uint32 Before=Simulation.StateHash(),Ecology=Simulation.TideHash();
                Act(EKeys::SpaceBar);Advance(.25f);
                if(!bFreeze||Genesis!=FilmTime||Simulation.Cursor()!=Cursor||Simulation.StateHash()!=Before||Simulation.TideHash()!=Ecology)
                    return Fail(TEXT("pause moved the camera clock or the sea"));
            }
            if(T>=12.75&&T<=19.7){
                const FLumeBody& B=*F.Get(F.Focus);
                LLMind Mind;
                if(!Simulation.Mind(B.Id,Mind)||Mind.tick>F.Tick||Mind.tick<=F.Tick-6||!FMath::IsFinite(Mind.error)||!FMath::IsFinite(Mind.change))
                    return Fail(TEXT("missing neural decision"));
                const LLPicture& Picture=Simulation.Sample();
                const LLActor* Source=nullptr;
                for(int32 I=0;I<Picture.count;++I)if(Picture.actors[I].id==B.Id)Source=&Picture.actors[I];
                float Activity=0.f;
                for(float Value:B.Memory)Activity+=FMath::Abs(Value);
                if(!Source||B.Decisions<=0||B.Decisions!=Source->decisions||!(Activity>0.f)||
                    FMemory::Memcmp(B.Memory,Source->memory,sizeof B.Memory)||FMemory::Memcmp(B.Motor,Source->motor,sizeof B.Motor))
                    return Fail(TEXT("visible neural state differs from the animal"));
            }
        }else if(T==24.){
            // From 23.70s a slow frame crosses 24s between ticks. Overshooting
            // and then seeking back would accidentally leave the viewer in replay.
            Advance(.25f);Advance(.125f);
            if(!Live())return Fail(TEXT("natural handoff left the live world"));
            Focus=F.Focus;Decisions=F.Get(Focus)->Decisions;
            World=Simulation.StateHash();Tide=Simulation.TideHash();
            if(Seed==709u&&(Founder!=7||Focus!=7||Decisions!=46||World!=15181611u||Tide!=2013595611u))
                return Fail(TEXT("Sea 709 diverged from the native simulation"));
        }else{
            for(int32 I=0;I<6;++I){
                Advance(.25f);
                DisplayGain=FMath::Min(1.f,DisplayGain+.25f*.81f);
                ObserveOcean(.25f);
            }
        }
        bCut=true;
    }
    if(Draws<(Capture==0?72:View.Clean?4:18))return;
    if(T>=11.5&&T<=23.7){
        const FLumeBody& B=*F.Get(F.Focus);
        FVector2D Centre;
        int32 Width=0,Height=0;
        Observer->GetViewportSize(Width,Height);
        if(!Observer->ProjectWorldLocationToScreen(B.Position+FVector::UpVector*(B.Radius*.42f),Centre)||
            Centre.X<Width*.1||Centre.X>Width*.9||Centre.Y<Height*.1||Centre.Y>Height*.9)
            return Fail(TEXT("subject left the frame"));
    }
    const FString Leaf=FString::Printf(TEXT("%05.2f%s.png"),T,View.Clean?TEXT("-clean"):View.Paused?TEXT("-paused"):TEXT(""));
    FScreenshotRequest::RequestScreenshot(FPaths::Combine(Dir,Leaf),false,false);
    ++Capture;Draws=0;
}
