#include "ExplorerHost.h"
#include "SiblingComparison.h"
#include "FamilyBodyReader.h"
#include "Landfall.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SWidget.h"

namespace
{
    void GameInput(ALandfallController& Controller)
    {
        FInputModeGameAndUI Mode;
        Mode.SetLockMouseToViewportBehavior(EMouseLockMode::LockOnCapture);
        Mode.SetHideCursorDuringCapture(false);
        Controller.SetInputMode(Mode);
        Controller.FlushPressedKeys();
        FSlateApplication::Get().SetUserFocusToGameViewport(0);
    }

    void Detach(UGameViewportClient* Viewport,FLifeSession& Session)
    {
        if(Session.Window&&Viewport)Viewport->RemoveViewportWidgetContent(Session.Window.ToSharedRef());
        Session.Model->ClearBindings();
        Session.Window.Reset();
    }

    void Project(FLifeSession& Session,const FLumeClock& Clock)
    {
        auto& M=*Session.Model;
        FLifePage& P=M.State;
        if(P.Tick!=Session.Snapshot){
            // Use the old selection to walk up to a visible parent before
            // replacing the previous cut. No future row enters a new widget.
            while(const FLifeRow* Row=M.Find(P.Selected)){
                if(Row->Entered<=P.Tick)break;
                P.bSiblings=P.bBodies=false;
                P.Selected=Row->Parent;
            }
            Clock.Ledger.ReadAt(P.Tick,M.Rows);
            M.Beats.Reset();
            if(P.Tick==M.Entry&&!Clock.IsProjection()){
                for(const auto& Beat:Clock.Frame.Beats){
                    if(Beat.Tick<=P.Tick&&Beat.Tick>=M.Oldest)M.Beats.Add(Beat);
                }
            }
            if(!M.Find(P.Compare))P.Compare=0;
            if(!M.Find(P.Line))P.Line=0;
            if(!M.Find(P.Filter.Root))P.Filter.Root=0;
            if(!M.Find(P.Filter.DescendantOf))P.Filter.DescendantOf=0;
            Session.Snapshot=P.Tick;
        }
        if(!M.Find(P.Selected)){P.Selected=0;P.bSiblings=P.bBodies=false;}
        if(!P.bBodies||P.bPopulation||P.bSiblings)M.Bodies.Reset();
        else if(!M.Bodies||M.Bodies->Tick!=P.Tick||M.Bodies->Members[0].Id!=P.Selected){
            M.Bodies.Reset();
            auto Record=MakeShared<LumeBodies::FRecord>();
            if(M.bComplete&&P.Tick<=M.Entry&&LumeBodies::ReadFamily(Clock,M.Rows,P.Selected,P.Tick,*Record))
                M.Bodies=Record;
        }
        if(!P.bSiblings||P.bPopulation){M.Siblings.Reset();return;}
        // The host has already checked the run token. Page and type-size
        // changes can reuse the same group without reading the clock again.
        if(M.Siblings&&M.Siblings->Tick==P.Tick&&M.Siblings->Members.front().Id==P.Selected)return;
        M.Siblings.Reset();
        auto Group=MakeShared<LumeSiblings::FGroup>();
        if(M.bComplete&&P.Tick<=M.Entry&&Group->Build(M.Rows.GetData(),M.Rows.Num(),
            P.Selected,P.Tick,M.Seed,M.bWild,M.bSocial)){
            Clock.ObserveSiblings(*Group);
            M.Siblings=Group;
        }
    }
}

void ALumeStage::OpenExplorer(int32 SubjectId,bool Population)
{
    if(Explorer||!Observer||!GetWorld()->GetGameViewport()||Simulation.Review||Wild.Playback)return;
    const auto& Frame=Simulation.Frame;
    if(TrackedRun!=Simulation.Ledger.RunId()){
        TrackedLives.Reset();TrackedRun=Simulation.Ledger.RunId();
    }
    Explorer=MakeShared<FLifeSession>();
    FLifeSession& S=*Explorer;
    S.Cursor=Simulation.Cursor();S.Focus=Frame.Focus;S.bPaused=bFreeze;S.bHidden=bHiddenUI;
    S.Orbit=OrbitPoint;S.Aim=PreviousAim;S.bCut=bCut;
    S.Lens=Lens->GetComponentTransform();S.Fov=Lens->FieldOfView;
    S.Exposure=Lens->PostProcessSettings.AutoExposureBias;
    S.FocalDistance=Lens->PostProcessSettings.DepthOfFieldFocalDistance;
    S.Aperture=Lens->PostProcessSettings.DepthOfFieldFstop;
    S.ReturnFocus=FSlateApplication::Get().GetKeyboardFocusedWidget();
    FLifeExplorer& M=*S.Model;
    M.bEngineView = DeskVisit.IsValid();
    M.Seed=Frame.Seed;M.bWild=Frame.bWild;M.bSocial=Simulation.HasSocialMemory();M.Tracked=TrackedLives;
    M.bShowBodies=Simulation.Ledger.Complete();
    M.bShowGrips=M.bShowBodies&&(Frame.Rules==LL_RULE_WORKING_SHORE_V1||Simulation.IsBlueprint());
    M.bComplete=Simulation.Ledger.Complete();M.Entry=M.State.Tick=Frame.Tick;
    M.Oldest=Simulation.Oldest();M.State.Selected=SubjectId;
    M.State.Page=-1;
    M.State.Trait=M.bWild?1:2;
    M.State.bPopulation=Population||(!SubjectId&&Frame.Bodies.IsEmpty());
    const TWeakPtr<FLifeSession> Weak=Explorer;
    M.Request=[Weak](ELifeAction Action,int32 Arg){
        if(auto Session=Weak.Pin()){
            if(Session->Pending.IsSet()&&Action==ELifeAction::Redraw)return;
            Session->Pending=Action;Session->Argument=Arg;
        }
    };
    bFreeze=true;ExitWindow=0;Hits.Reset();Sound();
    M.Refresh();UpdateExplorer();
}

