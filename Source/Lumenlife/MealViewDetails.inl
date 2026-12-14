const auto& M=*Meal;
const auto Actor=Identity(M.Eater.Id);
const auto Allocation=[](int Units){
    return Units?FString::Printf(TEXT("%+d/8 toward %s"),Units,Units>0?TEXT("A"):TEXT("B")):
        FString(TEXT("Balanced"));
};
if(Page==FMealPage::Copies){
    Header(TEXT("The same mouth"),Date,FString::Printf(
        TEXT("%s    ·    Each copy starts at %.4f energy    ·    Cap 122    ·    One meal"),*Actor,M.Before));
    const float Hand=Wide*.32f,Offer=Wide*.66f,Kept=Wide*.82f,Cap=Wide-22;
    const auto Heading=[&](const TCHAR* LabelText,float Edge){
        Write(LabelText,Edge,164,Small,Wide*.14f,Gray,1);
    };
    Write(TEXT("Meal"),24,164,Small,Hand-40,Gray);
    Write(TEXT("Digestion"),Hand,164,Small,Wide*.18f,Gray);
    Heading(TEXT("Offered"),Offer);
    Heading(TEXT("Kept"),Kept);
    Heading(TEXT("Cap loss"),Cap);
    const auto Row=[&](int I,const FMealFood* Food,const FString& Name,const FString& Mode,const LumeMeals::FGain& G){
        const float Y=218+I*64.f;
        Rect(0,Y,Wide,59,I==1?Petrol:Navy);
        if(Food)Symbol({45,Y+29},20,*Food);
        const float Top=Y+29-.6f*Small;
        Write(Name,Food?84.f:24.f,Top,Small,Hand-(Food?100.f:40.f),I?Mint:White);
        Write(Mode,Hand,Top,Small,Wide*.195f,White);
        const auto Value=[&](float X,float Amount,FLinearColor Ink){
            Write(FString::Printf(TEXT("%.4f"),Amount),X,Top,Small,Wide*.14f,Ink,1);
        };
        Value(Offer,G.Offered,White);
        Value(Kept,G.Absorbed,I==1?Mint:White);
        Value(Cap,G.Lost(),G.Lost()>0?Gold:Gray);
    };
    Row(0,nullptr,TEXT("Recorded light"),TEXT("Ordinary"),M.Ordinary);
    Row(1,&Light.Food,FString::Printf(TEXT("%s copy"),*Kind(Light.Food)),
        FString::Printf(TEXT("Inherited  %+d/8"),M.Units),M.Inherited);
    Row(2,&M.Other,FString::Printf(TEXT("%s copy"),*Kind(M.Other)),
        FString::Printf(TEXT("Inherited  %+d/8"),M.Units),M.Swapped);
    Row(3,&Light.Food,FString::Printf(TEXT("%s copy"),*Kind(Light.Food)),
        FString::Printf(TEXT("Reversed  %+d/8"),-M.Units),M.Reversed);
    const double Change=M.Inherited.Absorbed-M.Ordinary.Absorbed;
    const double Swap=M.Swapped.Absorbed-M.Ordinary.Absorbed;
    FString Finding;
    if(!M.Ordinary.Absorbed)Finding=TEXT("The eater was full. Every copy kept zero energy.");
    else if(!Change&&!Swap&&M.Inherited.Offered!=M.Swapped.Offered)
        Finding=FString::Printf(TEXT("Offers differ. At the cap, each copy kept %.4f energy."),M.Inherited.Absorbed);
    else if(!Change&&!Swap)Finding=TEXT("Both profiles gave the same return as the recorded light.");
    else Finding=FString::Printf(TEXT("Kept vs recorded    ·    %s  %+.4f    ·    %s  %+.4f"),
        *Kind(Light.Food),Change,*Kind(M.Other),Swap);
    Write(Finding,0,490,Small*1.09f,Wide,Gold);
    Write(FString::Printf(TEXT("Projected   %s    ·    Gross %.2f    ·    Local value %.2f    ·    Fertility used %.4f"),
        *Allocation(M.Units),M.Gross,M.Base,M.Debit),0,552,Small,Wide,Gray);
}else if(Page==FMealPage::Diet){
    const auto& Diet=M.Diet;
    Header(TEXT("Food and transfers"),Date,FString::Printf(
        TEXT("%s    ·    Intake from tick %d through this bite    ·    Projected light groups"),*Actor,M.Eater.Entered));
    if(!Diet.Count){
        Write(TEXT("No verified intake or nearby counts for this date."),Wide*.5f,325,Small,Wide,Gray,.5f);
    }else{
        const float Span=Wide*.606f;
        const auto Columns=[&](float Y,const FString& KindText,const FString& Source,const FString& Nearby,
                               const FString& Meals,const FString& Amount,FLinearColor Ink){
            Write(KindText,16,Y,Small,Span*.19f,Ink);
            Write(Source,Span*.397f,Y,Small,Span*.16f,Ink,1);
            Write(Nearby,Span*.593f,Y,Small,Span*.17f,Ink,1);
            Write(Meals,Span*.747f,Y,Small,Span*.13f,Ink,1);
            Write(Amount,Span-16,Y,Small,Span*.213f,Ink,1);
        };
        Columns(162,TEXT("Light"),TEXT("Source"),TEXT("Nearby"),TEXT("Meals"),TEXT("Kept"),Gray);
        const float Pitch=std::min(70.f,324.f/Diet.Count);
        for(int I=0;I<Diet.Count;++I){
            const auto& Row=Diet.Lights[I];
            const float Y=211+I*Pitch;
            const bool Selected=Row.Food.Profile==Light.Food.Profile&&Row.Food.Source==Light.Food.Source;
            Rect(0,Y,Span,Pitch-3,Selected?Petrol:Navy);
            Columns(Y+Pitch*.5f-Small*.6f-1,Kind(Row.Food),FString::Printf(TEXT("%d"),Row.Food.Source),
                FString::Printf(TEXT("%d"),Row.Nearby),FString::Printf(TEXT("%d"),Row.Meals),
                FString::Printf(TEXT("%.4f"),Row.Absorbed),Selected?Mint:White);
        }
        const float X=Span+36,Right=Wide-X;
        Rect(Span+16,165,2,367,Petrol);
        const auto Energy=[&](float Y,const TCHAR* Name,double Amount){
            Write(Name,X,Y,Small,Right*.57f,White);
            Write(FString::Printf(TEXT("%.4f"),Amount),Wide,Y,Small,Right*.41f,Mint,1);
        };
        Write(TEXT("Other food"),X,162,Small,Right,Gray);
        Energy(208,TEXT("Pearls"),Diet.Pearls);
        Energy(254,TEXT("Remains"),Diet.Remains);
        Write(TEXT("Energy transfers"),X,309,Small,Right,Gray);
        Energy(355,TEXT("Taken from others"),Diet.Stolen);
        Energy(401,TEXT("Taken by others"),Diet.Lost);
        Energy(447,TEXT("Gifts received"),Diet.Received);
        Energy(493,TEXT("Gifts given"),Diet.Given);
        Write(FString::Printf(TEXT("Nearby counts lights within %.2f units before this bite, after earlier removals."),Diet.Range),
            0,555,Small,Wide,Gold);
    }
}else{
    Header(TEXT("A family link"),Date,TEXT("Recorded births    ·    Digestive allocations are projections on this family."));
    const float Span=(Wide-20)*.5f;
    for(int I=0;I<2;++I){
        const auto& Life=I?M.Eater:M.Parent;
        const int Units=I?M.Units:M.ParentUnits;
        const float X=(Span+20)*I,Mid=X+Span*.5f;
        Rect(X,169,Span,300,I?Petrol:Navy);
        Rect(X,169,Span,3,I?Mint:Gray);
        Write(I?TEXT("Eater"):TEXT("Parent"),Mid,184,Small,Span-40,Gray,.5f);
        if(!Life.Id){
            Write(TEXT("Founder    ·    No parent"),Mid,275,Small,Span-46,White,.5f);
            continue;
        }
        Write(Identity(Life.Id),Mid,236,Small*1.2f,Span-46,White,.5f);
        const auto Dates=Life.Birth<0?FString::Printf(TEXT("Entered at %d    ·    Age %d ticks"),Life.Entered,Life.Entered-Life.Birth):
            FString::Printf(TEXT("Born %d    ·    Entered %d"),Life.Birth,Life.Entered);
        Write(Dates,Mid,296,Small,Span-46,Gray,.5f);
        const float Track=Span-170,Mark=Mid+Units*Track/16;
        Rect(Mid-Track*.5f,371,Track,3,Gray);
        Rect(Mid-1,363,2,19,White);
        Rect(Mark-5,357,10,31,Gold);
        Write(TEXT("B"),X+45,372-Small*.62f,Small,35,Gold,.5f);
        Write(TEXT("A"),X+Span-45,372-Small*.62f,Small,35,Mint,.5f);
        Write(Allocation(Units),Mid,404,Small,Span-46,Gold,.5f);
    }
    const auto* Earlier=View.RelatedMeal();
    if(Earlier){
        Write(FString::Printf(TEXT("Earlier meal    ·    %s    ·    Tick %d    ·    Projected %s"),
            *Identity(Earlier->Eater.Id),Earlier->Tick,*Kind(Earlier->Light.Food)),0,494,Small,Wide,White);
        Write(TEXT("F   Open that contact at its own date."),0,550,Small,Wide,Mint);
    }else{
        Write(TEXT("No earlier meal for a relative in this selection."),0,504,Small,Wide,Gray);
    }
}
