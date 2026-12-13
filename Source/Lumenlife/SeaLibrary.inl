if(A->bLibrary){
    const float X=W*.5f-404*K,Y=H*.5f-315*K;
    DrawRect(Alpha(Navy,.48f),0,0,W,H);
    Target(0,0,W/K,H/K,EKeys::Home);
    Target(X,Y,808,630,EKeys::AnyKey);
    Box(X,Y,808,630,Panel);Box(X,Y,808,2,Mint);
    Label(TEXT("THE FIRST NEIGHBOURS     /     9.6"),X+32*K,Y+24*K,15,Mint);
    if(A->ReplaceAction.IsValid()){
        const FKey Action=A->ReplaceAction;
        const TCHAR* Goal=Action==EKeys::B?TEXT("start a new Second Nature sea"):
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
    Label(TEXT("Your worlds"),X+32*K,Y+51*K,36,White);
    Button(TEXT("Continue this sea"),X+583*K,Y+27*K,193,EKeys::Home);
    Button(TEXT("N   New wild sea"),X+32*K,Y+112*K,147,EKeys::N);
    Button(TEXT("B   Second Nature"),X+184*K,Y+112*K,164,EKeys::B,true);
    Button(TEXT("R   Same seed"),X+353*K,Y+112*K,137,EKeys::R);
    Button(TEXT("T   First Tide"),X+495*K,Y+112*K,126,EKeys::T);
    Button(TEXT("D   Civilisation"),X+626*K,Y+112*K,150,EKeys::D);
    Fit(TEXT("Second Nature starts a new wild sea where Lumes learn from memories of individual neighbours."),
        X+32*K,Y+158*K,17,740,Mint);
    Fit(Sim.HasSocialMemory()?TEXT("This sea uses Second Nature. F10 shows the current Lume’s memory."):
        TEXT("The original wild sea uses one score for each neighbour. A saved sea keeps its rules."),
        X+32*K,Y+182*K,16,740,Gray);
    const int32 Count=A->Seas.Num(),FirstRow=A->SeaIndex/A->SeaRows*A->SeaRows;
    Label(TEXT("SAVED WORLDS"),X+32*K,Y+221*K,15,Gold);
    if(!Count){
        Label(TEXT("Your first save will appear here."),W*.5f,Y+337*K,24,White,.5f);
        Label(TEXT("S keeps a permanent copy of the moment on screen."),W*.5f,Y+380*K,18,Mint,.5f);
    }else{
        Fit(FString::Printf(TEXT("%d to %d of %d"),FirstRow+1,FMath::Min(Count,FirstRow+A->SeaRows),Count),
            X+603*K,Y+221*K,16,170,Gray,1);
        Button(TEXT("Up"),X+618*K,Y+209*K,75,EKeys::Up);
        Button(TEXT("Down"),X+698*K,Y+209*K,78,EKeys::Down);
    }
    for(int32 I=0;I<A->SeaRows&&FirstRow+I<Count;I++){
        const auto& Sea=A->Seas[FirstRow+I];
        const float RowY=Y+(257+51*I)*K;
        const bool Hover=Target(X+32*K,RowY,744,48,FWildlife::RowKey(I));
        const bool Active=FirstRow+I==A->SeaIndex;
        Box(X+32*K,RowY,744,48,Active||Hover?Petrol:Navy);
        Label(FString::FromInt(I+1),X+45*K,RowY+12*K,18,Mint);
        Fit(FString::Printf(TEXT("%s   %u"),Sea.bSocial?TEXT("Social"):Sea.bWild?TEXT("Wild"):TEXT("Classic"),Sea.Seed),X+82*K,RowY+12*K,18,163,White);
        Fit(FString::Printf(TEXT("%s #%d"),*LumeName(Sea.Focus,Sea.Seed),Sea.Focus),X+253*K,RowY+12*K,18,132,Mint);
        Fit(Clock(Sea.Tick/16),X+393*K,RowY+12*K,18,85,White);
        Label(Sea.bAuto?TEXT("Auto"):TEXT("Manual"),X+488*K,RowY+12*K,16,Sea.bAuto?Gray:Gold);
        Fit(Sea.When.ToString(TEXT("%d/%m/%Y   %H:%M UTC")),X+760*K,RowY+12*K,16,190,Gray,1);
    }
    if(Count)Button(TEXT("Enter   Load"),X+618*K,Y+530*K,158,EKeys::Enter,true);
    Fit(A->SaveError.IsEmpty()?TEXT("Select a row. Loaded worlds open on pause."):A->SaveError,
        X+32*K,Y+537*K,18,560,A->SaveError.IsEmpty()?White:Gold);
    Fit(TEXT("Wild seas autosave every two minutes. Each rule set keeps its four latest autosaves."),
        X+32*K,Y+579*K,17,743,Gray);
    return;
}