void ALumeStage::UpdateExplorer()
{
    if(!Explorer||!Explorer->Pending.IsSet())return;
    FLifeSession& S=*Explorer;
    const ELifeAction Action=S.Pending.GetValue();
    const int32 Value=S.Argument;
    S.Pending.Reset();
    auto& M=*S.Model;
    auto* Viewport=GetWorld()->GetGameViewport();
    if(!Viewport||TrackedRun!=Simulation.Ledger.RunId()){CloseExplorer();return;}
    TOptional<FLifePosition> ReturnTo;
    switch(Action){
    case ELifeAction::Simulate:
        if (DeskVisit) ReturnToDesk();
        return;
    case ELifeAction::Blueprint:{
        if(S.bHelp||!S.Window||!M.bShowGrips||!M.State.bBodies||M.State.Tick>M.Entry||
           M.State.Selected!=Value||!M.Find(Value)||M.Find(Value)->Entered>M.State.Tick)return;
        // Keep the actual sheet, including scroll position and keyboard focus.
        S.BodyFocus=FSlateApplication::Get().GetKeyboardFocusedWidget();
        S.Window->SetVisibility(EVisibility::Collapsed);
        GameInput(*Observer);
        bHiddenUI=false;
        OpenBlueprint(Value,M.State.Tick);
        return;
    }
    case ELifeAction::Back:
        if(S.bHelp)S.bHelp=false;
        else if(M.Social){M.Social.Reset();M.Faces.Reset();}
        else if(M.Stack.Num()){
            FLifeVisit Visit=M.Stack.Pop(EAllowShrinking::No);
            M.State=MoveTemp(Visit.Page);
            ReturnTo=Visit.Position;
        }
        else {CloseExplorer();return;}
        break;
    case ELifeAction::Social:{
        if(!M.bSocial||Value!=M.State.Selected||M.State.Tick>M.Entry||!M.Find(Value))return;
        M.Social=MakeShared<LLSocialView>();
        M.Faces.Reset();
        M.bHistory=M.bRepeated=M.bReverse=false;
        M.SocialPeer=M.SocialPane=0;
        Simulation.Remember(Value,M.State.Tick,*M.Social);
        break;
    }
    case ELifeAction::History:{
        // This session is bound to the current ledger run. Request the
        // bounded replay once, only when the reader opens the history.
        if(S.bHelp||!M.Social||M.Social->id!=M.State.Selected||M.State.Tick>M.Entry||
            M.Social->tick!=M.State.Tick||!M.Social->count)return;
        M.bHistory=!M.bHistory;
        M.bRepeated=M.bReverse=false;
        if(M.bHistory&&!M.Faces){
            auto Report=MakeShared<LLFaceHistory>();
            if(Simulation.Encounters(*M.Social,*Report))M.Faces=Report;
        }
        break;
    }
    case ELifeAction::Help:S.bHelp=!S.bHelp;break;
    case ELifeAction::Motion:bReducedMotion=!bReducedMotion;break;
    case ELifeAction::Zoom:ExplorerZoom=(ExplorerZoom+1)%3;break;
    case ELifeAction::Close:CloseExplorer();return;
    case ELifeAction::Live:
        CloseExplorer();
        if(Wild.Open)WildInput(EKeys::End);
        else SeekForViewer(Simulation.Present(),true);
        bHelp=false;bHiddenUI=false;
        return;
    case ELifeAction::Follow:
    case ELifeAction::View:{
        const int32 Tick=M.State.Tick;
        const FLifeRow* Person=M.Find(Value);
        if(!Person||Person->Death||Tick<M.Oldest||Tick>M.Entry)return;
        if(Action==ELifeAction::Follow&&(Tick!=M.Entry||!Simulation.Frame.Get(Value)))return;
        // No world movement at all until the user explicitly commits a view.
        if(Tick!=M.Entry){
            Simulation.Seek(Tick);Simulation.Render();
            if(!Simulation.Frame.Get(Value)){
                Simulation.Seek(S.Cursor);Simulation.Render();
                return;
            }
        }
        const bool FromLive=S.Cursor>=Simulation.Present();
        const int32 Original=S.Focus;
        CloseExplorer();
        if(Wild.Open)WildInput(EKeys::Escape);
        if(Action==ELifeAction::View){
            if(FromLive&&Simulation.InPast())LiveFocus=Original;
            bFreeze=true;
        }
        Shot=0;bAutoCamera=false;bHelp=bWorks=bJournal=bFamily=bPanel=bHiddenUI=false;
        StoryTick=HeardTick=Simulation.Frame.Tick;
        Choose(Value);Sound();
        Note(TEXT("Following  ")+Subject());
        return;
    }
    case ELifeAction::Watch:{
        if(M.State.Tick!=M.Entry||!M.Beats.IsValidIndex(Value))return;
        const FLumeBeat Beat=M.Beats[Value];
        if(Beat.Tick<M.Oldest||Beat.Tick>M.Entry)return;
        Detach(Viewport,S);
        GameInput(*Observer);
        S.Atlas=MoveTemp(Wild);
        Wild=FWildlife();
        Wild.Open=true;Wild.Origin=S.Cursor;Wild.Focus=S.Focus;Wild.Viewpoint=S.Orbit;
        Wild.Captions=S.Atlas.Captions;
        Wild.Choices.Add(Beat);
        bExplorerClip=true;bHiddenUI=false;
        StartClip(0);
        return;
    }
    default:break;
    }
    Project(S,Simulation);
    M.bReduced=bReducedMotion;
    M.Zoom=ExplorerZoom;
    if(S.Window){
        UpdateLifeWindow(S.Window.ToSharedRef(),S.bHelp,ExplorerZoom,Action==ELifeAction::Redraw,
            ReturnTo.IsSet()?&ReturnTo.GetValue():nullptr);
        return;
    }
    S.Window=MakeLifeWindow(S.Model,S.bHelp,ExplorerZoom);
    Viewport->AddViewportWidgetContent(S.Window.ToSharedRef(),100);
    const TSharedPtr<SWidget> Focus=M.PreferredFocus.IsValid()?M.PreferredFocus.Pin():S.Window;
    FInputModeUIOnly Mode;
    Mode.SetWidgetToFocus(Focus);
    Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    Observer->SetInputMode(Mode);
    FSlateApplication::Get().SetKeyboardFocus(Focus,EFocusCause::Navigation);
}

