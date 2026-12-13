#if UE_BUILD_SHIPPING
#line 3 "FaceHistory.inl"
#endif
// Two columns share a clock, never an interpretation. Each nearest
// sighting belongs to the animal that made the decision.
static const LLSocialMemory* RecordOf(const LLSocialView& View,int32 Id)
{
    for(const auto& Peer:View.peers)if(Peer.id==Id)return &Peer;
    return nullptr;
}

static FControl SideHeading(FModel M,const LLFacePair& Pair,int32 Side)
{
    const int32 Id=Side?Pair.id:M->State.Selected;
    const auto& Person=*M->Find(Id);
    FString Detail=FString::Printf(TEXT("Seen again    %d"),Pair.returns[Side]);
    if(Person.Death)Detail+=FString::Printf(TEXT("    /    Died at %d"),Person.Death);
    else{
        const auto& View=Side?Pair.reverse:*M->Social;
        const int32 Peer=Side?M->State.Selected:Pair.id;
        const auto* Record=RecordOf(View,Peer);
        if(!Record)Detail+=TEXT("    /    No record now");
        else if(!M->Zoom)Detail+=FString::Printf(TEXT("    /    Memory since %d"),Record->first);
    }
    return SNew(SHorizontalBox)
        +SHorizontalBox::Slot().AutoWidth().Padding(0,0,10,0)
            [SNew(LumeFamily::SLifePortrait).Life(Person).Size(51)]
        +SHorizontalBox::Slot().VAlign(VAlign_Center)
            [SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight()[Text(M->Label(Id),16,White,true)]
                +SVerticalBox::Slot().AutoHeight()[Note(Detail,Muted)]];
}

static FControl SideEvent(const LLFaceRow& Row,int32 Side,const FString& Other,bool Large)
{
    const bool Actor=Side==Row.actor;
    const float Value=Row.energy[Side];
    switch(Row.kind){
    case LL_FACE_NEAREST:{
        if(!Row.sightings[Side])return Text(TEXT("—"),14,Muted);
        const bool Again=Row.again[Side]!=0;
        const FString Count=FString::Printf(TEXT("Saw %s   ×%d"),*Other,Row.sightings[Side]);
        const FString When=Again?FString::Printf(TEXT("again at %d"),Row.first[Side]):
            FString::Printf(TEXT("first at %d"),Row.first[Side]);
        const FString Caption=Large?(Again?Count+TEXT("\n")+When:Count):Count+TEXT("    /    ")+When;
        return Text(Caption,14,Again?Mint:Muted,Again);
    }
    case LL_FACE_GIFT:
        return Text(Actor?FString::Printf(TEXT("Gave %.2f"),Value):FString::Printf(TEXT("Received %.2f"),Value),
            14,FLinearColor(.42f,.78f,1.f),true);
    case LL_FACE_DRAIN:
        return Text(Actor?FString::Printf(TEXT("Absorbed %.2f"),Value):FString::Printf(TEXT("Lost %.2f to drain"),Value),14,Gold,true);
    case LL_FACE_MEAL:
        return Text(FString::Printf(TEXT("Shared meal   +%.2f"),Value),14,FLinearColor(.8f,.61f,1.f),true);
    default:return SNullWidget::NullWidget;
    }
}

static FControl Timeline(FModel M,const LLFacePair& Pair)
{
    const float RailWidth=M->State.Tick<100000?146.f:246.f;
    const FString Subject=M->Name(M->State.Selected),Peer=M->Name(Pair.id);
    auto Lines=SNew(SVerticalBox);
    if(!Pair.count){
        Lines->AddSlot().AutoHeight()[Note(TEXT("No nearest sightings, shared meals or transfers for this pair in the available ticks."))];
    }
    for(int I=Pair.count-1;I>=0;--I){
        const LLFaceRow& Row=Pair.rows[I];
        const FString Time=Row.tick==Row.through?FString::FromInt(Row.tick):
            FString::Printf(TEXT("%d – %d"),Row.tick,Row.through);
        const auto Line=SNew(SHorizontalBox);
        Line->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(RailWidth)[Text(Time,14,Muted)]];
        if(Row.kind==LL_FACE_APART){
            const FString Span=FString::Printf(TEXT("Over %d units apart    /    %.2f s"),int(LL_FACE_DISTANCE),
                (Row.through-Row.tick+1)/16.);
            Line->AddSlot()[Text(Span,14,White,true)];
        }else{
            Line->AddSlot()[SideEvent(Row,0,Peer,M->Zoom||M->State.Tick>=100000)];
            Line->AddSlot()[SideEvent(Row,1,Subject,M->Zoom||M->State.Tick>=100000)];
        }
        const bool Again=Row.again[0]||Row.again[1];
        const FLinearColor Colour=Again?Active:Row.kind==LL_FACE_APART?Edge:I%2?Panel:Navy;
        Lines->AddSlot().AutoHeight().Padding(0,1)[Box(Line,Colour,FMargin(12,6))];
    }
    if(Pair.clipped)Lines->AddSlot().AutoHeight().Padding(0,8)
        [Note(FString::Printf(TEXT("Only the latest %d rows fit. Counts use the rows shown."),int(LL_FACE_ROWS)),Gold)];
    const auto Head=SNew(SHorizontalBox)
        +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(RailWidth)
            [SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight()[Text(TEXT("Tick"),15,White,true)]
                +SVerticalBox::Slot().AutoHeight()[Text(TEXT("Latest first"),13,Muted)]]]
        +SHorizontalBox::Slot()[SideHeading(M,Pair,0)]
        +SHorizontalBox::Slot()[SideHeading(M,Pair,1)];
    return SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight()[Box(Head,Panel,FMargin(31,9,38,8))]
        +SVerticalBox::Slot()[Sheet(M,Lines,Navy,true)]
        +SVerticalBox::Slot().AutoHeight().Padding(18,8)
            [Note(M->Zoom?TEXT("Only nearest sightings count. Page Up and Page Down scroll."):
                TEXT("Sightings count when the other Lume was nearest at a decision. Use Page Up and Page Down to scroll."))];
}

