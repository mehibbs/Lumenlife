#include "Landfall.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "CanvasItem.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Engine/Font.h"
#include "LightHistory.h"
#include "TideType.h"
#include "WeaveType.h"
#include "LumeNames.h"
#include "JournalWords.h"
#include "HuntResults.h"
#include "PlaceView.h"
#include "SettingsMenu.h"
#include "WithinReachPanel.h"
#include "FlowPanel.h"
#include "CrossingPanel.h"
#include "RenewalPanel.h"
#include "DistrictPanel.h"
#include "BlueprintView.h"
#include "BlueprintLine.h"
#include "TipView.h"
#include "MealView.h"
#include "HabitControls.h"
#include "LumeRenewal.h"
#include "JustNowSession.h"
#include "GuideHost.h"
#include "Engine/Texture2D.h"
#include "ObservationSession.h"
#include "Wildlife.h"
#include "FrondSession.h"
#include "RevisitSession.h"

namespace
{
struct FReachPopulation
{
    int32 Nearby = 0;
    int32 Lines = 0;
};

FReachPopulation ReadReachPopulation(const FLumeFrame& Frame, const LLHistory& History)
{
    const LLMemory& Coast = History.marks[LL_LANDFALL];
    FReachPopulation Population;
    TArray<int32, TInlineAllocator<24>> Roots;
    // The displayed frame uses centimetres. The recorded landmark and radius use world units.
    for (int32 Index = 0; Index < Frame.Bodies.Num(); ++Index)
    {
        const FVector Position = Frame.Bodies[Index].Position;
        if (FMath::Square(.1 * Position.X - Coast.x) + FMath::Square(.1 * Position.Y - Coast.y) > LL_RADIUS * LL_RADIUS)
            continue;
        ++Population.Nearby;
        Roots.AddUnique(History.people[Index].root);
    }
    Population.Lines = Roots.Num();
    return Population;
}

FString ConnectionCaption(const LLMemory& Memory, uint32 Seed)
{
    const auto Name = [Seed](int32 Id) { return LumeName(Id, Seed); };
    switch (Memory.type)
    {
    case LL_BORN: return Name(Memory.b) + TEXT(" had ") + Name(Memory.a);
    case LL_MEAL: return Name(Memory.a) + TEXT(" first ate");
    case LL_TAUGHT: return Name(Memory.a) + TEXT(" copied ") + Name(Memory.b);
    case LL_DIED: return Name(Memory.a) + TEXT(" died");
    case LL_GIFT: return Name(Memory.a) + TEXT(" gave to ") + Name(Memory.b);
    case LL_ASHORE: return Name(Memory.a) + TEXT(" made landfall");
    case LL_PAIR: return Name(Memory.a) + TEXT(" ate with ") + Name(Memory.b);
    default: return {};
    }
}

struct FFamilySummary
{
    struct FConnection
    {
        FString Caption;
        int32 Tick;
        bool IncludesFocus;
    };

    static constexpr int32 MaxRows = 5;
    FString Heading;
    FString Lineage;
    TArray<FConnection, TInlineAllocator<MaxRows>> Connections;
};

FFamilySummary ReadFamilySummary(const LLHistory& History, const LLPerson& Person, uint32 Seed)
{
    FFamilySummary Family;
    int32 Living = 0;
    for (int32 Index = 0; Index < History.count; ++Index)
        if (History.people[Index].root == Person.root) ++Living;
    Family.Heading = FString::Printf(TEXT("Gen %d     /     %d living in %s's line"),
        Person.gen, Living, *LumeName(Person.root, Seed));
    for (int32 Index = 2; Index >= 0; --Index)
        if (Person.forebears[Index])
            Family.Lineage += LumeName(Person.forebears[Index], Seed) + TEXT("   /   ");
    Family.Lineage += LumeName(Person.id, Seed);

    // The five newest distinct captions win, even when two IDs share a name.
    const int32 First = FMath::Max(0, History.total - LL_HISTORY_CAP);
    auto& Rows = Family.Connections;
    for (int32 Index = History.total - 1; Index >= First && Rows.Num() < FFamilySummary::MaxRows; --Index)
    {
        const LLMemory& Memory = History.events[Index % LL_HISTORY_CAP];
        if (Memory.root != Person.root && Memory.otherRoot != Person.root) continue;
        FString Caption = ConnectionCaption(Memory, Seed);
        if (Caption.IsEmpty() || Rows.FindByPredicate([&Caption](const FFamilySummary::FConnection& Row){
            return Row.Caption == Caption;
        })) continue;
        Rows.Add(FFamilySummary::FConnection{MoveTemp(Caption), Memory.tick, Memory.a == Person.id || Memory.b == Person.id});
    }
    return Family;
}

FString SocialMemoryCaption(const FLumeClock& Clock, int32 Id)
{
    // Match the neighbour at the last decision, even if it has moved away.
    LLSocialView View{};
    Clock.Remember(Id, Clock.Frame.Tick, View);
    for (int32 Index = 0; Index < View.count; ++Index)
    {
        const auto& Peer = View.peers[Index];
        if (Peer.id != View.neighbour) continue;
        const FString Name = LumeName(Peer.id, Clock.Frame.Seed);
        if (Peer.received > 0 && Peer.lost > 0)
            return FString::Printf(TEXT("F10   %s gave %.1f and took %.1f"), *Name, Peer.received, Peer.lost);
        if (Peer.giftsIn) return FString::Printf(TEXT("F10   Gifts from %s   /   %d"), *Name, Peer.giftsIn);
        if (Peer.drainsIn) return FString::Printf(TEXT("F10   Lost %.1f to %s"), Peer.lost, *Name);
        if (Peer.shared) return FString::Printf(TEXT("F10   Meals with %s   /   %d"), *Name, Peer.shared);
        if (Peer.returns) return FString::Printf(TEXT("F10   %s is nearest again"), *Name);
        break;
    }
    return FString::Printf(TEXT("F10   Social memory   /   %d of 5"), View.count);
}
}

