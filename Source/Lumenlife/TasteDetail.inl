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
    // At double size the three-column sheet would cover the swimmer.
    // Stack each light's credit under its contacts at the requested scale.
    const bool Stacked=Zoom>1.f;
    const float CardWidth=(Stacked?232.f:420.f)*Zoom;
    const float CardHeight=(Stacked?268.f:220.f)*Zoom;
    Target(TasteX,TasteY,CardWidth,CardHeight,EKeys::AnyKey);
    Box(TasteX,TasteY,CardWidth,CardHeight,Panel);
    Box(TasteX,TasteY,CardWidth,2*Zoom,Mint);
    if(Stacked){
        TextAt(FString::Printf(TEXT("%s #%d"),*LumeName(Hero->Id,F.Seed),Hero->Id),12,9,21,119,White);
        TextAt(FString::Printf(TEXT("Tick %d"),F.Tick),220,13,16,86,Gray,1);
        TextAt(TEXT("Light intake since entry"),12,36,16,208,Gray);
    }else{
        TextAt(FString::Printf(TEXT("%s #%d    /    Light intake"),*LumeName(Hero->Id,F.Seed),Hero->Id),
            16,12,21,252,White);
        TextAt(FString::Printf(TEXT("Tick %d"),F.Tick),404,16,16,128,Gray,1);
        TextAt(TEXT("Since entry"),16,46,16,126,Gray);
        TextAt(TEXT("Contacts"),238,46,16,90,Gray,1);
        TextAt(TEXT("Energy kept"),404,46,16,155,Gray,1);
    }
    const auto Intake=[&](float Y,bool Rim,const TCHAR* Name,int Count,float Energy,FLinearColor Ink){
        // Same size and markings as the two solitary lights in the study.
        const float X=Stacked?23.f:29.f,Mid=Y+10;
        for(int I=0;I<24;++I){
            const float A=I*.261799388f,B=(I+1)*.261799388f;
            const float U=std::cos(A),V=std::sin(A);
            Line(X+U*7,Mid+V*7,X+std::cos(B)*7,Mid+std::sin(B)*7,Ink,1.5f);
            if(!Rim)Line(X+U*11,Mid+V*11,X+std::cos(B)*11,Mid+std::sin(B)*11,Alpha(Ink,.5f),1.f);
            else if(I%2==0)Line(X+U*9,Mid+V*9,X+U*11,Mid+V*11,Ink,1.6f);
        }
        if(Stacked){
            TextAt(FString::Printf(TEXT("%s (%s)"),Name,Rim?TEXT("B"):TEXT("A")),41,Y,18,73,Ink);
            TextAt(FString::Printf(TEXT("%d %s"),Count,Count==1?TEXT("contact"):TEXT("contacts")),220,Y,18,103,White,1);
            TextAt(TEXT("Energy kept"),41,Y+24,16,87,Gray);
            TextAt(FString::Printf(TEXT("%.3f"),Energy),220,Y+22,18,89,White,1);
        }else{
            TextAt(Name,50,Y,18,96,Ink);
            TextAt(FString::Printf(TEXT("%d"),Count),238,Y,18,90,White,1);
            TextAt(FString::Printf(TEXT("%.3f"),Energy),404,Y,18,155,White,1);
        }
    };
    Intake(Stacked?62.f:73.f,false,TEXT("Flecks"),Hero->Flecks,Hero->FleckEnergy,Mint);
    Intake(Stacked?114.f:103.f,true,TEXT("Grains"),Hero->Grains,Hero->GrainEnergy,Gold);
    const auto Allocation=[](int Units){
        return Units?FString::Printf(TEXT("%+d/8 toward %s"),Units,Units>0?TEXT("A"):TEXT("B")):
            FString(TEXT("balanced"));
    };
    const auto Digestion=FString::Printf(TEXT("Digestion    %s"),*Allocation(Hero->DietUnits));
    const auto Origin=Hero->Parent?FString::Printf(TEXT("Parent    %+d/8"),Hero->ParentDietUnits):FString(TEXT("Founder"));
    if(Stacked){
        Box(TasteX+12*Step,TasteY+163*Step,208*Zoom,Zoom,Petrol);
        TextAt(Digestion,12,171,17,208,White);
        TextAt(Origin,12,193,17,208,Gray);
        TextAt(TEXT("Automatic feeding."),12,219,16,208,Gray);
        TextAt(TEXT("No signal for food type."),12,240,16,208,Gray);
    }else{
        Box(TasteX+16*Step,TasteY+135*Step,388*Zoom,Zoom,Petrol);
        TextAt(Digestion,16,144,17,221,White);
        TextAt(Origin,404,144,17,150,Gray,1);
        TextAt(TEXT("Flecks are rich in A. Grains are rich in B."),16,169,16,388,Gray);
        TextAt(TEXT("Automatic feeding. No signal for food type."),16,191,16,388,Gray);
    }
}
