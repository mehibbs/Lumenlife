// Alongside Inspect. TasteX and TasteY are pixel coordinates. The host
// supplies the text scale and the selected body from this exact frame.
if(Hero&&F.Rules==LL_RULE_TASTE){
    const float Zoom=std::isfinite(TasteScale)?FMath::Clamp(float(TasteScale),1.f,2.f):1.f;
    const float Step=Zoom*K;
    const auto TextAt=[&](const FString& Text,float X,float Y,float Px,float Room,FLinearColor Ink,float Align=0.f){
        Fit(Text,TasteX+X*Step,TasteY+Y*Step,Px*Zoom,Room*Zoom,Ink,Align);
    };
    const auto Line=[&](float X,float Y,float U,float V,FLinearColor Ink,float Weight){
        DrawLine(TasteX+X*Step,TasteY+Y*Step,TasteX+U*Step,TasteY+V*Step,Ink,FMath::Max(1.f,Step*Weight));
    };
    Target(TasteX,TasteY,420*Zoom,220*Zoom,EKeys::AnyKey);
    Box(TasteX,TasteY,420*Zoom,220*Zoom,Panel);
    Box(TasteX,TasteY,420*Zoom,2*Zoom,Mint);
    TextAt(FString::Printf(TEXT("%s #%d    /    Light intake"),*LumeName(Hero->Id,F.Seed),Hero->Id),
        16,12,21,252,White);
    TextAt(FString::Printf(TEXT("Tick %d"),F.Tick),404,16,16,128,Gray,1);
    TextAt(TEXT("Since entry"),16,46,16,126,Gray);
    TextAt(TEXT("Contacts"),238,46,16,90,Gray,1);
    TextAt(TEXT("Energy kept"),404,46,16,155,Gray,1);
    const auto Intake=[&](float Y,bool Rim,const TCHAR* Name,int Count,float Energy,FLinearColor Ink){
        // Same size and markings as the two solitary lights in the study.
        const float X=29,Mid=Y+10;
        for(int I=0;I<24;++I){
            const float A=I*.261799388f,B=(I+1)*.261799388f;
            const float U=std::cos(A),V=std::sin(A);
            Line(X+U*7,Mid+V*7,X+std::cos(B)*7,Mid+std::sin(B)*7,Ink,1.5f);
            if(!Rim)Line(X+U*11,Mid+V*11,X+std::cos(B)*11,Mid+std::sin(B)*11,Alpha(Ink,.5f),1.f);
            else if(I%2==0)Line(X+U*9,Mid+V*9,X+U*11,Mid+V*11,Ink,1.6f);
        }
        TextAt(Name,50,Y,18,96,Ink);
        TextAt(FString::Printf(TEXT("%d"),Count),238,Y,18,90,White,1);
        TextAt(FString::Printf(TEXT("%.3f"),Energy),404,Y,18,155,White,1);
    };
    Intake(73,false,TEXT("Flecks"),Hero->Flecks,Hero->FleckEnergy,Mint);
    Intake(103,true,TEXT("Grains"),Hero->Grains,Hero->GrainEnergy,Gold);
    Box(TasteX+16*Step,TasteY+135*Step,388*Zoom,Zoom,Petrol);
    const auto Allocation=[](int Units){
        return Units?FString::Printf(TEXT("%+d/8 toward %s"),Units,Units>0?TEXT("A"):TEXT("B")):
            FString(TEXT("balanced"));
    };
    TextAt(FString::Printf(TEXT("Digestion    %s"),*Allocation(Hero->DietUnits)),16,144,17,221,White);
    const auto Origin=Hero->Parent?FString::Printf(TEXT("Parent    %+d/8"),Hero->ParentDietUnits):FString(TEXT("Founder"));
    TextAt(Origin,404,144,17,150,Gray,1);
    TextAt(TEXT("Flecks are rich in A. Grains are rich in B."),16,169,16,388,Gray);
    TextAt(TEXT("Automatic feeding. No signal for food type."),16,191,16,388,Gray);
}