void ALumeStage::ReturnToBodies()
{
    if(!Explorer)return;
    FLifeSession& S=*Explorer;
    if(!S.Window||TrackedRun!=Simulation.Ledger.RunId()){CloseExplorer();return;}
    bHiddenUI=S.bHidden;
    S.Window->SetVisibility(EVisibility::Visible);
    const auto Focus=S.BodyFocus.IsValid()?S.BodyFocus.Pin():S.Model->PreferredFocus.Pin();
    FInputModeUIOnly Mode;
    Mode.SetWidgetToFocus(Focus?Focus:S.Window);
    Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    Observer->SetInputMode(Mode);
    Observer->FlushPressedKeys();
    FSlateApplication::Get().SetKeyboardFocus(Focus?Focus:S.Window,EFocusCause::Navigation);
    S.BodyFocus.Reset();
}

void ALumeStage::RestoreExplorer()
{
    if(!Explorer||!bExplorerClip)return;
    FLifeSession& S=*Explorer;
    S.Atlas.Captions=Wild.Captions;
    Wild=MoveTemp(S.Atlas);
    Simulation.Seek(S.Cursor);Simulation.Render();Simulation.Frame.Focus=S.Focus;
    OrbitPoint=S.Orbit;PreviousAim=S.Aim;
    Lens->SetWorldTransform(S.Lens);Lens->SetFieldOfView(S.Fov);
    Lens->PostProcessSettings.AutoExposureBias=S.Exposure;
    Lens->PostProcessSettings.DepthOfFieldFocalDistance=S.FocalDistance;
    Lens->PostProcessSettings.DepthOfFieldFstop=S.Aperture;
    bCut=S.bCut;bExplorerClip=false;bHiddenUI=S.bHidden;bRefreshSea=true;
    ClearContacts(Simulation.Frame.Tick);
    S.Model->Refresh();
    UpdateExplorer();
}

void ALumeStage::CloseExplorer(bool Teardown)
{
    if(!Explorer)return;
    FLifeSession& S=*Explorer;
    S.Model->Request=nullptr;
    Detach(GetWorld()?GetWorld()->GetGameViewport():nullptr,S);
    if(!Teardown){
        if(TrackedRun==Simulation.Ledger.RunId())TrackedLives=MoveTemp(S.Model->Tracked);
        bFreeze=S.bPaused;bHiddenUI=S.bHidden;ExitWindow=0.f;Idle=0;Hits.Reset();
        GameInput(*Observer);
        if(S.ReturnFocus.IsValid())FSlateApplication::Get().SetKeyboardFocus(S.ReturnFocus.Pin());
        Sound();
    }
    bExplorerClip=false;Explorer.Reset();
}

void ALumeStage::EndPlay(const EEndPlayReason::Type Reason)
{
    DisconnectDesk();
    CloseExplorer(true);
    Super::EndPlay(Reason);
}