void ALandfallHUD::DrawHUD()
{
    Super::DrawHUD();
    const ALandfallController* PC=Cast<ALandfallController>(GetOwningPlayerController());
    ALumeStage* A=PC?PC->Stage.Get():nullptr;
    if(!A||!Canvas||!GEngine||!A->IsActorTickEnabled()||A->Simulation.Frame.Height.IsEmpty())return;
    A->Hits.Reset();
    if (A->GuideOpen())
        A->GuidePresented(Canvas->SizeX, Canvas->SizeY);
    if((A->bHiddenUI&&!A->bMixOpen)||A->bPhoto||A->bGallery||A->Exploring())return;
    const float W=Canvas->SizeX,H=Canvas->SizeY;
    const float K=FMath::Max(.20f,FMath::Min(W/1440.f,H/810.f));
    const FLinearColor White(.93f,.968f,1.f),Gray(.56f,.685f,.78f),Mint(.34f,.95f,.84f),Gold(1.f,.76f,.43f),Navy(.003f,.008f,.021f,.86f);
    auto Alpha=[](FLinearColor C,float V){C.A*=V;return C;};
    const auto Metrics=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    auto Label=[&](const FString& Text,float X,float Y,float Px,FLinearColor Colour,float Align=0.f){
        if(!A->GuideOpen()&&A->Genesis<0.&&A->Film<0.&&A->AgeFilm<0.&&!A->bHelp&&!A->bMixOpen&&!A->Learning()&&!A->Mapping())Colour.A*=A->DisplayGain;
        if(Colour.A<.004f)return;
        const FSlateFontInfo Font(GEngine->GetLargeFont(),FMath::Max(6.f,K*Px*.645f),
            Px>39.f ? FName(TEXT("Light")) : FName(TEXT("Regular")));
        const FText Caption=FText::FromString(Text);
        const float SX=Align>0.f?float(Metrics->Measure(Caption,Font).X):0.f;
        FCanvasTextItem Item(FVector2D(FMath::RoundToFloat(X-Align*SX),FMath::RoundToFloat(Y)),Caption,Font,Colour);
        Item.EnableShadow(FLinearColor(.002f,.008f,.017f,.71f*Colour.A),FVector2D(.5f*K,1.34f*K));
        Canvas->DrawItem(Item);
    };
    if(const float Cover=A->IntroCover();Cover>0.f)
    {
        DrawRect(FLinearColor(.0015f,.0045f,.011f,Cover),0,0,W,H);
        DrawLumeWordmark(Canvas,.5f*W,.46f*H,FMath::Min(.62f*W,1.15f*H),Cover,2.7f);
        Label(TEXT("Created by Matt Hibbs"),.5f*W,.585f*H,25.f,Alpha(White,Cover),.5f);
        return;
    }
    const FLumeClock& Sim=A->Simulation;
    const FLumeFrame& F=Sim.Frame;
    const FLumeBody* Hero=F.Get(F.Focus);
    float MouseX=-1.f,MouseY=-1.f;
    if (!A->Flying()) PC->GetMousePosition(MouseX,MouseY);
    const float FadeUI=A->GuideOpen()||A->bHelp||A->bMixOpen||A->Learning()||A->Mapping()?1.f:A->DisplayGain;
    const auto Box=[&](float X,float Y,float L,float Tall,FLinearColor C){
        DrawRect(Alpha(C,FadeUI),X,Y,K*L,K*Tall);
    };
    const auto Target=[&](float X,float Y,float L,float Tall,FKey Key){
        const FBox2D Area(FVector2D(X,Y),FVector2D(X+K*L,Y+K*Tall));
        A->Hits.Add(FObserverHit{Area,Key});
        return Area.IsInside(FVector2D(MouseX,MouseY));
    };
    const auto TextWidth=[&](const FString& Text,float Px){
        const FSlateFontInfo Font(GEngine->GetLargeFont(),FMath::Max(6.f,K*Px*.645f),FName(TEXT("Regular")));
        return float(Metrics->Measure(FText::FromString(Text),Font).X)/K;
    };
    const auto Fit=[&](const FString& Text,float X,float Y,float Px,float Max,FLinearColor Colour,float Align=0.f){
        const float Actual=TextWidth(Text,Px);
        Label(Text,X,Y,Px*FMath::Min(1.f,Max/FMath::Max(Actual,1.f)),Colour,Align);
    };
    const FLinearColor Panel(.003f,.012f,.026f,.937f),Petrol(.016f,.096f,.112f,.93f);
    // Older panels also supply dynamic captions. Only separate a leading
    // shortcut when it actually describes this hit target.
    const auto ActionLabel = [&](const FString& Caption, float X, float Y, float Span, FKey Key, FLinearColor Colour){
        const int32 Separator = Caption.Find(TEXT("  "));
        if(Separator > 0 && Separator <= 6){
            const FString Hint = Caption.Left(Separator);
            const bool Matches = Hint.Equals(Key.GetFName().ToString(), ESearchCase::IgnoreCase)
                || (Key == EKeys::Escape && Hint == TEXT("Esc"))
                || (Key == EKeys::SpaceBar && Hint == TEXT("Space"))
                || (Key == EKeys::One && Hint == TEXT("1"))
                || (Key == EKeys::Two && Hint == TEXT("2"))
                || (Key == EKeys::Three && Hint == TEXT("3"))
                || (Key == EKeys::Five && Hint == TEXT("5"))
                || (Key == EKeys::Six && Hint == TEXT("6"))
                || (Key == EKeys::Seven && Hint == TEXT("7"))
                || (Key == EKeys::Eight && Hint == TEXT("8"))
                || (Key == EKeys::Nine && Hint == TEXT("9"))
                || (Key == EKeys::Zero && Hint == TEXT("0"));
            if(Matches){
                const FString Action = Caption.Mid(Separator).TrimStart();
                const float HintWidth = FMath::Max(23.f, TextWidth(Hint, 14.f) + 12.f);
                const float Available = Span - HintWidth - 25.f;
                if(Available >= TextWidth(Action, 16.f)){
                    Fit(Action, X + 10 * K, Y + 8 * K, 18, Available, Colour);
                    const float HintLeft = X + (Span - HintWidth - 7) * K;
                    Box(HintLeft, Y + 8 * K, HintWidth, 22, Alpha(Gray, .17f));
                    Label(Hint, HintLeft + HintWidth * K * .5f, Y + 10 * K, 14, Gray, .5f);
                }else{
                    Fit(Action, X + Span * .5f * K, Y + 8 * K, 18, Span - 12, Colour, .5f);
                }
                return;
            }
        }
        Fit(Caption, X + Span * .5f * K, Y + 8 * K, 18, Span - 12, Colour, .5f);
    };
    const auto Button=[&](const FString& Caption,float X,float Y,float Span,FKey Key,bool Active=false){
        const bool Hot=Target(X,Y,Span,38,Key);
        Box(X,Y,Span,38,Active?Petrol:Hot?FLinearColor(.029f,.14f,.17f,.95f):Alpha(Navy,.84f));
        if(Active||Hot)Box(X,Y+36*K,Span,2,Mint);
        ActionLabel(Caption, X, Y, Span, Key, Hot || Active ? Mint : White);
    };
    if (A->GuideOpen())
    {
        const auto DrawGuideShelf = [&]()
        {
            const auto Picture = [&](float X, float Y, float Width, float Height)
            {
                if (!A->GuidePhoto)
                    return;
                const float Aspect = float(A->GuidePhoto->GetSizeX()) / A->GuidePhoto->GetSizeY();
                const float Span = FMath::Min(Width, Height * Aspect);
                const float Tall = Span / Aspect;
                DrawTexture(A->GuidePhoto.Get(), X + .5f * (Width - Span), Y + .5f * (Height - Tall),
                    Span, Tall, 0, 0, 1, 1);
            };
            const auto SavedDate = [](uint64 Saved)
            {
                return FDateTime::FromUnixTimestamp(int64(Saved / 1000000)).ToString(TEXT("%Y-%m-%d"));
            };
#include "GuideShelf.inl"
        };
        DrawGuideShelf();
        return;
    }
#include "FastForwardPanel.inl"
    if (A->FrondPicker)
    {
#include "FrondPicker.inl"
        return;
    }
#include "SettingsSheet.inl"
#include "PlaceSheet.inl"
#include "LearnSheet.inl"
    if (A->bTideChoice)
    {
        const float X = W * .5f - 310 * K;
        const float Y = H - 219 * K;
        Box(X, Y, 620, 166, Panel);
        Box(X, Y, 620, 2, Mint);
        Label(TEXT("Your world has begun."), W * .5f, Y + 17 * K, 32, White, .5f);
        Fit(TEXT("Explore the first generation of life, or let evolution take its course."),
            W * .5f, Y + 64 * K, 20, 572, Gray, .5f);
        Button(TEXT("Enter   Continue exploring"), X + 24 * K, Y + 106 * K, 280, EKeys::Enter, true);
        Button(TEXT("F11   Open Simulate"), X + 316 * K, Y + 106 * K, 280, EKeys::F11);
        if (!A->EngineWarning.IsEmpty())
        {
            Box(W * .5f - 430 * K, Y - 50 * K, 860, 42, Navy);
            Fit(A->EngineWarning, W * .5f, Y - 40 * K, 18, 836, Gold, .5f);
        }
        return;
    }
    if(A->Genesis>=0.){
        const float Elapsed=float(A->Genesis),T=float(A->TideTime());
        const auto FadeAt=[](float At,float Start,float Attack,float Hold,float End){
            return FMath::SmoothStep(Start,Attack,At)*(1.f-FMath::SmoothStep(Hold,End,At));
        };
        const auto Reveal=[&](float Start,float Attack,float Hold,float End){
            return FadeAt(T,Start,Attack,Hold,End);
        };
#include "DawnTitle.inl"
#include "FirstMind.inl"
#include "FirstDecision.inl"
        const float Portrait=Reveal(20.73f,21.44f,23.38f,24.f);
        if(Portrait>.001f&&Hero){
            const FString Name=LumeName(Hero->Id,F.Seed);
            const FLumeBody* Young=A->Relative();
            // The birth at tick 244 belongs only to Sorrel's story.
            const bool Born=!F.bWild&&Young&&Young->Parent==Hero->Id&&Young->Birth==244;
            FString Title=TEXT("Meet ")+Name;
            FString Line=TEXT("What ")+Name+TEXT(" learns may live on.");
            if(Born){
                const FString Child=LumeName(Young->Id,F.Seed);
                Title=Child+TEXT(" is born");
                Line=Child+TEXT(" inherits part of ")+Name+TEXT("\u2019s neural network.");
                FVector2D Spot;
                if(PC->ProjectWorldLocationToScreen(Young->Position+FVector::UpVector*(Young->Radius*.37f),Spot)){
                    const float TagX=FMath::Clamp(float(Spot.X)+38*K,W*.51f,W-85*K);
                    const float TagY=FMath::Clamp(float(Spot.Y)-55*K,H*.22f,H*.66f);
                    DrawRect(Alpha(Mint,Portrait*.76f),TagX-12*K,TagY+24*K,30*K,K);
                    Label(Child,TagX-12*K,TagY,16,Alpha(Mint,Portrait));
                }
            }
            Label(Title,W*.5f,H*.757f,39,Alpha(White,Portrait),.5f);
            Label(Line,W*.5f,H*.833f,23,Alpha(Mint,Portrait),.5f);
        }
        const float Skip=FadeAt(Elapsed,.8f,1.56f,4.54f,5.5f);
        if(A->DeskVisit&&!A->bHelp&&!A->bMixOpen)
            Button(TEXT("Enter   Skip"),W-166*K,H-63*K,140,EKeys::Enter);
        else if(Skip>0.f)Label(TEXT("ENTER    Skip"),W-31*K,H-42*K,16,Alpha(White,.83f*Skip),1);
        if(!A->bHelp&&!A->bMixOpen)return;
    }
#include "CivTitle.inl"
    if(A->Film>=0)
    {
        const float T=float(A->Film);
        const float Letter=FMath::SmoothStep(0.f,1.2f,T)*(1.f-FMath::SmoothStep(18.f,21.6f,T))*H*.057f;
        DrawRect(FLinearColor(.001f,.002f,.009f),0,0,W,Letter);
        DrawRect(FLinearColor(.001f,.002f,.009f),0,H-Letter,W,Letter);
        const float Rise=FMath::SmoothStep(11.5f,13.55f,T);
        const float Opacity=Rise*(1.f-FMath::SmoothStep(16.3f,18.5f,T));
        if(Opacity>0.f)
        {
            for(int32 J=0;J<72;++J){
                const float V=float(J)/72.f;
                const float Top=FMath::RoundToFloat(H*(.58f+.42f*V));
                DrawRect(Alpha(Navy,Opacity*FMath::Square(V)),0,Top,W,FMath::RoundToFloat(H*(.58f+.42f*(V+1.f/72.f)))-Top);
            }
            const float Y=H*.737f+13*K*(1.f-Rise);
            Label(TEXT("P H A S E    I I"),W*.5f,Y,15,Alpha(Mint,Opacity),.5f);
            for(int32 D:{-1,1})DrawRect(Alpha(Mint,.63f*Opacity),W*.5f+(D<0?-129:73)*K,Y+9*K,56*K,K);
            Label(TEXT("L A N D F A L L"),W*.5f,Y+23*K,61.f,Alpha(White,Opacity),.5f);
            if(Hero)Label(FString::Printf(TEXT("%s     /     Generation %d     /     %d legs"),*A->Subject(),Hero->Generation,Hero->Pairs*2),
                          W*.5f,Y+97*K,17,Alpha(White,Opacity),.5f);
        }
        if(T<4.5f)Label(TEXT("ENTER   Skip"),W-28*K,H-36*K,15,Alpha(Gray,(1.f-FMath::SmoothStep(2.9f,4.5f,T))),1);
        if(A->bFreeze)Label(TEXT("PAUSED"),W*.5f,24*K,16,White,.5f);
        if(!A->bHelp&&!A->bMixOpen)return;
    }
    // Transport and shortcuts sit on a continuous surface. Only the active
    // command and the item under the pointer need a block of colour.
    const auto Bar=[&](float X,float Y,float Span){
        Box(X,Y,Span,38,Alpha(Navy,.78f));
        Box(X,Y,Span,1,Alpha(Gray,.17f));
    };
    const auto RailButton=[&](const FString& Caption,float X,float Y,float Span,FKey Key,bool Active=false){
        const bool Hot=Target(X,Y,Span,38,Key);
        if(Hot||Active){
            Box(X,Y,Span,38,Hot?FLinearColor(.032f,.162f,.191f,.95f):Petrol);
            Box(X+8*K,Y+36*K,Span-16,2,Mint);
        }
        ActionLabel(Caption, X, Y, Span, Key, Active || Hot ? Mint : White);
    };
    // One interpolated wash per edge keeps text readable over sunlit water.
    const auto EdgeWash=[&](bool Bottom,float Extent){
        const double Y0=Bottom?H:0.,Y1=Y0+(Bottom?-1.:1.)*Extent*K;
        const FLinearColor Dark=Alpha(Navy,FadeUI),Clear=Alpha(Navy,0.f);
        FCanvasTriangleItem Shade(FVector2D(0.,Y0),FVector2D(W,Y0),FVector2D(0.,Y1),GWhiteTexture);
        Shade.BlendMode=SE_BLEND_Translucent;
        FCanvasUVTri& Upper=Shade.TriangleList[0];
        Upper.V0_Color=Upper.V1_Color=Dark;
        Upper.V2_Color=Clear;
        FCanvasUVTri& Lower=Shade.TriangleList.AddDefaulted_GetRef();
        Lower.V0_UV=Lower.V1_UV=Lower.V2_UV=FVector2D::ZeroVector;
        Lower.V0_Pos=FVector2D(W,Y0);Lower.V0_Color=Dark;
        Lower.V1_Pos=FVector2D(W,Y1);Lower.V1_Color=Clear;
        Lower.V2_Pos=FVector2D(0.,Y1);Lower.V2_Color=Clear;
        Canvas->DrawItem(Shade);
    };
    const auto Clock=[](int32 Seconds){
        if(Seconds>=3600)return FString::Printf(TEXT("%d:%02d:%02d"),Seconds/3600,Seconds/60%60,Seconds%60);
        return FString::Printf(TEXT("%02d:%02d"),Seconds/60,Seconds%60);
    };
#include "SoundPanel.inl"
    if (A->Revisit)
    {
#include "RevisitPanel.inl"
        return;
    }
    if (A->JustNow)
    {
        if (const auto* Piece = A->SelectedFrond(); Piece && !Hero && !A->Investigation)
        {
            Box(24 * K, 24 * K, 392, 44, Panel);
            Fit(FString::Printf(TEXT("Frond #%d    /    %s"), Piece->Id, *A->FrondStatus(*Piece)),
                40 * K, 35 * K, 19, 360, Mint);
        }
#include "JustNowStrip.inl"
        return;
    }
#include "LessonSheet.inl"
    if(A->Meals){
        const auto DrawMeals=[&](){
#include "MealView.inl"
        };
        DrawMeals();
        return;
    }
    if(A->Tips){
        const auto DrawTips=[&](){
#include "TipView.inl"
        };
        DrawTips();
        return;
    }
    if(A->Blueprint){
        const auto DrawBlueprint=[&](){
            // Thick canvas lines are opaque. Keep the shaft axis legible.
            const FLinearColor ReedBand(.105f,.073f,.051f),GripGuide(.078f,.132f,.165f);
#include "BlueprintInheritance.inl"
#include "BlueprintView.inl"
        };
        DrawBlueprint();
        return;
    }
    if(A->Renewal){
        const auto DrawRenewal=[&](){
#include "RenewalPanel.inl"
        };
        DrawRenewal();
        return;
    }
    if(A->District){
        // Keep the large chart renderer separate from the live HUD.
        const auto DrawJourneys=[&](){
#include "DistrictPanel.inl"
        };
        DrawJourneys();
        return;
    }
    // Modal studies own their hit lists and finish the frame. Keep each
    // drawing routine small enough for the optimiser, like Blueprint.
    if(A->Passage){
        const auto DrawCrossing=[&](){
#include "CrossingPanel.inl"
        };
        DrawCrossing();
        return;
    }
    if(A->Flow){
        const auto DrawFlow=[&](){
#include "FlowPanel.inl"
        };
        DrawFlow();
        return;
    }
    if(A->Reach){
        const auto DrawReach=[&](){
#include "WithinReachPanel.inl"
        };
        DrawReach();
        return;
    }
    if (A->Habit)
    {
        const auto DrawHabit = [&]()
        {
#include "HabitPanel.inl"
        };
        DrawHabit();
        return;
    }
    if(A->bLibrary){
        const auto DrawLibrary=[&](){
#include "SeaLibrary.inl"
        };
        DrawLibrary();
        return;
    }
#include "Wildlife.inl"
    if(A->Film<0&&A->Genesis<0&&A->AgeFilm<0.)
    {
        const float X0=28*K,Top=18*K,Dock=H-70*K;
        const bool Past=Sim.InPast();
        const FLumeBody* Kin=A->Relative();
        EdgeWash(false,119.f);
        EdgeWash(true,105.f);
        // Leave the middle of the picture to the subject and its neighbours.
        Fit(A->WorldLabel,X0,Top,26,293,White);
        const auto* Frond = A->SelectedFrond();
        if(F.bWild&&Hero){
            Fit(FString::Printf(TEXT("%s    /    %s"),F.HabitatAt(Hero->Position),F.Daylight<.35f?TEXT("Night"):TEXT("Daylight")),
                X0,Top+56*K,15,F.Fronds.IsEmpty()?280:169,Gold);
        }else if(Sim.Sample().materials.firstSite)Label(TEXT("III    CIVILISATION"),X0,Top+56*K,14,Gold);
        const bool OverLives=Target(X0,Top+28*K,300,27,EKeys::F5);
        if(OverLives)Box(X0,Top+28*K,300,27,Petrol);
        Fit(FString::Printf(TEXT("%d alive   /   Gen %d   /   Explore"),F.Bodies.Num(),Sim.Sample().generation),X0,Top+31*K,17,300,OverLives?White:Mint);
        const LLMaterials& Reeds=Sim.Sample().materials;
        const bool SidePanel=A->bPanel||A->bJournal||A->bWorks;
        const bool ReadingCard=A->Investigation && A->Investigation->Side;
        const bool Quiet=A->Idle>10.f&&!A->bFreeze&&!Past&&!SidePanel&&!A->bHelp;
        if (A->Flying() && !Quiet)
        {
            Box(W*.5f-2*K, H*.5f-2*K, 4, 4, Navy);
            Box(W*.5f-K, H*.5f-K, 2, 2, White);
        }
        if(ReadingCard){
            Button(TEXT("Back to observation"),W*.5f-205*K,Top,196,EKeys::Escape);
            Button(TEXT("Return to my view"),W*.5f,Top,205,EKeys::BackSpace);
        }else if(!Quiet){
            if (!F.Fronds.IsEmpty())
                Button(TEXT("9   Fronds"), 208 * K, 74 * K, 137, EKeys::Nine, Frond != nullptr);
            const float Mid=W*.5f-365*K,At=Top+5*K;
            Bar(Mid,At,570);
            const bool Ended = A->DeskVisit.IsValid() && F.Bodies.IsEmpty();
            if (Ended) Label(TEXT("Ended"), Mid + 37 * K, At + 8 * K, 17, Gold, .5f);
            else RailButton(A->bFreeze?TEXT("Play"):TEXT("Pause"),Mid,At,74,EKeys::SpaceBar,A->bFreeze);
            Fit((Past?FString(TEXT("Past  ")):FString())+Clock(F.Tick/16),Mid+135*K,At+8*K,19,116,Past?Gold:White,.5f);
            if (A->DeskVisit)
            {
                if (!Ended)
                {
                    RailButton(TEXT("1   ¼×"), Mid + 196 * K, At, 69, EKeys::One, !A->bFreeze && A->Rate < 1.);
                    RailButton(TEXT("2   1×"), Mid + 265 * K, At, 69, EKeys::Two, !A->bFreeze && A->Rate == 1.);
                }
                RailButton(TEXT("F11   Return to Simulate"), Mid + 342 * K, At, 228, EKeys::F11);
            }
            else
            {
                RailButton(TEXT("-10 s"),Mid+196*K,At,69,EKeys::Left);
                RailButton(Past?TEXT("+10 s"):TEXT("Live"),Mid+265*K,At,69,Past?EKeys::Right:EKeys::End,!Past);
                const FKey Rates[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
                const double Speeds[]={.25,1.,3.,10.};
                const TCHAR* Pace[]={TEXT("¼×"),TEXT("1×"),TEXT("3×"),TEXT("10×")};
                for(int32 I=0;I<4;I++)RailButton(Pace[I],Mid+(342+57*I)*K,At,57,Rates[I],!A->bFreeze&&A->Rate==Speeds[I]);
            }
            Box(Mid+338*K,At+8*K,1,22,Alpha(Gray,.31f));
            // Keep the camera actions in reach with the inspector open.
            // This second row also leaves the four clock rates untouched.
            const float CameraY = At + 43 * K;
            const auto Mode = A->WatchMode();
            const bool Following = Mode == LumeWatch::EMode::Follow;
            const bool Staying = Mode == LumeWatch::EMode::StayHere;
            const bool Still = Mode == LumeWatch::EMode::Still;
            const TCHAR* Status = A->Directing() ? TEXT("Cinematic") : A->Orbiting() ? TEXT("Orbiting") : Following ? TEXT("Following")
                : Staying ? TEXT("Staying here") : Still ? TEXT("Still camera") : A->Flying() ? TEXT("Flying") : TEXT("Free roam");
            Bar(Mid, CameraY, 570);
            if (A->CanRevisit() && !A->Flying())
            {
                const bool Hot = Target(Mid, CameraY, 146, 38, EKeys::Period);
                Box(Mid, CameraY, 146, 38, Hot ? Petrol : Navy);
                Fit(Status, Mid + 10 * K, CameraY + K, 15, 95, Mint);
                Label(TEXT("Revisit"), Mid + 10 * K, CameraY + 17 * K, 18, Hot ? Mint : White);
                Box(Mid + 111 * K, CameraY + 7 * K, 24, 24, Alpha(Gray, .22f));
                Label(TEXT("."), Mid + 123 * K, CameraY + K, 24, White, .5f);
            }
            else
            {
                Label(Status, Mid + 12 * K, CameraY + K, 17, Mint);
                const TCHAR* Hint = A->Flying() ? TEXT("Right-click for cursor") : TEXT("WASD to fly");
                Fit(A->DeskVisit ? Hint : TEXT("Middle drag to pan"), Mid + 12 * K, CameraY + 20 * K, 14, 130, Gray);
            }
            // Keep the other targets fixed when Still disables direction.
            const bool OfferDirector = A->Directing() || (A->CanDirect() && (Hero || Frond || Staying));
            if (Hero || Frond)
                RailButton(Following ? TEXT("5   Release") : Frond ? TEXT("5   Follow frond") : TEXT("5   Follow"),
                    Mid + 150 * K, CameraY, 98, EKeys::Five, Following);
            else if (!F.Bodies.IsEmpty())
                RailButton(TEXT("Tab   Select"), Mid + 150 * K, CameraY, 98, EKeys::Tab);
            RailButton(Staying ? TEXT("6   Release") : TEXT("6   Stay here"),
                Mid + 248 * K, CameraY, 92, EKeys::Six, Staying);
            RailButton(Still ? TEXT("7   Release") : TEXT("7   Still camera"),
                Mid + 340 * K, CameraY, 102, EKeys::Seven, Still);
            if (OfferDirector)
            {
                const float WatchX = Mid + 442 * K;
                const bool Hot = Target(WatchX, CameraY, 128, 38, EKeys::Comma);
                if (Hot || A->Directing()) Box(WatchX, CameraY, 128, 38, Petrol);
                Fit(A->Directing() ? TEXT("Back to view") : TEXT("Watch for me"),
                    WatchX + 6 * K, CameraY + 9 * K, 17, 91, Mint);
                Box(WatchX + 101 * K, CameraY + 7 * K, 22, 24, Alpha(Gray,.22f));
                Label(TEXT(","), WatchX + 112 * K, CameraY, 23, White, .5f);
            }
            if (Past)
                Button(TEXT("End   Live"), Mid + 575 * K, CameraY, 104, EKeys::End, true);
            else if (A->CanFastTravel())
            {
                const float FastX = Mid + 575 * K;
                const float Span = A->bPanel ? FMath::Min(153.f, (W - FastX) / K - 406.f) : 153.f;
                Button(TEXT("8   Fast-forward"), FastX, CameraY, Span, EKeys::Eight);
            }
            const float Menu=W-470*K;
            Bar(Menu,At,442);
            if (A->DeskVisit) RailButton(TEXT("F5   Family"), Menu, At, 102, EKeys::F5);
            else RailButton(TEXT("A   Atlas"),Menu,At,102,EKeys::A);
            RailButton(TEXT("G   Journal"),Menu+102*K,At,119,EKeys::G,A->bJournal);
            if (A->DeskVisit) RailButton(TEXT("F6   Population"), Menu+221*K, At, 135, EKeys::F6);
            else RailButton(TEXT("Home  Worlds"),Menu+221*K,At,135,EKeys::Home);
            RailButton(TEXT("F1   Help"),Menu+356*K,At,86,EKeys::F1,A->bHelp);
            if(!A->DeskVisit&&F.bWild&&!SidePanel&&!A->bHelp)
                Button(TEXT("F7   Places"),W-349*K,At+43*K,134,EKeys::F7);
            if(Hero&&!SidePanel&&!A->bHelp)
                Button(TEXT("F12   Learn more…"),W-207*K,At+43*K,179,EKeys::F12);
        }else{
            Label(Clock(F.Tick/16)+TEXT("     /     ")+A->RateText(),W*.5f,Top+11*K,18,Gray,.5f);
            Label(FString::Printf(TEXT("World score   %d      /      Best   %d"),Sim.Score(),Sim.Record().bestScore),W-X0,Top+5*K,19,White,1);
            Label(A->DeskVisit ? TEXT("F5    Family    /    F11    Simulate") :
                TEXT("A    Atlas    /    F    Family    /    Home    Worlds"),W-X0,Top+34*K,16,Mint,1);
        }
        if(A->Welcome>0.f&&!SidePanel&&!A->bHelp&&!Past){
            const float Opacity=FMath::SmoothStep(0.f,1.f,A->Welcome);
            const float LineY=H*.756f;
            Label(Sim.HasSocialMemory()?TEXT("S E C O N D    N A T U R E"):TEXT("L I V I N G    L I G H T"),W*.5f,LineY,29,Alpha(White,Opacity),.5f);
            Label(Sim.HasSocialMemory()?TEXT("F10    Social memory     /     F5    Family     /     A    Wildlife atlas"):TEXT("A    Wildlife atlas     /     F4    Pursuits and research"),W*.5f,LineY+41*K,17,Alpha(Mint,Opacity),.5f);
        }
        if(A->Shot==2){
            for(const FLumeBody& B:F.Bodies){
                FVector2D P;
                if(!PC->ProjectWorldLocationToScreen(B.Position+FVector::UpVector*.63*B.Radius,P))continue;
                if(P.Y<89*K||P.Y>Dock-25*K||(SidePanel&&P.X>W-410*K))continue;
                const bool Selected=B.Id==F.Focus;
                const float Size=K*(Selected?14.f:6.6f);
                const FLinearColor C=Selected?White:Alpha(B.Colour*.76f+White*.24f,.67f);
                for(int32 J=0;J<16;J++){
                    const float U=J*.39269908f,V=U+.40f;
                    DrawLine(P.X+Size*FMath::Cos(U),P.Y+Size*FMath::Sin(U),
                        P.X+Size*FMath::Cos(V),P.Y+Size*FMath::Sin(V),Alpha(C,FadeUI),K*(Selected?1.75f:1.f));
                }
                if(Selected)Label(A->Subject(),FMath::Clamp(float(P.X),93*K,W-93*K),P.Y-41*K,18,White,.5f);
            }
        }
        if(Kin&&Hero&&!A->bHelp&&!SidePanel&&A->Shot==0&&F.Time<36.f){
            FVector2D At,Watch;
            if(PC->ProjectWorldLocationToScreen(Kin->Position+FVector::UpVector*(Kin->Radius*.4f),At)
                &&PC->ProjectWorldLocationToScreen(Hero->Position,Watch)
                &&At.X>40*K&&At.X<W-40*K&&At.Y>121*K&&At.Y<Dock-16*K
                &&(At.X>550*K||At.Y>245*K)&&FVector2D::Distance(At,Watch)>103*K){
                const float KX=FMath::Clamp(float(At.X),62*K,W-62*K);
                const float V=(1.f-FMath::SmoothStep(30.f,36.f,F.Time));
                Label(LumeName(Kin->Id,F.Seed),KX,At.Y-72*K,17,Alpha(Mint,V),.5f);
                Box(KX-13*K,At.Y-50*K,26,1,Alpha(Mint,V));
            }
        }
        if(A->DiscoveryLeft>0.f&&!SidePanel&&!A->bHelp&&!Past&&A->Shot<2){
            const float V=FMath::SmoothStep(0.f,.65f,A->DiscoveryLeft)*(1.f-FMath::SmoothStep(7.22f,7.80f,A->DiscoveryLeft));
            const float Left=X0, Y=(113.f+6.f*(1.f-V))*K;
            const float Card=FMath::Clamp(FMath::Max(TextWidth(A->Discovery,22),TextWidth(A->Observation,17))+45.f,299.f,502.f);
            Box(Left,Y,Card,82,Alpha(Panel,V*.87f));Box(Left,Y,2,82,Alpha(Mint,V));
            Fit(A->Discovery,Left+18*K,Y+11*K,22,Card-32,Alpha(White,V));
            Fit(A->Observation,Left+18*K,Y+45*K,17,Card-32,Alpha(Gray,V));
        }
        const float PX=W-402*K,PY=83*K;
        auto Field=[&](float Row,const FString& Name,const FString& Value,FLinearColor Colour){
            Label(Name,PX+21*K,PY+Row*K,18,Gray);
            Fit(Value,PX+352*K,PY+Row*K,18,186,Colour,1);
        };
        auto Rule=[&](float Row){Box(PX+21*K,PY+Row*K,331,1,Alpha(Gray,.20f));};
        auto Sheet=[&](float Size,FKey Dismiss,const FString& Heading){
            Target(PX,PY,374,Size,EKeys::AnyKey);
            Box(PX,PY,374,Size,Panel);
            Box(PX,PY,374,2,Mint);
            Fit(Heading,PX+21*K,PY+18*K,28,271,White);
            Button(TEXT("Close"),PX+293*K,PY+14*K,66,Dismiss);
        };
        if(A->bPanel&&Hero){
            if(F.Rules==LL_RULE_TASTE){
                const float TasteX=28*K,TasteY=113*K,TasteScale=A->StudyTextScale();
#include "TasteDetail.inl"
            }
            Sheet(639,EKeys::I,A->Subject());
            Label(FString::Printf(TEXT("Gen %d    /    %s    /    Age %s"),Hero->Generation,
                Hero->bOnLand?TEXT("On land"):TEXT("In water"),*Clock(FMath::Max(0,F.Tick-Hero->Birth)/16)),
                PX+22*K,PY+57*K,17,Mint);
            Field(94,TEXT("Energy"),FString::Printf(TEXT("%.0f / 122"),Hero->Energy),Hero->Energy<28?Gold:White);
            Box(PX+21*K,PY+122*K,331,4,Alpha(Gray,.22f));
            Box(PX+21*K,PY+122*K,331*FMath::Clamp(Hero->Energy/122.f,0.f,1.f),4,Hero->Energy<28?Gold:Mint);
            Field(143,TEXT("Parent"),Hero->Parent?LumeName(Hero->Parent,F.Seed):FString(TEXT("Founder")),White);
            Field(172,TEXT("Offspring"),FString::FromInt(Hero->Children),White);
            Field(201,TEXT("Meals  /  Gifts"),FString::Printf(TEXT("%d   /   %d"),Hero->Meals,Hero->Gifts),White);
            Field(230,TEXT("Lessons received"),FString::FromInt(Hero->Lessons),White);
            Rule(268);
            Fit(FString::Printf(TEXT("%d neural decisions"),Hero->Decisions),PX+21*K,PY+284*K,18,165,Mint);
            Button(TEXT("F12   Learn more…"),PX+190*K,PY+276*K,163,EKeys::F12,true);
            Label(TEXT("Memory"),PX+21*K,PY+325*K,17,Gray);
            for(int32 J=0;J<10;J++){
                const float V=Hero->Memory[J],X=PX+(135+22*J)*K,Y=PY+336*K;
                Box(X,Y,15,1,Alpha(Gray,.36f));
                Box(X,Y-18*K*FMath::Max(V,0.f),15,1+18*FMath::Abs(V),V>0?Mint:FLinearColor(.69f,.51f,1.f));
            }
            const TCHAR* Labels[]={TEXT("Turn"),TEXT("Thrust"),TEXT("Exchange"),TEXT("Signal")};
            Label(TEXT("Base response"),PX+21*K,PY+371*K,17,Gray);
            Label(TEXT("Inherited"),PX+254*K,PY+371*K,17,Gray,1);
            Label(TEXT("Now"),PX+352*K,PY+371*K,17,Mint,1);
            int32 Changed=0;float Delta=0.f;
            for(int32 J=0;J<4;J++){
                const float At=PY+(402+28*J)*K;
                Label(Labels[J],PX+21*K,At,18,White);
                Label(FString::Printf(TEXT("%+.2f"),Hero->Inherited[J]),PX+254*K,At,18,Gray,1);
                Label(FString::Printf(TEXT("%+.2f"),Hero->Preference[J]),PX+352*K,At,18,Mint,1);
                const float Diff=FMath::Abs(Hero->Preference[J]-Hero->Inherited[J]);
                if(Diff>Delta){Delta=Diff;Changed=J;}
            }
            Rule(522);
            Fit(Delta<.01f?FString(TEXT("Responses are close to inherited values.")):
                FString::Printf(TEXT("%s has shifted most since birth."),Labels[Changed]),PX+21*K,PY+536*K,17,332,White);
            if(Sim.HasSocialMemory()){
                LLSocialView Recall{};
                Sim.Remember(Hero->Id,F.Tick,Recall);
                const bool Over=Target(PX+20*K,PY+557*K,332,30,EKeys::F10);
                if(Over)Box(PX+20*K,PY+557*K,332,30,Petrol);
                Fit(FString::Printf(TEXT("F10   Social memory   /   %d remembered"),Recall.count),
                    PX+21*K,PY+561*K,16,332,Over?White:Mint);
            }else Label(TEXT("Same input, before and after learning."),PX+21*K,PY+561*K,16,Gray);
            Target(PX+20*K,PY+12*K,262,42,EKeys::F5);
            Button(TEXT("F5   Family tree"),PX+21*K,PY+592*K,162,EKeys::F5,true);
            if(!A->DeskVisit)Button(TEXT("Z   Replay lesson"),PX+190*K,PY+592*K,163,EKeys::Z);
        }
#include "FieldNotes.inl"
        const LLHistory& Hist=Sim.Record();
        const auto& Coast=Hist.marks[LL_LANDFALL];
        const FString Cove=LumeBook::Reach(Hist,F.Seed);
        FReachPopulation Population;
        if(Coast.tick&&(A->Shot>=2||A->bJournal)){
            Population = ReadReachPopulation(F, Hist);
            if(A->Shot>=2&&!SidePanel){
                const FVector Site(Coast.x*10.,Coast.y*10.,F.Surface(Coast.x*10.,Coast.y*10.)+22.);
                FVector2D Mark;
                if(PC->ProjectWorldLocationToScreen(Site,Mark)&&Mark.Y>180*K&&Mark.Y<Dock-16*K){
                    const float MK=FMath::Clamp(float(Mark.X),110*K,W-110*K);
                    Box(MK-1*K,Mark.Y-29*K,2,29,Gold);
                    Box(MK-97*K,Mark.Y-65*K,194,36,Navy);
                    Fit(Cove,MK,Mark.Y-59*K,19,174,Gold,.5f);
                    Target(MK-97*K,Mark.Y-65*K,194,36,EKeys::Y);
                }
            }
        }
        if(A->Shot==3&&Coast.tick&&!SidePanel){
            Box(X0,113*K,375,116,Panel);
            Fit(Cove,X0+20*K,123*K,24,329,Gold);
            Label(FString::Printf(TEXT("%d nearby    /    %d founding %s"),Population.Nearby,Population.Lines,Population.Lines==1?TEXT("line"):TEXT("lines")),X0+20*K,158*K,18,White);
            Fit(FString::Printf(TEXT("%d land births     %d gifts     %d lessons"),Hist.localBorn,Hist.localGifts,Hist.localLessons),X0+20*K,191*K,17,337,Gray);
            Button(TEXT("Y   Return to view"),X0,233*K,200,EKeys::Y);
            if(!A->DeskVisit)Button(TEXT("Z   Lessons here"),X0+206*K,233*K,169,EKeys::Z);
        }
        if(A->bJournal){
            const bool Family=A->bFamily;
            Sheet(639,EKeys::G,Family?TEXT("Family history"):TEXT("World journal"));
            Button(Family?TEXT("F   World journal"):TEXT("F   Family history"),PX+20*K,PY+65*K,165,EKeys::F,Family);
            if(Coast.tick)Button(A->Shot==3?TEXT("Y   Return"):TEXT("Y   Visit shore"),PX+190*K,PY+65*K,163,EKeys::Y);
            else Label(TEXT("No landing yet"),PX+352*K,PY+72*K,16,Gray,1);
            if(Family){
                const LLPerson* Person = Sim.Person(F.Focus);
                if (Person && Hero)
                {
                    const FFamilySummary Summary = ReadFamilySummary(Hist, *Person, F.Seed);
                    Fit(A->Subject(),PX+21*K,PY+119*K,24,329,White);
                    Fit(Summary.Heading,PX+21*K,PY+152*K,17,332,Mint);
                    Fit(Summary.Lineage,PX+21*K,PY+185*K,18,330,White);
                    Rule(220);
                    Label(TEXT("Recent connections"),PX+21*K,PY+237*K,20,White);
                    for (int32 Row = 0; Row < Summary.Connections.Num(); ++Row)
                    {
                        const auto& Connection = Summary.Connections[Row];
                        const float Pos = PY + (274 + Row * 33) * K;
                        Label(Clock(Connection.Tick / 16), PX + 21 * K, Pos, 16, Gray);
                        Fit(Connection.Caption, PX + 97 * K, Pos, 17, 254, Connection.IncludesFocus ? Mint : White);
                    }
                    if (Summary.Connections.IsEmpty())
                        Label(TEXT("No recent family records"),PX+21*K,PY+275*K,17,Gray);
                }
                else Label(A->DeskVisit?TEXT("No family selected"):TEXT("Waiting for the next family"),PX+21*K,PY+126*K,19,Gray);
                Rule(449);
                Fit(Cove,PX+21*K,PY+463*K,22,330,Gold);
                if(Coast.tick){
                    Field(503,TEXT("Nearby Lumes"),FString::FromInt(Population.Nearby),White);
                    Field(534,TEXT("Land births here"),FString::FromInt(Hist.localBorn),White);
                    Field(565,TEXT("Gifts  /  Lessons"),FString::Printf(TEXT("%d    /    %d"),Hist.localGifts,Hist.localLessons),White);
                }else Fit(TEXT("The first to land will give this place a name."),PX+21*K,PY+504*K,17,332,Gray);
            }else{
                Field(119,FString::Printf(TEXT("Score   %d / 100"),Hist.score),FString::Printf(TEXT("Best   %d   at %s"),Hist.bestScore,*Clock(Hist.bestTick/16)),Gold);
                const TCHAR* Names[]={TEXT("Population"),TEXT("Diversity"),TEXT("Generations")};
                for(int32 I=0;I<3;I++){
                    const float X=PX+(21+114*I)*K,Span=102.f;
                    const int32 Max=I==1?30:35;
                    Box(X,PY+158*K,Span,4,Alpha(Gray,.22f));
                    Box(X,PY+158*K,Span*Hist.scorePart[I]/Max,4,I==1?Gold:Mint);
                    Label(Names[I],X,PY+171*K,16,Gray);
                    Label(FString::Printf(TEXT("%d / %d"),Hist.scorePart[I],Max),X,PY+194*K,16,White);
                }
                Rule(227);
                Field(240,TEXT("Moments"),FString::Printf(TEXT("%d  /  %d"),LumeBook::Count(Hist),int32(LL_PAGES)),Mint);
                for(int32 I=0;I<LL_PAGES;I++){
                    const LLMemory& M=Hist.marks[I];
                    const bool Got=M.tick>0, CanPlay=!A->DeskVisit && Got && M.tick>=Sim.Oldest();
                    const float YY=PY+(274+30*I)*K;
                    const bool Hot=CanPlay && Target(PX+15*K,YY-3*K,345,30,LumeBook::Key(I));
                    if(Hot)Box(PX+15*K,YY-3*K,345,30,Petrol);
                    Box(PX+22*K,YY+7*K,7,7,Got?Gold:Alpha(Gray,.22f));
                    Fit(LumeBook::Title(I,Hist,F.Seed),PX+39*K,YY,17,207,Got?White:Gray);
                    const FString When=Got?(CanPlay?FString(TEXT("Play  ")):FString())+Clock(M.tick/16):FString(TEXT("Ahead"));
                    Fit(When,PX+351*K,YY,16,102,CanPlay?Mint:Gray,1);
                }
                Rule(550);
                Fit(LumeBook::Next(Hist),PX+21*K,PY+562*K,17,331,Gold);
            }
            Button(Family?TEXT("F5   Open tree"):TEXT("F6   Population"),PX+21*K,PY+592*K,162,Family?EKeys::F5:EKeys::F6,true);
            if(!A->DeskVisit)Button(TEXT("Z   Replay lesson"),PX+190*K,PY+592*K,163,EKeys::Z);
        }
        if(Quiet&&A->Shot!=3){
            const float End=W-28*K;
            if(Reeds.count){
                const FString Line=Reeds.firstSite?
                    FString::Printf(TEXT("Bonds now   %d     /     Shelter visits   %d"),Reeds.links,Reeds.uses):
                    !Reeds.firstMove?TEXT("Will a Lume move a frond?"):
                    !Reeds.firstTool?TEXT("Will a moved frond cast useful shade?"):
                    !Reeds.firstBuild?TEXT("Will two wet fronds catch together?"):
                    !Reeds.firstShared?TEXT("Will another Lume use the shade?"):
                    TEXT("Will a shelter last across generations?");
                Fit(Line,End,Dock-8*K,18,420,White,1);
                Fit(FString::Printf(TEXT("Useful moves   %d     /     B    Field notes"),Reeds.useful),End,Dock+21*K,16,420,Gold,1);
            }else{
                Fit(LumeBook::Next(Hist),End,Dock,18,420,White,1);
                for(int32 I=0;I<LL_PAGES;I++)Box(End-(LL_PAGES-I)*21*K,Dock+32*K,17,3,Hist.marks[I].tick?Gold:Alpha(Gray,.35f));
            }
        }
        if(Hero){
            const float Energy=FMath::Clamp(Hero->Energy/122.f,0.f,1.f);
            const FLinearColor Tone=Hero->Energy<28.f?Gold:Mint;
            Fit(A->Subject(),X0,Dock-14*K,25,240,White);
            Fit(FString::Printf(TEXT("Gen %d    /    %.0f%% energy"),Hero->Generation,Energy*100.f),
                X0,Dock+16*K,17,240,Hero->Energy<28?Gold:Gray);
            Box(X0,Dock+44*K,157,2,Alpha(White,.21f));
            Box(X0,Dock+44*K,157*Energy,2,Tone);
        }
        else if (A->FrondSelected())
        {
            Fit(Frond ? FString::Printf(TEXT("Frond #%d"), Frond->Id) : FString(TEXT("Frond absent")),
                X0, Dock - 12 * K, 24, 235, White);
            Fit(Frond ? A->FrondStatus(*Frond) : FString(TEXT("No match at this date")),
                X0, Dock + 17 * K, 18, 235, Mint);
        }
        else Label(F.Bodies.IsEmpty() ? (A->DeskVisit ? TEXT("Extinct") : TEXT("Waiting for life")) :
            TEXT("Select a Lume"), X0, Dock, 22, Gray);
        if(!Quiet&&!ReadingCard){
            const float Left = 275 * K;
            const float ActionsWidth = 168.f + (Hero ? 108.f : 0.f) + (Kin ? 155.f : 0.f)
                + (A->FrondSelected() ? 170.f : 0.f);
            Bar(Left, Dock, ActionsWidth);
            RailButton(TEXT("Enter   Look closer"), Left, Dock, 168, EKeys::Enter);
            if (A->CanOpenGuide() && A->FlashTime <= 0.f)
                Button(TEXT("0   Field guide"), Left, Dock - 45 * K, 168, EKeys::Zero);
            if (A->FrondSelected())
                RailButton(TEXT("Return to view"), Left + 168 * K, Dock, 170, EKeys::BackSpace);
            if(Hero){
                RailButton(TEXT("I   Inspect"), Left + 168 * K, Dock, 108, EKeys::I, A->bPanel);
                if (Kin)
                    RailButton(FString(TEXT("J   Follow ")) + LumeName(Kin->Id, F.Seed), Left + 276 * K, Dock, 155, EKeys::J);
            }
            const float End=W-28*K;
            const bool Notes=Reeds.count||A->bWorks;
            const float Width=Notes?481.f:318.f;
            if(Hero&&Sim.HasSocialMemory()){
                const FString Caption = SocialMemoryCaption(Sim, Hero->Id);
                const float Free = (End - Left) / K - Width - ActionsWidth;
                const float Span = FMath::Min(306.f, Free - 16.f);
                const float MemoryX = Left + (ActionsWidth + .5f * (Free - Span)) * K;
                Bar(MemoryX, Dock, Span);
                RailButton(Caption, MemoryX, Dock, Span, EKeys::F10);
            }
            Bar(End-Width*K,Dock,Width);
            if(Notes)RailButton(TEXT("B   Field notes"),End-481*K,Dock,163,EKeys::B,A->bWorks);
            RailButton(TEXT("V   View"),End-106*K,Dock,106,EKeys::V,A->Shot!=0);
            RailButton(TEXT("H   Hide"),End-212*K,Dock,106,EKeys::H);
            RailButton(A->DeskVisit ? TEXT("Ctrl+S   Save") : TEXT("S   Save"),End-318*K,Dock,106,EKeys::S);
        }
        if (!A->EngineWarning.IsEmpty())
        {
            Box(W * .5f - 430 * K, Dock - 59 * K, 860, 42, Navy);
            Fit(A->EngineWarning, W * .5f, Dock - 49 * K, 18, 836, Gold, .5f);
        }
        else if(A->FlashTime>0.){
            const float BW=FMath::Min(TextWidth(A->Flash,18)+40.f,590.f);
            Box(W*.5f-BW*.5f*K,Dock-59*K,BW,42,Navy);
            Fit(A->Flash,W*.5f,Dock-49*K,18,BW-28,Gold,.5f);
        }
    }
    if(A->bHelp){
        const float X=W*.5f-350*K,Y=H*.5f-319*K;
        Target(0,0,W/K,H/K,EKeys::F1);
        DrawRect(Alpha(Navy,.64f),0,0,W,H);
        Target(X,Y,700,638,EKeys::AnyKey);
        Box(X,Y,700,638,Panel);Box(X,Y,700,2,Mint);
        Label(TEXT("Observe a world"),X+32*K,Y+21*K,32,White);
        Button(TEXT("F5   Explore"),X+308*K,Y+20*K,125,EKeys::F5,true);
        Button(TEXT("F6   Population"),X+442*K,Y+20*K,140,EKeys::F6);
        Button(TEXT("Close"),X+590*K,Y+20*K,82,EKeys::F1);
        struct FGuideRow {const TCHAR* Keys;const TCHAR* Action;};
        const FGuideRow Guide[]={
            {TEXT("Enter   /   Enter"),TEXT("Look closer, then replay up to six seconds with Just now")},
            {TEXT("Click   /   Tab   /   J"),TEXT("Select, cycle the selection or follow a relative")},
            {TEXT("5   /   6   /   7   /   Period"),TEXT("Follow, mark this view with Stay here, lock or revisit")},
            {TEXT("Click rib   /   9   /   Backspace"),TEXT("Select a frond, browse fronds or return to your view")},
            {TEXT("Middle drag   /   Shift + arrows"),TEXT("Pan across the map. Any camera movement takes over.")},
            {Sim.HasSocialMemory()?TEXT("I   /   F10   /   G   /   F   /   H"):TEXT("I   /   G   /   F   /   H"),
                Sim.HasSocialMemory()?TEXT("Inspect, social memory, journal, family or hide"):TEXT("Inspect, journal, family history or hide the display")},
            {TEXT("Z   /   B   /   X"),TEXT("Review a lesson, open field notes or follow a carrier")},
            {TEXT("Right drag   /   Q E   /   ↑ ↓"),TEXT("Turn the camera or raise and lower the view")},
            {TEXT("Wheel   /   +  -   /   Comma"),TEXT("Zoom, or toggle Watch for me and return to your view")},
            {F.bWild ? TEXT("V   /   C   /   Y   /   F7") : TEXT("V   /   C   /   Y"),
                F.bWild ? TEXT("Cycle views, orbit, visit the first shore or open Places") :
                    TEXT("Cycle views, orbit or revisit the first shore")},
            {TEXT("Space   /   1 2 3 4   /   8"),TEXT("Pause, set ¼×, 1×, 3× or 10×, or open Fast-forward")},
            {TEXT("Left   /   Right   /   End"),TEXT("Back or forward 10 seconds, or return to live")},
            {TEXT("R   /   U   /   Enter"),TEXT("Replay Landfall or Civilisation here, or skip a film")},
            {TEXT("0   /   Home   /   S   /   L"),TEXT("Field guide, Worlds, save or load the latest save")},
            {TEXT("T   /   O   /   K   /   N"),TEXT("First Tide, Landfall, Sapphire or a fresh world")},
            {TEXT("A   /   F2   /   F3   /   F4"),TEXT("Atlas, captions, highlights or pursuit log")},
            {TEXT("Esc"),TEXT("Close a panel, skip a film or open settings and quit options")}
        };
        const FGuideRow LiveGuide[] = {
            {TEXT("Space   /   1   /   2"), TEXT("Pause or play, watch at ¼×, or return to 1×")},
            {TEXT("Ctrl+S   /   F11"), TEXT("Save this world or return to Simulate paused")},
            {TEXT("Click   /   Tab   /   J"), TEXT("Select, cycle the selection or follow a relative")},
            {TEXT("Enter   /   I"), TEXT("Look closer or inspect a Lume's decisions")},
            {TEXT("5   /   6   /   7"), TEXT("Follow, stay here or lock the camera")},
            {TEXT("9   /   Backspace"), TEXT("Browse fronds or return to your view")},
            {TEXT("WASD   /   Mouse"), TEXT("Fly, strafe and look around, even when paused")},
            {TEXT("Q   /   E   /   Shift   /   Wheel"), TEXT("Descend, rise, boost or adjust flight speed")},
            {TEXT("Right-click   /   Comma"), TEXT("Switch mouse look and cursor or toggle Watch for me")},
            {TEXT("V   /   C   /   Y"), TEXT("Cycle views, orbit or visit the first shore")},
            {TEXT("F5   /   F6"), TEXT("Explore families or inspect population trends")},
            {TEXT("G   /   F"), TEXT("Open the journal or the selected family history")},
            {TEXT("B   /   X"), TEXT("Read field notes or follow a carrier")},
            {TEXT("H   /   F2"), TEXT("Hide the display or toggle event captions")},
            {TEXT("Esc"), TEXT("Close a panel, skip the opening or open settings")}
        };
        const auto* Rows = A->DeskVisit ? LiveGuide : Guide;
        const int32 RowCount = A->DeskVisit ? UE_ARRAY_COUNT(LiveGuide) : UE_ARRAY_COUNT(Guide);
        for(int32 J=0;J<RowCount;J++){
            const float Row=Y+(76+26*J)*K;
            Fit(Rows[J].Keys,X+32*K,Row,18,220,Mint);
            Fit(Rows[J].Action,X+263*K,Row,18,411,White);
        }
        const TCHAR* Weather = A->bCalm ? TEXT("Clear skies") : TEXT("Landfall storm");
        Button(A->DeskVisit ? FString(Weather) : FString(TEXT("W    ")) + Weather,X+31*K,Y+527*K,207,EKeys::W,!A->bCalm);
        Button(A->bSilent?TEXT("M    Sound off"):TEXT("M    Sound on"),X+246*K,Y+527*K,146,EKeys::M,!A->bSilent);
        Button(A->bFreeze?TEXT("Space    Play"):TEXT("Space    Pause"),X+400*K,Y+527*K,142,EKeys::SpaceBar,A->bFreeze);
        Button(TEXT("F9    Mix"),X+550*K,Y+527*K,122,EKeys::F9);
        Button(A->bNative?TEXT("P    Full detail"):TEXT("P    Auto detail"),X+31*K,Y+577*K,164,EKeys::P,A->bNative);
        Button(TEXT("F12   Learn more…"),X+204*K,Y+577*K,181,EKeys::F12,true);
        Fit(FString::Printf(TEXT("%s   /   %d%%    /    F8   Photo"),
            A->bShowcase?TEXT("Showcase"):TEXT("Auto"),A->RenderScale),X+401*K,Y+585*K,17,270,Gold);
    }
}