static FControl ReverseMemory(FModel M,const LLFacePair& Pair)
{
    const auto* Other=RecordOf(Pair.reverse,M->State.Selected);
    const auto Record=Other?Encounters(M,Pair.reverse,Other):
        Note(FString::Printf(TEXT("%s has no record of %s at tick %d."),*M->Label(Pair.id),
            *M->Label(M->State.Selected),Pair.reverse.tick));
    const auto Choice=Decision(M,Pair.reverse);
    if(M->Zoom)return Sheet(M,SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight()[Record]
        +SVerticalBox::Slot().AutoHeight().Padding(0,24,0,0)[Choice],Navy);
    return SNew(SHorizontalBox)
        +SHorizontalBox::Slot()[Sheet(M,Record,Navy)]
        +SHorizontalBox::Slot().Padding(4,0,0,0)[Sheet(M,Choice,Panel)];
}

static FControl FaceHistory(FModel M)
{
    const auto* Pair=M->HistoryFor(M->SocialPeer);
    const auto& Report=*M->Faces;
    const auto Actions=SNew(SHorizontalBox);
    if(M->Zoom&&Pair){
        Actions->AddSlot().AutoWidth()[Button(TEXT("Previous"),[M]{M->SocialKey(EKeys::Left);},false,13,TEXT("FacePrevious"))];
        Actions->AddSlot().AutoWidth().Padding(6,0)[Button(TEXT("Next"),[M]{M->SocialKey(EKeys::Right);},false,13,TEXT("FaceNext"))];
    }
    const auto Filter=Button(TEXT("Seen again   R"),[M]{M->SocialKey(EKeys::R);},M->bRepeated,13,TEXT("FaceFilter"));
    Actions->AddSlot().AutoWidth()[Filter];
    if(M->Zoom||!Pair)M->PreferredFocus=Filter;
    if(Pair&&Pair->reverse.id){
        Actions->AddSlot().AutoWidth().Padding(6,0,0,0)
            [Button(M->bReverse?FString(TEXT("History   V")):M->Name(Pair->id)+TEXT("’s memory   V"),
                [M]{M->SocialKey(EKeys::V);},M->bReverse,13,TEXT("FaceReverse"))];
    }
    const FString Title=M->bReverse&&Pair?M->Label(Pair->id)+TEXT("    /    Memory"):TEXT("Encounter history");
    FString Interval=Report.first<=Report.tick?
        FString::Printf(TEXT("Ticks %d – %d"),Report.first,Report.tick):TEXT("At the rewind limit");
    if(M->bReverse)Interval=FString::Printf(TEXT("Tick %d"),Report.tick);
    else if(Pair&&Pair->clipped)Interval=FString::Printf(TEXT("Latest %d rows"),Pair->count);
    const auto Header=SNew(SVerticalBox);
    const auto Bar=SNew(SHorizontalBox);
    Bar->AddSlot().AutoWidth().VAlign(VAlign_Center)[Text(Title,18,White,true)];
    Bar->AddSlot().VAlign(VAlign_Center).Padding(16,0)[Text(Interval,13,Muted)];
    if(!M->Zoom)Bar->AddSlot().AutoWidth()[Actions];
    Header->AddSlot().AutoHeight()[Bar];
    if(M->Zoom)Header->AddSlot().AutoHeight().Padding(0,6,0,0)[Actions];
    if(!M->bReverse)Header->AddSlot().AutoHeight().Padding(0,6,0,0)
        [Note(FString::Printf(TEXT("Seen again    /    Nearest before and after moving over %d units apart."),int(LL_FACE_DISTANCE)),Mint)];
    const auto Body=SNew(SVerticalBox);
    Body->AddSlot().AutoHeight()[Box(Header,Panel,FMargin(18,10))];
    if(!Pair){
        Body->AddSlot()[Empty(M,TEXT("No matches in this history"),
            TEXT("No neighbour met the condition during these ticks. Switch off Seen again to see all remembered neighbours."))];
    }else{
        Body->AddSlot().Padding(0,3,0,0)[M->bReverse?ReverseMemory(M,*Pair):Timeline(M,*Pair)];
    }
    return Box(Body,Navy,FMargin(0));
}
