#include "LifeExplorer.h"
#if UE_BUILD_SHIPPING
// Slate captures __FILE__ in each widget. Keep only the source name.
#line 5 "LifeExplorer.cpp"
#endif
#include "LifeStyle.h"
#include "SLumeFamily.h"
#include "SLumeSocial.h"
#include "SLumePopulation.h"
#include "Styling/CoreStyle.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SCompoundWidget.h"

const FButtonStyle& ExplorerButtonStyle(bool Selected)
{
    const auto FixedPadding=[](FButtonStyle Style){
        Style.SetPressedPadding(Style.NormalPadding);
        return Style;
    };
    static const FButtonStyle Plain=FixedPadding(LifeStyle::Style(false));
    static const FButtonStyle Chosen=FixedPadding(LifeStyle::Style(true));
    return Selected?Chosen:Plain;
}

TSharedRef<SWidget> ExplorerButton(const FString& Caption,TFunction<void()> Click,bool Selected,int32 Size,FName Tag)
{
    const auto Control=LifeStyle::Button(Caption,MoveTemp(Click),Selected,Size,Tag);
    if(Control->GetType()==FName(TEXT("SButton"))){
        StaticCastSharedRef<SButton>(Control)->SetButtonStyle(&ExplorerButtonStyle(Selected));
    }
    return Control;
}

const TCHAR* FLifeExplorer::TraitName(int32 I) const
{
    static const TCHAR* Names[2][5]={
        {TEXT("Speed"),TEXT("Senses"),TEXT("Size"),TEXT("Learning"),TEXT("Imitation")},
        {TEXT("Fang"),TEXT("Armour"),TEXT("Veil"),TEXT("Burst"),TEXT("Scavenging")}
    };
    return Names[int32(bWild)][I];
}

int32 FLifeExplorer::Percent(const FLifeRow& Row,int32 I) const
{
    // Round half to even to match the atlas' %.0f display.
    return int32(FMath::RoundHalfToEven(100.f*FMath::Clamp(bWild?Row.Wild[I]:Row.Gene[I],0.f,1.f)));
}

FString FLifeExplorer::Time(int32 Tick)
{
    const int32 Seconds=Tick/16;
    return FString::Printf(TEXT("%02d:%02d:%02d"),Seconds/3600,Seconds/60%60,Seconds%60);
}

TSharedPtr<SWidget> FindLifeControl(const TSharedRef<SWidget>& Root,FName Tag)
{
    if(Root->GetTag()==Tag)return Root;
    if(FChildren* Children=Root->GetChildren()){
        for(int32 Index=0;Index<Children->Num();++Index){
            if(auto Found=FindLifeControl(Children->GetChildAt(Index),Tag))return Found;
        }
    }
    return nullptr;
}

FLifePosition FLifeExplorer::Position() const
{
    FLifePosition Result;
    Result.Zoom=Zoom;
    if(auto Focus=FSlateApplication::Get().GetKeyboardFocusedWidget())Result.Control=Focus->GetTag();
    if(auto Area=DirectoryScroll.Pin())Result.Directory=Area->GetScrollOffset();
    if(auto Area=BranchScroll.Pin())Result.Branch=Area->GetScrollOffset();
    if(auto Area=CardScroll.Pin())Result.Card=Area->GetScrollOffset();
    return Result;
}

void FLifeExplorer::ClearBindings()
{
    SearchBox.Reset();
    PreferredFocus.Reset();
    DirectoryScroll.Reset();
    BranchScroll.Reset();
    CardScroll.Reset();
    HandleKey=nullptr;
}

void FLifeExplorer::Push()
{
    if(Stack.Num()>=64)Stack.RemoveAt(0,1,EAllowShrinking::No);
    Stack.Add(FLifeVisit{State,Position()});
}

bool FLifeExplorer::SetSelection(int32 Id)
{
    if(!Find(Id))return false;
    if(State.Selected!=Id||State.bPopulation)Push();
    State.Selected=Id;
    State.Relatives=FLifePage::ERelatives::Children;
    State.RelativePage=0;
    State.bBeforeEntry=false;
    State.bSiblings=false;
    State.bBodies=false;
    State.bPopulation=false;
    State.Page=-1;
    State.Pane=0;
    State.SiblingPage=State.ChildPage=State.Line=State.LinePage=State.FocusRegion=0;
    if(State.Compare==Id)State.Compare=0;
    return true;
}

