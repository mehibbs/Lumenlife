#include "Landfall.h"
#include "BlueprintView.h"
#include "BlueprintLine.h"
#include "Camera/CameraComponent.h"
#include "FamilyPosture.h"
#include "ExplorerHost.h"
#include "LifeQuery.h"
#include "PopulationSeries.h"
#include "SiblingComparison.h"
#include "Framework/Application/SlateApplication.h"
#include "Layout/WidgetPath.h"
#include "Input/HittestGrid.h"
#include "Widgets/SWindow.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SWidget.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Widgets/SCompoundWidget.h"
#include "ExplorerTiming.inl"

namespace
{
    TSharedPtr<SWidget> Locate(const TSharedRef<SWidget>& Root,FName Tag)
    {
        return FindLifeControl(Root,Tag);
    }

    enum class ELifePointer { Click, Down, Up };

    // Direct Slate events exercise focus changes and the same click handlers
    // as ordinary play without moving the user's system pointer.
    bool ClickLife(FSlateApplication& Slate,const TSharedPtr<SWidget>& Button,
        ELifePointer Event=ELifePointer::Click,FVector2D FixedPoint=FVector2D::ZeroVector)
    {
        if(!Button)return false;
        auto Window=Slate.FindWidgetWindow(Button.ToSharedRef());
        if(!Window)return false;
        const FGeometry& G=Button->GetCachedGeometry();
        FVector2D Pos=FixedPoint;
        if(Event==ELifePointer::Click)Pos=G.LocalToAbsolute(G.GetLocalSize()*.5f);
        auto Hit=Window->GetHittestGrid().GetBubblePath(Pos,0.f,false,0);
        if(Hit.IsEmpty())return false;
        FWidgetPath Path(Hit);
        if(!Path.ContainsWidget(Button.Get()))return false;
        const TSet<FKey> Empty,Down={EKeys::LeftMouseButton};
        const FModifierKeysState Keys;
        Slate.RoutePointerMoveEvent(Path,FPointerEvent(0,Pos,Pos,Event==ELifePointer::Up?Down:Empty,EKeys::Invalid,0.f,Keys),false);
        if(Event!=ELifePointer::Up){
            const FPointerEvent Press(0,Pos,Pos,Down,EKeys::LeftMouseButton,0.f,Keys);
            if(!Slate.RoutePointerDownEvent(Path,Press).IsEventHandled())return false;
            if(Event==ELifePointer::Down)return true;
        }
        return Slate.RoutePointerUpEvent(Path,FPointerEvent(0,Pos,Pos,Empty,EKeys::LeftMouseButton,0.f,Keys)).IsEventHandled();
    }

    struct FLifeClickProof
    {
        struct FAnchor
        {
            TSharedPtr<SWidget> Painted;
            FVector2D Start;
            FVector2D End;
        };

        enum class EPhase { Before, Pressed, Released, FirstUpdate, SecondUpdate };
        EPhase Phase=EPhase::Before;
        TArray<FAnchor> Anchors;
        FVector2D Pointer;
        FString Report=TEXT("target,input,phase,anchor,left,top,right,bottom\n");

