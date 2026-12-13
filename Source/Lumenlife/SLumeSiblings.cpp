#include "SLumeSiblings.h"
#if UE_BUILD_SHIPPING
#line 4 "SLumeSiblings.cpp"
#endif
#include "LifeExplorer.h"
#include "SiblingComparison.h"
#include "SLumeFamilyArt.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace LumeSiblings
{
    using namespace LifeStyle;

    class SSiblingSheet final : public SCompoundWidget
    {
    public:
        SLATE_BEGIN_ARGS(SSiblingSheet) {}
        SLATE_END_ARGS()

        void Construct(const FArguments&,TSharedRef<FLifeExplorer> InModel)
        {
            Model=InModel;
            Model->PreferredFocus=SharedThis(this);
            if(!Model->Siblings){
                ChildSlot[Box(Note(TEXT("The family record is incomplete. Siblings are unavailable at this tick.")),Panel)];
                return;
            }
            const FGroup& G=*Model->Siblings;
            const int32 Peers=int32(G.Members.size())-1;
            Compact=Model->Zoom>0;
            const int32 Width=Model->Zoom==2?1:2;
            Pages=G.Pages(Width);
            int32& Current=Model->State.ComparisonPage;
            Current=FMath::Clamp(Current,0,Pages-1);
            Columns.Add(G.Members.front());
            for(int32 I=Current*Width;I<Peers&&I<(Current+1)*Width;I++)Columns.Add(G.Members[I+1]);

            const auto Header=SNew(SHorizontalBox);
            Header->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,18,0)
                [Text(TEXT("Siblings"),Compact?19:24,Mint,true)];
            const FString Line=G.Parent?FString::Printf(TEXT("Parent   %s    /    Era %d"),*Model->Label(G.Parent),G.Era):
                FString::Printf(TEXT("Founder    /    Era %d"),G.Era);
            Header->AddSlot().VAlign(VAlign_Center)[Text(Line,Compact?13:16,White,true)];
            if(Pages>1){
                Header->AddSlot().AutoWidth()[Button(TEXT("Prev"),[this]{Page(-1);},false,13,TEXT("SiblingsPrev"))];
                Header->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(9,0)
                    [Text(FString::Printf(TEXT("%d / %d"),Current+1,Pages),13)];
                Header->AddSlot().AutoWidth()[Button(TEXT("Next"),[this]{Page(1);},false,13,TEXT("SiblingsNext"))];
            }
            const auto Headings=SNew(SHorizontalBox);
            const FString AtTick=FString::Printf(TEXT("Through tick %d"),G.Tick);
            const TCHAR* Ecology=G.Social?TEXT("Second Nature"):G.Wild?TEXT("Ordinary wild"):TEXT("Classic");
            Headings->AddSlot().AutoWidth().VAlign(VAlign_Center)
                [SNew(SBox).WidthOverride(LabelWidth())[SNew(SVerticalBox)
                    +SVerticalBox::Slot().AutoHeight()[Text(Ecology,Compact?12:14,Mint,true)]
                    +SVerticalBox::Slot().AutoHeight()[Text(AtTick,Compact?13:16,Muted,true)]]];
            for(const auto& Member:Columns)Headings->AddSlot()[Identity(Member,Member.Id==Columns[0].Id)];

            const auto Body=SNew(SVerticalBox);
            if(!Peers)Body->AddSlot().AutoHeight().Padding(0,5,0,8)[Note(G.Parent?
                TEXT("This is the only recorded child of this parent so far."):
                TEXT("Founders have no recorded parent, so we cannot tell whether they are siblings."))];
            AddRow(Body,G.Parent?TEXT("Birth tick"):TEXT("Arrival tick"),[](const FMember& M){return FString::FromInt(M.Entered);});
            const bool AnyDeath=Columns.ContainsByPredicate([](const FMember& M){return M.Death!=0;});
            AddRow(Body,AnyDeath?TEXT("Age or age at death"):TEXT("Age"),[&](const FMember& M){
                return FString::Printf(TEXT("%.2f s"),((M.Death?M.Death:G.Tick)-M.Birth)/16.);
            });
            AddRow(Body,TEXT("Children"),[](const FMember& M){return FString::FromInt(M.Children);});
            Section(Body,G.Parent?TEXT("Inherited traits"):TEXT("Traits at arrival"));
            AddRow(Body,TEXT("Learning rate"),[](const FMember& M){return FString::Printf(TEXT("%.5f"),M.Step());});
            AddRow(Body,TEXT("Imitation chance"),[](const FMember& M){return FString::Printf(TEXT("%.2f%%"),100.*M.CopyChance());});
            Body->AddSlot().AutoHeight().Padding(0,5,0,4)[Note(TEXT("The rate sets the size of a learning step. Imitation chance applies when a young Lume can copy a neighbour."))];
            const TCHAR* Gap=nullptr;
            if(Columns.ContainsByPredicate([](const FMember& M){return !M.Observed;})){
                Gap=G.Tick<Model->Oldest?TEXT("Dashes mark a tick outside the recording. Only the family record remains."):
                    TEXT("A dash means there is no reading for this tick. Zero is an observed count.");
            }
            Section(Body,TEXT("Observed through this tick"),Gap);
            AddRow(Body,TEXT("Decisions"),[](const FMember& M){return M.Observed?FString::FromInt(M.Decisions):FString(TEXT("—"));});
            AddRow(Body,TEXT("Lessons copied"),[](const FMember& M){return M.Observed?FString::FromInt(M.Lessons):FString(TEXT("—"));});
            AddRow(Body,TEXT("Last turn"),[](const FMember& M){
                if(!M.Observed)return FString(TEXT("—"));
                if(!M.HasTurn())return FString(TEXT("No decision yet"));
                return FString::Printf(TEXT("%+.4f   /   %+.4f"),M.Preference,M.Command);
            });
            Body->AddSlot().AutoHeight().Padding(0,6,0,0)[Note(TEXT("Last turn shows the preferred turn first, then the command after exploration and any adjustment near materials."))];
            ChildSlot[Box(SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,Compact?4:9)[Header]
                +SVerticalBox::Slot().AutoHeight().Padding(0,0,18,3)[Headings]
                +SVerticalBox::Slot().FillHeight(1.f)
                    [SAssignNew(Scroll,SScrollBox).Tag(TEXT("SiblingRows")).AnimateWheelScrolling(!Model->bReduced)
                        .ScrollBarThickness(FVector2f(8,8)).ScrollBarAlwaysVisible(true)
                        +SScrollBox::Slot().Padding(0,0,6,0)[Body]]
                +SVerticalBox::Slot().AutoHeight().Padding(0,6,0,0)
                    [Text(Pages>1?TEXT("Left / Right   Siblings      ·      PgUp / PgDn   Scroll      ·      Esc   Back"):
                        TEXT("Page Up / Page Down   Scroll      ·      Esc   Back"),13,Muted)],
                Navy,Compact?FMargin(16,10):FMargin(62,14))];
        }
        bool SupportsKeyboardFocus() const override {return true;}
        FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent&) override
        {
            return FReply::Handled().SetUserFocus(SharedThis(this));
        }
        FReply OnPreviewKeyDown(const FGeometry&,const FKeyEvent& E) override
        {
            const FKey K=E.GetKey();
            if(Pages>1&&(K==EKeys::Left||K==EKeys::Right)){
                if(!E.IsRepeat())Page(K==EKeys::Left?-1:1);
                return FReply::Handled();
            }
            if(Scroll&&(K==EKeys::PageUp||K==EKeys::PageDown)){
                const float Amount=.85f*float(Scroll->GetCachedGeometry().GetLocalSize().Y);
                Scroll->SetScrollOffset(FMath::Clamp(Scroll->GetScrollOffset()+(K==EKeys::PageUp?-Amount:Amount),0.f,Scroll->GetScrollOffsetOfEnd()));
                return FReply::Handled();
            }
            return FReply::Unhandled();
        }
    private:
        TSharedPtr<FLifeExplorer> Model;
        TSharedPtr<SScrollBox> Scroll;
        TArray<FMember> Columns;
        bool Compact=false;
        int32 Pages=1;
        float LabelWidth() const {return Compact?198.f:300.f;}
        void Page(int32 Step)
        {
            auto& Current=Model->State.ComparisonPage;
            Current=(Current+Step+Pages)%Pages;
            Model->Refresh();
        }
        TSharedRef<SWidget> Note(const FString& Caption,FLinearColor Ink=Muted) const
        {
            return SNew(STextBlock).AutoWrapText(true).Font(Font(Compact?13:14))
                .ColorAndOpacity(Ink).Text(FText::FromString(Caption));
        }
        TSharedRef<SWidget> Identity(const FMember& M,bool Selected) const
        {
            const auto* Person=Model->Find(M.Id);
            const FString Status=M.Death?FString::Printf(TEXT("Died at %d"),M.Death):TEXT("Alive");
            const auto Badge=SNew(SHorizontalBox)
                +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,Compact?5:12,0)
                    [SNew(LumeFamily::SLifePortrait).Life(*Person).Size(Compact?42.f:60.f)]
                +SHorizontalBox::Slot().VAlign(VAlign_Center)
                    [SNew(SVerticalBox)
                        +SVerticalBox::Slot().AutoHeight()[Text(Model->Label(M.Id),Compact?14:18,Selected?Mint:White,true)]
                        +SVerticalBox::Slot().AutoHeight()[Text(Status,Compact?12:14,M.Death?Gold:Muted)]];
            return Box(Badge,Selected?Active:Panel,FMargin(Compact?6:10));
        }
        void Section(TSharedRef<SVerticalBox> List,const TCHAR* Caption,const TCHAR* Hint=nullptr) const
        {
            auto Line=SNew(SHorizontalBox);
            Line->AddSlot().AutoWidth()[Text(Caption,Compact?15:18,Mint,true)];
            if(Hint&&!Compact)Line->AddSlot().VAlign(VAlign_Center).Padding(18,0,0,0)[Note(Hint,Gold)];
            List->AddSlot().AutoHeight().Padding(0,Compact?9:12,0,5)[Line];
            if(Hint&&Compact)List->AddSlot().AutoHeight().Padding(0,0,0,4)[Note(Hint,Gold)];
        }
        template<class Format>
        void AddRow(TSharedRef<SVerticalBox> List,const TCHAR* Label,Format Value) const
        {
            auto Row=SNew(SHorizontalBox);
            Row->AddSlot().AutoWidth().VAlign(VAlign_Center)
                [SNew(SBox).WidthOverride(LabelWidth())[Text(Label,Compact?13:15,White)]];
            for(const auto& Member:Columns){
                const bool Selected=Member.Id==Columns[0].Id;
                Row->AddSlot()[Box(Text(Value(Member),Compact?15:17,Selected?Mint:White,true),
                    Selected?Rail:Panel,FMargin(Compact?12:20,4))];
            }
            List->AddSlot().AutoHeight().Padding(0,1)[Row];
        }
    };
}

TSharedRef<SWidget> BuildLumeSiblings(TSharedRef<FLifeExplorer> Model)
{
    return SNew(LumeSiblings::SSiblingSheet,Model);
}