void FLifeExplorer::Select(int32 Id)
{
    if(SetSelection(Id))Refresh();
}

void FLifeExplorer::At(int32 Tick)
{
    Tick=FMath::Clamp(Tick,0,Entry);
    if(Tick==State.Tick)return;
    Push();
    const auto* Subject=Find(State.Selected);
    State.bBeforeEntry=Subject&&Subject->Entered>Tick;
    State.RelativePage=0;
    State.Tick=Tick;
    State.Page=State.ChildPage=State.SiblingPage=State.ChartPage=State.LinePage=0;
    State.ChartCursor=-1;
    Refresh();
}

void FLifeExplorer::Results(const FLifeFilter& Filter)
{
    Push();
    State.Filter=Filter;
    State.bBeforeEntry=false;
    State.RelativePage=0;
    State.bSiblings=false;
    State.bBodies=false;
    State.bPopulation=false;
    State.Page=State.ChildPage=State.SiblingPage=State.Sort=0;
    State.FocusRegion=State.Pane=1;
    State.Selected=0; // Select the first matching result after the new projection.
    Refresh();
}

namespace
{
using namespace LifeStyle;

class SLifeWindow final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SLifeWindow) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&,TSharedRef<FLifeExplorer> InModel,bool Help,int32 Zoom)
    {
        Model=InModel;
        // ScaleToFit uses the previous paint's allotted area during prepass.
        // Keep that scale and the viewport attachment for the full session.
        ChildSlot[
            SAssignNew(Background,SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).Padding(6)
            [
                SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::Both)
                [SAssignNew(Frame,SBox).WidthOverride(1440).HeightOverride(810)]
            ]
        ];
        Show(InModel,Help,Zoom);
    }

    void Update(bool Help,int32 Zoom,bool Redraw,const FLifePosition* ReturnTo)
    {
        const FLifePage& Page=Model->State;
        const bool SameSheet=Redraw&&Sheet&&!Help&&!Model->Social&&!Page.bBodies&&!Page.bSiblings&&
            Page.bPopulation==bPopulation&&Page.Tick==DisplayedTick&&(!Zoom||Pane==(bPopulation?Page.GraphPane:Page.Pane));
        // A new branch requests a fresh page and focus on the selected node.
        const bool KeepPosition=SameSheet&&(bPopulation||(Page.Page>=0&&Page.bLinear==bOutline));
        FLifePosition Previous;
        if(KeepPosition)Previous=Model->Position();
        Model->ClearBindings();
        if(SameSheet){
            Sheet->SetContent(ReadingArea(Model.ToSharedRef(),Help,Zoom));
        }else{
            Show(Model.ToSharedRef(),Help,Zoom);
        }
        if(ReturnTo&&RestorePosition(*ReturnTo))return;
        if(KeepPosition&&RestorePosition(Previous))return;
        const auto Focus=Model->PreferredFocus.Pin();
        FSlateApplication::Get().SetKeyboardFocus(Focus?Focus:AsShared(),EFocusCause::Navigation);
    }

