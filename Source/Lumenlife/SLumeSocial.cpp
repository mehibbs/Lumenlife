#include "SLumeSocial.h"
#if UE_BUILD_SHIPPING
// Slate captures __FILE__ in each widget. Keep only the source name.
#line 5 "SLumeSocial.cpp"
#endif
#include "LifeExplorer.h"
#include "LifeStyle.h"
#include "SLumeFamilyArt.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

const LLFacePair* FLifeExplorer::HistoryFor(int32 Id) const
{
    if(!Social||!Faces||Faces->tick!=State.Tick||Faces->id!=State.Selected||
       Faces->seed!=Seed||Faces->epoch!=Social->epoch||Faces->count!=Social->count)return nullptr;
    for(int I=0;I<Faces->count;++I)if(Faces->peers[I].id==Id)return &Faces->peers[I];
    return nullptr;
}

bool FLifeExplorer::SocialKey(FKey Key)
{
    if(!Social||!Social->count)return false;
    if(Key==EKeys::H){Send(ELifeAction::History);return true;}
    if(!bHistory||!Faces)return false;
    if(Key==EKeys::V){
        const auto* Pair=HistoryFor(SocialPeer);
        if(Pair&&Pair->reverse.id){
            bReverse=!bReverse;
            Refresh();
        }
        return true;
    }
    if(Key!=EKeys::Left&&Key!=EKeys::Right&&Key!=EKeys::R)return false;
    if(Key==EKeys::R)bRepeated=!bRepeated;
    TArray<int32,TInlineAllocator<LL_SOCIAL_SLOTS>> Ids;
    for(int I=0;I<Faces->count;I++){
        const LLFacePair& Pair=Faces->peers[I];
        if(!bRepeated||Pair.returns[0])Ids.Add(Pair.id);
    }
    const int32 At=Ids.IndexOfByKey(SocialPeer);
    const int32 Delta=Key==EKeys::R?0:Key==EKeys::Left?-1:1;
    SocialPeer=Ids.IsEmpty()?0:Ids[At==INDEX_NONE?0:(At+Delta+Ids.Num())%Ids.Num()];
    bReverse=false;
    Refresh();
    return true;
}

namespace LumeSocial
{
    using namespace LifeStyle;
    using FModel=TSharedRef<FLifeExplorer>;
    using FControl=TSharedRef<SWidget>;

    static FControl Note(const FString& Words,FLinearColor Ink=Muted)
    {
        return SNew(STextBlock).Text(FText::FromString(Words)).AutoWrapText(true).Font(Font(13)).ColorAndOpacity(Ink);
    }

    static FString Since(int32 Now,int32 Then)
    {
        if(!Then)return TEXT("Never");
        if(Now==Then)return TEXT("This tick");
        return FString::Printf(TEXT("%.2f s ago"),(Now-Then)/16.);
    }

    // Quantities in the two panels use the same 0..1 scale. Preferences
    // have a centre mark at zero and range from -1 to 1.
    class SReading final : public SLeafWidget
    {
    public:
        SLATE_BEGIN_ARGS(SReading) : _Value(0),_Ink(Mint),_Signed(false) {}
            SLATE_ARGUMENT(float,Value)
            SLATE_ARGUMENT(FLinearColor,Ink)
            SLATE_ARGUMENT(bool,Signed)
        SLATE_END_ARGS()

        void Construct(const FArguments& Args)
        {
            SetVisibility(EVisibility::HitTestInvisible);
            Value=Args._Value;Ink=Args._Ink;bSigned=Args._Signed;
        }

        FVector2D ComputeDesiredSize(float) const override {return FVector2D(44,20);}
        int32 OnPaint(const FPaintArgs&,const FGeometry& Geo,const FSlateRect&,
            FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
        {
            const FVector2f Span=Geo.GetLocalSize();
            auto Bar=[&](int Z,float X,float Width,float Height,FLinearColor Colour){
                if(Width<=0)return;
                FSlateDrawElement::MakeBox(Out,Layer+Z,Geo.ToPaintGeometry(
                    FVector2f(Width,Height),FSlateLayoutTransform(FVector2f(X,(Span.Y-Height)*.5f))),
                    FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Colour);
            };
            const float Start=bSigned?.5f*Span.X:0.f;
            const float Stop=Start+(Span.X-Start)*FMath::Clamp(Value,bSigned?-1.f:0.f,1.f);
            Bar(0,0,Span.X,7,Edge);
            Bar(1,FMath::Min(Start,Stop),FMath::Abs(Stop-Start),7,Ink);
            if(bSigned)Bar(2,Start-1,2,15,Muted);
            return Layer+2;
        }

    private:
        float Value=0;
        FLinearColor Ink;
        bool bSigned=false;
    };

