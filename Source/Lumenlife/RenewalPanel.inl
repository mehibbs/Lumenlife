// Places stays paused behind this study. Nothing in the sea, life book or
// hit list behind it supplies an observation to the selected recording.
if(A->Renewal){
    using FSiteKey=LumeRenewal::EKey;
    using FSiteKind=LumeRenewal::EKind;
    using FSiteReason=LumeRenewal::EReason;
    using FSiteRelation=LumeRenewal::ERelation;
    using FSiteInterval=LumeRenewal::EInterval;
    const auto& View=*A->Renewal;
    Target(0,0,W/K,H/K,EKeys::AnyKey);
    if(View.Returning())return;
    const float Size=View.Scale(),Small=16.5f*Size,Large=21.f*Size;
    const float Width=W/K,Height=H/K,Margin=26.f;
    if(!View.Active()){
        const float X=W*.5f-370*K,Y=H*.5f-100*K;
        Box(X,Y,740,200,Panel);
        Fit(TEXT("Checking this place…"),W*.5f,Y+24*K,Large,700,White,.5f);
        const bool Hot=Target(W*.5f-150*K,Y+106*K,300,68,EKeys::Escape);
        Box(W*.5f-150*K,Y+106*K,300,68,Hot?Petrol:Navy);
        Fit(TEXT("Esc    Cancel"),W*.5f,Y+(140-.61f*Small)*K,Small,280,Mint,.5f);
        return;
    }
    const auto& Clip=View.Location();
    const auto& Sample=View.Frame();
    const auto* Seen=View.Visible();
    struct FSiteButton
    {
        FSiteKey Command;
        FKey Code;
        const TCHAR* Caption;
        float X=0,Y=0,Span=0;
    };
    FSiteButton Buttons[]={
        {FSiteKey::PageUp,EKeys::PageUp,TEXT("PgUp   Previous event")},
        {FSiteKey::PageDown,EKeys::PageDown,TEXT("PgDn   Next event")},
        {FSiteKey::Left,EKeys::Left,TEXT("← Tick")},
        {FSiteKey::Right,EKeys::Right,TEXT("→ Tick")},
        {FSiteKey::Space,EKeys::SpaceBar,View.AtEnd()?TEXT("Space Replay"):View.Running()?TEXT("Space Pause"):TEXT("Space Play")},
        {FSiteKey::V,EKeys::V,View.Overhead()?TEXT("V   Close"):TEXT("V   Above")},
        {FSiteKey::Tab,EKeys::Tab,TEXT("Tab   Next site")},
        {FSiteKey::Escape,EKeys::Escape,TEXT("Esc   Return")}
    };
    const float Tall=std::max(43.f,Small*1.60f),Gap=5*Size;
    float RowX=0,RowY=0;
    for(auto& Item:Buttons){
        if(Item.Command==FSiteKey::Tab&&!View.CanSwitch)continue;
        const auto* Longest=Item.Command==FSiteKey::Space?TEXT("Space Replay"):
            Item.Command==FSiteKey::V?TEXT("V   Above"):Item.Caption;
        Item.Span=std::max(TextWidth(Item.Caption,Small),TextWidth(Longest,Small))+Small;
        if(RowX+Item.Span>Width-2*Margin){RowX=0;RowY+=Tall+Gap;}
        Item.X=RowX;Item.Y=RowY;RowX+=Item.Span+Gap;
    }
    const float Dock=Height-RowY-Tall-14,Strip=Dock-Small*1.45f-8;
    const float Note=Strip-Small*1.45f-4,SafeBottom=Note-10;
    const float Top=14,TitleY=Top+Small*1.44f,DetailY=TitleY+Large*1.26f;
    const float SafeTop=DetailY+Small*1.5f;
    if(!View.HasFrame())Box(0,0,Width,Height,Panel);
    EdgeWash(false,SafeTop+60*Size);
    EdgeWash(true,Height-Note+60*Size);
    for(const auto& Item:Buttons)if(Item.Span){
        float Extent=0;
        for(const auto& Other:Buttons)if(Other.Y==Item.Y&&Other.Span)Extent=std::max(Extent,Other.X+Other.Span);
        const float X=K*(Item.X+.5f*(Width-Extent)),Y=K*(Dock+Item.Y);
        const bool Enabled=View.Enabled(Item.Command);
        const bool Hot=Enabled&&Target(X,Y,Item.Span,Tall,Item.Code);
        const bool On=(Item.Command==FSiteKey::Space&&View.Running())||
            (Item.Command==FSiteKey::V&&View.Overhead());
        Box(X,Y,Item.Span,Tall,Hot||On?Petrol:Navy);
        if(Hot||On)Box(X,Y+(Tall-2)*K,Item.Span,2,Mint);
        Fit(Item.Caption,X+K*.5f*Item.Span,Y+K*.5f*(Tall-1.22f*Small),Small,Item.Span-10,
            Hot||On?Mint:Enabled?White:Gray,.5f);
    }

    const TCHAR* SeaType=Clip.Sea.Rules==LL_RULE_SOCIAL?TEXT("Second Nature"):
        Clip.Sea.Rules==LL_RULE_WILD?TEXT("Wild"):TEXT("Sea");
    Fit(FString::Printf(TEXT("WHAT SURVIVES    /    %s %u"),SeaType,Clip.Sea.Seed),
        Margin*K,Top*K,Small,Width*.52f-Margin,Mint);
    Fit(FString::Printf(TEXT("Tick %d    ·    %s"),View.Tick(),View.Running()?TEXT("Playing"):TEXT("Paused")),
        W-Margin*K,Top*K,Small,Width*.48f-Margin,White,1);

    // Each mark represents one record, irrespective of the intervening time.
    // Only reached records are labelled. Never draw a line through a gap.
    const float Track=Width*.29f;
    const float Step=std::min(34.f*Size,Track/Clip.Count);
    for(int32 I=0;I<Clip.Count;I++){
        const bool Current=I==View.Index(),Past=I<View.Index()&&Clip.Events[I].Tick<=View.Tick();
        const float Mark=(Current?1.f:.38f)*Small;
        const float X=Width-Margin-Step*(Clip.Count-I-.5f);
        Box((X-Step*.28f)*K,(Strip+.62f*Small-.5f*Mark)*K,Step*.56f,Mark,
            Current&&Seen?Gold:Past?Mint:Alpha(Gray,.54f));
    }
    const float CaptionWidth=Width-2*Margin-Step*Clip.Count-12;
    if(!View.HasFrame())Fit(TEXT("No scene recorded at this tick."),W*.5f,H*.5f,
        Large,Width-2*Margin,White,.5f);
    if(!Seen){
        Fit(TEXT("Earlier in this recording"),Margin*K,TitleY*K,Large,Width-2*Margin,White);
        Fit(TEXT("Step one tick or play this short recording."),Margin*K,Strip*K,Small,CaptionWidth,White);
        return;
    }
    const auto& Row=*Seen;
    const auto& Life=Row.Actor;
    const auto Person=Life.Id?FString::Printf(TEXT("%s #%d"),*LumeName(Life.Id,Clip.Sea.Seed),Life.Id):FString(TEXT(""));
    const auto Describe=[&]()->FString{
        switch(Row.Kind){
        case FSiteKind::Move:return FString::Printf(TEXT("%s moved frond #%d"),*Person,Row.Piece);
        case FSiteKind::Hold:return FString::Printf(TEXT("%s held frond #%d"),*Person,Row.Piece);
        case FSiteKind::Release:return FString::Printf(TEXT("%s released #%d%s"),*Person,Row.Piece,
            Row.AtDeath()?TEXT(" at death"):TEXT(""));
        case FSiteKind::Join:case FSiteKind::Rejoin:
            return FString::Printf(TEXT("%s    ·    #%d %s #%d"),*Person,Row.Piece,
                Row.Kind==FSiteKind::Join?TEXT("joined"):TEXT("rejoined"),Row.Peer);
        case FSiteKind::Break:return FString::Printf(TEXT("#%d and #%d came apart"),Row.Piece,Row.Peer);
        case FSiteKind::Loss:return TEXT("Shade was lost here");
        case FSiteKind::Guest:return Row.Piece?FString::Printf(TEXT("Guest %s    ·    Frond #%d"),*Person,Row.Piece):
            FString::Printf(TEXT("Guest %s"),*Person);
        case FSiteKind::Death:return FString::Printf(TEXT("%s died"),*Person);
        case FSiteKind::Leave:return FString::Printf(TEXT("Last inside    ·    %s"),*Person);
        case FSiteKind::Enter:return FString::Printf(TEXT("First inside    ·    %s"),*Person);
        default:return TEXT("");
        }
    };
    const auto Title=Describe();
    const auto Append=[](FString& S,const FString& More){
        S=(*S)[0]?FString::Printf(TEXT("%s   ·   %s"),*S,*More):More;
    };
    FString Dates(TEXT("")),Detail(TEXT("")),Kin(TEXT(""));
    if(Life.Id&&Life.Born!=LumeRenewal::FLife::UnknownBirth)Append(Dates,FString::Printf(TEXT("Born %d"),Life.Born));
    if(Life.Died)Append(Dates,FString::Printf(TEXT("Died %d"),Life.Died));
    if(Life.Id&&Life.Generation>=0)Append(Dates,FString::Printf(TEXT("Gen %d"),Life.Generation));
    if(Row.IsRelease()||Row.Kind==FSiteKind::Death){
        if(Row.Kind==FSiteKind::Release&&Row.Peer)Append(Detail,FString::Printf(TEXT("#%d joined #%d"),Row.Piece,Row.Peer));
        const TCHAR* Causes[]={TEXT("Grip signal"),TEXT("Strain"),TEXT("Energy depleted"),
            TEXT("Age limit"),TEXT("Grip disabled"),TEXT("Prior break recorded")};
        for(int32 I=0;I<6;I++)if(Row.Causes&(1u<<I))Append(Detail,Causes[I]);
        if(!(Row.Causes&63u))Append(Detail,TEXT("Cause unrecorded"));
    }else if(Row.Kind==FSiteKind::Guest){
        if(Row.Saving<0)Detail=TEXT("Extra shade saving unrecorded");
        else{
            const auto Amount=Row.Saving>0&&Row.Saving<.00001f?FString(TEXT("<0.00001")):
                FString::Printf(TEXT("%.5f"),Row.Saving);
            Detail=FString::Printf(TEXT("Extra energy saved by shade   %s %s tick %d"),*Amount,
                Row.Cumulative?TEXT("through"):TEXT("on"),Row.Tick);
        }
    }else if(Row.Kind==FSiteKind::Leave||Row.Kind==FSiteKind::Enter){
        Detail=Row.Piece?FString::Printf(TEXT("Within 96 units of the fixed point at frond #%d"),Row.Piece):
            FString(TEXT("Within 96 units of the fixed point"));
    }else if(Life.Id&&(Row.Kind==FSiteKind::Break||Row.Kind==FSiteKind::Loss))Detail=Person;
    const TCHAR* Relation=nullptr;
    switch(Row.Relation){
    case FSiteRelation::Child:Relation=TEXT("Child of");break;
    case FSiteRelation::Descendant:Relation=TEXT("Descendant of");break;
    case FSiteRelation::SameLine:Relation=TEXT("Same founding line as");break;
    case FSiteRelation::OtherLine:Relation=TEXT("Different founding line from");break;
    case FSiteRelation::NotDescendant:Relation=TEXT("No descent from");break;
    default:break;
    }
    if(Relation)Kin=FString::Printf(TEXT("%s #%d"),Relation,Row.Related);
    const auto Pair=[&](const FString& Left,const FString& Right,float Y,float Px,FLinearColor Colour){
        const float R=std::min(Width*.42f,TextWidth(Right,Small));
        Fit(Left,Margin*K,Y*K,Px,Width-2*Margin-R-18,Colour);
        if(R>0)Fit(Right,W-Margin*K,Y*K,Small,R,White,1);
    };
    Pair(Title,Dates,TitleY,Large,White);
    Pair(Detail,Kin,DetailY,Small,Mint);

    FString When=FString::Printf(TEXT("Event %d at tick %d"),View.Index()+1,Row.Tick);
    if(View.Index()){
        const int32 Between=Row.Tick-Clip.Events[View.Index()-1].Tick-1;
        if(Between>0){
            const TCHAR* Span=Row.Interval==FSiteInterval::Empty?TEXT("empty"):
                Row.Interval==FSiteInterval::Observed?TEXT("observed"):TEXT("skipped");
            if(Row.Interval==FSiteInterval::Missing)Append(When,TEXT("Incomplete history since the last event"));
            else Append(When,FString::Printf(TEXT("%d %s %s between events"),Between,Span,Between==1?TEXT("tick"):TEXT("ticks")));
        }
    }
    Fit(When,Margin*K,Strip*K,Small,CaptionWidth,White);
    const TCHAR* Why=nullptr;
    switch(Row.Reason){
    case FSiteReason::DeathRelease:Why=TEXT("A release at death cannot establish a repair by a living Lume.");break;
    case FSiteReason::NoLoss:Why=TEXT("Earlier loss of shade is unverified.");break;
    case FSiteReason::MakerAlive:Why=TEXT("An original mover was still alive.");break;
    case FSiteReason::Generation:Why=TEXT("Work by a later generation is unverified.");break;
    case FSiteReason::NoLivingWork:Why=TEXT("No later work by a living Lume was verified.");break;
    case FSiteReason::NoLinkedBenefit:Why=TEXT("The new link’s effect on guest shade is unverified.");break;
    case FSiteReason::Missing:Why=TEXT("Part of the site’s history is missing.");break;
    case FSiteReason::Replacement:Why=TEXT("The nearby fronds belong to a different shelter.");break;
    default:break;
    }
    if(Why)Fit(FString::Printf(TEXT("Legacy withheld    ·    %s"),Why),Margin*K,Note*K,Small,Width-2*Margin,Gold);

    // Point to the current rendered spine, never to the old position of an
    // object or an inferred joint. The release can outlive its mover.
    const auto Project=[&](LumeRenewal::FPoint P,FVector2D& Screen){
        if(!PC->ProjectWorldLocationToScreen(FVector(10.*P.X,10.*P.Y,10.*P.Z),Screen))return false;
        Screen=Screen*(1./K);
        return Screen.X>18&&Screen.X<Width-18&&Screen.Y>SafeTop&&Screen.Y<SafeBottom;
    };
    const auto Stroke=[&](FVector2D U,FVector2D V,FLinearColor Colour,float Weight){
        DrawLine(float(U.X)*K,float(U.Y)*K,float(V.X)*K,float(V.Y)*K,Colour,std::max(1.f,Weight*K));
    };
    FVector2D Here;
    if(Sample.HasActor&&Project(Sample.Position,Here)){
        for(double Sign:{-1.,1.}){
            Stroke(Here+FVector2D(Sign*9,0),Here+FVector2D(Sign*16,0),Gold,2);
            if(!View.Reduced)Stroke(Here+FVector2D(0,Sign*9),Here+FVector2D(0,Sign*16),Gold,2);
        }
    }
    int32 Used[2]={};
    const float TagWidth=std::min(Width*.19f,Small*8),TagHeight=Small*2.75f;
    for(int32 I=0;I<2;I++){
        const auto& P=Sample.Pieces[I];
        if(!P.Verified)continue;
        FVector2D U,V;
        const bool First=Project(P.A,U),Last=Project(P.B,V);
        if(!First&&!Last)continue;
        const auto Anchor=First&&(!Last||std::abs(U.X-Width*.5f)>std::abs(V.X-Width*.5f))?U:V;
        const int32 Side=Anchor.X>Width*.5f;
        const float X=Side?Width-Margin-TagWidth:Margin,Y=SafeTop+8+(TagHeight+8)*Used[Side]++;
        const float Edge=Side?X:X+TagWidth;
        Stroke(Anchor,FVector2D(Edge,Y+TagHeight*.5f),Gray,1);
        Stroke(Anchor-FVector2D(0,4),Anchor+FVector2D(0,4),Mint,2);
        Box(X*K,Y*K,TagWidth,TagHeight,Navy);
        const float CX=(X+TagWidth*.5f)*K;
        Fit(FString::Printf(TEXT("Frond #%d"),P.Slot),CX,(Y+.12f*Small)*K,Small,TagWidth-12,Mint,.5f);
        const auto State=Sample.Holders[I]?FString::Printf(TEXT("Held by #%d"),Sample.Holders[I]):
            P.Wear>=0?FString::Printf(TEXT("%.1f%% worn"),100.*P.Wear):FString(TEXT("Wear unknown"));
        Fit(State,CX,(Y+1.42f*Small)*K,Small,TagWidth-12,White,.5f);
    }
    return;
}