        bool Sample(FSlateApplication& Slate,const TSharedRef<SWidget>& Window,FName Target,bool Keyboard,
            const TArray<FName>& Neighbours)
        {
            const auto Button=Locate(Window,Target);
            if(!Button||Button->GetType()!=FName(TEXT("SButton")))return false;
            if(Phase==EPhase::Before){
                const FGeometry& Geometry=Button->GetCachedGeometry();
                Pointer=Geometry.LocalToAbsolute(Geometry.GetLocalSize()*.5f);
                Anchors.Reset();
                TArray<FName> Tags={Target,TEXT("LifeClose"),TEXT("LifeClock")};
                Tags.Append(Neighbours);
                for(FName Tag:Tags){
                    const auto Widget=Locate(Window,Tag);
                    if(!Widget)return false;
                    const FGeometry& Bounds=Widget->GetCachedGeometry();
                    if(Bounds.GetLocalSize().IsNearlyZero())return false;
                    Anchors.Add(FAnchor{Widget,Bounds.LocalToAbsolute(FVector2D::ZeroVector),Bounds.LocalToAbsolute(Bounds.GetLocalSize())});
                }
            }
            // UpdateExplorer runs before this test. Read the widget that actually
            // painted last frame, then follow its tag into the next paint.
            for(FAnchor& Anchor:Anchors){
                const FName Tag=Anchor.Painted->GetTag();
                const FGeometry& Bounds=Anchor.Painted->GetCachedGeometry();
                const FVector2D Start=Bounds.LocalToAbsolute(FVector2D::ZeroVector);
                const FVector2D End=Bounds.LocalToAbsolute(Bounds.GetLocalSize());
                Report+=FString::Printf(TEXT("%s,%s,%d,%s,%.4f,%.4f,%.4f,%.4f\n"),*Target.ToString(),
                    Keyboard?TEXT("keyboard"):TEXT("pointer"),int32(Phase),*Tag.ToString(),Start.X,Start.Y,End.X,End.Y);
                constexpr double TolerancePixels=.49;
                if(!Start.Equals(Anchor.Start,TolerancePixels)||!End.Equals(Anchor.End,TolerancePixels))return false;
                Anchor.Painted=Locate(Window,Tag);
                if(!Anchor.Painted)return false;
            }
            if((Keyboard||Phase!=EPhase::Before)&&Slate.GetKeyboardFocusedWidget()!=Button)return false;
            if(StaticCastSharedPtr<SButton>(Button)->IsPressed()!=(Phase==EPhase::Pressed))return false;
            const FKeyEvent Space(EKeys::SpaceBar,FModifierKeysState(),0,false,0,0);
            switch(Phase){
            case EPhase::Before:
                Phase=EPhase::Pressed;
                return Keyboard?Slate.ProcessKeyDownEvent(Space):ClickLife(Slate,Button,ELifePointer::Down,Pointer);
            case EPhase::Pressed:
                Phase=EPhase::Released;
                return Keyboard?Slate.ProcessKeyUpEvent(Space):ClickLife(Slate,Button,ELifePointer::Up,Pointer);
            case EPhase::Released:
                Phase=EPhase::FirstUpdate;
                break;
            case EPhase::FirstUpdate:
                Phase=EPhase::SecondUpdate;
                break;
            case EPhase::SecondUpdate:
                Phase=EPhase::Before;
                Anchors.Reset();
                break;
            }
            return true;
        }
    };
}

#include "SocialProof.inl"
#include "BlueprintProof.inl"
#include "FormsProof.inl"
#include "TasteProof.inl"

