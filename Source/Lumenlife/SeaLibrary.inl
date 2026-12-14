if(A->bLibrary){
    const float Height=A->ReplaceAction.IsValid()?630.f:678.f;
    const float X=W*.5f-404*K,Y=H*.5f-Height*.5f*K;
    DrawRect(Alpha(Navy,.48f),0,0,W,H);
    Target(0,0,W/K,H/K,EKeys::Home);
    Target(X,Y,808,Height,EKeys::AnyKey);
    Box(X,Y,808,Height,Panel);Box(X,Y,808,2,Mint);
    if(A->ReplaceAction.IsValid()){
        const FKey Action=A->ReplaceAction;
        const TCHAR* Goal=Action==EKeys::J?TEXT("start an experimental Two Lights sea"):
            Action==EKeys::E?TEXT("start an experimental Endless Forms sea"):
            Action==EKeys::P?TEXT("start an experimental body study"):
            Action==EKeys::W?TEXT("start a new Working Shore sea"):
            Action==EKeys::B?TEXT("start a new Second Nature sea"):
            Action==EKeys::Enter?TEXT("load the selected world"):Action==EKeys::N?TEXT("start a new sea"):
            Action==EKeys::R?TEXT("restart this seed"):Action==EKeys::T?TEXT("watch First Tide"):TEXT("watch Civilisation");
        Label(TEXT("Keep this moment?"),X+32*K,Y+64*K,36,White);
        Fit(FString::Printf(TEXT("%s    /    %s    /    %d alive"),*A->WorldLabel,*Clock(F.Tick/16),F.Bodies.Num()),
            X+32*K,Y+149*K,25,734,Mint);
        Fit(FString::Printf(TEXT("You are about to %s."),Goal),X+32*K,Y+201*K,21,734,White);
        Fit(TEXT("Progress since your last save may be lost."),X+32*K,Y+237*K,21,734,White);
        const FString Last=A->LastKeep>=0?TEXT("Last saved or restored at  ")+Clock(A->LastKeep/16):TEXT("No permanent save in this session.");
        Fit(Last,X+32*K,Y+300*K,19,735,Gray);
        if(!Sim.CanResume())Fit(TEXT("Archive only. This world is beyond the seven-day resume limit."),X+32*K,Y+338*K,19,735,Gold);
        else if(Sim.InPast())Fit(TEXT("Saving keeps the viewed moment. Later live time will be lost."),X+32*K,Y+338*K,19,735,Gold);
        if(!A->SaveError.IsEmpty())Fit(A->SaveError,X+32*K,Y+395*K,19,735,Gold);
        Button(Sim.CanResume()?TEXT("S   Save and continue"):TEXT("S   Archive and continue"),X+32*K,Y+478*K,244,EKeys::S,true);
        Button(TEXT("Enter   Continue without saving"),X+286*K,Y+478*K,314,EKeys::Enter);
        Button(TEXT("Esc   Cancel"),X+610*K,Y+478*K,166,EKeys::Escape);
        return;
    }
    Fit(TEXT("Your worlds"),X+32*K,Y+14*K,33,165,White);
    Fit(F.Rules==LL_RULE_TASTE?TEXT("Two Lights"):F.Rules==LL_RULE_BLUEPRINT?TEXT("Endless Forms"):F.Rules==LL_RULE_WORKING_SHORE_V2?TEXT("Body study"):
        F.Rules==LL_RULE_WORKING_SHORE_V1?TEXT("Working Shore"):Sim.HasSocialMemory()?TEXT("Second Nature"):
        F.bWild?TEXT("Wild"):TEXT("Classic"),X+32*K,Y+51*K,16,165,Gray);
    Button(TEXT("G   Drift study"),X+209*K,Y+26*K,145,EKeys::G,true);
    Button(TEXT("H   Crossing study"),X+360*K,Y+26*K,184,EKeys::H,true);
    Button(TEXT("Home   Continue this sea"),X+550*K,Y+26*K,226,EKeys::Home);
    Button(TEXT("N   New wild sea"),X+32*K,Y+78*K,181,EKeys::N);
    Button(TEXT("B   Second Nature"),X+219*K,Y+78*K,181,EKeys::B);
    Button(TEXT("W   Working Shore"),X+406*K,Y+78*K,181,EKeys::W,true);
    Button(TEXT("V   Follow a reed"),X+593*K,Y+78*K,183,EKeys::V,true);
    Button(TEXT("R   Same seed"),X+32*K,Y+122*K,181,EKeys::R);
    Button(TEXT("T   First Tide"),X+219*K,Y+122*K,181,EKeys::T);
    Button(TEXT("D   Civilisation"),X+406*K,Y+122*K,181,EKeys::D);
    Button(TEXT("P   Body study"),X+593*K,Y+122*K,183,EKeys::P);
    Button(TEXT("U   Living Blueprint"),X+32*K,Y+169*K,181,EKeys::U,true);
    Button(TEXT("E   Endless Forms"),X+219*K,Y+169*K,181,EKeys::E);
    Button(TEXT("K   Happy Accidents"),X+406*K,Y+169*K,181,EKeys::K,true);
    Button(TEXT("F   A Taste for Light"),X+593*K,Y+169*K,183,EKeys::F,true);
    Button(TEXT("J   Two Lights"),X+32*K,Y+215*K,181,EKeys::J);
    Fit(TEXT("J starts a sea with two foods. Inspect a swimmer with I."),X+224*K,Y+225*K,17,550,Mint);
    const float ListY=Y+48*K;
    const int32 Count=A->Seas.Num(),FirstRow=A->SeaIndex/A->SeaRows*A->SeaRows;
    Label(TEXT("SAVED WORLDS"),X+32*K,ListY+221*K,15,Gold);
    if(!Count){
        Label(TEXT("Your first save will appear here."),W*.5f,ListY+337*K,24,White,.5f);
        Label(TEXT("S keeps a permanent copy of the moment on screen."),W*.5f,ListY+380*K,18,Mint,.5f);
    }else{
        Fit(FString::Printf(TEXT("%d to %d of %d"),FirstRow+1,FMath::Min(Count,FirstRow+A->SeaRows),Count),
            X+604*K,ListY+221*K,16,170,Gray,1);
        Button(TEXT("Up"),X+618*K,ListY+209*K,75,EKeys::Up);
        Button(TEXT("Down"),X+698*K,ListY+209*K,78,EKeys::Down);
    }
    for(int32 I=0;I<A->SeaRows&&FirstRow+I<Count;I++){
        const auto& Sea=A->Seas[FirstRow+I];
        const float RowY=ListY+(257+51*I)*K;
        const bool Hover=Target(X+32*K,RowY,744,48,FWildlife::RowKey(I));
        const bool Active=FirstRow+I==A->SeaIndex;
        Box(X+32*K,RowY,744,48,Active||Hover?Petrol:Navy);
        Label(FString::FromInt(I+1),X+45*K,RowY+12*K,18,Mint);
        const TCHAR* Rules=Sea.Rules==LL_RULE_TASTE?TEXT("Two Lights"):Sea.Rules==LL_RULE_BLUEPRINT?TEXT("Forms"):
            Sea.Rules==LL_RULE_WORKING_SHORE_V2?TEXT("Body study"):
            Sea.Rules==LL_RULE_WORKING_SHORE_V1?TEXT("Shore"):
            Sea.bSocial?TEXT("Social"):Sea.bWild?TEXT("Wild"):TEXT("Classic");
        Fit(FString::Printf(TEXT("%s   %u"),Rules,Sea.Seed),X+82*K,RowY+12*K,18,163,White);
        Fit(Sea.Focus?FString::Printf(TEXT("%s #%d"),*LumeName(Sea.Focus,Sea.Seed),Sea.Focus):FString(TEXT("Open water")),
            X+253*K,RowY+12*K,18,132,Mint);
        Fit(Clock(Sea.Tick/16),X+393*K,RowY+12*K,18,85,White);
        Label(Sea.bAuto?TEXT("Auto"):TEXT("Manual"),X+488*K,RowY+12*K,16,Sea.bAuto?Gray:Gold);
        Fit(Sea.When.ToString(TEXT("%d/%m/%Y   %H:%M UTC")),X+760*K,RowY+12*K,16,190,Gray,1);
    }
    if(Count)Button(TEXT("Enter   Load"),X+618*K,ListY+530*K,158,EKeys::Enter,true);
    Fit(A->SaveError.IsEmpty()?TEXT("Select a row. Loaded worlds open on pause."):A->SaveError,
        X+32*K,ListY+537*K,18,560,A->SaveError.IsEmpty()?White:Gold);
    Fit(TEXT("Wild seas autosave every two minutes. Each rule set keeps its four latest autosaves."),
        X+32*K,ListY+579*K,17,743,Gray);
    return;
}