    static FControl Cell(const FString& Words,float W,FLinearColor Ink=White,bool Bold=false)
    {
        return SNew(SBox).WidthOverride(W).HAlign(HAlign_Right).VAlign(VAlign_Center)[Text(Words,14,Ink,Bold)];
    }

    static FControl Traces(const float* Values)
    {
        const TCHAR* Names[]={TEXT("Familiarity"),TEXT("Gifts received"),TEXT("Energy taken away"),TEXT("Shared meals")};
        const FLinearColor Colours[]={Mint,FLinearColor(.35f,.70f,1.f),Gold,FLinearColor(.8f,.61f,1.f)};
        auto Rows=SNew(SVerticalBox);
        for(int I=0;I<LL_SOCIAL_INPUTS;++I){
            Rows->AddSlot().AutoHeight().Padding(0,4)
            [SNew(SHorizontalBox)
                +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(188)[Text(Names[I],14)]]
                +SHorizontalBox::Slot()[SNew(SReading).Value(Values[I]).Ink(Colours[I])]
                +SHorizontalBox::Slot().AutoWidth()[Cell(FString::Printf(TEXT("%.3f"),Values[I]),76,Colours[I],true)]];
        }
        return Rows;
    }

    static FControl Metric(const FString& What,const FString& Value)
    {
        return SNew(SHorizontalBox)
            +SHorizontalBox::Slot()[Text(What,14,Muted)]
            +SHorizontalBox::Slot().AutoWidth()[Text(Value,14,White,true)];
    }

