const int Moves=View.Pushes();
const auto* Last=View.Push(Moves-1);
const auto Food=Light.Food;
const auto Title=Meal?FString::Printf(TEXT("%s ate the light"),*LumeName(Meal->Eater.Id,Light.Seed)):
    Last?FString::Printf(TEXT("Reed %d moved it"),Last->Piece):FString(TEXT("A light appears"));
Header(Title,Date,FString::Printf(TEXT("Projected %s    ·    Source %d    ·    Profile %d    ·    %.1f%% A    /    %.1f%% B"),
    *Kind(Food),Food.Source,Food.Profile,Food.PartA*.1,(1000-Food.PartA)*.1));

const float Span=Wide*.46f,Mid=Span*.5f,Top=166,High=342;
const FMealPoint Centre{Mid,Top+High*.5f};
Rect(0,Top,Span,High,Navy);
const auto Position=View.Position();
if(!Meal&&!Last){
    // Whole sea at allocation. Do not use the later route to choose a
    // focus, scale or heading, even when the first move is very close.
    const float Scale=std::min((Span-88)/1800,(High-88)/1170);
    const float X=Mid-900*Scale,Y=Centre.Y-585*Scale;
    Rect(X,Y,1800*Scale,1170*Scale,Petrol);
    const FMealPoint Spot{X+Position.X*Scale,Y+(1170-Position.Y)*Scale};
    Stroke({X,Spot.Y},{X+1800*Scale,Spot.Y},Gray,1);
    Stroke({Spot.X,Y},{Spot.X,Y+1170*Scale},Gray,1);
    Symbol(Spot,27,Food);
}else{
    // Zoom round the chosen light. Every visible location uses the same
    // XY scale. The contact ring uses the native mouth radius.
    const auto Origin=Meal?Meal->Mouth:Position;
    float ExtentX=23,ExtentY=23;
    const auto Include=[&](FMealPoint P,float Radius){
        ExtentX=std::max(ExtentX,std::abs(P.X-Origin.X)+Radius);
        ExtentY=std::max(ExtentY,std::abs(P.Y-Origin.Y)+Radius);
    };
    Include(Light.Origin,0);
    for(int I=0;I<Moves;++I)Include(View.Push(I)->To,0);
    if(Meal)Include(Meal->Mouth,Meal->Radius);
    const float Scale=std::min((Mid-37)/ExtentX,(High*.5f-37)/ExtentY);
    const LumeBlueprint::FPlot Plot{Origin,Centre,1,0,Scale};
    if(Meal){
        Ring(Plot(Meal->Mouth),Scale*Meal->Radius,Mint,2.5f);
        Ring(Plot(Meal->Mouth),5,Mint,2);
    }else if(!Last->A.Same(Last->B)){
        auto P=Plot(Last->A),Q=Plot(Last->B);
        if(LumeBlueprint::Trim(P,Q,Centre,Mid-12,High*.5f-12)){
            Stroke(P,Q,Petrol,15);
            Stroke(P,Q,Gold,3);
        }
    }
    auto Prior=Plot(Light.Origin);
    if(Moves)Ring(Prior,6,Gray,2);
    for(int I=0;I<Moves;++I){
        const auto Next=Plot(View.Push(I)->To);
        Stroke(Prior,Next,Gray,2.5f);
        if(!View.Reduced&&I%5==0)Ring(Next,3,White,2);
        Prior=Next;
    }
    Symbol(Plot(Position),22,Food);
}
const auto Legend=Meal?TEXT("Circle   ·   feeding range"):Last?
    Last->A.Same(Last->B)?TEXT("Path of the light"):TEXT("Gold line   ·   reed shaft"):TEXT("Whole world   ·   arrival site");
Write(Legend,Mid,529,Small,Span-24,Gray,.5f);
const float X=Span+30,Room=Wide-X;
const auto Detail=[&](int Row,const FString& S,FLinearColor Ink){
    Write(S,X,171+Row*57.f,Small,Room,Ink);
};
Detail(0,FString::Printf(TEXT("Arrived %d    ·    Era %d    ·    Generation %u"),Light.Born,Light.Era,Light.Generation),Gray);
Detail(1,FString::Printf(TEXT("Origin    %.2f,  %.2f"),Light.Origin.X,Light.Origin.Y),White);
if(Meal){
    Detail(2,FString::Printf(TEXT("Reed pushes   %d    ·    Contact   %.2f,  %.2f"),Moves,Position.X,Position.Y),White);
    Detail(3,FString::Printf(TEXT("%s    ·    Era %d    ·    Meal %d this tick"),
        *Identity(Meal->Eater.Id),Meal->Sea.Era,Meal->Ordinal),Mint);
    Detail(4,FString::Printf(TEXT("Energy before    %.4f    /    122"),Meal->Before),White);
    Detail(5,FString::Printf(TEXT("Recorded gain    %.4f    ·    Cap loss   %.4f"),Meal->Ordinary.Absorbed,Meal->Ordinary.Lost()),Gold);
    if(Light.Era<Meal->Sea.Era)Detail(6,FString::Printf(
        TEXT("This light survived from era %d into era %d."),Light.Era,Meal->Sea.Era),Gold);
    else Detail(6,!Meal->Ordinary.Absorbed?TEXT("Full at contact. This light gave zero energy."):
        Meal->Ordinary.Lost()>0?TEXT("Only part of the offer fit under the cap."):TEXT("C   Try both profiles on unfed copies."),Gray);
}else if(Last){
    Detail(2,FString::Printf(TEXT("Now    %.2f,  %.2f"),Position.X,Position.Y),White);
    Detail(3,FString::Printf(TEXT("Push %d    ·    Reed %d    ·    Era %d"),Moves,Last->Piece,Last->Era),Gold);
    Detail(4,FString::Printf(TEXT("Held by %s"),*Identity(Last->Holder)),Mint);
    Detail(5,FString::Printf(TEXT("Reed born %d    ·    Revision %d"),Last->Born,Last->Revision),White);
    Detail(6,TEXT("The light keeps its original profile."),Gray);
}else{
    Detail(2,TEXT("Reed pushes so far    0"),White);
    Detail(3,TEXT("The recording has one kind of light."),Mint);
    Detail(4,TEXT("Flecks and grains are test profiles."),White);
    Detail(5,TEXT("M   Jump to the meal"),Gold);
    Detail(6,TEXT("Play steps through dated events only."),Gray);
}
