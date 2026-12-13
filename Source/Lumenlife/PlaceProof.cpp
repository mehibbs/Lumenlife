#include "Landfall.h"
#include "PlaceView.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Real keyboard dispatch and HUD hit rectangles. Only this proof sets up
// example worlds. The displayed routes always come from ordinary readback.
void ALumeStage::PlaceTest()
{
    const FString Folder=FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Places")));
    const auto Fail=[&](const TCHAR* Reason){
        const FString Text=FString::Printf(TEXT("Places step %d failed at tick %d / %s"),Capture,Simulation.Frame.Tick,Reason);
        FFileHelper::SaveStringToFile(Text,*FPaths::Combine(Folder,TEXT("Failure.txt")));
        UE_LOG(LogTemp,Error,TEXT("%s"),*Text);
        FPlatformMisc::RequestExitWithStatus(false,8);
    };
    if(FScreenshotRequest::IsScreenshotRequested()){Draws=0;return;}
    if(Draws<(Capture?5:50))return;
    if(Mapping()){
        if(Places->Reader->Failed||Draws>800)return Fail(TEXT("readback"));
        if(!Places->Reader->Book.Ready)return;
    }
    const auto Hit=[&](FKey Key){
        for(const FObserverHit& H:Hits)if(H.Key==Key){
            const FVector2D Centre=H.Area.GetCenter();
            if(PickAction(Centre.X,Centre.Y)==Key)return true;
        }
        return false;
    };
    // Allow the first draw with the completed map to replace the progress bar.
    if(Mapping()&&!Hit(EKeys::Q))return;
    Draws=0;
    const auto Click=[&](FKey Key){
        if(!Hit(Key))return false;
        Act(Key);return true;
    };
    const auto Snap=[&](const TCHAR* Name){
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(Folder,FString(Name)+TEXT(".png")),false,false);
    };
    static FGuid Run;
    static int32 Focus=0,Live=0;
    static uint32 World=0,Tide=0,Memory=0;
    static double Cursor=0,Speed=0;
    static bool Paused=false,Silent=false,Calm=false;
    const auto Start=[&](){
        Run=Simulation.Ledger.RunId();Focus=Simulation.Frame.Focus;Live=Simulation.Present();
        World=Simulation.StateHash();Tide=Simulation.TideHash();Memory=Simulation.SocialHash();
        Cursor=Simulation.Cursor();Speed=Rate;Paused=bFreeze;Silent=bSilent;Calm=bCalm;
        Act(EKeys::F7);
        return Mapping()&&bFreeze;
    };
    const auto Same=[&](){
        return Run==Simulation.Ledger.RunId()&&Focus==Simulation.Frame.Focus&&Live==Simulation.Present()&&
            Cursor==Simulation.Cursor()&&Speed==Rate&&Silent==bSilent&&Calm==bCalm&&
            World==Simulation.StateHash()&&Tide==Simulation.TideHash()&&Memory==Simulation.SocialHash();
    };
    const auto Close=[&](){
        if(!Click(EKeys::Escape))return false;
        return !Mapping()&&bFreeze==Paused&&Same();
    };
    const auto Select=[&](int32 Tab,int32 Id,int32 Tick){
        if(!Mapping())return false;
        const FKey Key[]={EKeys::Q,EKeys::W,EKeys::E};
        if(!Click(Key[Tab]))return false;
        const auto& B=Places->Reader->Book;
        const auto& V=Places->Selection;
        int32 Row=0;
        for(int32 N:B.Pages[Tab]){
            const auto& Site=B.Sites[N];
            for(int32 I=0;I<int32(Site.Uses.size());I++){
                if(Site.Uses[I].Id!=Id||Site.Uses[I].Tick!=Tick)continue;
                for(int32 P=0;P<Row/V.Rows;P++)Act(EKeys::PageDown);
                Act(FWildlife::RowKey(Row%V.Rows));
                if(V.Current(B)!=&Site)return false;
                for(int32 J=0;J<int32(Site.Uses.size())&&V.Visit!=I;J++)Act(EKeys::Right);
                return V.Visit==I;
            }
            ++Row;
        }
        return false;
    };
    if(Mapping()){
        if(!Hit(EKeys::Escape)||Hit(EKeys::Home)||Hit(EKeys::F5)||Hit(EKeys::F12))return Fail(TEXT("hit list"));
        for(FKey Key:{EKeys::N,EKeys::F10,EKeys::F5,EKeys::F12,EKeys::H,EKeys::M,EKeys::S,
                      EKeys::Home,EKeys::Z,EKeys::End,EKeys::SpaceBar,EKeys::F9})Act(Key);
        if(!Same()||!Mapping()||!bFreeze||bLibrary||bHiddenUI||bMixOpen||Learning()||Exploring()||Simulation.Review)
            return Fail(TEXT("input leak"));
    }
