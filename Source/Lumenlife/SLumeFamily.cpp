#include "SLumeFamily.h"
#if UE_BUILD_SHIPPING
// Slate captures __FILE__ in each widget. Keep only the source name.
#line 5 "SLumeFamily.cpp"
#endif
#include "LifeExplorer.h"
#include "FamilyBranch.h"
#include "LifeQuery.h"
#include "LifeStyle.h"
#include "SLumeFamilyArt.h"
#include "SLumeSiblings.h"
#include "SLumeBodies.h"
#include "LumenCore.h"
#include "Wildlife.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace LumeFamily
{
    class SFamilyScroll final : public SScrollBox
    {
    public:
        void OnFocusChanging(const FWeakWidgetPath& Previous,const FWidgetPath& Next,const FFocusEvent& Event) override
        {
            // Pointer focus must not move the hit target between down and up.
            // A restored position already has an offset. Tab and arrows still reveal their target.
            if(Event.GetCause()==EFocusCause::Mouse||Event.GetCause()==EFocusCause::SetDirectly)return;
            SScrollBox::OnFocusChanging(Previous,Next,Event);
        }
    };

    class SFamilySearch final : public SEditableTextBox
    {
    public:
        void Construct(const FArguments& Args)
        {
            SEditableTextBox::Construct(Args);
            EditableText->SetHintTextOpacity(.86f);
        }
    };

    static FName TagId(const TCHAR* Stem,int32 Id)
    {
        return FName(*FString::Printf(TEXT("%s%d"),Stem,Id));
    }
    static TSharedRef<STextBlock> Note(const FString& Label,FLinearColor Ink=Muted)
    {
        return SNew(STextBlock).Font(Font(13)).Text(FText::FromString(Label)).AutoWrapText(true).ColorAndOpacity(Ink);
    }
    static TSharedRef<SWidget> Number(const FString& Label,float Width,FLinearColor Ink=White)
    {
        return SNew(SBox).WidthOverride(Width).HAlign(HAlign_Right).VAlign(VAlign_Center)[Text(Label,13,Ink)];
    }
    static TSharedRef<SWidget> Scroll(TSharedRef<SWidget> Content,bool Instant,TWeakPtr<SScrollBox>& Binding)
    {
        const auto Area=SNew(SFamilyScroll).AnimateWheelScrolling(!Instant).ScrollBarThickness(FVector2f(6,6))
            .ScrollWhenFocusChanges(EScrollWhenFocusChanges::InstantScroll)
            + SScrollBox::Slot().Padding(0,0,4,0)[Content];
        Binding=Area;
        return Area;
    }
    static TSharedRef<SWidget> Key(const FString& Label,TFunction<void()> OnClick,bool ActiveKey=false,FName NameTag=NAME_None)
    {
        return ExplorerButton(Label,MoveTemp(OnClick),ActiveKey,13,NameTag);
    }
    static TSharedRef<SWidget> Status(const FLifeRow& Row)
    {
        return Text(Row.Death?TEXT("Dead"):TEXT("Alive"),13,Row.Death?Muted:Mint);
    }
    static TSharedRef<SWidget> TrackFlag(bool Tracked)
    {
        return Text(Tracked?TEXT("Tracked"):TEXT(""),12,Gold);
    }
    static int32 MaxPage(int32 Count,int32 Size){return FMath::Max(0,Count-1)/Size;}
    static bool HasFocus(const TSharedPtr<SWidget>& Widget)
    {
        return Widget&&(Widget->HasKeyboardFocus()||Widget->HasFocusedDescendants());
    }

    class SFamilySheet final : public SCompoundWidget
    {
    public:
        SLATE_BEGIN_ARGS(SFamilySheet) {}
        SLATE_END_ARGS()

        void Construct(const FArguments&,TSharedRef<FLifeExplorer> InModel)
        {
            Model=InModel;
            const FLifePage& State=Model->State;
            SAssignNew(Search,SFamilySearch).Tag(TEXT("LifeSearch"))
                .HintText(FText::FromString(TEXT("Search name or #ID    /"))).ForegroundColor(White)
                .Text(FText::FromString(State.Filter.Search)).Font(Font())
                .MaximumLength(60).Padding(FMargin(9,6)).AllowContextMenu(false)
                .RevertTextOnEscape(false).SelectAllTextWhenFocused(true)
                .OnTextChanged(this,&SFamilySheet::SearchChanged)
                .OnTextCommitted(this,&SFamilySheet::SearchCommitted);
            Model->SearchBox=Search;
            TWeakPtr<SFamilySheet> Weak=SharedThis(this);
            Model->HandleKey=[Weak](FKey Code){
                const auto Sheet=Weak.Pin();
                return Sheet&&Sheet->Handle(Code);
            };
            TSharedRef<SVerticalBox> Left=SNew(SVerticalBox);
            Left->AddSlot().AutoHeight().Padding(0,0,0,8)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().VAlign(VAlign_Center)[Text(TEXT("All Lumes"),18,White,true)]
                + SHorizontalBox::Slot().AutoWidth()[Key(TEXT("Filters"),[this]{ShowFilters();},false,TEXT("LifeFilters"))]
            ];
            Left->AddSlot().AutoHeight()[Search.ToSharedRef()];
            Left->AddSlot().AutoHeight().Padding(0,8,0,0)[SAssignNew(Directory,SBox)];
            if(Model->Zoom>0){
                Branch=SNew(SBox);
                Card=SNew(SBox);
                Rebuild();
                CompactLayout(Left);
                return;
            }
            ChildSlot
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().Padding(0,0,2,0)
                [SNew(SBox).WidthOverride(314)[Box(Scroll(Left,Model->bReduced,Model->DirectoryScroll),Panel,FMargin(14,12,7,10))]]
                + SHorizontalBox::Slot().FillWidth(1)
                [Box(Scroll(SAssignNew(Branch,SBox),Model->bReduced,Model->BranchScroll),Navy,FMargin(16,12,8,10))]
                + SHorizontalBox::Slot().AutoWidth().Padding(2,0,0,0)
                [SNew(SBox).WidthOverride(420)[Box(Scroll(SAssignNew(Card,SBox),Model->bReduced,Model->CardScroll),Panel,FMargin(14,12,6,10))]]
            ];
            Rebuild();
            if(State.FocusRegion==2)Model->PreferredFocus=Search;
            else if(State.FocusRegion==1&&!Rows.IsEmpty()){
                const int32 At=Query.Results.IndexOfByKey(State.Selected)-State.Page*PageSize;
                Model->PreferredFocus=Rows.IsValidIndex(At)?Rows[At]:Rows[0];
            }
            else if(State.FocusRegion>=3)Model->PreferredFocus=CardFocus();
            else Model->PreferredFocus=Centre;
        }

    private:
        static constexpr int32 PageSize=6;
        static constexpr int32 TierSize=3;
        TSharedPtr<FLifeExplorer> Model;
        FLifeQuery Query;
        TSharedPtr<SFamilySearch> Search;
        TSharedPtr<SBox> Directory,Branch,Card;
        TSharedPtr<SBox> CompactBody;
        TSharedPtr<SWidget> Centre,TrackButton,SocialButton,SiblingButton,BodiesButton;
        TSharedPtr<SWidget> CardFocus() const
        {
            if(Model->State.FocusRegion==5&&SiblingButton)return SiblingButton;
            if(Model->State.FocusRegion==6&&BodiesButton)return BodiesButton;
            return Model->State.FocusRegion==4&&SocialButton?SocialButton:TrackButton;
        }
        void CompareSiblings()
        {
            auto& State=Model->State;
            if(!Model->Find(State.Selected)||State.bSiblings||Editing||ShowingPath)return;
            if(HasFocus(SiblingButton))State.FocusRegion=5;
            Model->Push();
            State.bSiblings=true;
            State.ComparisonPage=0;
            Model->Refresh();
        }
        void CompareBodies()
        {
            auto& State=Model->State;
            if(!Model->bShowBodies||!Model->Find(State.Selected)||Editing||ShowingPath||State.bBodies)return;
            if(HasFocus(BodiesButton))State.FocusRegion=6;
            Model->Push();
            State.bBodies=true;State.bBodyMatched=false;
            Model->Refresh();
        }
        void SocialMemory()
        {
            Model->State.FocusRegion=4;
            Model->SocialPane=Model->SocialPeer=0;
            Model->Send(ELifeAction::Social,Model->State.Selected);
        }
        TArray<TSharedPtr<SWidget>> Rows;
        TMap<int32,TSharedPtr<SWidget>> Nodes;
        TArray<int32> Peers,Buds;
        bool Editing=false;
        FLifeFilter Draft;
        TSharedPtr<SEditableTextBox> Low[6],High[6],Founder;
        TSharedPtr<STextBlock> Error,Explanation;

        // At large type sizes attach a single pane. Off-screen controls then
        // cannot take tab focus, and the tabs remain visible while scrolling.
        void SwitchPane(int32 Pane,bool FocusSearch=false)
        {
            auto& State=Model->State;
            if(State.Pane!=Pane)Model->Push();
            State.Pane=Pane;
            State.FocusRegion=Pane==2?3:FocusSearch?2:Pane;
            Model->Refresh();
        }
        void ShowCompact(TSharedRef<SWidget> Content,bool CentreSelection)
        {
            const bool CentreTree=CentreSelection&&!Model->State.bLinear;
            const auto ScrollArea=SNew(SFamilyScroll)
                .ScrollWhenFocusChanges(EScrollWhenFocusChanges::InstantScroll)
                .NavigationDestination(CentreTree?EDescendantScrollDestination::Center:EDescendantScrollDestination::IntoView)
                .ScrollBarThickness(FVector2f(9,9)).ScrollBarAlwaysVisible(true)
                .AnimateWheelScrolling(!Model->bReduced)
                + SScrollBox::Slot().Padding(0,0,7,0)[Content];
            CompactBody->SetContent(Box(ScrollArea, CentreSelection?Navy:Panel, FMargin(12,8,4,8)));
            if(CentreSelection)Model->BranchScroll=ScrollArea;
            else if(Model->State.Pane==2)Model->CardScroll=ScrollArea;
            else if(!Editing)Model->DirectoryScroll=ScrollArea;
            if(CentreTree&&Centre)ScrollArea->ScrollDescendantIntoView(Centre,false,EDescendantScrollDestination::Center);
        }
        void CompactLayout(TSharedRef<SWidget> DirectoryPane)
        {
            const auto& State=Model->State;
            const int32 Pane=State.Pane;
            ChildSlot
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,3)
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth()
                    [Key(TEXT("Directory"),[this]{SwitchPane(1,true);},Pane==1,TEXT("LifeDirectoryTab"))]
                    + SHorizontalBox::Slot().AutoWidth().Padding(5,0)
                    [Key(TEXT("Branch"),[this]{SwitchPane(0);},Pane==0,TEXT("LifeBranchTab"))]
                    + SHorizontalBox::Slot().AutoWidth()
                    [Key(TEXT("Life card"),[this]{SwitchPane(2);},Pane==2,TEXT("LifeCardTab"))]
                    + SHorizontalBox::Slot().AutoWidth().Padding(5,0,0,0)
                    [SNew(SBox).Visibility(Pane==0&&Model->Find(State.Selected)?EVisibility::Visible:EVisibility::Collapsed)
                        .IsEnabled_Lambda([this]{return !Editing&&!ShowingPath;})[OutlineSwitch()]]
                    + SHorizontalBox::Slot().AutoWidth().Padding(5,0,0,0)
                    [SNew(SBox).Visibility(Pane==0&&Model->Find(State.Selected)?EVisibility::Visible:EVisibility::Collapsed)
                        .IsEnabled_Lambda([this]{return !Editing&&!ShowingPath;})
                        [Key(TEXT("Siblings"),[this]{CompareSiblings();},false,TEXT("LifeBranchSiblings"))]]
                    + SHorizontalBox::Slot().AutoWidth()
                    [SNew(SBox).Visibility(Model->bShowBodies&&Pane==0&&Model->Find(State.Selected)?EVisibility::Visible:EVisibility::Collapsed)
                        .IsEnabled_Lambda([this]{return !Editing&&!ShowingPath;})
                        [Key(TEXT("Bodies"),[this]{CompareBodies();},false,TEXT("LifeBranchBodies"))]]
                    + SHorizontalBox::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0,0,8,0)
                    [Text(Model->Find(State.Selected)?Model->Label(State.Selected):TEXT("All Lumes"),14,Mint,true)]
                ]
                + SVerticalBox::Slot().FillHeight(1)[SAssignNew(CompactBody,SBox)]
            ];
            if(Pane==1){
                ShowCompact(DirectoryPane,false);
                Model->PreferredFocus=Search;
                if(State.FocusRegion==1&&!Rows.IsEmpty()){
                    const int32 At=Query.Results.IndexOfByKey(State.Selected)-State.Page*PageSize;
                    Model->PreferredFocus=Rows.IsValidIndex(At)?Rows[At]:Rows[0];
                }
            }else{
                Model->SearchBox.Reset();
                if(Pane==2){
                    ShowCompact(Card.ToSharedRef(),false);
                    Model->PreferredFocus=CardFocus();
                }else{
                    ShowCompact(Branch.ToSharedRef(),true);
                    Model->PreferredFocus=Centre;
                }
            }
        }

        FReply OnPreviewKeyDown(const FGeometry&,const FKeyEvent& Event) override
        {
            const FKey Code=Event.GetKey();
            if(Code==EKeys::O&&!Editing&&!ShowingPath&&HasFocus(Branch)&&Model->Find(Model->State.Selected)){
                if(!Event.IsRepeat())ToggleOutline();
                return FReply::Handled();
            }
            if(Code!=EKeys::Escape&&Handle(Code))return FReply::Handled();
            return FReply::Unhandled();
        }
        void SearchChanged(const FText& Value)
        {
            if(!Directory||Model->State.Filter.Search==Value.ToString())return;
            Model->State.Filter.Search=Value.ToString();
            Model->State.Page=0;
            Query.Rebuild(*Model);
            DrawDirectory();
            if(!Editing&&!ShowingPath)DrawBranch();
        }
        void SearchCommitted(const FText&,ETextCommit::Type Type)
        {
            if(Type==ETextCommit::OnEnter&&Query.Results.Num()&&!Editing)Pick(Query.Results[0],2);
        }
        void Pick(int32 Id,int32 From=0)
        {
            if(!Model->Find(Id))return;
            Model->State.FocusRegion=From;
            constexpr int32 DirectoryRegion=1;
            if(From==DirectoryRegion&&Model->State.Page>=0&&!CompactBody&&!Editing&&!ShowingPath){
                PickDirectoryRow(Id);
                return;
            }
            Model->Select(Id);
            Model->State.FocusRegion=0;
        }
        void PickDirectoryRow(int32 Id)
        {
            // The query and page haven't changed. Leave the focused button,
            // neighbouring rows, filter chips and scroll areas attached.
            auto& State=Model->State;
            const int32 DirectoryPage=State.Page;
            if(!Model->SetSelection(Id))return;
            State.Page=DirectoryPage;
            const FName SelectedTag=TagId(TEXT("LifeRow"),Id);
            for(const auto& Row:Rows){
                const bool Selected=Row->GetTag()==SelectedTag;
                StaticCastSharedPtr<SButton>(Row)->SetButtonStyle(&ExplorerButtonStyle(Selected));
                if(Selected)Model->PreferredFocus=Row;
            }
            EventPage=0;
            AllEvents=false;
            DrawBranch();
            DrawCard();
        }
        void Rebuild()
        {
            Query.Rebuild(*Model);
            if(!Model->State.bBeforeEntry&&!Model->Find(Model->State.Selected)&&!Model->Rows.IsEmpty())
                Model->State.Selected=Query.Results.IsEmpty()?Model->Rows.Last().Id:Query.Results[0];
            DrawDirectory();
            DrawBranch();
            DrawCard();
        }
        void FilterBy(const FLifeFilter& Filter)
        {
            Model->Push();
            Model->State.Filter=Filter;
            Model->State.Page=0;
            if(Model->Zoom>0)Model->State.Pane=1;
            Model->State.FocusRegion=1;
            Model->Refresh();
        }
        bool Handle(FKey Code)
        {
            if(Code==EKeys::Slash&&CompactBody&&!Model->SearchBox.IsValid()){
                SwitchPane(1,true);return true;
            }
            if(ShowingPath&&Code==EKeys::Escape){CancelFilters();return true;}
            if(Editing){
                if(Code==EKeys::Escape){CancelFilters();return true;}
                if(Code==EKeys::Enter){
                    bool Numeric=HasFocus(Founder);
                    for(int32 I=0;I<6;++I)Numeric|=HasFocus(Low[I])||HasFocus(High[I]);
                    if(Numeric){Apply();return true;}
                }
                return false;
            }
            if(HasFocus(Search)){
                if(Code==EKeys::Escape){
                    // Once the field is clear let the host pop the previous
                    // pane. Switching panes here would push a new history entry.
                    if(CompactBody&&Search->GetText().IsEmpty())return false;
                    Search->SetText(FText::GetEmpty());
                    if(!CompactBody)FSlateApplication::Get().SetKeyboardFocus(Centre);
                    return true;
                }
                if(Code==EKeys::Down&&!Rows.IsEmpty()){
                    FSlateApplication::Get().SetKeyboardFocus(Rows[0],EFocusCause::Navigation);
                    return true;
                }
                return false;
            }
            if(Code==EKeys::B&&Model->bShowBodies&&BodiesButton&&!ShowingPath){
                CompareBodies();
                return true;
            }
            if(Code==EKeys::M&&SocialButton&&!ShowingPath){
                SocialMemory();
                return true;
            }
            if(Code==EKeys::S&&SiblingButton&&!ShowingPath){
                CompareSiblings();
                return true;
            }
            const auto Focus=FSlateApplication::Get().GetKeyboardFocusedWidget();
            const int32 Index=Rows.IndexOfByKey(Focus);
            if(Index!=INDEX_NONE){
                int32 Jump=0;
                if(Code==EKeys::Up)Jump=-1;
                else if(Code==EKeys::Down)Jump=1;
                else if(Code==EKeys::PageUp)Jump=-PageSize;
                else if(Code==EKeys::PageDown)Jump=PageSize;
                else if(Code==EKeys::Home)Jump=-Query.Results.Num();
                else if(Code==EKeys::End)Jump=Query.Results.Num();
                else return false;
                const int32 Target=FMath::Clamp(Model->State.Page*PageSize+Index+Jump,0,Query.Results.Num()-1);
                if(Model->State.Page!=Target/PageSize){
                    Model->State.Page=Target/PageSize;
                    DrawDirectory();
                }
                FSlateApplication::Get().SetKeyboardFocus(Rows[Target%PageSize],EFocusCause::Navigation);
                return true;
            }
            const int32* Here=Nodes.FindKey(Focus);
            if(!Here)return false;
            const FLifeRow* Life=Model->Find(*Here);
            if(!Life)return false;
            int32 Id=0;
            if(Code==EKeys::Up)Id=Life->Parent;
            else if(Code==EKeys::Down){
                const auto Children=Query.Children(*Model,*Here);
                if(!Children.IsEmpty())Id=Children[0];
            }
            else if(Code==EKeys::Left||Code==EKeys::Right){
                const auto Siblings=Query.Children(*Model,Life->Parent);
                const int32 At=Siblings.IndexOfByKey(*Here)+(Code==EKeys::Right?1:-1);
                if(Siblings.IsValidIndex(At))Id=Siblings[At];
            }
            else return false;
            if(Id)Pick(Id);
            return true;
        }

        TSharedRef<SWidget> Entry(const FLifeRow& Row)
        {
            const bool Selected=Row.Id==Model->State.Selected;
            const int32 Sort=Model->State.Sort;
            FString Detail=FString::Printf(TEXT("G%d  /  Era %d"),Row.Gen,Row.Era);
            if(Sort==FLifeQuery::ChildrenFirst)Detail=FString::Printf(TEXT("%d children"),Query.Direct[Row.Id]);
            if(Sort>=FLifeQuery::Trait0)Detail=FString::Printf(TEXT("%d%%  /  G%d"),Model->Percent(Row,Sort-FLifeQuery::Trait0),Row.Gen);
            TSharedRef<SWidget> Item=SNew(SButton).Tag(TagId(TEXT("LifeRow"),Row.Id))
                .ButtonStyle(&ExplorerButtonStyle(Selected)).ContentPadding(FMargin(6,4)).HAlign(HAlign_Fill)
                .OnClicked_Lambda([this,Id=Row.Id]{Pick(Id,1);return FReply::Handled();})
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,6,0)
                    [SNew(SLifePortrait).Life(Row).Size(42)]
                    + SHorizontalBox::Slot().VAlign(VAlign_Center)
                    [
                        SNew(SVerticalBox)
                        + SVerticalBox::Slot().AutoHeight()
                        [SNew(SHorizontalBox)
                            + SHorizontalBox::Slot()[Text(Model->Label(Row.Id),14,White,true)]
                            + SHorizontalBox::Slot().AutoWidth()[TrackFlag(Model->Tracked.Contains(Row.Id))]]
                        + SVerticalBox::Slot().AutoHeight()
                        [SNew(SHorizontalBox)
                            + SHorizontalBox::Slot().AutoWidth().Padding(0,0,12,0)[Status(Row)]
                            + SHorizontalBox::Slot()[Text(Detail,12,Muted)]]
                    ]
                ];
            Rows.Add(Item);
            return Item;
        }
        void DrawDirectory()
        {
            FLifePage& State=Model->State;
            const auto& F=State.Filter;
            Rows.Reset();
            const auto List=SNew(SVerticalBox);
            const auto States=SNew(SHorizontalBox);
            const TCHAR* Labels[]={TEXT("All"),TEXT("Alive"),TEXT("Dead")};
            const TCHAR* Tags[]={TEXT("LifeAll"),TEXT("LifeAlive"),TEXT("LifeDead")};
            for(int32 I=0;I<3;++I){
                States->AddSlot().Padding(I?3.f:0.f,0,0,0)
                [Key(Labels[I],[this,I]{auto Next=Model->State.Filter;Next.Status=I;FilterBy(Next);},F.Status==I,Tags[I])];
            }
            List->AddSlot().AutoHeight()[States];
            const auto Chips=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(4,4));
            int32 ActiveCount=0;
            auto Add=[&](const FString& Caption,TFunction<void(FLifeFilter&)> Remove){
                ++ActiveCount;
                Chips->AddSlot()[Key(Caption+TEXT("  ×"),[this,Remove=MoveTemp(Remove)]{
                    auto Next=Model->State.Filter;Remove(Next);FilterBy(Next);
                })];
            };
            if(F.bTracked)Add(TEXT("Tracked"),[](FLifeFilter& Next){Next.bTracked=false;});
            if(F.Root)Add(Model->Find(F.Root)?Model->Label(F.Root):TEXT("Line"),[](FLifeFilter& Next){Next.Root=0;});
            if(F.DescendantOf)Add(TEXT("Descendants"),[](FLifeFilter& Next){Next.DescendantOf=0;});
            if(F.MinGen!=1||F.MaxGen!=MAX_int32)Add(FString::Printf(TEXT("Gen %d–%s"),F.MinGen,F.MaxGen==MAX_int32?TEXT("all"):*FString::FromInt(F.MaxGen)),
                [](FLifeFilter& Next){Next.MinGen=1;Next.MaxGen=MAX_int32;});
            for(int32 I=0;I<5;++I){
                if(F.Min[I]||F.Max[I]!=100)Add(FString::Printf(TEXT("%s %d–%d%%"),Model->TraitName(I),F.Min[I],F.Max[I]),
                    [I](FLifeFilter& Next){Next.Min[I]=0;Next.Max[I]=100;});
            }
            if(ActiveCount||F.Status||!F.Search.IsEmpty()){
                Chips->AddSlot()[Key(TEXT("Clear all"),[this]{FilterBy(FLifeFilter{});},false,TEXT("LifeClear"))];
                List->AddSlot().AutoHeight().Padding(0,7,0,0)[Chips];
            }
            const TCHAR* Orders[]={TEXT("Newest"),TEXT("First seen"),TEXT("Name"),TEXT("Generation"),TEXT("Children")};
            const TCHAR* Sort=State.Sort<FLifeQuery::Trait0?Orders[State.Sort]:Model->TraitName(State.Sort-FLifeQuery::Trait0);
            List->AddSlot().AutoHeight().Padding(0,7)
            [SNew(SHorizontalBox)
                + SHorizontalBox::Slot().VAlign(VAlign_Center)[Text(FString::Printf(TEXT("%d of %d"),Query.Results.Num(),Model->Rows.Num()),13,Muted)]
                + SHorizontalBox::Slot().AutoWidth()[Key(FString(TEXT("Sort  ·  "))+Sort,[this]{
                    Model->State.Sort=(Model->State.Sort+1)%FLifeQuery::OrderCount;
                    Model->State.Page=0;Model->State.FocusRegion=1;Model->Refresh();
                },false,TEXT("LifeSort"))]];
            const int32 Last=MaxPage(Query.Results.Num(),PageSize);
            if(State.Page<0)State.Page=FMath::Max(0,Query.Results.IndexOfByKey(State.Selected))/PageSize;
            State.Page=FMath::Clamp(State.Page,0,Last);
            const int32 First=State.Page*PageSize;
            for(int32 I=First;I<First+PageSize&&I<Query.Results.Num();++I)
                List->AddSlot().AutoHeight().Padding(0,2)[Entry(*Model->Find(Query.Results[I]))];
            if(Last){
                auto PageBy=[this,Last](int32 Delta){
                    Model->State.Page=(Model->State.Page+Last+1+Delta)%(Last+1);DrawDirectory();
                };
                List->AddSlot().AutoHeight().Padding(0,9,0,0)
                [SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth()[Key(TEXT("Prev"),[PageBy]{PageBy(-1);},false,TEXT("LifePrev"))]
                    + SHorizontalBox::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
                    [Text(FString::Printf(TEXT("%d / %d"),State.Page+1,Last+1),13,Muted)]
                    + SHorizontalBox::Slot().AutoWidth()[Key(TEXT("Next"),[PageBy]{PageBy(1);},false,TEXT("LifeNext"))]];
            }
            if(Rows.IsEmpty()){
                List->AddSlot().AutoHeight().Padding(0,14)[Note(F.Status==1&&Model->Rows.Num()&&
                    !Model->Rows.ContainsByPredicate([](const FLifeRow& R){return R.Death==0;})?
                    TEXT("No Lumes are alive at this time."):TEXT("No Lumes match these filters. Try a wider range or clear all."))];
            }
            Directory->SetContent(List);
        }

        static TSharedRef<SEditableTextBox> Bound(FName NameTag,int32 Value,bool Blank=false)
        {
            return SNew(SEditableTextBox).Tag(NameTag).MaximumLength(10).Font(Font(14))
                .Padding(FMargin(9,6)).AllowContextMenu(false).SelectAllTextWhenFocused(true)
                .Text(Blank?FText::GetEmpty():FText::FromString(FString::FromInt(Value)));
        }
        void ShowFilters()
        {
            if(Editing){CancelFilters();return;}
            Editing=true;
            ShowingPath=false;
            Model->SearchBox=Search;
            Draft=Model->State.Filter;
            const auto Form=SNew(SVerticalBox);
            Form->AddSlot().AutoHeight().Padding(0,1,0,14)[Text(TEXT("Filter Lumes"),19,White,true)];
            Founder=Bound(TEXT("LifeFounder"),Draft.Root,!Draft.Root);
            Form->AddSlot().AutoHeight().Padding(0,0,0,8)
            [SNew(SHorizontalBox)
                + SHorizontalBox::Slot().VAlign(VAlign_Center)[Text(TEXT("Founder ID"),14)]
                + SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(145)[Founder.ToSharedRef()]]
                + SHorizontalBox::Slot().AutoWidth().Padding(6,0,0,0)
                [Key(TEXT("This line"),[this]{
                    if(const auto* R=Model->Find(Model->State.Selected))Founder->SetText(FText::FromString(FString::FromInt(R->Root)));
                })]
                + SHorizontalBox::Slot().AutoWidth().Padding(6,0,0,0)[Key(TEXT("Any"),[this]{Founder->SetText(FText::GetEmpty());})]];
            Form->AddSlot().AutoHeight().Padding(0,5)
            [SNew(SHorizontalBox)
                + SHorizontalBox::Slot()[Text(TEXT("Inclusive range"),13,Muted)]
                + SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(145)[Text(TEXT("Minimum"),13,Muted)]]
                + SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(145)[Text(TEXT("Maximum"),13,Muted)]]];
            for(int32 J=0;J<6;++J){
                const int32 I=(J+5)%6;
                Low[I]=Bound(TagId(TEXT("LifeMin"),I),I==5?Draft.MinGen:Draft.Min[I]);
                High[I]=Bound(TagId(TEXT("LifeMax"),I),I==5?Draft.MaxGen:Draft.Max[I],I==5&&Draft.MaxGen==MAX_int32);
                Form->AddSlot().AutoHeight().Padding(0,3)
                [SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().VAlign(VAlign_Center)
                    [Text(I==5?TEXT("Generation"):FString(Model->TraitName(I))+TEXT(" (%)"),14)]
                    + SHorizontalBox::Slot().AutoWidth().Padding(6,0,0,0)[SNew(SBox).WidthOverride(140)[Low[I].ToSharedRef()]]
                    + SHorizontalBox::Slot().AutoWidth().Padding(6,0,0,0)[SNew(SBox).WidthOverride(140)[High[I].ToSharedRef()]]];
            }
            Form->AddSlot().AutoHeight().Padding(0,12,0,3).HAlign(HAlign_Left)
            [SNew(SButton).Tag(TEXT("LifeTracked")).ButtonStyle(&ExplorerButtonStyle()).ContentPadding(FMargin(12,8))
                .OnClicked_Lambda([this]{Draft.bTracked=!Draft.bTracked;return FReply::Handled();})
                [SNew(STextBlock).Font(Font(14)).ColorAndOpacity(Gold)
                    .Text_Lambda([this]{return FText::FromString(Draft.bTracked?TEXT("Tracked only   ·   On"):TEXT("Tracked only   ·   Off"));})]];
            Form->AddSlot().AutoHeight().Padding(0,5)[Note(TEXT("Use whole numbers. Leave a box blank to remove its limit."))];
            Form->AddSlot().AutoHeight().Padding(0,1,0,7)[SAssignNew(Error,STextBlock).Font(Font(13)).ColorAndOpacity(Gold).AutoWrapText(true)];
            Form->AddSlot().AutoHeight()
            [SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth()[Key(TEXT("Clear all"),[this]{FilterBy(FLifeFilter{});})]
                + SHorizontalBox::Slot().HAlign(HAlign_Right).Padding(0,0,8,0)[Key(TEXT("Cancel"),[this]{CancelFilters();})]
                + SHorizontalBox::Slot().AutoWidth()[Key(TEXT("Apply filters"),[this]{Apply();},true,TEXT("LifeApply"))]];
            Branch->SetContent(Form);
            if(CompactBody){
                Model->SearchBox.Reset();
                ShowCompact(Branch.ToSharedRef(),false);
            }
            FSlateApplication::Get().SetKeyboardFocus(Founder,EFocusCause::Navigation);
        }
        void CancelFilters()
        {
            Editing=ShowingPath=false;
            if(CompactBody){SwitchPane(Model->State.Pane,true);return;}
            Model->SearchBox=Search;
            DrawBranch();
            FSlateApplication::Get().SetKeyboardFocus(Centre,EFocusCause::Navigation);
        }
        void Apply()
        {
            auto Parse=[](const TSharedPtr<SEditableTextBox>& Editor,int32 Default)->int32{
                const FString Value=Editor->GetText().ToString().TrimStartAndEnd();
                if(Value.IsEmpty())return Default;
                for(TCHAR C:Value)if(C<'0'||C>'9')return INDEX_NONE;
                const int64 N=FCString::Atoi64(*Value);
                return N>MAX_int32?INDEX_NONE:int32(N);
            };
            Draft.Root=Parse(Founder,0);
            if(Draft.Root&&(!Model->Find(Draft.Root)||Model->Find(Draft.Root)->Parent!=0)){
                Error->SetText(FText::FromString(TEXT("Enter a founder ID from this time or choose Any.")));return;
            }
            for(int32 I=0;I<6;++I){
                const int32 Min=I==5?1:0,Max=I==5?MAX_int32:100;
                const int32 A=Parse(Low[I],Min),B=Parse(High[I],Max);
                if(A<Min||B>Max||A>B){
                    Error->SetText(FText::FromString(FString::Printf(TEXT("Check %s. %s"),I==5?TEXT("generation"):Model->TraitName(I),
                        I==5?TEXT("Enter a range starting at 1 or higher."):TEXT("Enter a range from 0 to 100, smaller value first."))));
                    return;
                }
                if(I==5){Draft.MinGen=A;Draft.MaxGen=B;}
                else {Draft.Min[I]=A;Draft.Max[I]=B;}
            }
            Draft.Search=Model->State.Filter.Search;
            FilterBy(Draft);
        }
        TSharedRef<SWidget> Node(const FLifeRow& Row)
        {
            const bool Selected=Row.Id==Model->State.Selected;
            const bool Match=Query.Matches[Row.Id]!=0;
            const auto List=SNew(SVerticalBox);
            List->AddSlot().AutoHeight().HAlign(HAlign_Center)[SNew(SLifePortrait).Life(Row).Size(Selected?68.f:58.f)];
            List->AddSlot().AutoHeight().HAlign(HAlign_Center)
                [Text(Model->Label(Row.Id),14,Match||Selected?White:Muted,true)];
            List->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,2,0,0)
            [SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0)[Status(Row)]
                + SHorizontalBox::Slot().AutoWidth()[Text(FString::Printf(TEXT("Gen %d"),Row.Gen),12,Muted)]];
            if(Model->Tracked.Contains(Row.Id))List->AddSlot().AutoHeight().HAlign(HAlign_Center)[TrackFlag(true)];
            const auto Control=SNew(SButton).Tag(TagId(TEXT("LifeNode"),Row.Id))
                .ButtonStyle(&ExplorerButtonStyle(Selected)).ContentPadding(FMargin(5,8)).HAlign(HAlign_Center)
                .OnClicked_Lambda([this,Id=Row.Id]{Pick(Id);return FReply::Handled();})[List];
            Nodes.Add(Row.Id,Control);
            if(Selected)Centre=Control;
            auto Shape=SNew(SOverlay)+SOverlay::Slot()[Control];
            if(!Match)Shape->AddSlot()[SNew(SContextLine)];
            return SNew(SBox).WidthOverride(177)[Shape];
        }
        TSharedRef<SWidget> Tier(const TArray<int32>& Group)
        {
            const auto Row=SNew(SHorizontalBox);
            for(int32 Id:Group){
                Row->AddSlot().FillWidth(1).HAlign(HAlign_Center).VAlign(VAlign_Fill)[Node(*Model->Find(Id))];
            }
            return Row;
        }
        TArray<int32> TierPage(const TArray<int32>& Group,bool Pinned)
        {
            TArray<int32> Out;
            const int32 N=TierSize-int32(Pinned);
            const int32 Page=Pinned?Model->State.SiblingPage:Model->State.ChildPage;
            int32 K=0;
            for(int32 Id:Group){
                if(Pinned&&Id==Model->State.Selected)Out.Add(Id);
                else if(K++/N==Page)Out.Add(Id);
            }
            return Out;
        }
        TSharedRef<SWidget> More(const TArray<int32>& Group,bool Pinned)
        {
            const int32 Count=Group.Num()-int32(Pinned);
            const int32 Last=MaxPage(Count,TierSize-int32(Pinned));
            const int32 Page=Pinned?Model->State.SiblingPage:Model->State.ChildPage;
            const TCHAR* Kind=Pinned?(Count==1?TEXT("sibling"):TEXT("siblings")):(Count==1?TEXT("child"):TEXT("children"));
            int32 Hits=0;
            for(int32 Id:Group)if(!Pinned||Id!=Model->State.Selected)Hits+=Query.Matches[Id]+Query.MatchingBelow[Id];
            FString Label=FString::Printf(TEXT("%d %s"),Count,Kind);
            if(Count&&Query.Results.Num()!=Model->Rows.Num())
                Label+=FString::Printf(TEXT("   ·   %d %s"),Hits,Hits==1?TEXT("match"):TEXT("matches"));
            if(!Last)return Text(Label,13,Muted);
            return Key(Label+FString::Printf(TEXT("    %d / %d   ›"),Page+1,Last+1),[this,Pinned,Last]{
                int32& P=Pinned?Model->State.SiblingPage:Model->State.ChildPage;
                P=(P+1)%(Last+1);DrawBranch();
            },false,Pinned?TEXT("LifeMorePeers"):TEXT("LifeMoreChildren"));
        }
        using ERelatives=FLifePage::ERelatives;

        void ToggleOutline()
        {
            auto& State=Model->State;
            Model->Push();
            State.bLinear=!State.bLinear;
            State.Pane=0;
            State.FocusRegion=0;
            Model->Refresh();
        }

        TSharedRef<SWidget> OutlineSwitch()
        {
            return SNew(SBox).WidthOverride(96)
                [Key(Model->State.bLinear?TEXT("Tree"):TEXT("Outline"),[this]{ToggleOutline();},false,TEXT("LifeLinear"))];
        }

        TSharedRef<SWidget> OutlineRow(const FLifeRow& Row,const TCHAR* Role)
        {
            const bool Selected=Row.Id==Model->State.Selected;
            const bool Match=Query.Matches[Row.Id]!=0;
            const auto StatusText=Row.Death?FString::Printf(TEXT("Died %d"),Row.Death):
                FString(Model->bComplete?TEXT("Alive"):TEXT("Unknown"));
            const auto Dates=FString::Printf(TEXT("%s %d   ·   %s"),Row.Parent?TEXT("Born"):TEXT("Joined"),
                Row.Parent?Row.Birth:Row.Entered,*StatusText);
            FString Identity=FString::Printf(TEXT("%s   ·   G%d"),*Model->Label(Row.Id),Row.Gen);
            if(!Match)Identity+=TEXT("  *");
            const auto Control=SNew(SButton).Tag(TagId(TEXT("LifeNode"),Row.Id))
                .ButtonStyle(&ExplorerButtonStyle(Selected)).ContentPadding(FMargin(10,8)).HAlign(HAlign_Fill)
                .ToolTipText(FText::FromString(Selected?TEXT("Go to the life card"):TEXT("Explore this branch")))
                .OnClicked_Lambda([this,Id=Row.Id,Selected]{
                    if(!Selected)Pick(Id);
                    else if(CompactBody)SwitchPane(2);
                    else FSlateApplication::Get().SetKeyboardFocus(TrackButton,EFocusCause::Navigation);
                    return FReply::Handled();
                })
                [
                    SNew(SHorizontalBox)
                    +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(120)[Text(Role,13,Selected?Mint:Muted)]]
                    +SHorizontalBox::Slot()[Text(Identity,13,Match||Selected?White:Muted,true)]
                    +SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0)[TrackFlag(Model->Tracked.Contains(Row.Id))]
                    +SHorizontalBox::Slot().AutoWidth()
                        [SNew(STextBlock).Tag(TagId(TEXT("LifeDates"),Row.Id)).Font(Font(13))
                            .Text(FText::FromString(Dates)).ColorAndOpacity(Row.Death?Muted:White)]
                ];
            Nodes.Add(Row.Id,Control);
            if(Selected)Centre=Control;
            return Control;
        }

        TSharedRef<SWidget> RelativeTab(ERelatives Group,const TCHAR* Caption,int32 Count,FName ControlTag)
        {
            const auto Title=FString::Printf(TEXT("%s   %d"),Caption,Count);
            return Key(Title,[this,Group]{
                auto& State=Model->State;
                if(State.Relatives==Group)return;
                State.Relatives=Group;
                State.RelativePage=0;
                Model->Refresh();
            },Model->State.Relatives==Group,ControlTag);
        }

        void DrawOutline(const TSharedRef<SVerticalBox>& List,const FLifeRow& Subject)
        {
            auto& State=Model->State;
            const FBranch Family(Model->Rows,Subject,State.Tick);
            const int32 Living=Query.LivingBelow[Subject.Id];
            const auto Condition=BranchState(Subject,State.Tick,Living,Model->bComplete&&!Family.bMissingParent);
            const FString Heading=FString::Printf(TEXT("Era %d   ·   Dates in ticks through %d"),Subject.Era,State.Tick);
            List->AddSlot().AutoHeight().Padding(0,6)[Text(Heading,13,Muted)];
            List->AddSlot().AutoHeight()[OutlineRow(Subject,TEXT("Selected"))];
            if(Condition==EBranchState::Ended){
                List->AddSlot().AutoHeight().Padding(0,5)
                    [SNew(SBox).Tag(TEXT("LifeBranchEnded"))[Note(TEXT("This branch ended. No descendants are alive at this date."),Gold)]];
            }else if(Condition==EBranchState::Descendants){
                List->AddSlot().AutoHeight().Padding(0,5)
                    [Note(FString::Printf(TEXT("Living descendants at this date    %d"),Living),Mint)];
            }
            if(State.bBeforeEntry)List->AddSlot().AutoHeight().Padding(0,4)
                [SNew(SBox).Tag(TEXT("LifeBeforeEntry"))
                    [Note(TEXT("The chosen life had not joined yet. Showing its nearest recorded ancestor."),Gold)]];
            if(Condition==EBranchState::Unknown)List->AddSlot().AutoHeight().Padding(0,4)
                [Note(TEXT("Part of this family record is missing. Only known links are shown."),Gold)];
            if(!Subject.Parent)List->AddSlot().AutoHeight().Padding(0,4)
                [Note(TEXT("Founder. The record starts on arrival. Earlier family is unknown."))];
            List->AddSlot().AutoHeight().Padding(0,8)
            [
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot()[RelativeTab(ERelatives::Ancestors,TEXT("Ancestors"),Family.Ancestors.Num(),TEXT("LifeAncestors"))]
                +SHorizontalBox::Slot().Padding(5,0)[RelativeTab(ERelatives::Siblings,TEXT("Siblings"),Family.Siblings.Num(),TEXT("LifePeers"))]
                +SHorizontalBox::Slot()[RelativeTab(ERelatives::Children,TEXT("Children"),Family.Children.Num(),TEXT("LifeChildren"))]
            ];
            DrawRelatives(List,Family);
            if(State.Tick<Model->Oldest)List->AddSlot().AutoHeight().Padding(0,5)
                [SNew(SBox).Tag(TEXT("LifeRecordOnly"))[Note(TEXT("This date is outside the replay window. Only records are available."),Gold)]];
            if(Query.Results.Num()!=Model->Rows.Num())List->AddSlot().AutoHeight().Padding(0,5)
                [Note(TEXT("* Outside the directory filters."))];
            List->AddSlot().AutoHeight().Padding(0,6)
                [Note(TEXT("Choose a relative to open their branch. Back returns to the same row."))];
        }

        void DrawRelatives(const TSharedRef<SVerticalBox>& List,const FBranch& Family)
        {
            auto& State=Model->State;
            const bool Ancestors=State.Relatives==ERelatives::Ancestors;
            const bool Siblings=State.Relatives==ERelatives::Siblings;
            const auto& Group=Ancestors?Family.Ancestors:Siblings?Family.Siblings:Family.Children;
            const int32 Last=FBranch::LastPage(Group.Num());
            State.RelativePage=FMath::Clamp(State.RelativePage,0,Last);
            if(Last){
                const auto Change=[this,Last](int32 Delta){
                    auto& Page=Model->State.RelativePage;
                    Page=(Page+Delta+Last+1)%(Last+1);
                    Model->Refresh();
                };
                List->AddSlot().AutoHeight().Padding(0,0,0,4)
                [
                    SNew(SHorizontalBox)
                    +SHorizontalBox::Slot().AutoWidth()[Key(TEXT("Previous"),[Change]{Change(-1);},false,TEXT("LifeBranchPrev"))]
                    +SHorizontalBox::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
                        [Text(FString::Printf(TEXT("Page %d of %d"),State.RelativePage+1,Last+1),13,Muted)]
                    +SHorizontalBox::Slot().AutoWidth()[Key(TEXT("Next"),[Change]{Change(1);},false,TEXT("LifeBranchNext"))]
                ];
            }
            if(Group.IsEmpty()){
                const TCHAR* Empty=Ancestors?TEXT("No parent on record."):Siblings?
                    TEXT("No siblings recorded by this date."):TEXT("No children recorded by this date.");
                List->AddSlot().AutoHeight().Padding(0,6)[SNew(SBox).Tag(TEXT("LifeBranchEmpty"))[Note(Empty)]];
            }
            const int32 First=State.RelativePage*FBranch::PageSize;
            for(int32 Index=First;Index<Group.Num()&&Index<First+FBranch::PageSize;++Index){
                const auto& Relative=*Model->Find(Group[Index]);
                const TCHAR* Role=Siblings?TEXT("Sibling"):TEXT("Child");
                if(Ancestors){
                    const int32 Generations=Index+1;
                    Role=Generations==1?TEXT("Parent"):Generations==2?TEXT("Grandparent"):TEXT("Ancestor");
                }
                List->AddSlot().AutoHeight().Padding(0,2)[OutlineRow(Relative,Role)];
            }
        }

        void DrawBranch()
        {
            Nodes.Reset();
            Centre.Reset();
            FLifePage& State=Model->State;
            const FLifeRow* R=Model->Find(State.Selected);
            if(!R){
                Branch->SetContent(Note(State.bBeforeEntry?TEXT("No record of this branch yet. Go Back or choose another life."):
                    TEXT("No life selected at this date. Choose a Lume in the directory.")));
                return;
            }
            const auto* Parent=Model->Find(R->Parent);
            const auto* Root=Model->Find(R->Root);
            const auto List=SNew(SVerticalBox);
            const int32 Id=R->Id;
            if(Root){
                const int32 Living=Query.LivingBelow[Root->Id]+int32(Root->Death==0);
                int32 Total=0;
                for(const auto& Row:Model->Rows)Total+=int32(Row.Root==Root->Id);
                const FString Title=Model->bComplete?
                    FString::Printf(TEXT("%s’s line    ·    %d alive of %d"),*Model->Name(Root->Id),Living,Total):
                    FString::Printf(TEXT("%s’s line    ·    Incomplete record"),*Model->Name(Root->Id));
                List->AddSlot().AutoHeight()
                [SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().VAlign(VAlign_Center)
                    [Text(Title,16,White,true)]
                    + SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)
                    [Key(TEXT("Filter to line"),[this,RootId=R->Root]{
                        auto Next=Model->State.Filter;Next.Root=RootId;FilterBy(Next);
                    },State.Filter.Root==Root->Id,TEXT("LifeLine"))]
                    + SHorizontalBox::Slot().AutoWidth()
                    [Model->Zoom?SNullWidget::NullWidget:OutlineSwitch()]];
            }
            if(State.bLinear){
                DrawOutline(List,*R);
                Branch->SetContent(List);
                return;
            }
            if(Root){
                const auto Path=SNew(SHorizontalBox);
                Path->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,9,0)[Text(TEXT("Founder"),13,Muted)];
                Path->AddSlot().AutoWidth()[Key(Model->Label(Root->Id),[this,RootId=R->Root]{Pick(RootId);},false,TEXT("LifeRoot"))];
                if(Parent&&Parent->Parent&&Parent->Parent!=Root->Id){
                    Path->AddSlot().AutoWidth().Padding(6,0)[Key(TEXT("Ancestors"),[this]{AncestorList();},false,TEXT("LifePath"))];
                    if(Model->Find(Parent->Parent))Path->AddSlot().AutoWidth()
                        [Key(Model->Label(Parent->Parent),[this,Who=Parent->Parent]{Pick(Who);})];
                }
                List->AddSlot().AutoHeight().Padding(0,7,0,12)[Path];
            }
            Peers=Parent?Query.Children(*Model,R->Parent):TArray<int32>{Id};
            Buds=Query.Children(*Model,Id);
            State.SiblingPage=FMath::Clamp(State.SiblingPage,0,MaxPage(Peers.Num()-1,TierSize-1));
            State.ChildPage=FMath::Clamp(State.ChildPage,0,MaxPage(Buds.Num(),TierSize));
            const auto Middle=TierPage(Peers,true),Bottom=TierPage(Buds,false);
            const int32 CentreAt=Middle.IndexOfByKey(Id);
            if(Parent){
                List->AddSlot().AutoHeight()[Tier({Parent->Id})];
                List->AddSlot().AutoHeight()[SNew(SLifeLinks).Count(Middle.Num()).Lit(CentreAt)];
            }else List->AddSlot().AutoHeight().Padding(0,17).HAlign(HAlign_Center)
                [Text(R->Parent?TEXT("Parent unavailable"):TEXT("Founder   /   No parent"),14,Muted)];
            List->AddSlot().AutoHeight()[Tier(Middle)];
            if(!Bottom.IsEmpty()){
                List->AddSlot().AutoHeight()
                    [SNew(SLifeLinks).Stem((CentreAt+.5f)/Middle.Num()).Count(Bottom.Num())];
                List->AddSlot().AutoHeight()[Tier(Bottom)];
            }else List->AddSlot().AutoHeight().Padding(0,19).HAlign(HAlign_Center)
                [Text(R->Death?TEXT("No children"):TEXT("No children yet"),14,Muted)];
            List->AddSlot().AutoHeight().Padding(0,14,0,8)
            [SNew(SHorizontalBox)
                + SHorizontalBox::Slot().VAlign(VAlign_Center)[More(Peers,true)]
                + SHorizontalBox::Slot().VAlign(VAlign_Center).HAlign(HAlign_Right)[More(Buds,false)]];
            const bool Filtered=Query.Results.Num()!=Model->Rows.Num();
            List->AddSlot().AutoHeight()[Note(!Filtered?TEXT("Select a relative to centre the tree. Use the arrow keys to move through generations."):
                Query.Matches[Id]?TEXT("Dashed relatives give context outside the filters."):TEXT("The selected Lume and other dashed relatives are outside the filters."))];
            Branch->SetContent(List);
        }

        bool ShowingPath=false;
        TSharedPtr<SBox> Routes;
        TSharedPtr<SFamilySearch> PathInput;
        TArray<int32> Lineage;
        int32 PathPage=0;
        void AncestorList()
        {
            ShowingPath=true;
            PathPage=0;
            const auto List=SNew(SVerticalBox);
            List->AddSlot().AutoHeight()
            [SNew(SHorizontalBox)
                + SHorizontalBox::Slot().VAlign(VAlign_Center)[Text(TEXT("Ancestor path"),19,White,true)]
                + SHorizontalBox::Slot().AutoWidth()[Key(TEXT("Back to tree"),[this]{CancelFilters();})]];
            List->AddSlot().AutoHeight().Padding(0,10)
            [SAssignNew(PathInput,SFamilySearch).Font(Font(14)).MaximumLength(60).ForegroundColor(White)
                .HintText(FText::FromString(TEXT("Search ancestors by name or #ID")))
                .OnTextChanged_Lambda([this](const FText&){PathPage=0;ShowPath();})];
            Model->SearchBox=PathInput;
            List->AddSlot().AutoHeight()[SAssignNew(Routes,SBox)];
            Branch->SetContent(List);
            ShowPath();
            FSlateApplication::Get().SetKeyboardFocus(PathInput,EFocusCause::Navigation);
        }
        void ShowPath()
        {
            if(!Routes||!PathInput)return;
            Lineage.Reset();
            const FString Term=PathInput->GetText().ToString().TrimStartAndEnd();
            const auto* R=Model->Find(Model->State.Selected);
            while(R&&R->Parent){
                const int32 Id=R->Parent;
                if(Id>=R->Id)break;
                R=Model->Find(Id);
                if(R&&(Term.IsEmpty()||Model->Name(Id).Contains(Term)||Term==FString::FromInt(Id)||Term==FString::Printf(TEXT("#%d"),Id)))Lineage.Add(Id);
            }
            const auto List=SNew(SVerticalBox);
            const int32 Last=MaxPage(Lineage.Num(),10);
            List->AddSlot().AutoHeight().Padding(0,4)
            [SNew(SHorizontalBox)
                + SHorizontalBox::Slot().VAlign(VAlign_Center)[Text(FString::Printf(TEXT("%d ancestors   /   page %d of %d"),Lineage.Num(),PathPage+1,Last+1),13,Muted)]
                + SHorizontalBox::Slot().AutoWidth()[Key(TEXT("Prev"),[this,Last]{PathPage=(PathPage+Last)%(Last+1);ShowPath();})]
                + SHorizontalBox::Slot().AutoWidth().Padding(6,0)[Key(TEXT("Next"),[this,Last]{PathPage=(PathPage+1)%(Last+1);ShowPath();})]];
            for(int32 I=PathPage*10;I<(PathPage+1)*10&&I<Lineage.Num();++I){
                const auto* Row=Model->Find(Lineage[I]);
                const FString Label=FString::Printf(TEXT("%s    ·    Gen %d    ·    %s"),*Model->Label(Row->Id),Row->Gen,Row->Death?TEXT("Dead"):TEXT("Alive"));
                List->AddSlot().AutoHeight().Padding(0,2)[Key(Label,[this,Id=Row->Id]{Pick(Id);})];
            }
            Routes->SetContent(List);
        }

        static FString Explain(bool Wild,int32 Index)
        {
            const TCHAR* Notes[2][5]={
                {TEXT("Inherited capacity for movement."),TEXT("Inherited sensitivity to the surrounding sea."),
                 TEXT("Body size influences radius and maturation."),TEXT("Inherited learning rate. It does not measure skill."),
                 TEXT("Inherited tendency to copy other Lumes.")},
                {TEXT("Larger fangs improve drains but make lights less nourishing."),TEXT("Armour reduces losses to drains and slows movement."),
                 TEXT("The veil conceals slow movement. Bright signals can reveal a Lume."),
                 TEXT("Burst gives a brief surge of speed before fatigue sets in."),
                 TEXT("Scavenging favours remains at a cost to feeding on lights.")}};
            return Notes[int32(Wild)][Index];
        }
        TSharedRef<SWidget> Trait(const FLifeRow& Row,const FLifeRow* Other,int32 I)
        {
            const int32 Value=Model->Percent(Row,I);
            const int32 Ref=Other?Model->Percent(*Other,I):-1;
            const FString Description=Explain(Model->bWild,I);
            auto Reveal=[this,Description]{if(Explanation)Explanation->SetText(FText::FromString(Description));};
            const auto Pair=SNew(SHorizontalBox);
            Pair->AddSlot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(108)[Text(Model->TraitName(I),13)]];
            Pair->AddSlot().VAlign(VAlign_Center)[SNew(STraitLine).Value(Value).Reference(Ref)];
            Pair->AddSlot().AutoWidth()[Number(FString::Printf(TEXT("%d%%"),Value),53,Mint)];
            if(Other){
                Pair->AddSlot().AutoWidth()[Number(FString::Printf(TEXT("%d%%"),Ref),54,Gold)];
                Pair->AddSlot().AutoWidth()[Number(Value==Ref?TEXT("0"):FString::Printf(TEXT("%+d"),Value-Ref),49,Muted)];
            }
            return SNew(SButton).ButtonStyle(&ExplorerButtonStyle()).ContentPadding(FMargin(7,5)).HAlign(HAlign_Fill)
                .OnHovered_Lambda(Reveal).OnReceivedFocus_Lambda(Reveal)
                .OnClicked_Lambda([Reveal]{Reveal();return FReply::Handled();})[Pair];
        }
        void ChangeReference(int32 Current)
        {
            const auto* R=Model->Find(Model->State.Selected);
            if(!R)return;
            TArray<int32> Options;
            if(Model->Find(R->Parent))Options.Add(R->Parent);
            TArray<int32> Marked=Model->Tracked.Array();
            Marked.Sort();
            for(int32 Id:Marked)if(Id!=R->Id&&Id!=R->Parent&&Model->Find(Id))Options.Add(Id);
            if(Options.IsEmpty())return;
            const int32 Next=Options[(Options.IndexOfByKey(Current)+1)%Options.Num()];
            Model->State.Compare=Next==R->Parent?0:Next;
            DrawCard();
        }
        int32 EventPage=0;
        bool AllEvents=false;
        void DrawCard()
        {
            const int32 Id=Model->State.Selected;
            const FLifeRow* R=Model->Find(Id);
            if(!R){
                Card->SetContent(Note(Model->State.bBeforeEntry?TEXT("No record of this branch at this date."):TEXT("No Lumes in this record.")));
                return;
            }
            const auto List=SNew(SVerticalBox);
            const bool Tracked=Model->Tracked.Contains(Id);
            TrackButton=Key(Tracked?TEXT("Tracked"):TEXT("+ Track"),[this,Id]{
                if(Model->Tracked.Contains(Id))Model->Tracked.Remove(Id);else Model->Tracked.Add(Id);
                Model->State.FocusRegion=3;
                Model->Refresh();
            },Tracked,TEXT("LifeTrack"));
            const FString Title=Model->Label(Id);
            SiblingButton=Key(TEXT("Siblings"),[this]{CompareSiblings();},false,TEXT("LifeSiblings"));
            List->AddSlot().AutoHeight()
            [SNew(SHorizontalBox)
                + SHorizontalBox::Slot().VAlign(VAlign_Center)[Text(Title,Title.Len()>13?15:19,White,true)]
                + SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)
                    [SNew(SBox).IsEnabled_Lambda([this]{return !Editing&&!ShowingPath;})[SiblingButton.ToSharedRef()]]
                + SHorizontalBox::Slot().AutoWidth()[TrackButton.ToSharedRef()]];
            List->AddSlot().AutoHeight().Padding(0,3,0,9)
                [Text(FString::Printf(TEXT("%s     /     Gen %d     /     Era %d"),R->Death?TEXT("Dead"):TEXT("Alive"),R->Gen,R->Era),14,R->Death?Muted:Mint)];
            auto Field=[&](const FString& Name,const FString& Value){
                List->AddSlot().AutoHeight().Padding(0,1)
                [SNew(SHorizontalBox)
                    + SHorizontalBox::Slot()[Text(Name,13,Muted)]
                    + SHorizontalBox::Slot().AutoWidth()[Text(Value,13)]];
            };
            Field(R->Parent?TEXT("Born"):TEXT("Joined"),Model->Time(R->Entered));
            if(R->Death)Field(TEXT("Died"),Model->Time(R->Death));
            Field(R->Death?TEXT("Age at death"):TEXT("Age"),Model->Time((R->Death?R->Death:Model->State.Tick)-R->Birth));
            Field(TEXT("Children  /  living descendants"),FString::Printf(TEXT("%d  /  %d"),Query.Direct[Id],Query.LivingBelow[Id]));
            auto Actions=SNew(SHorizontalBox);
            if(!R->Death&&Model->State.Tick==Model->Entry){
                Actions->AddSlot()[Key(TEXT("Follow ")+Model->Name(Id),[this,Id]{Model->Send(ELifeAction::Follow,Id);},true,TEXT("LifeFollow"))];
            }else if(!R->Death&&Model->State.Tick>=Model->Oldest){
                Actions->AddSlot()[Key(TEXT("View in 3D"),[this,Id]{Model->Send(ELifeAction::View,Id);},true,TEXT("LifeView"))];
            }else if(R->Death>Model->Oldest){
                Actions->AddSlot()[Key(TEXT("Last moment"),[this,T=R->Death-1]{Model->At(T);},false,TEXT("LifeLast"))];
            }else{
                Actions->AddSlot().VAlign(VAlign_Center)[Text(TEXT("Record only"),13,Gold)];
            }
            if(Query.LivingBelow[Id]){
                Actions->AddSlot().AutoWidth().Padding(6,0,0,0)
                [Key(TEXT("Living descendants"),[this,Id]{
                    FLifeFilter Desc;Desc.DescendantOf=Id;Desc.Status=1;FilterBy(Desc);
                },false,TEXT("LifeDescendants"))];
            }
            List->AddSlot().AutoHeight().Padding(0,9,0,Model->bSocial?5:13)[Actions];
            if(Model->bSocial){
                SocialButton=Key(TEXT("Social memory"),[this]{SocialMemory();},false,TEXT("LifeSocial"));
                List->AddSlot().AutoHeight().Padding(0,0,0,10)[SocialButton.ToSharedRef()];
            }
            if(Model->bShowBodies){
                BodiesButton=Key(TEXT("Bodies"),[this]{CompareBodies();},false,TEXT("LifeBodies"));
                List->AddSlot().AutoHeight().Padding(0,0,0,10)
                    [SNew(SBox).IsEnabled_Lambda([this]{return !Editing&&!ShowingPath;})[BodiesButton.ToSharedRef()]];
            }
            const int32 Compared=Model->State.Compare;
            const auto* Other=Model->Find(Compared!=Id&&Model->Tracked.Contains(Compared)?Compared:R->Parent);
            const int32 Ref=Other?Other->Id:0;
            bool CanChange=Model->Find(R->Parent)&&R->Parent!=Ref;
            for(int32 Marked:Model->Tracked)if(Marked!=Id&&Marked!=Ref&&Model->Find(Marked)){CanChange=true;break;}
            const auto Header=SNew(SHorizontalBox);
            Header->AddSlot().VAlign(VAlign_Center)[Text(TEXT("Inherited traits"),15,White,true)];
            if(CanChange)
                Header->AddSlot().AutoWidth()[Key(Other?Model->Label(Ref)+TEXT("  ›"):TEXT("Compare  ›"),
                    [this,Ref]{ChangeReference(Ref);},false,TEXT("LifeCompare"))];
            else if(Other)Header->AddSlot().AutoWidth().VAlign(VAlign_Center)[Text(Model->Label(Ref),14,Gold,true)];
            const auto Guide=Other?(Ref==R->Parent?TEXT("Parent in gold. Difference in points."):
                TEXT("Tracked Lume in gold. Difference in points.")):TEXT("Track another Lume to compare.");
            List->AddSlot().AutoHeight().Padding(0,0,0,5)
                [SNew(SBox).MinDesiredHeight(36)[Header]];
            List->AddSlot().AutoHeight().Padding(0,0,0,5)[Note(Guide,Muted)];
            for(int32 I=0;I<5;++I)List->AddSlot().AutoHeight().Padding(0,1)[Trait(*R,Other,I)];
            List->AddSlot().AutoHeight().Padding(0,4,0,9)
            [SAssignNew(Explanation,STextBlock).Font(Font(12)).ColorAndOpacity(Muted).AutoWrapText(true)
                .Text(FText::FromString(TEXT("Select a trait to learn what it measures.")))];
            DrawEvents(List,*R);
            Card->SetContent(List);
        }

        void DrawEvents(const TSharedRef<SVerticalBox>& List,const FLifeRow& Row)
        {
            TArray<int32> Related,Milestones;
            for(int32 I=Model->Beats.Num()-1;I>=0;--I){
                const auto& Beat=Model->Beats[I];
                if(Beat.Tick<Model->Oldest||Beat.Tick>Model->State.Tick)continue;
                if(Beat.A!=Row.Id&&Beat.B!=Row.Id)continue;
                Related.Add(I);
                if(Beat.Kind==LL_BUD||Beat.Kind==LL_LOSS)Milestones.Add(I);
            }
            auto Head=SNew(SHorizontalBox);
            const bool Highlights=!AllEvents&&Related.Num()>2;
            Head->AddSlot().VAlign(VAlign_Center)[Text(Highlights?TEXT("Highlights"):TEXT("Encounters"),15,White,true)];
            if(Related.Num()>2)
                Head->AddSlot().AutoWidth()[Key(AllEvents?TEXT("Highlights"):FString::Printf(TEXT("All available  ·  %d"),Related.Num()),
                    [this]{AllEvents=!AllEvents;EventPage=0;DrawCard();},false,TEXT("LifeEvents"))];
            List->AddSlot().AutoHeight().Padding(0,0,0,5)[Head];
            if(Related.IsEmpty()){
                const bool InRange=Model->State.Tick>=Model->Oldest;
                List->AddSlot().AutoHeight()
                [Note(Model->bEngineView ? TEXT("No encounter details are available for this date.") :
                    !InRange?TEXT("This time is outside the five-minute rewind."):
                    Model->State.Tick!=Model->Entry?TEXT("Open this moment in the world to inspect its encounters."):
                    TEXT("No encounters remain in the available recording."))];
                return;
            }
            // Surface births and losses ahead of routine meals. The expanded
            // list always retains the exact reverse-chronological order.
            if(Highlights&&!Milestones.IsEmpty()){
                for(int32 Index:Related)if(Milestones.Num()<2)Milestones.AddUnique(Index);
                Related=MoveTemp(Milestones);
            }
            const int32 Limit=AllEvents?6:2;
            const int32 First=EventPage*Limit;
            for(int32 I=First;I<First+Limit&&I<Related.Num();++I){
                const int32 Index=Related[I];
                const auto& Beat=Model->Beats[Index];
                const int32 Peer=Beat.A==Row.Id?Beat.B:Beat.A;
                FString Label=Model->Time(Beat.Tick)+TEXT("    ");
                if(Beat.Kind==LL_BUD&&Model->Find(Peer))
                    Label+=Beat.A==Row.Id?TEXT("Born to ")+Model->Label(Peer):TEXT("Birth of ")+Model->Label(Peer);
                else{
                    Label+=FWildlife::Kind(Beat.Kind);
                    if(Peer&&Model->Find(Peer))Label+=TEXT("   ·   ")+Model->Label(Peer);
                }
                List->AddSlot().AutoHeight().Padding(0,2)
                    [Key(Label,[this,Index]{Model->Send(ELifeAction::Watch,Index);},false,TagId(TEXT("LifeWatch"),I-First))];
            }
            if(AllEvents&&Related.Num()>Limit){
                const int32 Last=MaxPage(Related.Num(),Limit);
                List->AddSlot().AutoHeight().Padding(0,4)
                [Key(FString::Printf(TEXT("Page %d of %d    ›"),EventPage+1,Last+1),[this,Last]{EventPage=(EventPage+1)%(Last+1);DrawCard();})];
            }
        }
    };
}

TSharedRef<SWidget> BuildLumeFamily(TSharedRef<FLifeExplorer> Model)
{
    if(Model->State.bSiblings)return BuildLumeSiblings(Model);
    if(Model->State.bBodies&&Model->bShowBodies)return BuildLumeBodies(Model);
    return SNew(LumeFamily::SFamilySheet,Model);
}