void ALumeStage::ExplorerTest()
{
    if(FScreenshotRequest::IsScreenshotRequested()||Draws<6)return;
    Draws=0;
    FSlateApplication& Slate=FSlateApplication::Get();
    const FString Dir=FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Explorer")));
    auto& F=Simulation.Frame;
    const auto M=Explorer?Explorer->Model.ToSharedPtr():TSharedPtr<FLifeExplorer>();
    const auto Assert=[&](bool Ok,const TCHAR* Reason){
        if(!Ok){
            const FString Error=FString::Printf(TEXT("Step %d: %s"),Capture-1,Reason);
            UE_LOG(LogTemp,Error,TEXT("LUMEN_EXPLORER_FAILED %s"),*Error);
            FFileHelper::SaveStringToFile(Error,*(Dir/TEXT("Failure.txt")));
            FPlatformMisc::RequestExitWithStatus(false,9);
        }
        return Ok;
    };
    const auto Picture=[&](const TCHAR* Name){
        FScreenshotRequest::RequestScreenshot(Dir/(FString(Name)+TEXT(".png")),true,false);
    };
    const auto Find=[&](FName Tag)->TSharedPtr<SWidget>{
        return Explorer&&Explorer->Window?Locate(Explorer->Window.ToSharedRef(),Tag):nullptr;
    };
    const auto Click=[&](const TCHAR* Tag){return Assert(ClickLife(Slate,Find(Tag)),Tag);};
    const auto Edit=[&](const TCHAR* Tag,const TCHAR* Text){
        auto Widget=Find(Tag);
        if(!Assert(Widget&&(Widget->GetType()==FName("SEditableTextBox")||Widget->GetType()==FName("SFamilySearch")),Tag))return;
        StaticCastSharedPtr<SEditableTextBox>(Widget)->SetText(FText::FromString(Text));
    };
    const auto Key=[&](FKey K){
        FKeyEvent Event(K,FModifierKeysState(),0,false,0,0);
        Slate.ProcessKeyDownEvent(Event);
        Slate.ProcessKeyUpEvent(Event);
    };
    const auto Original=[&]{
        return F.Tick==9600&&F.Seed==709&&Simulation.StateHash()==3312381551u&&Simulation.TideHash()==3506400662u;
    };
    if(FParse::Param(FCommandLine::Get(),TEXT("LumeBodyProof"))){
        #include "BodyProof.inl"
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("LumeSiblingProof"))){
        #include "SiblingProof.inl"
        return;
    }
    const auto Data=[&](int32 Root){
        LumePopulation::FSeries Series;
        Series.Build(M->Rows,M->State.Tick,Root,[&](const FLifeRow& R,int I){return M->Percent(R,I);});
        return Series;
    };
    static FLifeClickProof Stability;
    static float DirectoryOffset=0.f;
    const auto StableClick=[&](FName Target,bool Keyboard,const TArray<FName>& Neighbours){
        const bool Stable=Explorer&&Explorer->Window&&Original()&&bFreeze&&F.Focus==83&&
            Simulation.Cursor()==9600.25&&Lens->GetComponentTransform().Equals(Explorer->Lens)&&
            Lens->FieldOfView==Explorer->Fov&&Stability.Sample(Slate,Explorer->Window.ToSharedRef(),Target,Keyboard,Neighbours);
        if(!Stable)FFileHelper::SaveStringToFile(Stability.Report,*(Dir/TEXT("Stability.csv")));
        if(!Assert(Stable,*FString::Printf(TEXT("unstable selection %s"),*Target.ToString())))return false;
        if(Stability.Phase==FLifeClickProof::EPhase::Before)return true;
        // Run the same case on the very next paint, including the release frame.
        --Capture;
        Draws=5;
        return false;
    };
    if(Capture>0&&Capture<24&&!Assert(M.IsValid(),TEXT("unexpected close")))return;
    switch(Capture++){
    case 0:
        IFileManager::Get().MakeDirectory(*Dir,true);
        if(FParse::Param(FCommandLine::Get(),TEXT("LumeMeasure"))){
            if(!LifeTiming)LifeTiming=MakeShared<FExplorerSample>();
            if(!LifeTiming->Advance(*GetWorld()->GetGameViewport())){
                Capture=0;Draws=5;return;
            }
            if(!Assert(FFileHelper::SaveStringToFile(LifeTiming->Report,*(Dir/TEXT("Menu.csv"))),TEXT("menu timing report")))return;
            LifeTiming.Reset();
        }
        if(!Assert(Original()&&Simulation.Ledger.Num()==121&&F.Focus==83,TEXT("Willa baseline")))return;
        Simulation.Seek(9600.25);Simulation.Render();
        Act(EKeys::F5);break;
    case 1:{
        FLifeQuery Q;Q.Rebuild(*M);
        if(!Assert(Exploring()&&bFreeze&&M->State.Selected==83&&M->bComplete&&M->Rows.Num()==121&&
            Q.Direct[83]==3&&Q.LivingBelow[83]==4&&Find(TEXT("LifeNode119")),TEXT("three generations")))return;
        Picture(TEXT("01-tree"));break;
    }
    case 2:
        Key(EKeys::Slash);break;
    case 3:
        for(const TCHAR Ch:FString(TEXT("Nora 1234"))){
            const FKey Code=FInputKeyManager::Get().GetKeyFromCodes(uint32(FChar::ToUpper(Ch)),uint32(Ch));
            if(Code.IsValid())Key(Code);
            Slate.ProcessKeyCharEvent(FCharacterEvent(Ch,FModifierKeysState(),0,false));
        }
        break;
    case 4:
        if(!Assert(M->State.Filter.Search==TEXT("Nora 1234")&&Original()&&bFreeze&&Rate==1.,TEXT("typed shortcuts isolated")))return;
        Picture(TEXT("02-search"));break;
    case 5: Edit(TEXT("LifeSearch"),TEXT(""));break;
    case 6: Click(TEXT("LifeAlive"));break;
    case 7: Click(TEXT("LifeFilters"));break;
    case 8:
        Edit(TEXT("LifeMin1"),TEXT("90"));Edit(TEXT("LifeMin2"),TEXT("80"));break;
    case 9: Picture(TEXT("03-ranges"));break;
    case 10: Click(TEXT("LifeApply"));break;
    case 11:{
        FLifeQuery Query;Query.Rebuild(*M);
        if(!Assert(Query.Results==TArray<int32>{119,115,83}&&Find(TEXT("LifeNode104")),TEXT("three matches plus context")))return;
        Picture(TEXT("04-matches"));break;
    }
    case 12: Click(TEXT("LifeTrack"));break;
    case 13: Click(TEXT("LifeNode119"));break;
    case 14:
        if(!Assert(M->Tracked.Contains(83)&&M->State.Selected==119,TEXT("track and select Penn")))return;
        Click(TEXT("LifePopulation"));break;
    case 15:{
        const auto D=Data(8);
        if(!Assert(M->State.bPopulation&&D.Peak==41&&D.PeakTick==8933&&D.Alive==38&&D.Births==91&&D.Deaths==83&&
            D.At(9600).InLine==18&&D.LivingLines==5&&D.Bins[1][9]==4&&D.At(4549).Deaths==1&&D.At(4549).Births==1,
            TEXT("population series")))return;
        Picture(TEXT("05-population"));break;
    }
    case 16: Click(TEXT("LifeBin9"));break;
    case 17:{
        FLifeQuery Q;Q.Rebuild(*M);
        if(!Assert(!M->State.bPopulation&&M->State.Selected==120&&Q.Results==TArray<int32>{120,119,115,83},TEXT("chart drill-down")))return;
        Picture(TEXT("06-bin"));break;
    }
    case 18: Click(TEXT("LifeBack"));break;
    case 19: Click(TEXT("LifeTable"));break;
    case 20: Picture(TEXT("07-changes"));break;
    case 21: Click(TEXT("LifeTable"));break;
    case 22: Click(TEXT("LifeBack"));break;
    case 23:
        if(!Assert(M->State.Selected==119&&M->State.Filter.Min[2]==80&&!M->State.bPopulation,TEXT("restored query")))return;
        Click(TEXT("LifeFollow"));break;
    case 24:
        if(!Assert(!Explorer&&Original()&&F.Focus==119&&!bFreeze&&Simulation.Cursor()==9600.25,TEXT("commit focus only")))return;
        Act(EKeys::F5);break;
    case 25:
        if(!Assert(M&&M->Tracked.Contains(83),TEXT("session marks")))return;
        M->Select(62);break;
    case 26:
        if(!Assert(M&&M->Find(62)->Death==8735&&!Find(TEXT("LifeFollow")),TEXT("dead Lyra")))return;
        Picture(TEXT("08-dead"));break;
    case 27: Click(TEXT("LifeWatch0"));break;
    case 28:
        if(!Assert(bExplorerClip&&Wild.Playback,TEXT("clip ownership")))return;
        Act(EKeys::One);break;
    case 29: Act(EKeys::Escape);break;
    case 30:
        if(!Assert(M&&Exploring()&&Original()&&Simulation.Cursor()==9600.25&&F.Focus==119&&M->State.Selected==62,TEXT("return from clip")))return;
        M->At(8734);break;
    case 31:
        if(!Assert(M&&M->Find(62)->Death==0&&M->Beats.IsEmpty()&&Original(),TEXT("later death hidden")))return;
        M->At(9464);break;
    case 32:
        if(!Assert(M&&!M->Find(121),TEXT("Mara hidden")))return;
        M->At(9465);break;
    case 33:
        if(!Assert(M&&M->Find(121)&&M->Find(121)->Parent==111,TEXT("Mara birth")))return;
        M->At(4549);break;
    case 34:
        if(!Assert(M&&M->State.Tick<M->Oldest&&M->Find(41)->Death==4549&&M->Find(57)->Entered==4549&&
            !Find(TEXT("LifeFollow"))&&!Find(TEXT("LifeView")),TEXT("outside rewind")))return;
        Picture(TEXT("09-record"));break;
    case 35: Click(TEXT("LifeLatest"));break;
    case 36: Click(TEXT("LifeSize"));break;
    case 37: Picture(TEXT("10-large"));break;
    case 38: Click(TEXT("LifeSize"));break;
    case 39: Picture(TEXT("11-double"));break;
    case 40: Click(TEXT("LifeSize"));break;
    case 41: Click(TEXT("LifeClose"));break;
    case 42:{
        if(!Assert(!Explorer&&Original()&&F.Focus==119&&Simulation.Cursor()==9600.25,TEXT("close unchanged")))return;
        const auto Run=Simulation.Ledger.RunId();
        if(!Assert(!Simulation.Export().IsEmpty(),TEXT("manual save")))return;
        const auto Saved=Simulation.Library();
        if(!Assert(!Saved.IsEmpty(),TEXT("save listed")))return;
        FSeaSave Bad=Saved[0];Bad.Leaf+=TEXT("x");
        if(!Assert(!Simulation.Restore(Bad)&&Simulation.Ledger.RunId()==Run&&Original(),TEXT("rejected save isolation")))return;
        if(!Assert(Simulation.Restore(Saved[0])&&Simulation.Ledger.RunId()!=Run&&Simulation.Ledger.Num()==121&&Original(),TEXT("verified restore")))return;
        Restored();Act(EKeys::F5);break;
    }
    case 43:
        if(!Assert(M&&M->Tracked.IsEmpty()&&M->Find(83)->Root==8,TEXT("verified ledger and reset marks")))return;
        Click(TEXT("LifeClose"));break;
    case 44:
        Visit(70020,11520,false,true);
        if(!Assert(Simulation.StateHash()==2188438695u&&Simulation.TideHash()==2829674421u,TEXT("second sea hashes")))return;
        Act(EKeys::F6);break;
    case 45: if(M)M->At(7882);break;
    case 46:
        if(!Assert(M&&M->Rows.Num()==53&&Data(7).Alive==0&&!M->Find(54),TEXT("empty sea")))return;
        Picture(TEXT("12-extinction"));break;
    case 47: M->At(7929);break;
    case 48:
        if(!Assert(M&&Data(7).Alive==0&&!M->Find(54),TEXT("no early founders")))return;
        M->At(7930);break;
    case 49:
        if(!Assert(M&&Data(7).Alive==30&&M->Find(54)->Birth==7576&&M->Find(54)->Entered==7930&&M->Find(54)->Root==54,TEXT("fresh era")))return;
        Picture(TEXT("13-reseed"));break;
    case 50: Click(TEXT("LifeClose"));break;
    case 51:
        HuntStory();
        if(!Assert(Simulation.StateHash()==3294524006u&&Simulation.TideHash()==2207751145u,TEXT("pursuit baseline")))return;
        Act(EKeys::F7);break;
    case 52:
        if(!Assert(M&&M->State.Selected==539,TEXT("second participant")))return;
        Edit(TEXT("LifeSearch"),TEXT("Tara"));break;
    case 53:{
        FLifeQuery Q;Q.Rebuild(*M);
        if(!Assert(Q.Results==TArray<int32>{539,150}&&M->Find(150)->Death&&!M->Find(539)->Death,TEXT("repeated names")))return;
        Picture(TEXT("14-tara"));break;
    }
    case 54: Click(TEXT("LifeClose"));break;
    case 55:
        if(!Assert(Wild.Open&&Wild.Hunts&&Wild.Personal&&Wild.Index==0&&F.Focus==539&&F.Tick==40789,TEXT("return to pursuit log")))return;
        Act(EKeys::Escape);Visit(306,11520,false);OpenExplorer(48,false);break;
    case 56:
        if(!Assert(M&&!M->bWild&&M->Find(48)->Death==6178&&M->Find(48)->Root==28&&Simulation.StateHash()==1634034152u,TEXT("classic genealogy")))return;
        Picture(TEXT("15-classic"));break;
    case 57: Click(TEXT("LifeClose"));break;
    case 58:
        Visit(709,9600,false,true);Choose(83);
        Act(EKeys::Left);Act(EKeys::F5);break;
    case 59:
        if(!Assert(M&&M->Entry==9440&&!M->Find(121),TEXT("past entry ceiling")))return;
        M->At(9600);M->Send(ELifeAction::Close);break;
    case 60:{
        if(!Assert(!Explorer&&F.Tick==9440&&Simulation.InPast(),TEXT("stay in past")))return;
        if(!Assert(!Simulation.Export().IsEmpty(),TEXT("keep past moment")))return;
        const auto History=Simulation.Library();
        const auto* Prior=History.FindByPredicate([](const FSeaSave& Item){
            return Item.Seed==709&&Item.Tick==9440&&Item.bWild&&!Item.bAuto;
        });
        FLumeClock Earlier;
        if(!Assert(Prior&&Earlier.Restore(*Prior)&&Earlier.Present()==9440&&Earlier.Ledger.Num()<121&&
            Earlier.StateHash()==Simulation.StateHash()&&Earlier.TideHash()==Simulation.TideHash()&&
            Simulation.Present()==9600&&Simulation.Ledger.Num()==121,TEXT("past save has no later lives")))return;
        Act(EKeys::End);Act(EKeys::Home);Act(EKeys::N);break;
    }
    case 61:
        if(!Assert(bLibrary&&ReplaceAction==EKeys::N&&Original(),TEXT("confirm replace")))return;
        Picture(TEXT("16-confirm"));break;
    case 62: Act(EKeys::Escape);Act(EKeys::Escape);break;
    case 63:
        if(!Assert(!bLibrary&&Original(),TEXT("cancel preserves world")))return;
        Act(EKeys::F5);break;
    case 64: if(M)M->At(8734);break;
    case 65: Click(TEXT("LifeView"));break;
    case 66:
        if(!Assert(!Explorer&&bFreeze&&F.Tick==8734&&F.Focus==83,TEXT("visit on pause")))return;
        Act(EKeys::End);break;
    case 67: Act(EKeys::F5);break;
    case 68: case 69: Click(TEXT("LifeSize"));break;
    case 70: Key(EKeys::Slash);break;
    case 71:
        if(!Assert(M&&M->Zoom==2&&M->State.Pane==1&&Find(TEXT("LifeSearch")),TEXT("large directory")))return;
        Picture(TEXT("17-directory"));break;
    case 72: Click(TEXT("LifeCardTab"));break;
    case 73: Picture(TEXT("18-card"));break;
    case 74: Click(TEXT("LifePopulation"));break;
    case 75: Picture(TEXT("19-chart"));break;
    case 76: Click(TEXT("LifeGraphPane1"));break;
    case 77: Picture(TEXT("20-traits"));break;
    case 78: Click(TEXT("LifeGraphPane2"));break;
    case 79: Picture(TEXT("21-founders"));break;
    case 80: Click(TEXT("LifeGraphPane3"));break;
    case 81: Picture(TEXT("22-totals"));break;
    case 82: Click(TEXT("LifeSize"));break;
    case 83: Key(EKeys::F1);break;
    case 84: Picture(TEXT("23-help"));break;
    case 85: Key(EKeys::Escape);break;
    case 86: Key(EKeys::F5);break;
    case 87:
        if(!Assert(!Explorer&&Original(),TEXT("close help and population")))return;
        Act(EKeys::H);Act(EKeys::F5);break;
    case 88: case 89: Click(TEXT("LifeSize"));break;
    case 90: Key(EKeys::Slash);break;
    case 91:
        if(!Assert(M&&M->State.Pane==1&&M->Stack.Num()==1,TEXT("keyboard directory")))return;
        Slate.ProcessKeyCharEvent(FCharacterEvent('W',FModifierKeysState(),0,false));break;
    case 92:
        if(!Assert(M&&M->State.Filter.Search==TEXT("W"),TEXT("large keyboard search")))return;
        Key(EKeys::Escape);break;
    case 93:
        if(!Assert(M&&M->State.Filter.Search.IsEmpty()&&M->Stack.Num()==1,TEXT("cancel text only")))return;
        Key(EKeys::Escape);break;
    case 94:
        if(!Assert(M&&M->State.Pane==0&&M->Stack.IsEmpty(),TEXT("back without re-entering search")))return;
        Key(EKeys::Escape);break;
    case 95:
        if(!Assert(!Explorer&&bHiddenUI&&Original(),TEXT("restore hidden interface")))return;
        Act(EKeys::H);break;
    case 96:
        Simulation.Seek(9600.25);
        Simulation.Render();
        Act(EKeys::F5);
        break;
    case 97:
        Key(EKeys::Slash);
        break;
    case 98:
        if(!Assert(M&&M->Zoom==2&&M->DirectoryScroll.IsValid(),TEXT("enlarged directory")))return;
        // The page containing Willa runs from #85 down to #80.
        for(int32 Id=85;Id>=80;--Id)Key(EKeys::Down);
        break;
    case 99:
        if(!Assert(M&&M->DirectoryScroll.IsValid()&&Find(TEXT("LifeRow80"))==Slate.GetKeyboardFocusedWidget(),
            TEXT("keyboard reached last directory row")))return;
        DirectoryOffset=M->DirectoryScroll.Pin()->GetScrollOffset();
        if(!Assert(DirectoryOffset>0.f,TEXT("directory did not scroll")))return;
        Click(TEXT("LifeRow80"));
        break;
    case 100:
        if(!Assert(M&&M->State.Selected==80&&M->State.Pane==0,TEXT("enlarged selection")))return;
        Key(EKeys::Escape);
        break;
    case 101:
        if(!Assert(M&&M->State.Selected==83&&M->DirectoryScroll.IsValid()&&
            FMath::IsNearlyEqual(M->DirectoryScroll.Pin()->GetScrollOffset(),DirectoryOffset,.01f)&&
            Find(TEXT("LifeRow80"))==Slate.GetKeyboardFocusedWidget(),TEXT("restore directory row and offset")))return;
        Click(TEXT("LifeSize"));
        break;
    case 102:
        if(!StableClick(TEXT("LifeRow84"),false,{TEXT("LifeSearch"),TEXT("LifeRow82")}))return;
        if(!Assert(M->State.Selected==84&&Find(TEXT("LifeNode84")),TEXT("directory selection changed branch")))return;
        Key(EKeys::Down);
        break;
    case 103:
        if(!StableClick(TEXT("LifeRow83"),true,{TEXT("LifeSearch"),TEXT("LifeRow82")}))return;
        if(!Assert(M->State.Selected==83&&Find(TEXT("LifeNode119")),TEXT("keyboard returned to Willa")))return;
        Click(TEXT("LifePopulation"));
        break;
    case 104:
        if(!StableClick(TEXT("LifeTrait0"),false,{TEXT("LifePlot"),TEXT("LifeLineSearch"),TEXT("LifeTrait2")}))return;
        if(!Assert(M->State.Trait==0,TEXT("selected Fang")))return;
        Key(EKeys::Tab);
        break;
    case 105:
        if(!StableClick(TEXT("LifeTrait1"),true,{TEXT("LifePlot"),TEXT("LifeLineSearch"),TEXT("LifeTrait2")}))return;
        if(!Assert(M->State.Trait==1,TEXT("selected Armour")))return;
        break;
    case 106:
        if(!StableClick(TEXT("LifeLine3"),false,{TEXT("LifePlot"),TEXT("LifeLine19"),TEXT("LifeTrait2")}))return;
        if(!Assert(M->State.Line==3&&Data(3).At(9600).InLine==9,TEXT("selected second founder line")))return;
        Click(TEXT("LifeBin9"));
        break;
    case 107:
        if(!Assert(M&&!M->State.bPopulation&&M->State.Selected==120,TEXT("Armour results")))return;
        Key(EKeys::Escape);
        break;
    case 108:
        if(!Assert(M&&M->State.bPopulation&&M->State.Line==3&&Find(TEXT("LifeBin9"))==Slate.GetKeyboardFocusedWidget(),
            TEXT("return to Armour bin")))return;
        Click(TEXT("LifeSize"));
        break;
    case 109:
        Click(TEXT("LifeSize"));
        break;
    case 110:
        Click(TEXT("LifeGraphPane1"));
        break;
    case 111:
        if(!StableClick(TEXT("LifeTrait2"),false,{TEXT("LifeGraphPane1"),TEXT("LifeTrait3")}))return;
        if(!Assert(M->Zoom==2&&M->State.Trait==2,TEXT("selected Veil at double size")))return;
        if(!Assert(FFileHelper::SaveStringToFile(Stability.Report,*(Dir/TEXT("Stability.csv"))),TEXT("geometry report")))return;
        Key(EKeys::F5);
        break;
    case 112:
        if(!Assert(!Explorer&&Original()&&F.Focus==83&&!bFreeze&&Simulation.Ledger.Num()==121,TEXT("before branches")))return;
        Act(EKeys::F5);
        break;
    case 113:{
        #include "FamilyBranchProof.inl"
        break;
    }
    default:{
        if(!Assert(!Explorer&&Original()&&F.Focus==83&&!bFreeze&&Simulation.Ledger.Num()==121,TEXT("unchanged after actions")))return;
        const FString Report=TEXT("LUMEN_EXPLORER_DONE seed=709 world=3312381551 tide=3506400662 lives=121 frames=23");
        FFileHelper::SaveStringToFile(Report,*(Dir/TEXT("Verified.txt")));
        UE_LOG(LogTemp,Display,TEXT("%s"),*Report);
        FPlatformMisc::RequestExit(false);
    }}
}
