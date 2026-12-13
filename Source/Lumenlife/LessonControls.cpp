#include "Landfall.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"

void ALumeStage::LessonInput(FKey Button)
{
    auto Key=[&](FKey K){return Button.IsValid()?K==Button:Observer->WasInputKeyJustPressed(K);};
    FLessonClip& C=*Simulation.Review;
    LL6Key E=C.Key();
    if(Key(EKeys::Escape)||Key(EKeys::Z)||Key(EKeys::End)||Key(EKeys::Q)||Key(EKeys::E)){
        const int32 Follow=Key(EKeys::Q)?E.pupil:Key(EKeys::E)?E.teacher:0;
        const bool Live=Key(EKeys::End);
        Simulation.LeaveFootage();Simulation.Review.Reset();bFreeze=bReviewPaused;Sound();Idle=0;
        if(Live)SeekForViewer(Simulation.Present(),true);
        if(Follow){
            if(E.tick>=Simulation.Oldest())SeekForViewer(E.tick,false);
            if(Simulation.Frame.Get(Follow)){
                Choose(Follow);Shot=0;bPanel=true;bJournal=bFamily=bWorks=false;
                bFreeze=true;Sound();
            }else Note(TEXT("This Lume is outside the available 3D history."));
        }
        return;
    }
    if(Key(EKeys::Tab)||Key(EKeys::BackSpace)){
        Simulation.LeaveFootage();
        const int32 Offset=Key(EKeys::Tab)?1:-1;
        LessonNote.Reset();
        if(!Simulation.StartReview(0,false,Offset))LessonNote=TEXT("This recording has expired.");
        return;
    }
    if(!C.Ready())return;
    if(Key(EKeys::V)){
        if(C.Cinema){Simulation.LeaveFootage();C.Playing=false;}
        else{C.Cinema=true;C.Position=C.Start;C.Playing=true;}
        bCut=true;return;
    }
    if(C.Cinema&&(Key(EKeys::S)||Key(EKeys::P)))return;
    if(Key(EKeys::P)){
        const bool Pinned=Simulation.IsPinned(E.sequence);
        if(!Simulation.TogglePin(E))LessonNote=TEXT("Four pins in use. Unpin a lesson to keep another.");
        else LessonNote=Pinned?TEXT("Pin removed."):TEXT("Pinned beyond rewind. Press S to save this world.");
    }
    if(Key(EKeys::S)){
        LessonNote=Simulation.Export().IsEmpty()?TEXT("Save failed."):Simulation.CanResume()?
            TEXT("World and pinned lessons saved."):TEXT("Archive only. This world is over seven days old.");
    }
    if(Key(EKeys::X)){
        C.Compare=!C.Compare;
        if(C.Cinema){C.Position=C.Start;C.Playing=true;bCut=true;}
    }
    if(Key(EKeys::R)){C.Position=C.Start;C.Playing=true;}
    if(Key(EKeys::SpaceBar)){
        if(C.AtTick()>=C.End)C.Position=C.Start;
        C.Playing=!C.Playing;
    }
    auto Jump=[&](int32 Tick){
        C.Position=FMath::Clamp(Tick,C.Start,C.End);C.Playing=false;
        if(Tick>C.End)LessonNote=TEXT("Recording ends here. Let live time pass to see more.");
        else LessonNote.Reset();
    };
    if(Key(EKeys::One))Jump(E.tick);
    if(Key(EKeys::Two))Jump(E.tick+48);
    if(Key(EKeys::Three))Jump(E.tick+192);
    if(Key(EKeys::Four))Jump(E.tick+960);
    if(Key(EKeys::Left))Jump(C.AtTick()-1);
    if(Key(EKeys::Right))Jump(C.AtTick()+1);
}