    static FControl Empty(FModel M,const FString& Title,const FString& Words)
    {
        auto List=SNew(SVerticalBox);
        if(const auto* Subject=M->Find(M->State.Selected))
            List->AddSlot().AutoHeight().HAlign(HAlign_Center)[SNew(LumeFamily::SLifePortrait).Life(*Subject).Size(94)];
        List->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,12)[Text(Title,20,White,true)];
        List->AddSlot().AutoHeight()[Note(Words)];
        return SNew(SBox).VAlign(VAlign_Center).HAlign(HAlign_Center)
            [SNew(SBox).WidthOverride(580)[Box(List,Navy,FMargin(32))]];
    }

    // Moving among records only changes which neighbour's numbers are
    // displayed. The last decision always refers to its original neighbour.
    static FControl Remembered(FModel M)
    {
        const auto& V=*M->Social;
        const auto List=SNew(SVerticalBox);
        int32 Matching=0;
        if(M->bRepeated){
            for(int I=0;I<V.count;I++){
                const auto* Pair=M->HistoryFor(V.peers[I].id);
                Matching+=Pair&&Pair->returns[0]>0;
            }
        }
        List->AddSlot().AutoHeight().Padding(0,0,0,12)
            [SNew(SHorizontalBox)
                +SHorizontalBox::Slot()[Text(M->bRepeated?TEXT("Seen again"):TEXT("Remembered"),19,White,true)]
                +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                    [Text(M->bRepeated?FString::Printf(TEXT("%d / %d"),Matching,V.count):
                        FString::Printf(TEXT("%d / %d"),V.count,int32(LL_SOCIAL_SLOTS)),14,Mint,true)]];
        if(!V.count){
            List->AddSlot().AutoHeight()[Note(TEXT("No neighbours in memory at this tick."))];
        }
        for(int I=0;I<V.count;++I){
            const auto& R=V.peers[I];
            const auto* Pair=M->bHistory?M->HistoryFor(R.id):nullptr;
            if(M->bRepeated&&(!Pair||!Pair->returns[0]))continue;
            const auto& Peer=*M->Find(R.id);
            const bool Selected=Peer.Id==M->SocialPeer;
            const auto Choose=SNew(SButton)
                .Tag(FName(*FString::Printf(TEXT("SocialPeer%d"),I))).ButtonStyle(&Style(Selected))
                .ContentPadding(FMargin(10,9)).HAlign(HAlign_Fill)
                .OnClicked_Lambda([M,Id=Peer.Id]{
                    M->SocialPeer=Id;
                    M->SocialPane=1;
                    M->bReverse=false;
                    M->Refresh();
                    return FReply::Handled();
                })
                [SNew(SHorizontalBox)
                    +SHorizontalBox::Slot().AutoWidth().Padding(0,0,10,0).VAlign(VAlign_Center)
                        [SNew(LumeFamily::SLifePortrait).Life(Peer).Size(64)]
                    +SHorizontalBox::Slot().VAlign(VAlign_Center)
                    [SNew(SVerticalBox)
                        +SVerticalBox::Slot().AutoHeight()[Text(M->Label(Peer.Id),15,Selected?Mint:White,true)]
                        +SVerticalBox::Slot().AutoHeight().Padding(0,3,0,0)
                            [Text(Peer.Death?TEXT("Dead"):TEXT("Alive"),13,Muted)]
                        +SVerticalBox::Slot().AutoHeight()
                            [Text(Pair?FString::Printf(TEXT("Seen again    %d"),Pair->returns[0]):
                                R.lastSeen?TEXT("Nearest   ")+Since(V.tick,R.lastSeen):FString(TEXT("Never nearest")),13,
                                Pair&&Pair->returns[0]?Mint:Muted)]]];
            List->AddSlot().AutoHeight().Padding(0,3)[Choose];
            if(Selected)M->PreferredFocus=Choose;
        }
        if(!M->bRepeated||Matching)List->AddSlot().AutoHeight().Padding(0,15,0,0)
            [Note(M->bHistory?TEXT("Use Left and Right to change neighbours. The history can include events from before a memory was replaced."):
                TEXT("A Lume remembers up to five others. Traces fade with time. A new encounter can replace the weakest record."))];
        return List;
    }

    static FControl Encounters(FModel M,const LLSocialView& V,const LLSocialMemory* R)
    {
        if(!R)return Note(TEXT("The first sighting or contact can start a record here."));
        auto List=SNew(SVerticalBox);
        List->AddSlot().AutoHeight()[Text(TEXT("Memory of ")+M->Label(R->id),19,White,true)];
        List->AddSlot().AutoHeight().Padding(0,7,0,9)
            [Note(FString::Printf(TEXT("Current strength    /    Tick %d"),V.tick),Mint)];
        List->AddSlot().AutoHeight()[Traces(R->trace)];
        List->AddSlot().AutoHeight().Padding(0,13,0,7)[Text(TEXT("Encounters"),16,White,true)];
        List->AddSlot().AutoHeight()[Metric(TEXT("Record began"),FString::Printf(TEXT("Tick %d"),R->first))];
        List->AddSlot().AutoHeight()[Metric(TEXT("Last seen as nearest"),Since(V.tick,R->lastSeen))];
        List->AddSlot().AutoHeight()[Metric(TEXT("Last meal or exchange"),Since(V.tick,R->lastContact))];
        List->AddSlot().AutoHeight()[Metric(TEXT("Shared meals"),FString::FromInt(R->shared))];
        List->AddSlot().AutoHeight()[Metric(TEXT("Sightings as nearest"),FString::FromInt(R->sightings))];
        List->AddSlot().AutoHeight()[Metric(TEXT("Sightings after a gap over 6 s"),FString::FromInt(R->returns))];
        List->AddSlot().AutoHeight().Padding(0,8,0,6)
            [Note(TEXT("Only the nearest visible neighbour counts at each decision. Both can stay nearby during a gap."))];
        List->AddSlot().AutoHeight().Padding(0,6)
            [SNew(SHorizontalBox)
                +SHorizontalBox::Slot()[Text(TEXT("Exchanges"),16,White,true)]
                +SHorizontalBox::Slot().AutoWidth()[Cell(TEXT("Count"),80,Muted)]
                +SHorizontalBox::Slot().AutoWidth()[Cell(TEXT("Energy"),114,Muted)]];
        auto Flow=[List](const TCHAR* Kind,int Count,float Amount){
            List->AddSlot().AutoHeight().Padding(0,2)
                [SNew(SHorizontalBox)
                    +SHorizontalBox::Slot()[Text(Kind,14)]
                    +SHorizontalBox::Slot().AutoWidth()[Cell(FString::FromInt(Count),80,Muted)]
                    +SHorizontalBox::Slot().AutoWidth()[Cell(FString::Printf(TEXT("%.2f"),Amount),114,White,true)]];
        };
        Flow(TEXT("Gifts received"),R->giftsIn,R->received);
        Flow(TEXT("Gifts given"),R->giftsOut,R->given);
        Flow(TEXT("Lost to drains"),R->drainsIn,R->lost);
        Flow(TEXT("Taken from neighbour"),R->drainsOut,R->taken);
        List->AddSlot().AutoHeight().Padding(0,10,0,0)
            [Note(TEXT("Totals cover this record only. Drains show the energy removed before conversion."))];
        return List;
    }

    static FString SignedNumber(float Value)
    {
        return Value==0?TEXT("0"):FString::Printf(TEXT("%+.4g"),Value);
    }

    static FControl Decision(FModel M,const LLSocialView& V)
    {
        const auto List=SNew(SVerticalBox);
        List->AddSlot().AutoHeight()
            [SNew(SHorizontalBox)
                +SHorizontalBox::Slot()[Text(TEXT("Last decision"),19,White,true)]
                +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                    [Text(V.decision?FString::Printf(TEXT("Tick %d"),V.decision):TEXT(""),14,Mint,true)]];
        if(!V.decision){
            List->AddSlot().AutoHeight().Padding(0,20)[Note(TEXT("No decision yet."))];
            return List;
        }
        const auto* Other=M->Find(V.neighbour);
        if(Other){
            List->AddSlot().AutoHeight().Padding(0,7)
                [SNew(SHorizontalBox)
                    +SHorizontalBox::Slot().AutoWidth().Padding(0,0,12,0)
                        [SNew(LumeFamily::SLifePortrait).Life(*Other).Size(60)]
                    +SHorizontalBox::Slot().VAlign(VAlign_Center)
                        [SNew(SVerticalBox)
                            +SVerticalBox::Slot().AutoHeight()[Text(TEXT("Nearest visible neighbour"),13,Muted)]
                            +SVerticalBox::Slot().AutoHeight()[Text(M->Label(V.neighbour),16,Mint,true)]]];
        }else{
            List->AddSlot().AutoHeight().Padding(0,21)
                [Text(TEXT("No visible neighbour"),16,Muted)];
        }
        List->AddSlot().AutoHeight().Padding(0,5,0,7)[Text(Other?TEXT("Recall before this sighting"):TEXT("Recall at this decision"),15,Mint,true)];
        List->AddSlot().AutoHeight()[Traces(V.input)];
        List->AddSlot().AutoHeight().Padding(0,6,0,16)
            [Note(Other?TEXT("Only the nearest visible neighbour can bring these traces into a decision. This sighting updates memory afterwards."):
                TEXT("Without a visible neighbour, no social trace enters this decision."))];

        List->AddSlot().AutoHeight().Padding(0,0,0,8)
            [SNew(SHorizontalBox)
                +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(98)[Text(TEXT("Control"),14,White,true)]]
                +SHorizontalBox::Slot().AutoWidth()[Cell(TEXT("Recall"),110,Mint,true)]
                +SHorizontalBox::Slot().HAlign(HAlign_Right)[Text(TEXT("Preference"),14,White,true)]];
        const TCHAR* Controls[]={TEXT("Turn"),TEXT("Thrust"),TEXT("Exchange"),TEXT("Signal")};
        for(int I=0;I<4;++I){
            List->AddSlot().AutoHeight().Padding(0,4)
                [SNew(SHorizontalBox)
                    +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(98)[Text(Controls[I],14)]]
                    +SHorizontalBox::Slot().AutoWidth()[Cell(SignedNumber(V.drive[I]),110,Mint,true)]
                    +SHorizontalBox::Slot().Padding(16,0,0,0)[SNew(SReading).Value(V.preference[I]).Signed(true).Ink(White)]
                    +SHorizontalBox::Slot().AutoWidth()[Cell(SignedNumber(V.preference[I]),112,White,true)]];
        }
        List->AddSlot().AutoHeight().Padding(0,11,0,6)
            [Note(TEXT("Recall shows how much the memory weights added to or subtracted from each control’s raw score."))];
        List->AddSlot().AutoHeight()[Note(TEXT("Preference includes all inputs and ranges from −1 to +1. Exploration can still change the movement."))];
        return List;
    }

    static FControl Sheet(FModel M,FControl Contents,FLinearColor Colour,bool ScrollKeys=false)
    {
        const auto Scroll=SNew(SScrollBox)
            .AnimateWheelScrolling(!M->bReduced)
            .ScrollWhenFocusChanges(EScrollWhenFocusChanges::InstantScroll)
            .ScrollBarThickness(FVector2f(8,8))
            +SScrollBox::Slot().Padding(0,0,8,0)[Contents];
        if(M->Zoom||ScrollKeys){
            M->HandleKey=[Weak=TWeakPtr<SScrollBox>(Scroll)](FKey Key){
                if(Key!=EKeys::PageUp&&Key!=EKeys::PageDown)return false;
                const auto Pane=Weak.Pin();
                if(!Pane)return false;
                const float Amount=.85f*float(Pane->GetCachedGeometry().GetLocalSize().Y);
                Pane->SetScrollOffset(FMath::Clamp(Pane->GetScrollOffset()+(Key==EKeys::PageUp?-Amount:Amount),0.f,Pane->GetScrollOffsetOfEnd()));
                return true;
            };
        }
        return Box(Scroll,Colour,ScrollKeys?FMargin(19,8,10,6):FMargin(19,19,10,14));
    }

    #include "FaceHistory.inl"

    static FControl Social(FModel M)
    {
        const auto* Subject=M->Find(M->State.Selected);
        const auto& V=*M->Social;
        if(Subject&&Subject->Death)
            return Empty(M,TEXT("A life on record"),FString::Printf(TEXT("%s died at tick %d. Choose an earlier moment in Family to look for a living memory."),
                *M->Label(Subject->Id),Subject->Death));
        const auto Unavailable=[M]{
            return Empty(M,TEXT("No memory at this moment"),TEXT("The family record can outlast the world’s five-minute rewind. Choose a more recent moment in Family."));
        };
        if(!Subject||V.version!=LL_SOCIAL_ABI||V.id!=Subject->Id||V.epoch!=Subject->Era||
            V.seed!=M->Seed||V.tick!=M->State.Tick||V.decision>V.tick||V.count<0||V.count>LL_SOCIAL_SLOTS)return Unavailable();

        const auto Known=[&](int32 Id,int32 When){
            const auto* Row=M->Find(Id);
            return Row&&Row->Era==V.epoch&&Row->Entered<=When&&Id!=V.id;
        };
        if(V.neighbour&&!Known(V.neighbour,V.decision))return Unavailable();
        const LLSocialMemory* Selected=nullptr;
        for(int I=0;I<V.count;++I){
            const auto& R=V.peers[I];
            if(!Known(R.id,R.first)||R.first>V.tick||R.lastSeen>V.tick||R.lastContact>V.tick)return Unavailable();
            if(!Selected||R.id==(M->SocialPeer?M->SocialPeer:V.neighbour))Selected=&R;
        }
        M->SocialPeer=Selected&&!(M->bRepeated&&!M->SocialPeer)?Selected->id:0;
        const FLinearColor Deep(.004f,.015f,.028f,.88f);
        const FLinearColor Water(.008f,.029f,.045f,.91f);
        if(M->bHistory){
            if(!M->Faces||!M->HistoryFor(V.peers[0].id))return Unavailable();
            const auto History=FaceHistory(M);
            if(M->Zoom)return History;
            return SNew(SHorizontalBox)
                +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(355)[Sheet(M,Remembered(M),Water)]]
                +SHorizontalBox::Slot().Padding(4,0,0,0)[History];
        }
        if(!M->Zoom){
            return SNew(SHorizontalBox)
                +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(355)[Sheet(M,Remembered(M),Water)]]
                +SHorizontalBox::Slot().Padding(4,0)[Sheet(M,Encounters(M,V,Selected),Deep)]
                +SHorizontalBox::Slot()[Sheet(M,Decision(M,V),Water)];
        }

        const int32 Pane=FMath::Clamp(M->SocialPane,0,2);
        const TCHAR* Labels[]={TEXT("Remembered"),TEXT("Encounters"),TEXT("Last decision")};
        const auto Tabs=SNew(SHorizontalBox);
        for(int32 I=0;I<3;++I){
            const auto Tab=Button(Labels[I],[M,I]{
                M->SocialPane=I;
                M->Refresh();
            },Pane==I,13,FName(*FString::Printf(TEXT("SocialPane%d"),I)));
            Tabs->AddSlot().Padding(2,0)[Tab];
            if(Pane==I)M->PreferredFocus=Tab;
        }
        const FControl Content=Pane==0?Remembered(M):Pane==1?Encounters(M,V,Selected):Decision(M,V);
        return SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()[Tabs]
            +SVerticalBox::Slot().Padding(0,4)[Sheet(M,Content,Deep)];
    }
}

TSharedRef<SWidget> BuildLumeSocial(TSharedRef<FLifeExplorer> Model)
{
    return LumeSocial::Social(Model);
}
