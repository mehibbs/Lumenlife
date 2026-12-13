if(A->bLibrary){
    const float X=W*.5f-404*K,Y=H*.5f-315*K;
    DrawRect(Alpha(Navy,.48f),0,0,W,H);
    Target(0,0,W/K,H/K,EKeys::Home);
    Target(X,Y,808,630,EKeys::AnyKey);
    Box(X,Y,808,630,Panel);Box(X,Y,808,2,Mint);
    Label(TEXT("THE HUNGRY TIDE     /     7.0"),X+32*K,Y+24*K,15,Mint);
    Label(TEXT("Your worlds"),X+32*K,Y+51*K,36,White);
    Button(TEXT("Close"),X+686*K,Y+27*K,90,EKeys::Home);
    Button(TEXT("N    New wild sea"),X+32*K,Y+112*K,187,EKeys::N,true);
    Button(TEXT("R    Same seed"),X+224*K,Y+112*K,177,EKeys::R);
    Button(TEXT("T    First Tide"),X+406*K,Y+112*K,170,EKeys::T);
    Button(TEXT("D    Civilisation"),X+581*K,Y+112*K,195,EKeys::D);
    Fit(TEXT("New seas start with inherited variation. Same seed restarts this landscape under wild rules."),
        X+32*K,Y+162*K,17,740,Gray);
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
        Fit(FString::Printf(TEXT("%s   %u"),Sea.bWild?TEXT("Wild"):TEXT("Classic"),Sea.Seed),X+82*K,RowY+12*K,18,177,White);
        Fit(LumeName(Sea.Focus,Sea.Seed),X+279*K,RowY+12*K,18,102,Mint);
        Fit(Clock(Sea.Tick/16),X+390*K,RowY+12*K,18,80,White);
        Label(Sea.bAuto?TEXT("Auto"):TEXT("Manual"),X+488*K,RowY+12*K,16,Sea.bAuto?Gray:Gold);
        Fit(Sea.When.ToString(TEXT("%d %b %Y   %H:%M UTC")),X+760*K,RowY+12*K,16,190,Gray,1);
    }
    Fit(A->SaveError.IsEmpty()?TEXT("Choose a row or press Enter to load. Restored worlds open on pause."):A->SaveError,
        X+32*K,Y+537*K,18,750,A->SaveError.IsEmpty()?White:Gold);
    Fit(TEXT("Wild seas autosave every two minutes of play. The most recent four autosaves are kept."),
        X+32*K,Y+579*K,17,743,Gray);
    return;
}