private:
    TSharedPtr<SBorder> Background;
    TSharedPtr<SBox> Frame;
    TSharedPtr<SBox> Sheet;
    bool bPopulation=false;
    bool bOutline=false;
    int32 Pane=0;
    int32 DisplayedTick=0;

    bool RestorePosition(const FLifePosition& Position)
    {
        if(Position.Zoom!=Model->Zoom)return false;
        if(auto Area=Model->DirectoryScroll.Pin())Area->SetScrollOffset(Position.Directory);
        if(auto Area=Model->BranchScroll.Pin())Area->SetScrollOffset(Position.Branch);
        if(auto Area=Model->CardScroll.Pin())Area->SetScrollOffset(Position.Card);
        if(Position.Control.IsNone())return false;
        const auto Target=FindLifeControl(Frame.ToSharedRef(),Position.Control);
        if(!Target||!Target->SupportsKeyboardFocus()||!Target->IsEnabled())return false;
        // Cancel the compact branch's queued initial centring when going Back.
        if(auto Area=Model->BranchScroll.Pin())Area->ScrollDescendantIntoView(nullptr,false);
        Model->PreferredFocus=Target;
        return FSlateApplication::Get().SetKeyboardFocus(Target,EFocusCause::SetDirectly);
    }

    TSharedRef<SWidget> ReadingArea(TSharedRef<FLifeExplorer> InModel,bool Help,int32 Zoom)
    {
        const FLifePage& Page=InModel->State;
        bPopulation=Page.bPopulation;
        bOutline=Page.bLinear;
        Pane=bPopulation?Page.GraphPane:Page.Pane;
        TSharedRef<SWidget> Body=Help?Instructions(InModel):bPopulation?BuildLumePopulation(InModel):BuildLumeFamily(InModel);
        DisplayedTick=Page.Tick;
        if(Zoom>0)Body=SNew(SDPIScaler).DPIScale(1.f+.5f*Zoom)[Body];
        return Body;
    }

    void Show(TSharedRef<FLifeExplorer> InModel,bool Help,int32 Zoom)
    {
        Sheet.Reset();
        bSliding=false;
        bShowingHelp=Help;
        Background->SetBorderBackgroundColor(FLinearColor(.002f,.007f,.012f,Model->Social?.56f:.91f));
        const FLifePage& Page=Model->State;
        const FString Sea=FString::Printf(TEXT("%s %u    /    %s"),
            Model->bWild?TEXT("WORLD"):TEXT("CLASSIC"),Model->Seed,Page.Tick==Model->Entry?TEXT("PAUSED"):TEXT("PAST"));
        if(Model->Social){
            auto Body=Help?Instructions(InModel):BuildLumeSocial(InModel);
            if(Zoom>0)Body=SNew(SDPIScaler).DPIScale(1.f+.5f*Zoom)[Body];
            const auto Back=ExplorerButton(Help?TEXT("Back"):TEXT("Family"),[InModel]{InModel->Send(ELifeAction::Back);},false,14,TEXT("SocialBack"));
            if(!Model->PreferredFocus.IsValid())Model->PreferredFocus=Back;
            const auto* Subject=Model->Find(Page.Selected);
            const FString Record=FString::Printf(TEXT("%s    /    Era %d    /    Tick %d"),*Sea,Subject?Subject->Era:0,Page.Tick);
            const auto Header=Box(SNew(SHorizontalBox)
                +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4,0,16,0)[Text(TEXT("Social memory"),20,Mint,true)]
                +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Text(Subject?Model->Label(Page.Selected):TEXT(""),18,White,true)]
                +SHorizontalBox::Slot().VAlign(VAlign_Center).HAlign(HAlign_Center)[Text(Record,13,Muted)]
                +SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0)
                    [SNew(SBox).Visibility(!Help&&Model->Social->count?EVisibility::Visible:EVisibility::Collapsed)
                        [ExplorerButton(Model->bHistory?TEXT("Memory"):TEXT("History"),
                            [InModel]{InModel->Send(ELifeAction::History);},true,14,TEXT("SocialHistory"))]]
                +SHorizontalBox::Slot().AutoWidth()[Back]
                +SHorizontalBox::Slot().AutoWidth().Padding(8,0)
                    [ExplorerButton(FString::Printf(TEXT("Size  %d%%"),100+50*Zoom),[InModel]{InModel->Send(ELifeAction::Zoom);},false,14,TEXT("LifeSize"))]
                +SHorizontalBox::Slot().AutoWidth()[ExplorerButton(TEXT("Help"),[InModel]{InModel->Send(ELifeAction::Help);},Help,14,TEXT("LifeHelp"))]
                +SHorizontalBox::Slot().AutoWidth().Padding(8,0,0,0)
                    [ExplorerButton(TEXT("Close"),[InModel]{InModel->Send(ELifeAction::Close);},false,14,TEXT("LifeClose"))],Panel,FMargin(14,12));
            Frame->SetContent(SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight()[Header]
                +SVerticalBox::Slot().FillHeight(1.f).Padding(0,4,0,0)[Body]);
            return;
        }
        const auto Tab=[M=InModel,Help](bool Population){
            return ExplorerButton(Population?TEXT("Population"):TEXT("Family tree"),[M,Population,Help]{
                if(Help)M->Send(ELifeAction::Help);
                if(M->State.bPopulation!=Population||M->State.bSiblings||M->State.bBodies){
                    M->Push();M->State.bPopulation=Population;M->State.bSiblings=M->State.bBodies=false;
                    if(!Help)M->Refresh();
                }
            },!Help&&PageIs(M,Population),16,Population?TEXT("LifePopulation"):TEXT("LifeFamily"));
        };
        const TSharedRef<SWidget> Header=Box(
            SNew(SHorizontalBox)
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(5,0,28,0)[Text(Sea,14,Mint,true)]
            +SHorizontalBox::Slot().AutoWidth()[Tab(false)]
            +SHorizontalBox::Slot().AutoWidth().Padding(8,0)[Tab(true)]
            +SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).HAlign(HAlign_Center)
            [Text(Model->bComplete?FString::Printf(TEXT("%d lives on record"),Model->Rows.Num()):TEXT("Incomplete life history"),14,Model->bComplete?Muted:Gold)]
            +SHorizontalBox::Slot().AutoWidth()[ExplorerButton(TEXT("Back"),[InModel]{InModel->Send(ELifeAction::Back);},false,14,TEXT("LifeBack"))]
            +SHorizontalBox::Slot().AutoWidth().Padding(8,0)
            [ExplorerButton(FString::Printf(TEXT("Size  %d%%"),100+50*Zoom),[InModel]{InModel->Send(ELifeAction::Zoom);},false,14,TEXT("LifeSize"))]
            +SHorizontalBox::Slot().AutoWidth()[ExplorerButton(TEXT("Help"),[InModel]{InModel->Send(ELifeAction::Help);},Help)]
            +SHorizontalBox::Slot().AutoWidth().Padding(8,0,0,0)
            [ExplorerButton(TEXT("Close"),[InModel]{InModel->Send(ELifeAction::Close);},false,14,TEXT("LifeClose"))],Panel,FMargin(14,12));

        // At large type sizes each view arranges its own narrow panes. The
        // fixed navigation and time controls remain reachable at every size.
        const auto Body=ReadingArea(InModel,Help,Zoom);
        Frame->SetContent(SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()[Header]
            +SVerticalBox::Slot().FillHeight(1.f).Padding(0,2)[SAssignNew(Sheet,SBox)[Body]]
            +SVerticalBox::Slot().AutoHeight()[ClockBar(InModel)]);
        if(Help||Page.bSiblings||Page.bBodies)Sheet.Reset();
    }