#include "PlaceHistoryProof.inl"
    switch(Capture++){
    case 0:
        IFileManager::Get().MakeDirectory(*Folder,true);
        if(!Hit(EKeys::F7)||!Start()||Paused||Speed!=10.||World!=953881427u||Tide!=871796518u||Memory!=75939213u)
            return Fail(TEXT("open from fast play"));
        Act(EKeys::Escape);
        if(Mapping()||bFreeze||!Same()||!Start())return Fail(TEXT("cancel readback"));
        break;
    case 1:
        if(!Select(0,89,8290)||Places->Selection.Trip.Left!=8322||Places->Selection.Trip.Out!=8394||
            Places->Selection.Trip.End!=8608||Places->Selection.Trip.EmptyTicks!=1084||!Places->Selection.Trip.Presence.back()||
            FMath::Abs(Places->Selection.Trip.Distance-444.846192)>.001)return Fail(TEXT("Perry"));
        Snap(TEXT("Perry"));break;
    case 2:
        if(!Click(EKeys::Right)||Places->Selection.Trip.End!=9720||!Same())return Fail(TEXT("after return"));
        Snap(TEXT("Empty"));break;
    case 3:
        if(!Click(EKeys::Left)||!Click(EKeys::PageDown)||!Click(EKeys::PageUp)||!Close())return Fail(TEXT("browse or close"));
        bFreeze=true;SeekForViewer(8607.,false);
        if(!Start())return Fail(TEXT("open in past"));
        break;
    case 4:
        if(!Select(0,89,8290)||Places->Selection.Trip.End!=8607||
           Places->Selection.Current(Places->Reader->Book)->Uses[Places->Selection.Visit].Next>=0)
            return Fail(TEXT("future return"));
        Snap(TEXT("Before"));break;
    case 5:
        if(!Close()||!bFreeze||!Simulation.InPast())return Fail(TEXT("return to past"));
        SeekForViewer(8608.,false);
        if(!Start())return Fail(TEXT("open at return"));
        break;
    case 6:
        if(!Select(0,89,8290)||Places->Selection.Trip.End!=8608||Places->Selection.Trip.EmptyTicks!=244)
            return Fail(TEXT("return without future gap"));
        Snap(TEXT("Return"));break;
    case 7:
        if(!Close())return Fail(TEXT("close at return"));
        SeekForViewer(Simulation.Present(),true);
        if(Simulation.StateHash()!=953881427u||Simulation.SocialHash()!=75939213u)return Fail(TEXT("restore live"));
        Visit(71003,12584,false,true);Shot=0;
        if(!Start())return Fail(TEXT("ordinary"));
        break;
    case 8:
        if(!Select(0,105,10375)||Places->Selection.Trip.Out||Places->Selection.Trip.End!=11899||
            FMath::Abs(Places->Selection.Trip.Distance-1297.06993)>.001)return Fail(TEXT("Finn"));
        Snap(TEXT("Finn"));break;
    case 9:
        if(!Close())return Fail(TEXT("close Finn"));
        Visit(71028,21260,false,true);Shot=0;
        if(!Start())return Fail(TEXT("ordinary repeat"));
        break;
    case 10:
        if(!Select(0,232,19433)||Places->Selection.Trip.Out!=19513||Places->Selection.Trip.End!=20083)
            return Fail(TEXT("Nia"));
        Snap(TEXT("Nia"));break;
    case 11:
        if(!Close())return Fail(TEXT("close Nia"));
        Visit(71003,4760,false,true,true);Shot=0;
        if(!Start())return Fail(TEXT("food and shore"));
        break;
    case 12:
        if(!Select(1,17,358)||Places->Selection.Trip.End!=1111)return Fail(TEXT("Cyra"));
        Snap(TEXT("Food"));break;
    case 13:
        if(!Select(2,45,4452)||Places->Selection.Trip.End!=4746)return Fail(TEXT("Yara"));
        Snap(TEXT("Crossing"));break;
    case 14:
        if(!Click(EKeys::Q)||Places->Selection.Current(Places->Reader->Book)!=nullptr)return Fail(TEXT("empty page"));
        Snap(TEXT("None"));break;
    case 15:
        if(!Close())return Fail(TEXT("close empty page"));
        Visit(709,9600,false,true,true);Shot=0;
        if(!Start())return Fail(TEXT("reference"));
        break;
    case 16:
        Act(EKeys::F7);
        if(Mapping()||!Same()||bFreeze||World!=2582052840u||Tide!=2560111041u||Memory!=1353585997u)
            return Fail(TEXT("final hashes"));
        break;
    case 17:
        if(!Hit(EKeys::F7)||!Same())return Fail(TEXT("restored controls"));
        Act(EKeys::F12);Act(EKeys::F7);
        if(!Learning()||Mapping()||!Same())return Fail(TEXT("Learn lost input"));
        Act(EKeys::Escape);
        if(Learning()||bFreeze||!Same())return Fail(TEXT("Learn did not restore the live sea"));
        Snap(TEXT("Live"));break;
    case 18:
        if(!FFileHelper::SaveStringToFile(TEXT("LUMEN_PLACES_DONE seed=709 tick=9600 world=2582052840 tide=2560111041 memory=1353585997 frames=10"),
            *FPaths::Combine(Folder,TEXT("Verified.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))return Fail(TEXT("write record"));
        FPlatformMisc::RequestExit(false);break;
    }
}
