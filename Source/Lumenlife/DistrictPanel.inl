// Own the hit list ahead of Places. The chart reads only the study's book
// and selected projection, including when a different sea is still paused.
if(A->District){
    using FJourneyKey=LumeDistrict::EKey;
    using FChartPoint=LumeDistrict::FPoint;
    const auto& View=*A->District;
    Target(0,0,W/K,H/K,EKeys::AnyKey);
    if(View.Returning())return;
    const float Width=W/K,Height=H/K,Size=View.Scale();
    const float Small=16.f*Size,Large=22.f*Size,Line=1.32f*Small,Margin=18.f;
    const auto Write=[&](const FString& S,float X,float Y,float Px,float Span,FLinearColor C,float Align=0.f){
        Fit(S,K*X,K*Y,Px,Span,C,Align);
    };
    const auto Rect=[&](float X,float Y,float Span,float High,FLinearColor Colour){
        Box(X*K,Y*K,Span,High,Colour);
    };
    const auto Stroke=[&](FChartPoint U,FChartPoint V,FLinearColor Colour,float Weight){
        DrawLine(U.X*K,U.Y*K,V.X*K,V.Y*K,Colour,std::max(1.f,K*Weight));
    };
    if(!View.Active()){
        const float X=Width*.5f,Y=Height*.5f;
        Rect(X-378,Y-98,756,196,Panel);
        Write(TEXT("Tracing journeys…"),X,Y-78,Large,716,White,.5f);
        const bool Hot=Target((X-150)*K,(Y+9)*K,300,66,EKeys::Escape);
        Rect(X-150,Y+9,300,66,Hot?Petrol:Navy);
        Write(TEXT("Esc   Cancel"),X,Y+42-Line*.46f,Small,276,Mint,.5f);
        return;
    }
    const auto& Clip=View.Location();
    const auto& Map=Clip.Map;
    const auto& Trip=View.Trip();
    const bool Chosen=View.HasTrip(),Above=View.Overhead();
    const bool Arrived=Chosen&&View.Tick()>=Trip.Arrive;
    struct FJourneyButton
    {
        FJourneyKey Command;
        FKey Code;
        const TCHAR* Caption;
        float Span=0;
    };
    FJourneyButton Buttons[]={
        {FJourneyKey::PageUp,EKeys::PageUp,TEXT("PgUp Prev trip")},
        {FJourneyKey::PageDown,EKeys::PageDown,TEXT("PgDn Next trip")},
        {FJourneyKey::Up,EKeys::Up,TEXT("↑ Mark")},
        {FJourneyKey::Down,EKeys::Down,TEXT("↓ Mark")},
        {FJourneyKey::V,EKeys::V,Above?TEXT("V Follow"):TEXT("V Above")},
        {FJourneyKey::Left,EKeys::Left,TEXT("← Tick")},
        {FJourneyKey::Right,EKeys::Right,TEXT("→ Tick")},
        {FJourneyKey::Space,EKeys::SpaceBar,View.AtEnd()?TEXT("Space Replay"):View.Running()?TEXT("Space Pause"):TEXT("Space Play")},
        {FJourneyKey::Tab,EKeys::Tab,Clip.Archived?TEXT("Tab Live"):TEXT("Tab Example")},
        {FJourneyKey::Escape,EKeys::Escape,TEXT("Esc Return")}
    };
    const float Tall=std::max(43.f,1.62f*Small),Gap=4*Size;
    float Length[2]={};
    for(int32 I=0;I<10;I++){
        auto& B=Buttons[I];
        if((!Chosen&&I<8)||(I==8&&!View.CanSwitch))continue;
        const TCHAR* Full=I==7?TEXT("Space Replay"):I==4?TEXT("V Follow"):I==8?TEXT("Tab Example"):B.Caption;
        B.Span=std::max(TextWidth(Full,Small),TextWidth(B.Caption,Small))+Small;
        Length[I/5]+=B.Span+Gap;
    }
    const bool Wrap=Length[0]+Length[1]-Gap>Width-2*Margin;
    const float Dock=Height-12-Tall-(Wrap?Tall+Gap:0);
    Rect(0,Dock-8,Width,Height-Dock+8,Panel);
    float BX=(Width-Length[0]-(Wrap?0:Length[1])+Gap)*.5f,BY=Dock;
    for(int32 I=0;I<10;I++){
        const auto& B=Buttons[I];
        if(!B.Span)continue;
        if(Wrap&&I==5){BX=(Width-Length[1]+Gap)*.5f;BY+=Tall+Gap;}
        const bool Enabled=View.Enabled(B.Command);
        const bool Hot=Enabled&&Target(BX*K,BY*K,B.Span,Tall,B.Code);
        const bool Active=Hot||(I==4&&!Above)||(I==7&&View.Running())||(I==8&&!Chosen);
        Rect(BX,BY,B.Span,Tall,Active?Petrol:Navy);
        if(Active)Rect(BX,BY+Tall-2,B.Span,2,Mint);
        Write(B.Caption,BX+B.Span*.5f,BY+.5f*Tall-.46f*Line,Small,B.Span-8,
            Active?Mint:Enabled?White:Gray,.5f);
        BX+=B.Span+Gap;
    }

    const float Split=float(View.MapFraction())*Width,Left=Margin,Span=Split-2*Margin;
    const float Right=Split+Margin,Room=Width-Right-Margin;
    const float Head=12+Large*1.23f+Line+10,Foot=Dock-22;
    Rect(0,0,Split,Foot+14,Panel);
    Rect(Split-1,0,1,Foot+14,Alpha(Mint,.32f));
    Write(TEXT("Journeys"),Left,10,Large,Span*.57f,White);
    Write(Clip.Archived?TEXT("EXAMPLE"):TEXT("LIVE"),Split-Margin,14,Small,Span*.4f,Mint,1);
    const TCHAR* Ecology=Clip.Sea.Rules==LL_RULE_SOCIAL?TEXT("Second Nature"):
        Clip.Sea.Rules==LL_RULE_WORKING_SHORE_V1?TEXT("Working Shore"):
        Clip.Sea.Rules==LL_RULE_WORKING_SHORE_V2?TEXT("Body study"):TEXT("Wild");
    const auto Origin=FString::Printf(TEXT("%s %u    ·    Era %d"),Ecology,Map.Seed,Map.Epoch);
    Write(Origin,Left,Head-Line-10,Small,Span,Gray);

    // Site counts cover the full paused window. The two dated credits by
    // the traveller are revealed only when playback reaches their ticks.
    const float HeaderRows=TextWidth(TEXT("Site   Inside   Guest shade   Meals   Bank entries   Longest empty   Last group end"),Small)>Span?2.f:1.f;
    const auto Table=[&](float X,float Y,float Space,bool Endpoints){
        const float Edge[]={0,.09f,.22f,.35f,.47f,.63f,.805f,1};
        const TCHAR* Labels[]={TEXT("Site"),TEXT("Inside"),TEXT("Guest shade"),TEXT("Meals"),
            TEXT("Bank entries"),TEXT("Longest empty"),TEXT("Last group end")};
        const TCHAR* Upper[]={nullptr,nullptr,TEXT("Guest"),nullptr,TEXT("Bank"),TEXT("Longest"),TEXT("Last")};
        const TCHAR* Lower[]={TEXT("Site"),TEXT("Inside"),TEXT("shade"),TEXT("Meals"),
            TEXT("entries"),TEXT("empty"),TEXT("group end")};
        const auto Cell=[&](int32 I,float Row,const FString& S,FLinearColor Ink){
            const float CX=X+Space*.5f*(Edge[I]+Edge[I+1]);
            Write(S,CX,Y+Row*Line,Small,Space*(Edge[I+1]-Edge[I])-9,Ink,.5f);
        };
        for(int32 I=0;I<7;I++){
            if(HeaderRows==2&&Upper[I])Cell(I,0,Upper[I],Gray);
            Cell(I,HeaderRows-1,HeaderRows==2?Lower[I]:Labels[I],Gray);
        }
        Rect(X,Y+Line*(HeaderRows-.06f),Space,1,Alpha(Gray,.46f));
        for(int32 J=0;J<(Endpoints?2:Map.SiteCount);J++){
            const auto& Site=Map.Sites[Endpoints?(J?Trip.To:Trip.From):J];
            const float Row=HeaderRows+.08f+J;
            Cell(0,Row,FString::Printf(TEXT("%d"),Site.Site),Endpoints&&J==0?Gold:Mint);
            Cell(1,Row,FString::Printf(TEXT("%d"),Site.Occupants),White);
            Cell(2,Row,FString::Printf(TEXT("%d"),Site.Shade),White);
            Cell(3,Row,FString::Printf(TEXT("%d"),Site.Food),White);
            Cell(4,Row,FString::Printf(TEXT("%d"),Site.Crossings),White);
            Cell(5,Row,Site.EmptyTicks>0?FString::Printf(TEXT("%d ticks"),Site.EmptyTicks):FString(TEXT("—")),White);
            Cell(6,Row,Site.LastLost>0&&Site.LastLost<=Map.Through?
                FString::Printf(TEXT("%d"),Site.LastLost):FString(TEXT("—")),White);
        }
    };
    const int32 Older=std::max(0,Map.TotalTrips-Map.TripCount);
    const bool Clipped=Map.ClippedSites>0||Older>0;
    const float Summary=Foot-((Chosen&&Above)?4.25f+HeaderRows:2.1f)*Line-(Clipped?Line:0);
    const auto Counts=FString::Printf(TEXT("%d completed %s   ·   %d other %s"),Map.TotalTrips,
        Map.TotalTrips==1?TEXT("trip"):TEXT("trips"),Map.TotalExits,Map.TotalExits==1?TEXT("exit"):TEXT("exits"));
    Write(FString::Printf(TEXT("Map paused at tick %d"),Map.Through),Left,Summary,Small,Span,Mint);
    Write(Counts,Left,Summary+Line,Small,Span,White);
    if(Clipped){
        const auto Sites=FString::Printf(TEXT("%d %s omitted"),Map.ClippedSites,Map.ClippedSites==1?TEXT("site"):TEXT("sites"));
        const auto Trips=FString::Printf(TEXT("%d older %s hidden"),Older,Older==1?TEXT("trip"):TEXT("trips"));
        const auto Limits=Older&&Map.ClippedSites?FString::Printf(TEXT("%s   ·   %s"),*Sites,*Trips):Older?Trips:Sites;
        Write(Limits,Left,Summary+2*Line,Small,Span,Gold);
    }
    if(Chosen&&Above)Table(Left,Summary+(Clipped?3.14f:2.14f)*Line,Span,true);
    if(!Chosen){
        Rect(Split,0,Width-Split,Foot+14,Panel);
        Write(TEXT("No completed journeys"),Right,24,Large,Room,White);
        Write(!Map.SiteCount?TEXT("No fixed sites in this window."):Map.SiteCount==1?
            TEXT("One fixed site in this window."):TEXT("No continuous trip between two sites was recorded."),
            Right,Head,Small,Room,Gray);
        if(Map.SiteCount)Table(Right,Head+Line*1.7f,Room,false);
        if(View.CanSwitch)Write(Clip.Archived?TEXT("Tab   Return to your sea"):TEXT("Tab   Open the recorded example"),
            Right,Foot-Line*1.2f,Large,Room,Mint);
    }
    if(!Map.SiteCount)return;

    // The waterline comes from the selected sea at the selected tick. Its
    // chart and every track point share the same equal-scale projection.
    const float Legend=Summary-Line-12,MapH=Legend-Head-6;
    const auto& Bounds=View.Bounds();
    const auto& Coast=View.Coast();
    const float Scale=std::min((Span-8)/Bounds.Width(),(MapH-8)/Bounds.Height());
    const auto Pin=Bounds.Centre();
    const auto Plot=[&](FChartPoint P)->FChartPoint{
        return {Split*.5f+(P.X-Pin.X)*Scale,Head+MapH*.5f+(P.Y-Pin.Y)*Scale};
    };
    Rect(Left,Head,Span,MapH,Navy);
    Coast.Banks([&](float X,float Y,float L,float Depth){
        const auto P=Plot({X,Y});
        if(L>0)Rect(P.X,P.Y,L*Scale,Depth*Scale+.22f,Petrol);
    });
    if(!View.Reduced)for(float Level:{-10.f,10.f})Coast.Contour(Level,[&](FChartPoint U,FChartPoint V){
        Stroke(Plot(U),Plot(V),Alpha(Level<0?Gray:Mint,.30f),1.f);
    });
    Coast.Contour(0,[&](FChartPoint U,FChartPoint V){Stroke(Plot(U),Plot(V),Mint,1.7f);});
    Write(Coast.Ready?TEXT("96-unit radius"):TEXT("Shore unavailable"),Left,Legend,Small,Span*.54f,Gray);
    if(Chosen)Write(FString::Printf(TEXT("Replay %d"),View.Tick()),Split-Margin,Legend,Small,Span*.44f,White,1);
    const auto Circle=[&](FChartPoint C,float R,FLinearColor Ink,float Weight,int32 Dash){
        const int32 N=R>22?64:24;
        FChartPoint U={C.X+R,C.Y};
        for(int32 J=1;J<=N;J++){
            const double T=UE_TWO_PI*J/N;
            const FChartPoint V={C.X+R*float(std::cos(T)),C.Y+R*float(std::sin(T))};
            if(!Dash||((J-1)/Dash)%2==0)Stroke(U,V,Ink,Weight);
            U=V;
        }
    };
    const float RadiusPx=Scale*LumeDistrict::Radius;
    for(int32 I=0;I<Map.SiteCount;I++){
        const auto& Site=Map.Sites[I];
        const auto Disk=Plot(Site.Pin);
        const bool Start=Chosen&&I==Trip.From,End=Chosen&&I==Trip.To;
        const auto Ink=Start?Gold:End?White:Gray;
        Circle(Disk,RadiusPx,Ink,Start||End?2.4f:1.3f,Start?0:End?2:1);
        const float Tag=std::min(1.35f*Small,RadiusPx*1.1f);
        const float CX=Disk.X+(Disk.X<Split*.5f?-.48f:.48f)*RadiusPx;
        Rect(CX-Tag*.5f,Disk.Y-Tag*.5f,Tag,Tag,Panel);
        Write(FString::Printf(TEXT("%d"),Site.Site),CX,Disk.Y-.45f*std::min(Tag,Small),std::min(Tag,Small),Tag,Ink,.5f);
    }
    if(!Chosen)return;

    const auto& From=Map.Sites[Trip.From];
    const auto& To=Map.Sites[Trip.To];
    const auto Traveller=FString::Printf(TEXT("%s #%d    ·    Gen %d"),*LumeName(Trip.Id,Map.Seed),Trip.Id,Trip.Generation);
    Rect(Split,0,Width-Split,Head,Navy);
    Write(Traveller,Right,10,Large,Room*.68f,White);
    Write(View.Running()?TEXT("Playing"):TEXT("Paused"),Width-Margin,14,Small,Room*.30f,Mint,1);
    Write(FString::Printf(TEXT("Trip %d of %d    ·    %d → %d%s"),
        View.Index()+1,Map.TripCount,From.Site,To.Site,Arrived&&Trip.Returned?TEXT("    ·    Return"):TEXT("")),
        Right,Head-Line-10,Small,Room*.66f,Mint);
    if(Arrived&&Trip.HoldKnown&&Trip.Carry>0)
        Write(FString::Printf(TEXT("Carried #%d"),Trip.Carry),Width-Margin,Head-Line-10,Small,Room*.32f,White,1);

    const float Facts=Foot-2.18f*Line,TripBar=Facts-21;
    Rect(Split,TripBar-16,Width-Split,Foot+30-TripBar,Panel);
    for(int32 I=0;I<2;I++){
        const int32 At=I?Trip.Arrive:Trip.Depart,Use=I?Trip.ToUse:Trip.FromUse;
        const int32 Piece=I?Trip.ToPiece:Trip.FromPiece;
        const auto& Site=I?To:From;
        const float Y=Facts+Line*I;
        const auto Where=View.Tick()>=At?FString::Printf(TEXT("%d    %s %d"),Site.Site,I?TEXT("Entered"):TEXT("Left"),At):
            FString::Printf(TEXT("Site %d"),Site.Site);
        Write(Where,Right,Y,Small,Room*.43f,I?White:Gold);
        if(Use&&Use<=View.Tick())Write(FString::Printf(TEXT("Guest shade #%d at %d"),Piece,Use),
            Width-Margin,Y,Small,Room*.55f,White,1);
        else if(I&&View.HasFrame()&&View.Frame().Placement)
            Write(FString::Printf(TEXT("Placed #%d at %d"),Trip.Carry,View.Frame().Placement),
                Width-Margin,Y,Small,Room*.55f,Gold,1);
    }
    const auto TimeX=[&](int32 Tick){return Right+Room*float(Tick-View.First())/float(View.Last()-View.First());};
    Rect(Right,TripBar-1,Room,2,Gray);
    Rect(Right,TripBar-2,TimeX(View.Tick())-Right,4,Mint);
    for(int32 T:{Trip.FromUse,Trip.Depart,Trip.Arrive,Trip.ToUse})
        if(T>0&&T>=View.First()&&T<=View.Last())Rect(TimeX(T)-1.5f,TripBar-7,3,14,White);
    Rect(TimeX(View.Tick())-4,TripBar-9,8,18,Gold);

    // Sample every intervening tick. A receipt is one square at its real
    // position. The current location is a ring, also in monochrome.
    FChartPoint Prior{};
    bool Linked=false;
    for(int32 T=View.First();T<=View.Tick();T++){
        FChartPoint P;
        if(!View.PointAt(T,P)){Linked=false;continue;}
        const auto Here=Plot(P);
        if(Linked&&Here.Squared(Prior)>.0001f)Stroke(Prior,Here,Gold,3.f);
        Prior=Here;Linked=true;
    }
    for(int32 T:{Trip.FromUse,Trip.ToUse}){
        FChartPoint P;
        if(T&&View.PointAt(T,P)){
            const auto Here=Plot(P);
            Rect(Here.X-5,Here.Y-5,10,10,Navy);Rect(Here.X-3,Here.Y-3,6,6,White);
        }
    }
    if(Linked)Circle(Prior,8,White,2.4f,0);
    if(!View.HasFrame()){
        Rect(Split,Head,Width-Split,TripBar-16-Head,Panel);
        Write(TEXT("Waiting for the selected frame…"),Right,Height*.45f,Small,Room,Gray);
        return;
    }
    const auto& Pos=View.Frame().Position;
    FVector2D Seen;
    if(PC->ProjectWorldLocationToScreen(FVector(Pos.X*10.,Pos.Y*10.,Pos.Z*10.),Seen)){
        const float CX=float(Seen.X)/K,CY=float(Seen.Y)/K;
        if(CX>Right+28&&CX<Width-Margin-28&&CY>Head+28&&CY<TripBar-42&&Above)
            for(float D:{-1.f,1.f}){
                Stroke({CX+18*D,CY},{CX+27*D,CY},Gold,2.6f);
                if(!View.Reduced)Stroke({CX,CY+18*D},{CX,CY+27*D},Gold,2.6f);
            }
    }
    return;
}
