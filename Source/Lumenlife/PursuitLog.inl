// Inside the atlas. Everything on the left is a live observation through
// the viewed tick. The optional research page uses archived cohort means.
const int32 Total=Atlas.Choices.Num();
const int32 Page=Atlas.Index/FWildlife::Rows;
const int32 Pages=Total?1+(Total-1)/FWildlife::Rows:1;
const int32 Reversed=Atlas.Reversal(Atlas.Index);
const TCHAR* FilmTitle=Reversed>=0?TEXT("F3    Watch both"):TEXT("F3    Highlights");
TextAt(TEXT("Pursuit log"),27,42,37,216,White);
Action(TEXT("F12   Learn more…"),247,40,181,EKeys::F12);
Action(TEXT("F4    Atlas"),440,29,148,EKeys::F4);
const TCHAR* ResearchTabs[]={TEXT("E    Study results"),TEXT("E    Generations"),TEXT("E    Two-way drains"),TEXT("E    Encounter")};
Action(ResearchTabs[Atlas.Findings],600,29,204,EKeys::E,Atlas.Findings!=0);
if(Total)Action(FilmTitle,816,29,190,EKeys::F3,true);
Action(TEXT("Esc    Close"),1018,29,138,EKeys::Escape);
Action(TEXT("End    Live"),1167,29,110,EKeys::End);
Fill(29,103,1242,1,Line);
Fill(635,122,1,554,Line);
TextAt(Atlas.Personal?LumeName(Atlas.Focus,F.Seed)+TEXT("'s pursuits"):TEXT("Recent pursuits"),29,119,26,287,White);
if(Atlas.Focus)Action(Atlas.Personal?TEXT("Tab    Everyone"):TEXT("Tab    Only ")+LumeName(Atlas.Focus,F.Seed),373,116,230,EKeys::Tab,Atlas.Personal);
TextAt(TEXT("Amounts show energy absorbed before subtracting losses."),29,162,17,564,Gray);
if(!Total){
    TextAt(TEXT("No matching pursuit in this window"),318,336,24,556,White,.5f);
    TextAt(Atlas.Personal?TEXT("Tab returns to everyone."):TEXT("Return to live play or explore the study with E."),
        318,377,18,550,Mint,.5f);
}
for(int32 Row=0;Row<FWildlife::Rows;++Row){
    const int32 N=Page*FWildlife::Rows+Row;
    if(N>=Total)break;
    const FLumeBeat& Event=Atlas.Choices[N];
    const float V=200+65*Row;
    const bool Hot=Target(X+29*K,Y+V*K,574,61,FWildlife::RowKey(Row));
    const bool Pair=Atlas.Reversal(N)>=0;
    Fill(29,V,574,61,N==Atlas.Index||Hot?Petrol:Ink);
    Fill(29,V,3,61,Pair?Gold:Coral);
    TextAt(FString::FromInt(Row+1),54,V+18,18,23,White,.5f);
    TextAt(Clock(Event.Tick/16)+(Pair?TEXT("     /     Roles reversed"):TEXT("")),82,V+6,16,369,Pair?Gold:Gray);
    TextAt(LumeName(Event.A,F.Seed)+TEXT(" pursued ")+LumeName(Event.B,F.Seed),82,V+27,21,407,White);
    TextAt(FString::Printf(TEXT("+%.2f"),Event.Value),581,V+17,21,90,Coral,1);
}
if(Total){
    Action(TEXT("Enter    Watch"),29,606,176,EKeys::Enter,true);
    Action(TEXT("PgUp"),319,606,80,EKeys::PageUp);
    TextAt(FString::Printf(TEXT("%d / %d"),Page+1,Pages),460,615,17,100,Gray,.5f);
    Action(TEXT("PgDn"),518,606,85,EKeys::PageDown);
    if(!Atlas.Findings){
        const auto& Current=Atlas.Choices[Atlas.Index];
        Action(FString::Printf(TEXT("F5   Tree   /   %s #%d"),*LumeName(Current.A,F.Seed),Current.A),29,654,276,EKeys::F5);
        Action(FString::Printf(TEXT("F7   Tree   /   %s #%d"),*LumeName(Current.B,F.Seed),Current.B),315,654,288,EKeys::F7);
    }else TextAt(TEXT("Up and down to select    /    1–6 to play a single event"),29,662,17,572,Gray);
}
if(Atlas.Findings==3){
    TextAt(TEXT("48 PAIRED WORLDS     /     A CLOSER LOOK AT CONTACT"),670,123,16,590,Mint);
    TextAt(TEXT("Who took energy?"),669,152,28,596,White);
    TextAt(TEXT("Pursuits with a gain per 1,000 seconds of Lume life"),670,201,18,584,Gray);
    for(int32 I=0;I<2;I++){
        const float V=249+100*I;
        const float Only=HuntResults::OneWay[I],All=HuntResults::AllRates[I];
        TextAt(I?TEXT("Weights frozen"):TEXT("Learning on"),670,V,20,300,White);
        TextAt(FString::Printf(TEXT("%.2f total"),All),1250,V,19,200,Gray,1);
        Fill(670,V+33,Only*180,40,Petrol);
        Fill(671+Only*180,V+33,(All-Only)*180,40,Ink);
        Fill(670,V+33,Only*180,3,Mint);
        Fill(671+Only*180,V+33,(All-Only)*180,3,Gold);
        TextAt(FString::Printf(TEXT("%.2f    One-way"),Only),681,V+42,17,Only*180-20,Mint);
        TextAt(FString::Printf(TEXT("%.2f    Both took energy"),All-Only),682+Only*180,V+42,17,(All-Only)*180-21,Gold);
    }
    Fill(670,450,580,1,Line);
    TextAt(FString::Printf(TEXT("%.1f%% of pursuits were two-way with learning on"),
        100.*HuntResults::Returned/HuntResults::Paid),670,474,22,584,White);
    TextAt(FString::Printf(TEXT("In %d of %d pursuits, the target drained the pursuer"),
        HuntResults::Returned,HuntResults::Paid),670,518,18,583,Gray);
    TextAt(TEXT("on the same tick. Each animal can lose more than it takes."),670,545,18,586,Gray);
    TextAt(TEXT("One-way pursuits were less frequent with learning on."),670,594,19,584,White);
    TextAt(TEXT("These are archived trials. E returns to the encounter."),670,655,16,595,Gray);
}else if(Atlas.Findings==2){
    TextAt(TEXT("48 WILD WORLDS     /     COMPLETED LIVES"),670,123,16,588,Mint);
    TextAt(TEXT("Do the roles persist?"),669,152,28,596,White);
    TextAt(FString::Printf(TEXT("%d lives lasted at least a minute and gained 30+ energy."),HuntResults::Eligible),
        670,205,18,585,Gray);
    const auto Stat=[&](int32 N,float V,const TCHAR* LineOne,const TCHAR* LineTwo,FLinearColor Hue){
        Fill(670,V,580,95,Ink);Fill(670,V,3,95,Hue);
        TextAt(FString::FromInt(N),735,V+26,31,101,Hue,.5f);
        TextAt(LineOne,801,V+17,19,425,White);
        TextAt(LineTwo,801,V+51,17,425,Gray);
    };
    Stat(HuntResults::Hunters,254,TEXT("Made at least two successful pursuits"),TEXT("At least half of their intake came from drains."),Coral);
    Stat(HuntResults::Victims,360,TEXT("Pursued twice or more, never pursued others"),TEXT("At most 10% of intake came from drains."),Mint);
    Stat(HuntResults::Reversed,466,TEXT("Hunters who were also targets"),TEXT("These animals appeared on both sides."),Gold);
    TextAt(TEXT("Short family streaks appeared. Neither pattern lasted past"),670,590,18,588,White);
    TextAt(TEXT("three successive generations under these criteria."),670,617,18,588,White);
    TextAt(TEXT("Broader definitions gave longer streaks. E shows two-way drains."),670,661,16,590,Gray);
}else if(Atlas.Findings){
    TextAt(TEXT("48 PAIRED WORLDS     /     3 SIMULATED HOURS EACH"),670,123,16,590,Mint);
    TextAt(TEXT("Does learning improve pursuit?"),669,152,28,596,White);
    TextAt(TEXT("Successful pursuits per 1,000 seconds of Lume life"),670,201,18,584,Gray);
    for(int32 I=0;I<6;I++){
        const float U=713+96*I;
        for(int32 J=0;J<2;J++){
            const float Rate=J?HuntResults::Frozen[I]:HuntResults::Active[I];
            const float Tall=Rate*37.f,Left=U-36+J*39;
            Fill(Left,397-Tall,33,Tall,J?Iris:Mint);
            TextAt(FString::Printf(TEXT("%.2f"),Rate),Left+16,372-Tall,15,38,J?Iris:Mint,.5f);
        }
        TextAt(FString::FromInt((I+1)*30)+TEXT(" min"),U,406,15,82,Gray,.5f);
    }
    Fill(670,397,580,1,Line);
    TextAt(TEXT("Learning on"),672,445,17,160,Mint);
    TextAt(TEXT("Weights frozen"),860,445,17,180,Iris);
    TextAt(TEXT("30-minute windows"),1250,445,16,193,Gray,1);
    Fill(670,482,580,1,Line);
    TextAt(TEXT("Same adult, same moving target"),669,502,24,585,White);
    TextAt(FString::Printf(TEXT("%.2f%% with current weights      %.2f%% with birth weights"),
        HuntResults::Current,HuntResults::Inherited),670,542,20,589,Gold);
    TextAt(TEXT("Worlds with learning had more pursuits. On a controlled course,"),670,587,17,596,White);
    TextAt(TEXT("the same adults showed no improvement over their birth weights."),670,612,17,594,White);
    TextAt(TEXT("These are archived trials. E shows the family results."),670,656,16,595,Gray);
}else if(Total){
    const FLumeBeat& Selected=Atlas.Choices[Atlas.Index];
    const auto NameId=[&](int32 Id){return LumeName(Id,F.Seed)+FString::Printf(TEXT("   #%d"),Id);};
    TextAt(Reversed>=0?TEXT("ROLES REVERSED"):TEXT("SELECTED ENCOUNTER"),670,123,16,544,Gold);
    TextAt(NameId(Selected.A),670,162,25,256,Coral);
    TextAt(NameId(Selected.B),1253,162,25,256,Mint,1);
    TextAt(TEXT("Selected pursuer"),670,200,17,260,Gray);
    TextAt(TEXT("Selected target"),1253,200,17,260,Gray,1);
    const auto Arrow=[&](float V,bool Back,float Value){
        const float Dir=Back?1.f:-1.f;
        const float Tip=Back?1248.f:677.f;
        const FLinearColor Hue=Back?Mint:Coral;
        Fill(679,V,568,2,Hue);
        for(int Side:{-1,1})DrawLine(X+K*Tip,Y+K*(V+1),X+K*(Tip-15*Dir),Y+K*(V+1+Side*8),Hue,K*2);
        Fill(890,V-20,144,41,Panel);
        TextAt(FString::Printf(TEXT("+%.2f"),Value),962,V-16,25,136,Hue,.5f);
    };
    Arrow(253,false,Selected.Value);
    const FLumeBeat* Return=FWildlife::ReturnDrain(F,Selected);
    if(Reversed>=0){
        const FLumeBeat& Other=Atlas.Choices[Reversed];
        Arrow(311,true,Other.Value);
        TextAt(FString::Printf(TEXT("They exchanged roles %.2f seconds apart."),FMath::Abs(Selected.Tick-Other.Tick)/16.),
            670,341,21,590,White);
        if(Return&&FWildlife::ReturnDrain(F,Other))
            TextAt(TEXT("Both took energy at each contact. Arrows show pursuit gains."),670,375,17,590,Gray);
        else if(Return)
            TextAt(TEXT("Both took energy at the selected contact."),670,375,17,590,Gray);
        else if(FWildlife::ReturnDrain(F,Other))
            TextAt(TEXT("Both took energy at the other contact."),670,375,17,590,Gray);
        TextAt(TEXT("F3 plays both pursuits in time order."),670,406,18,580,Gold);
    }else{
        TextAt(TEXT("No reverse pursuit appears in this window."),670,322,21,585,White);
        if(Return)TextAt(FString::Printf(TEXT("On the same tick, %s took back %.2f energy."),
            *LumeName(Selected.B,F.Seed),Return->Value),670,366,18,585,Gray);
        else TextAt(TEXT("The arrow shows how much energy the pursuer absorbed."),670,366,18,585,Gray);
    }
    Fill(670,444,580,1,Line);
    TextAt(TEXT("Pursuits in the current list"),670,461,22,584,White);
    for(int32 I=0;I<2;I++){
        const int32 Id=I?Selected.B:Selected.A;
        int32 Made=0,Received=0;
        for(const auto& E:Atlas.Choices){Made+=E.A==Id;Received+=E.B==Id;}
        const float V=506+I*39;
        TextAt(NameId(Id),670,V,19,215,I?Mint:Coral);
        TextAt(FString::Printf(TEXT("Pursued   %d"),Made),890,V,18,154,White);
        TextAt(FString::Printf(TEXT("Was pursued   %d"),Received),1250,V,18,196,White,1);
    }
    TextAt(TEXT("The log looks back up to five minutes or 512 encounters."),670,604,17,593,Gray);
    TextAt(TEXT("E compares 48 pairs of worlds with and without learning."),670,649,17,593,Mint);
}else{
    TextAt(TEXT("What makes a pursuit?"),670,162,28,579,White);
    TextAt(TEXT("A Lume must keep closing on a moving neighbour"),670,225,20,575,Gray);
    TextAt(TEXT("and take energy from it. A single bump does not count."),670,259,20,575,Gray);
    Action(TEXT("E    Explore the study"),670,331,243,EKeys::E,true);
}
