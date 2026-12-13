#include "Landfall.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "CanvasItem.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Engine/Font.h"
#include "TideType.h"
#include "LumeNames.h"

void ALandfallHUD::DrawHUD()
{
    Super::DrawHUD();
    const ALandfallController* PC=Cast<ALandfallController>(GetOwningPlayerController());
    ALumeStage* A=PC?PC->Stage.Get():nullptr;
    if(!A||!Canvas||A->bHiddenUI||!GEngine)return;
    const float W=Canvas->SizeX,H=Canvas->SizeY;
    const float K=FMath::Max(.46f,FMath::Min(W/1440.f,H/810.f));
    const FLinearColor White(.93f,.968f,1.f),Gray(.56f,.685f,.78f),Mint(.34f,.95f,.84f),Gold(1.f,.76f,.43f),Navy(.003f,.008f,.021f,.86f);
    auto Alpha=[](FLinearColor C,float V){C.A*=V;return C;};
    const auto Metrics=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    auto Label=[&](const FString& Text,float X,float Y,float Px,FLinearColor Colour,float Align=0.f){
        if(A->Genesis<0.&&A->Film<0.&&!A->bHelp)Colour.A*=A->DisplayGain;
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
        Label(TEXT("L U M E N L I F E"),.5f*W,.47f*H-20*K,37,Alpha(White,Cover),.5f);
        Label(TEXT("Imagined by Matt Hibbs"),.5f*W,.47f*H+44*K,16,Alpha(Mint,Cover),.5f);
        return;
    }
    const FLumeClock& Sim=A->Simulation;
    const FLumeFrame& F=Sim.Frame;
    const FLumeBody* Hero=F.Get(F.Focus);
    if(A->Genesis>=0.){
        const float T=float(A->Genesis);
        const auto Reveal=[T](float Start,float Attack,float Hold,float End){
            return FMath::SmoothStep(Start,Attack,T)*(1.f-FMath::SmoothStep(Hold,End,T));
        };
        const float Title=Reveal(10.62f,12.35f,16.19f,17.94f);
        const float Width=FMath::Min(W*.366f,H*.633f);
        const float CY=H*.684f;
        if(Title>.001f){
            for(int32 J=0;J<70;J++){
                const float V=(J+.5f)/70;
                const float Top=FMath::RoundToFloat(H*(.49f+J*(.51f/70.f)));
                DrawRect(Alpha(Navy,Title*.67f*FMath::Square(FMath::Sin(PI*.84f*V))),0,Top,W,
                    FMath::RoundToFloat(H*(.49f+(J+1)*(.51f/70.f)))-Top);
            }
            DrawLumeWordmark(Canvas,.5f*W,CY,Width,Title,T);
            const float Sub=Reveal(11.67f,13.26f,16.04f,17.51f);
            Label(TEXT("T H E    F I R S T    T I D E"),W*.5f,CY+Width*.094f,17,Alpha(Mint,Sub),.5f);
            const float Credit=Reveal(12.83f,13.91f,16.14f,17.1f);
            Label(TEXT("I M A G I N E D   B Y"),W*.5f,H*.865f,12,Alpha(Gray,Credit),.5f);
            Label(TEXT("Matt Hibbs"),W*.5f,H*.886f,21,Alpha(White,Credit),.5f);
        }
        const float Name=Reveal(17.82f,18.82f,20.18f,20.94f);
        if(Name>0.f&&Hero){
            Label(A->Subject(),W*.275f,H*.618f,33,Alpha(White,Name),1.f);
            Label(TEXT("F O U N D E R"),W*.275f,H*.692f,14,Alpha(Mint,Name),1.f);
        }
        const float Birth=Reveal(20.88f,21.79f,23.34f,24.f);
        if(Birth>0.f&&Hero){
            const FLumeBody* Young=A->Relative();
            if(Young&&Young->Parent==Hero->Id){
                FVector2D Spot;
                if(PC->ProjectWorldLocationToScreen(Young->Position+FVector::UpVector*(Young->Radius*.37f),Spot)){
                    const float TagX=FMath::Clamp(float(Spot.X)+38*K,W*.51f,W-85*K);
                    const float TagY=FMath::Clamp(float(Spot.Y)-55*K,H*.22f,H*.66f);
                    DrawRect(Alpha(Mint,Birth*.76f),TagX-12*K,TagY+24*K,30*K,K);
                    Label(LumeName(Young->Id,F.Seed),TagX-12*K,TagY,16,Alpha(Mint,Birth));
                }
                Label(LumeName(Young->Id,F.Seed)+TEXT(" is born"),W*.5f,H*.758f,30,Alpha(White,Birth),.5f);
                Label(TEXT("Generation 2    /    Child of ")+A->Subject(),W*.5f,H*.819f,16,Alpha(Mint,Birth),.5f);
            }
        }
        if(T>1.3f&&T<6.f)Label(TEXT("ENTER    Skip"),W-31*K,H-42*K,15,Alpha(White,.78f*Reveal(1.3f,2.f,4.32f,6.f)),1);
        if(A->bFreeze)Label(TEXT("PAUSED"),W*.5f,24*K,16,White,.5f);
        if(!A->bHelp)return;
    }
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
        if(!A->bHelp)return;
    }
    if(A->Film<0&&A->Genesis<0)
    {
        for(int32 J=0;J<32;++J){
            const float V=float(J)/32;
            const float Top=FMath::RoundToFloat(V*K*108.f);
            DrawRect(Alpha(Navy,A->DisplayGain*.94f*FMath::Square(1.f-V)),0,Top,W,FMath::RoundToFloat((V+1.f/32.f)*K*108.f)-Top);
        }
        Label(TEXT("L U M E N L I F E"),32*K,23*K,21,White);
        Label(A->WorldLabel,254*K,24*K,19,Mint);
        const int32 Sec=F.Tick/16;
        Label(FString::Printf(TEXT("%02d:%02d:%02d     /     %s%s"),Sec/3600,(Sec/60)%60,Sec%60,Sim.InPast()?TEXT("REPLAY    "):TEXT(""),*A->RateText()),
              W*.5f,24*K,18,White,.5f);
        Label(FString::Printf(TEXT("%d alive     /     World score  %d     /     F1  Controls"),F.Bodies.Num(),Sim.Score()),W-32*K,24*K,18,White,1);
        if(A->Shot==2){
            // Tiny swimmers can be only a few pixels across in the aerial view.
            // Give each a hollow, lineage-coloured sighting mark. H clears it.
            for(const FLumeBody& B:F.Bodies){
                FVector2D P;
                if(!PC->ProjectWorldLocationToScreen(B.Position+FVector::UpVector*.63*B.Radius,P))continue;
                if(P.Y<58*K||P.Y>H-60*K||(A->bPanel&&P.X>W-355*K&&P.Y<500*K))continue;
                const bool Selected=B.Id==F.Focus;
                const float Size=K*(Selected?14.f:7.3f);
                const FLinearColor C=Selected?White:Alpha((B.Colour*.73f+White*.27f),.76f);
                for(int32 J=0;J<16;J++){
                    const float U=J*.39269908f,V=U+.40f;
                    DrawLine(P.X+Size*FMath::Cos(U),P.Y+Size*FMath::Sin(U),
                        P.X+Size*FMath::Cos(V),P.Y+Size*FMath::Sin(V),C,K*(Selected?1.75f:1.02f));
                }
                if(Selected)Label(A->Subject(),P.X,P.Y-39*K,16,White,.5f);
            }
        }
        if(A->DiscoveryLeft>0.f&&!A->bPanel&&!A->bHelp&&!Sim.InPast()&&A->Shot!=2){
            const float V=FMath::SmoothStep(0.f,.65f,A->DiscoveryLeft)*(1.f-FMath::SmoothStep(7.22f,7.80f,A->DiscoveryLeft));
            const float Left=32*K,Top=(76.f+7.f*(1.f-V))*K;
            DrawRect(Alpha(Navy,V*.86f),Left,Top,503*K,78*K);
            DrawRect(Alpha(Mint,V),Left,Top,2*K,78*K);
            Label(A->Discovery,Left+18*K,Top+11*K,21,Alpha(White,V));
            Label(A->Observation,Left+18*K,Top+43*K,16,Alpha(Gray,V));
        }
        if(A->bPanel&&Hero)
        {
            const float X=W-346*K,Y=78*K;
            DrawRect(Navy,X,Y,316*K,411*K);
            DrawRect(Hero->Colour,X,Y,316*K,2*K);
            auto Row=[&](float R,const FString& Name,const FString& Val){
                Label(Name,X+23*K,Y+R*K,16,Gray);
                Label(Val,X+293*K,Y+R*K,16,White,1);
            };
            Label(A->Subject(),X+23*K,Y+18*K,30,White);
            Label(FString::Printf(TEXT("GEN %d     /     %d LEGS     /     %s"),Hero->Generation,Hero->Pairs*2,Hero->bOnLand?TEXT("ON SHORE"):TEXT("IN WATER")),
                X+23*K,Y+61*K,14,Mint);
            Row(98,TEXT("Energy"),FString::Printf(TEXT("%.0f / 122"),Hero->Energy));
            DrawRect(Alpha(Gray,.22f),X+23*K,Y+123*K,270*K,4*K);
            DrawRect(Hero->Colour,X+23*K,Y+123*K,270*K*FMath::Clamp(Hero->Energy/122.f,0.f,1.f),4*K);
            Row(144,TEXT("Neural decisions"),FString::FromInt(Hero->Decisions));
            Label(TEXT("Memory activity"),X+23*K,Y+173*K,16,Gray);
            for(int32 J=0;J<10;J++){
                const float V=Hero->Memory[J],Centre=Y+217*K;
                DrawRect(Alpha(Gray,.3f),X+(25+27*J)*K,Centre,19*K,1*K);
                DrawRect(V>0?Mint:FLinearColor(.67f,.46f,1.f),X+(25+27*J)*K,Centre-22*K*FMath::Max(V,0.f),19*K,K*(1+22*FMath::Abs(V)));
            }
            Label(TEXT("Response"),X+23*K,Y+246*K,16,Gray);
            Label(TEXT("Birth"),X+202*K,Y+246*K,16,Gray,1);
            Label(TEXT("Now"),X+293*K,Y+246*K,16,Mint,1);
            const TCHAR* Labels[]={TEXT("Turn"),TEXT("Thrust"),TEXT("Exchange"),TEXT("Signal")};
            for(int32 J=0;J<4;J++){
                const float YY=Y+(275+J*27)*K;
                Label(Labels[J],X+23*K,YY,16,White);
                Label(FString::Printf(TEXT("%+.2f"),Hero->Inherited[J]),X+202*K,YY,16,Gray,1);
                Label(FString::Printf(TEXT("%+.2f"),Hero->Preference[J]),X+293*K,YY,16,Mint,1);
            }
            Label(TEXT("Same inputs, before random exploration"),X+23*K,Y+383*K,13,Gray);
        }
        if(Hero)Label(A->Subject(),34*K,H-58*K,24,White);
        if(A->Hints>0.)Label(TEXT("Click a Lume to follow    /    I  Inspect    /    V  Camera    /    H  Hide    /    S  Save    /    L  Load"),W*.5f,H-51*K,17,White,.5f);
        if(A->FlashTime>0.)Label(A->Flash,W*.5f,H-104*K,18,Gold,.5f);
    }
    if(A->bHelp){
        const float X=W*.5f-335*K,Y=H*.5f-282*K;
        DrawRect(Navy,X,Y,670*K,564*K);
        Label(TEXT("Observe a world"),X+32*K,Y+26*K,33,White);
        Label(TEXT("Imagined by Matt Hibbs"),X+638*K,Y+35*K,16,Gray,1.f);
        const TCHAR* Keys[]={TEXT("Click   /   Tab   /   J"),TEXT("Right drag   /   Q E"),TEXT("Wheel   /   +  -"),TEXT("V   /   C"),TEXT("Space   /   1 2 3 4"),TEXT("Left   /   Right   /   End"),TEXT("R   /   Enter"),TEXT("T   /   O   /   K   /   N"),TEXT("S   /   L"),TEXT("I   /   H   /   M"),TEXT("F1   /   Esc")};
        const TCHAR* Actions[]={TEXT("Follow, cycle, or visit a living relative"),TEXT("Orbit the subject"),TEXT("Zoom in and out"),TEXT("Cycle views or orbit automatically"),TEXT("Pause or choose 0.25x, 1x, 3x, 10x"),TEXT("Replay 10 seconds, forward or return to live"),TEXT("Replay the crossing or skip the film"),TEXT("First Tide, Landfall, Sapphire or a fresh sea"),TEXT("Save this moment or load your latest save"),TEXT("Inspect, hide the display or mute"),TEXT("Close help. Esc again closes the game.")};
        for(int32 J=0;J<UE_ARRAY_COUNT(Keys);J++){
            Label(Keys[J],X+32*K,Y+(90+37*J)*K,18,Mint);
            Label(Actions[J],X+261*K,Y+(90+37*J)*K,18,White);
        }
        Label(TEXT("Switching worlds replaces this session. Save first to keep it."),X+32*K,Y+512*K,16,Gold);
    }
}
