// A separate study with a different history. Render only paired action
// readings, never the player sea or the unrelated rule 100 picture.
if(A->BlueprintLine){
    const auto& Read=*A->BlueprintLine;
    const float Size=A->Blueprint->Scale(),Small=17*Size;
    const float X=W*.5f-648*K,Y=H*.5f-360*K;
    Target(0,0,W/K,H/K,EKeys::AnyKey);
    Box(0,0,W/K,H/K,Navy);
    Box(X,Y,1296,720,Panel);
    Box(X,Y,1296,3,Mint);
    const auto Print=[&](const FString& Text,float Left,float Top,float Span,float Px,FLinearColor Ink){
        Fit(Text,X+Left*K,Y+Top*K,Px,Span,Ink);
    };
    Print(TEXT("One change, two outcomes"),34,20,754,31*Size,White);
    Print(TEXT("Sea 71038   /   Growth study   /   Rule 110"),806,29,456,Small,Gold);
    const auto Control=[&](const TCHAR* Text,float Left,float Span,FKey Key,bool Active){
        const bool Hot=Target(X+Left*K,Y+638*K,Span,56,Key);
        Box(X+Left*K,Y+638*K,Span,56,Active||Hot?Petrol:Navy);
        Fit(Text,X+(Left+Span*.5f)*K,Y+(666-.6f*Small)*K,Small,Span-16,Active||Hot?Mint:White,.5f);
    };
    Control(TEXT("Esc   Back to Fenn’s family"),892,370,EKeys::Escape,false);
    if(!Read.Ready()){
        Print(TEXT("Replaying births and checking each grip…"),34,297,1170,Small,White);
        Print(FString::Printf(TEXT("Tick %d of %d"),Read.ScannedTick(),Read.Through),34,358,1024,Small,Mint);
        return;
    }
    const int Choice=A->BlueprintEvent;
    const auto& Acted=*Read.Pickup(Choice);
    const auto& Result=*Read.Outcome(Choice);
    for(int I=0;I<3;++I){
        const auto& B=*Read.Birth(I);
        const float Left=34+414*I;
        Box(X+Left*K,Y+100*K,400,104,I==Choice+1?Petrol:Navy);
        Print(FString::Printf(TEXT("%s #%d    ·    Born %d"),*LumeName(B.id,B.seed),B.id,B.birth),
              Left+16,110,369,Small,White);
        const auto Instruction=I?FString::Printf(TEXT("Copied %+d/32 from #%d"),B.units,B.parent):
            FString::Printf(TEXT("Changed from %+d/32 to %+d/32"),B.inherited,B.units);
        Print(Instruction,Left+16,155,369,Small,I?Mint:Gold);
    }
    Print(TEXT("Growing farther from the shoulder leaves a narrower grip."),34,219,1228,Small,Gray);
    Print(FString::Printf(TEXT("%s’s hand    /    Tick %d    /    Reed %d    /    Pressure %.3f"),
        *LumeName(Acted.id,Acted.scope.seed),Acted.scope.tick,Acted.shaft.reed.slot,Acted.grip),34,274,1228,Small,White);
    for(int I=0;I<2;++I){
        const auto& T=I?Acted.comparison:Acted.actual;
        const auto& Body=T.body;
        const float Left=34+I*621;
        Box(X+Left*K,Y+326*K,607,178,Navy);
        const bool Caught=T.winner==Acted.shaft.reed.slot;
        const auto Ink=Caught?Mint:Gold;
        Print(I?TEXT("Copy with growth change off"):TEXT("Inherited hand"),Left+17,335,571,Small,White);
        Print(FString::Printf(TEXT("Length %.3f     Radius %.3f"),Body.extension,Body.pickupRadius),
              Left+17,378,571,Small,Gray);
        Print(FString::Printf(TEXT("%s by %.4f"),Caught?TEXT("In reach"):TEXT("Missed"),FMath::Abs(T.gap)),
              Left+17,422,571,Small,Ink);
        const float Extent=FMath::Min(270.f,450.f*FMath::Abs(T.gap));
        const float Zero=Left+303;
        Box(X+(Zero-270)*K,Y+482*K,540,2,Gray);
        Box(X+(Zero-(Caught?Extent:0))*K,Y+477*K,Extent,11,Ink);
        Box(X+(Zero-1)*K,Y+470*K,2,25,White);
    }
    const auto Outcome=Result.Released?
        FString::Printf(TEXT("Recorded grip lasted %d ticks. Released at %d."),Result.HeldTicks,Result.Released):
        FString(TEXT("The recorded hand closed on empty water."));
    Print(Outcome,34,516,1228,Small,White);
    Print(FString::Printf(TEXT("Recorded cost   %.6f grip  +  %.6f carry. The copy tests pickup only."),
          Result.GripTotal,Result.CarryTotal),34,566,1228,Small,Gray);
    Control(TEXT("1   Parent’s grip"),34,264,EKeys::One,Choice==0);
    Control(TEXT("2   Child’s miss"),310,288,EKeys::Two,Choice==1);
    return;
}
