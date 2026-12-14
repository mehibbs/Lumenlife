// This overlay uses the verified event cursor only. Keep the host sea,
// camera and selection parked, including while the recording is loading.
if(A->Meals){
    using FMealKey=LumeMeals::EKey;
    using FMealPage=LumeMeals::EPage;
    using FMealPoint=LumeMeals::FPoint;
    using FMealFood=LumeMeals::FFood;
    using FMealPattern=LumeMeals::EPattern;
    const auto& View=*A->Meals;
    Target(0,0,W/K,H/K,EKeys::AnyKey);
    if(View.Returning())return;
    Box(0,0,W/K,H/K,Alpha(Panel,1));
    const float Wide=std::min(1680.f,W/K-76),X0=(W/K-Wide)*.5f,Y0=(H/K-810)*.5f;
    const float Size=View.Scale(),Small=17*Size,Large=29*Size;
    const auto Rect=[&](float X,float Y,float Span,float High,FLinearColor Ink){
        Box((X0+X)*K,(Y0+Y)*K,Span,High,Ink);
    };
    const auto Write=[&](const FString& S,float X,float Y,float Px,float Span,FLinearColor Ink,float Align=0.f){
        Fit(S,(X0+X)*K,(Y0+Y)*K,Px,Span,Ink,Align);
    };
    const auto Hit=[&](float X,float Y,float Span,float High,FKey Code){
        return Target((X0+X)*K,(Y0+Y)*K,Span,High,Code);
    };
    const auto Stroke=[&](FMealPoint P,FMealPoint Q,FLinearColor Ink,float Weight){
        DrawLine((X0+P.X)*K,(Y0+P.Y)*K,(X0+Q.X)*K,(Y0+Q.Y)*K,Ink,std::max(1.f,Weight*K));
    };
    const auto Ring=[&](FMealPoint P,float Radius,FLinearColor Ink,float Weight,bool Dashed=false){
        LumeBlueprint::Circle(P,Radius,LumeBlueprint::EInk::Guide,Weight,Dashed,
            [&](FMealPoint U,FMealPoint V,LumeBlueprint::EInk,float Line){Stroke(U,V,Ink,Line);});
    };
    const auto Control=[&](float X,float Y,float Span,FMealKey Key,FKey Code,const TCHAR* Caption,bool Selected=false){
        const bool On=View.Enabled(Key),Hot=On&&Hit(X,Y,Span,60,Code);
        Rect(X,Y,Span,60,Hot||Selected?Petrol:Navy);
        if(Hot||Selected)Rect(X,Y+57,Span,3,Mint);
        Write(Caption,X+Span*.5f,Y+30-.62f*Small,Small,Span-14,Hot||Selected?Mint:On?White:Gray,.5f);
    };
    const auto Header=[&](const FString& Title,const FString& Date,const FString& Scope){
        Write(Title,0,19,Large,Wide*.54f,White);
        Write(Date,Wide,19+Large*.3f,Small,Wide*.45f,Mint,1);
        Write(Scope,0,91,Small,Wide,Gold);
        Rect(0,145,Wide,2,Petrol);
    };
    if(!View.Active()||!View.Count()){
        const bool Loading=!View.Active();
        Write(TEXT("A Taste for Light"),Wide*.5f,254,Large,Wide,White,.5f);
        Write(Loading?TEXT("Checking light arrivals and meals…"):
            View.Interrupted()?TEXT("Recording interrupted. No complete meal to show."):
            TEXT("No verified contact in this recording."),Wide*.5f,352,Small,Wide,Gold,.5f);
        Control(Wide*.5f-160,696,320,FMealKey::Escape,EKeys::Escape,Loading?TEXT("Esc   Cancel"):TEXT("Esc   Return"));
        return;
    }

    // A profile can share its pattern with another. Keep identification
    // independent of artwork, composition and the order of the catalogue.
    const auto Kind=[](const FMealFood& Food){
        if(Food.Profile==37)return FString(TEXT("Fleck"));
        if(Food.Profile==811)return FString(TEXT("Grain"));
        return FString::Printf(TEXT("P%d"),Food.Profile);
    };
    const auto Symbol=[&](FMealPoint Centre,float Radius,const FMealFood& Food){
        // One outer extent and one core size for every profile.
        const auto Ink=Food.Pattern==FMealPattern::Halo?Mint:Food.Pattern==FMealPattern::Rim?Gold:White;
        if(Food.Pattern==FMealPattern::Halo){
            Ring(Centre,Radius,Alpha(Ink,.36f),1.5f);
            Ring(Centre,.84f*Radius,Alpha(Ink,.7f),2);
        }else if(Food.Pattern==FMealPattern::Rim){
            for(int I=0;I<16;++I){
                const float Theta=.392699082f*I;
                const float X=Radius*std::cos(Theta),Y=Radius*std::sin(Theta);
                Stroke({Centre.X+.81f*X,Centre.Y+.81f*Y},{Centre.X+X,Centre.Y+Y},Ink,2);
            }
        }
        Ring(Centre,.66f*Radius,Ink,2.5f);
        Ring(Centre,.16f*Radius,White,std::max(2.f,Radius*.15f));
    };
    const auto* Meal=View.Meal();
    const auto& Light=*View.Light();
    const auto Date=FString::Printf(TEXT("Sea %u    ·    Light %d    ·    Tick %d"),Light.Seed,Light.Slot,View.Tick());
    const auto Identity=[&](int Id){return FString::Printf(TEXT("%s #%d"),*LumeName(Id,Light.Seed),Id);};
    const auto Page=View.Page();
    if(Page==FMealPage::Lights){
        Header(TEXT("Pick a light"),FString::Printf(TEXT("Arrivals    ·    Page %d of %d"),
            1+View.FirstLight()/4,(View.Count()+3)/4),TEXT("Projected profiles on recorded lights    ·    Flecks have a halo. Grains have a ridged rim."));
        const FKey Digits[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
        const float Span=(Wide-20)*.5f;
        for(int I=0;I<4;++I){
            const int Index=View.FirstLight()+I;
            const auto* Item=View.Choice(Index);
            if(!Item)break;
            const float X=(I%2)*(Span+20),Y=169+(I/2)*246.f;
            const bool Current=Index==View.Index();
            const bool Hot=Hit(X,Y,Span,226,Digits[I]);
            Rect(X,Y,Span,226,Current||Hot?Petrol:Navy);
            Rect(X,Y,Span,3,Current||Hot?Mint:Gray);
            Symbol({X+90,Y+112},55,Item->Food);
            const float Room=Span-188;
            Write(FString::Printf(TEXT("%d    %s    ·    Light %d"),I+1,*Kind(Item->Food),Item->Slot),
                X+166,Y+22,Small*1.22f,Room,White);
            Write(FString::Printf(TEXT("Sea %u    ·    Tick %d"),Item->Seed,Item->Born),
                X+166,Y+93,Small,Room,Mint);
            Write(FString::Printf(TEXT("Source %d    ·    Profile %d"),Item->Food.Source,Item->Food.Profile),
                X+166,Y+151,Small,Room,Gray);
        }
        const float Third=(Wide-16)/3;
        Control(0,710,Third,FMealKey::R,EKeys::R,TEXT("R   Return to route"));
        Control(Third+8,710,Third,FMealKey::Tab,EKeys::Tab,TEXT("Tab   Next page"));
        Control(2*(Third+8),710,Third,FMealKey::Escape,EKeys::Escape,TEXT("Esc   Return"));
        return;
    }
    if(Page==FMealPage::Route){
#include "MealViewRoute.inl"
    }else if(Meal){
#include "MealViewDetails.inl"
    }
    const float Unit=(Wide-32)/5;
    const bool Family=Page==FMealPage::Family;
    Control(0,619,Unit,FMealKey::L,EKeys::L,TEXT("L   Lights"));
    Control(Unit+8,619,Unit,FMealKey::R,EKeys::R,TEXT("R   Route"),Page==FMealPage::Route);
    Control(2*(Unit+8),619,Unit,FMealKey::C,EKeys::C,TEXT("C   Compare"),Page==FMealPage::Copies);
    Control(3*(Unit+8),619,Unit,FMealKey::D,EKeys::D,TEXT("D   Diet"),Page==FMealPage::Diet);
    Control(4*(Unit+8),619,Unit,FMealKey::F,EKeys::F,
        Family&&View.Relative()>=0?TEXT("F   Earlier meal"):TEXT("F   Family"),Family);
    Rect(0,699,Wide,2,Petrol);
    if(Page==FMealPage::Route){
        const float Span=(Wide-48)/7;
        Control(0,722,Span*.68f,FMealKey::Left,EKeys::Left,TEXT("←   Back"));
        Control(.68f*Span+8,722,Span*.68f,FMealKey::Right,EKeys::Right,TEXT("→   Next"));
        Control(1.36f*Span+16,722,Span*1.29f,FMealKey::Space,EKeys::SpaceBar,
            View.Running()?TEXT("Space   Pause"):Meal?TEXT("Space   Replay"):TEXT("Space   Play"));
        Control(2.65f*Span+24,722,Span*1.08f,FMealKey::A,EKeys::A,TEXT("A   Arrival"));
        Control(3.73f*Span+32,722,Span*1.08f,FMealKey::M,EKeys::M,TEXT("M   Meal"));
        Control(4.81f*Span+40,722,Span*1.12f,FMealKey::Tab,EKeys::Tab,TEXT("Tab   Light"));
        Control(5.93f*Span+48,722,Span*1.07f,FMealKey::Escape,EKeys::Escape,TEXT("Esc   Return"));
    }else{
        Write(View.Interrupted()?TEXT("A gap limits this recording."):TEXT("Automatic feeding gives no evidence of preference."),
            0,749-Small*.6f,Small,Wide-578,Gray);
        Control(Wide-552,722,283,FMealKey::Tab,EKeys::Tab,TEXT("Tab   Next light"));
        Control(Wide-261,722,261,FMealKey::Escape,EKeys::Escape,TEXT("Esc   Return"));
    }
    return;
}