public:
    virtual bool SupportsKeyboardFocus() const override {return true;}
    virtual FReply OnPreviewKeyDown(const FGeometry&,const FKeyEvent& Event) override
    {
        const FKey K=Event.GetKey();
        if (Model->bEngineView && K == EKeys::F11)
        {
            if (!Event.IsRepeat()) Model->Send(ELifeAction::Simulate);
            return FReply::Handled();
        }
        if(Model->Social){
            if(K==EKeys::F10||K==EKeys::F12)return FReply::Handled();
            if(!bShowingHelp&&!Event.IsRepeat()&&Model->SocialKey(K))return FReply::Handled();
        }
        if(Model->Social&&(K==EKeys::PageUp||K==EKeys::PageDown)&&Model->HandleKey&&Model->HandleKey(K))return FReply::Handled();
        if(K==EKeys::Escape&&Model->HandleKey&&Model->HandleKey(K))return FReply::Handled();
        if(K==EKeys::Slash&&Model->Zoom&&Model->HandleKey&&Model->HandleKey(K))return FReply::Handled();
        if(K==EKeys::Escape||K==EKeys::F5||K==EKeys::F1){
            if(!Event.IsRepeat())Model->Send(K==EKeys::Escape?ELifeAction::Back:K==EKeys::F1?ELifeAction::Help:ELifeAction::Close);
            return FReply::Handled();
        }
        if(K==EKeys::Slash&&Model->SearchBox.IsValid()){
            TSharedPtr<SWidget> Search=Model->SearchBox.Pin();
            if(!Search->HasAnyUserFocusOrFocusedDescendants()){
                RegisterActiveTimer(0.f,FWidgetActiveTimerDelegate::CreateLambda([Search,Owner=Model](double,float){
                    if(Owner->SearchBox.Pin()==Search)FSlateApplication::Get().SetKeyboardFocus(Search,EFocusCause::Navigation);
                    return EActiveTimerReturnType::Stop;
                }));
                return FReply::Handled();
            }
        }
        return FReply::Unhandled();
    }

    virtual FReply OnKeyDown(const FGeometry&,const FKeyEvent& Event) override
    {
        const FKey K=Event.GetKey();
        if(Model->HandleKey&&Model->HandleKey(K))return FReply::Handled();
        if(K==EKeys::End&&!Model->Social){Model->Send(ELifeAction::Live);return FReply::Handled();}
        return FReply::Unhandled();
    }
    virtual FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent&) override
    {
        return FReply::Handled().SetUserFocus(SharedThis(this));
    }