void ALumeStage::LessonTest()
{
    if(FScreenshotRequest::IsScreenshotRequested()||Draws<42)return;
    if(Simulation.Review&&!Simulation.Review->Ready()&&!Simulation.Review->Failed)return;
    if(++NextCapture<5.)return;
    NextCapture=0.;
    auto Test=[&](bool OK,const TCHAR* Message){
        if(!OK){
            UE_LOG(LogTemp,Error,TEXT("LUMEN_LESSON_FAILED %s"),Message);
            FPlatformMisc::RequestExitWithStatus(false,6);
        }
        return OK;
    };
    auto Snap=[&](const TCHAR* File){
        const FString Folder=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Lessons"));
        IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::Combine(Folder,FString(File)+TEXT(".png"))),false,false);
    };
    if(Simulation.Review&&!Test(!Simulation.Review->Failed,TEXT("verification")))return;
    switch(Capture++){
    case 0:{
        if(!Test(Simulation.Review&&Simulation.Review->Key().tick==6070,TEXT("lesson identity")))return;
        const auto& C=*Simulation.Review;
        if(!Test(C.FirstMove==6070&&C.FirstSplit==6396&&C.Moment(0,6178).teacherDeath==6178&&
            C.Moment(0,6262).food==45&&C.Moment(1,6262).food==30,TEXT("native results")))return;
        Snap(TEXT("01-encounter"));break;
    }
    case 1:{
        bool Clicked=false;
        for(const auto& Hit:Hits)if(Hit.Key==EKeys::X){
            const FVector2D Center=Hit.Area.GetCenter();
            Clicked=PickAction(Center.X,Center.Y)==EKeys::X;break;
        }
        if(!Test(Clicked,TEXT("button hit test")))return;
        Act(EKeys::X);Snap(TEXT("02-choice"));break;
    }
    case 2:Act(EKeys::Three);Snap(TEXT("03-after"));break;
    case 3:Act(EKeys::Four);Snap(TEXT("04-minute"));break;
    case 4:Act(EKeys::P);Act(EKeys::Tab);break;
    case 5:Act(EKeys::BackSpace);break;
    case 6:{
        if(!Test(Simulation.Review->Key().tick==6070,TEXT("selection")))return;
        const uint32 Digest=Simulation.StateHash();
        Act(EKeys::R);Simulation.DevelopReview(.1f);
        Act(EKeys::Escape);
        if(!Test(!Simulation.Review&&Simulation.StateHash()==Digest&&Simulation.Present()==7030&&
                 Simulation.Frame.Focus==61&&!bFreeze,TEXT("return to live")))return;
        Act(EKeys::G);Snap(TEXT("05-journal"));break;
    }
    case 7:Act(EKeys::G);SeekForViewer(6069,false);Act(EKeys::Z);break;
    case 8:
        if(Simulation.Review){
            for(const auto& Key:Simulation.Review->Choices)if(!Test(Key.tick<=6069,TEXT("future fact")))return;
            Act(EKeys::Escape);
        }
        SeekForViewer(7030,true);Simulation.Seek(11520);Simulation.Render();
        if(!Test(Simulation.StateHash()==1634034152u,TEXT("continuation")))return;
        Act(EKeys::S);break;
    case 9:
        Visit(101,1,false);Act(EKeys::Z);
        if(!Test(!Simulation.Review,TEXT("quiet fallback")))return;
        Snap(TEXT("06-quiet"));break;
    case 10:
        Act(EKeys::L);
        if(!Test(Simulation.StateHash()==1634034152u&&Simulation.IsPinned(394)&&Simulation.Oldest()>6070,TEXT("restored pin")))return;
        Act(EKeys::G);Act(EKeys::Z);break;
    case 11:
        if(!Test(Simulation.Review&&Simulation.Review->Key().sequence==394,TEXT("expired replay")))return;
        Act(EKeys::X);Act(EKeys::Three);Snap(TEXT("07-pin"));break;
    case 12:Act(EKeys::X);Act(EKeys::V);Act(EKeys::One);break;
    case 13:
        if(!Test(Simulation.Review->Showing==0&&Simulation.Frame.Tick==6070,TEXT("original shot")))return;
        Snap(TEXT("08-original"));break;
    case 14:Act(EKeys::X);Act(EKeys::One);break;
    case 15:
        if(!Test(Simulation.Review->Showing==1&&Simulation.Frame.Tick==6070,TEXT("copy shot")))return;
        Snap(TEXT("09-copy"));break;
    case 16:Act(EKeys::Three);break;
    case 17:Snap(TEXT("10-immersive"));break;
    case 18:{
        Act(EKeys::Escape);
        if(!Test(Simulation.Frame.Tick==11520&&Simulation.StateHash()==1634034152u,TEXT("film return")))return;
        FLumeClock Oracle;Oracle.Reset(306);Oracle.Seek(11840);Oracle.Render();
        Simulation.Seek(11840);Simulation.Render();
        if(!Test(Oracle.StateHash()==Simulation.StateHash()&&!FMemory::Memcmp(&Oracle.Record(),&Simulation.Record(),sizeof(LLHistory)),TEXT("resumed history")))return;
        UE_LOG(LogTemp,Display,TEXT("LUMEN_LESSON_DONE tick=%d hash=%u"),Simulation.Present(),Simulation.StateHash());
        FPlatformMisc::RequestExit(false);break;
    }
    }
}