private:
    TSharedPtr<FLifeExplorer> Model;
    bool bShowingHelp=false;
    bool bSliding=false;
    int32 PreviewTick=0;
    static bool PageIs(const TSharedRef<FLifeExplorer>& M,bool Population)
    {
        return !M->State.bSiblings&&!M->State.bBodies&&M->State.bPopulation==Population;
    }

    TSharedRef<SWidget> ClockBar(TSharedRef<FLifeExplorer> M)
    {
        static const FSliderStyle Timeline=[]{
            auto StyleCopy=FCoreStyle::Get().GetWidgetStyle<FSliderStyle>("Slider");
            auto Brush=*FCoreStyle::Get().GetBrush("WhiteBrush");
            Brush.ImageSize=FVector2f(15.f,22.f);
            StyleCopy.SetNormalBarImage(Brush).SetHoveredBarImage(Brush).SetBarThickness(4.f)
                     .SetNormalThumbImage(Brush).SetHoveredThumbImage(Brush);
            return StyleCopy;
        }();
        PreviewTick=M->State.Tick;
        const auto Step=[M](int32 Delta,const TCHAR* Title){
            return ExplorerButton(Title,[M,Delta]{M->At(M->State.Tick+Delta);},false,13);
        };
        return Box(SNew(SHorizontalBox)
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4,0,18,0)[
                SNew(SBox).WidthOverride(146)[SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight()[Text(PreviewTick<M->Oldest?TEXT("RECORD ONLY"):TEXT("VIEW THROUGH"),11,Gold,true)]
                +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(Font(16,true)).ColorAndOpacity(White)
                    .Text_Lambda([this]{return FText::FromString(FLifeExplorer::Time(PreviewTick));})]]]
            +SHorizontalBox::Slot().AutoWidth()[Step(-160,TEXT("-10 s"))]
            +SHorizontalBox::Slot().AutoWidth().Padding(6,0)[Step(-1,TEXT("-1 tick"))]
            +SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(10,0)[
                SNew(SSlider).Tag(TEXT("LifeClock")).Style(&Timeline).MinValue(0.f).MaxValue(float(FMath::Max(M->Entry,1)))
                .Value(float(PreviewTick)).StepSize(1.f).SliderBarColor(FLinearColor(.18f,.33f,.39f)).SliderHandleColor(Mint)
                .OnMouseCaptureBegin_Lambda([this]{bSliding=true;})
                .OnMouseCaptureEnd_Lambda([this]{bSliding=false;Model->At(PreviewTick);})
                .OnValueChanged_Lambda([this](float Value){
                    PreviewTick=FMath::Clamp(FMath::RoundToInt(Value),0,Model->Entry);
                    if(!bSliding)Model->At(PreviewTick);
                })]
            +SHorizontalBox::Slot().AutoWidth().Padding(6,0)[Step(1,TEXT("+1 tick"))]
            +SHorizontalBox::Slot().AutoWidth()[Step(160,TEXT("+10 s"))]
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(15,0,6,0)[Text(TEXT("Tick"),14,Muted)]
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[
                SNew(SBox).WidthOverride(126)[SNew(SEditableTextBox).Tag(TEXT("LifeTick"))
                    .Font(Font(14)).SelectAllTextWhenFocused(true).Text(FText::AsNumber(PreviewTick,&FNumberFormattingOptions::DefaultNoGrouping()))
                    .OnTextCommitted_Lambda([M](const FText& TextIn,ETextCommit::Type Why){
                        int32 Tick=0;
                        if(Why==ETextCommit::OnEnter&&LexTryParseString(Tick,*TextIn.ToString()))M->At(Tick);
                    })]]
            +SHorizontalBox::Slot().AutoWidth().Padding(10,0,0,0)
            [ExplorerButton(TEXT("Latest"),[M]{M->At(M->Entry);},false,14,TEXT("LifeLatest"))],
            Panel,FMargin(16,12));
    }

    static TSharedRef<SWidget> Instructions(TSharedRef<FLifeExplorer> M)
    {
        auto List=SNew(SVerticalBox);
        auto Line=[List](const TCHAR* Title,const TCHAR* Copy){
            List->AddSlot().AutoHeight().Padding(0,12)
            [
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(245)[Text(Title,16,Mint,true)]]
                +SHorizontalBox::Slot().FillWidth(1.f)[SNew(STextBlock).Font(Font(15)).Text(FText::FromString(Copy)).AutoWrapText(true).ColorAndOpacity(White)]
            ];
        };
        List->AddSlot().AutoHeight().Padding(0,0,0,14)[Text(TEXT("Exploring your world"),26,White,true)];
        Line(TEXT("Find a Lume"),TEXT("Press / to search by name or #ID. Combine Alive or Dead with a founder, generation or any of the five inherited traits."));
        Line(TEXT("Family tree"),TEXT("Pick a relative to centre its branch. Track a Lume to find it again or compare traits. Marks last until you restart or load a world."));
        Line(TEXT("Outline"),TEXT("Choose Outline or press O on a branch to see dated relatives. Pick a parent, sibling or child to explore their branch. Back restores the previous list and date."));
        if(M->bSocial){
            Line(TEXT("Social memory"),TEXT("Press M on a life card. H switches between memory and the pair’s history. Page Up and Page Down scroll the history or an enlarged pane."));
            Line(TEXT("History"),TEXT("Use Left and Right to change neighbours. R filters for a second sighting as nearest after more than 300 units apart. V opens the other Lume’s memory when available."));
        }
        Line(TEXT("Population"),TEXT("Choose a founder to compare a line with the whole world. Select a trait bar for the exact list of living Lumes in that interval."));
        Line(TEXT("Siblings"),TEXT("Press S on a branch or life card. Compare children of the same parent through the selected tick. Left and Right page through siblings. Page Up and Page Down scroll."));
        if(M->bShowBodies)Line(TEXT("Bodies"),TEXT("Press B on a life card to compare three generations. M matches growth to the selected Lume or restores actual ages. The recorded poses keep their own dates."));
        Line(TEXT("Time"), M->bEngineView
            ? TEXT("The slider changes the family record. The world stays paused at the present.")
            : TEXT("The slider changes the record without moving the world. Enter a tick for a precise view. The last five minutes can be revisited. Recent recordings have a separate limit."));
        Line(TEXT("Keyboard"),TEXT("Tab moves between controls. Enter or Space activates a button. Esc takes you back one step. F5 closes the explorer."));
        Line(TEXT("Return"), M->bEngineView
            ? TEXT("Follow a living Lume or close the explorer to see the world again. F11 returns to Simulate.")
            : TEXT("Follow a living Lume or visit a moment on pause. Close restores your earlier view. Press End in play to return to live time."));
        List->AddSlot().AutoHeight().Padding(0,12).HAlign(HAlign_Left)[ExplorerButton(
            M->bReduced?TEXT("Reduced motion on"):TEXT("Reduced motion off"),
            [M]{M->Send(ELifeAction::Motion);},M->bReduced)];
        return Box(SNew(SScrollBox).AnimateWheelScrolling(!M->bReduced)
            .ScrollWhenFocusChanges(EScrollWhenFocusChanges::InstantScroll)
            +SScrollBox::Slot()[List],Navy,M->Zoom?FMargin(20,14):FMargin(110,34));
    }
};
}

TSharedRef<SWidget> MakeLifeWindow(TSharedRef<FLifeExplorer> Model,bool Help,int32 Zoom)
{
    return SNew(SLifeWindow,Model,Help,Zoom);
}

void UpdateLifeWindow(const TSharedRef<SWidget>& Window,bool Help,int32 Zoom,bool Redraw,const FLifePosition* ReturnTo)
{
    StaticCastSharedRef<SLifeWindow>(Window)->Update(Help,Zoom,Redraw,ReturnTo);
}
