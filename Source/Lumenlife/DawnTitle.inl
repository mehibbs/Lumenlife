// Keep the companion and the bright rim of the planet clear. By the time
// the sun leaves the horizon the lens is already accelerating into the sea.
if(Elapsed<5.65f){
    const float Light=FadeAt(Elapsed,0.f,.24f,4.78f,5.65f);
    const float Approach=FMath::SmoothStep(0.f,5.65f,Elapsed);
    const float Width=FMath::Min(W,1.94f*H)*(.602f+.069f*Approach);
    const float CY=H*(.72f-.039f*Approach);
    DrawLumeWordmark(Canvas,.5f*W,CY,Width,Light,Elapsed,.35f+.39f*Approach);
    const float Credit=FadeAt(Elapsed,1.34f,2.19f,4.51f,5.24f);
    Label(TEXT("Created by Matt Hibbs"),.5f*W,CY+Width*.096f,25.f,Alpha(White,Credit),.5f);
}
if(Elapsed>5.48f&&Elapsed<20.48f){
    // The thread from the title's pearl splits into possible histories,
    // then gathers back into a single light as the sun clears the horizon.
    struct FLine { float Start,End; const TCHAR* Words; };
    static constexpr FLine Lines[]={
        {5.48f,8.58f,TEXT("From here, the sea looks empty.")},
        {8.58f,10.94f,TEXT("Thirty Lumes swim below.")},
        {10.94f,14.56f,TEXT("They learn from experience and from each other.")},
        {14.56f,17.64f,TEXT("Can a lesson outlive its teacher?")},
        {17.99f,20.48f,TEXT("Your world begins.")}
    };
    const float Span=FadeAt(Elapsed,5.48f,6.24f,19.81f,20.48f);
    const float Branch=FadeAt(Elapsed,Lines[1].Start-.24f,Lines[1].Start+1.54f,16.39f,18.97f);
    const float Arrival=FMath::SmoothStep(17.99f,19.82f,Elapsed);
    const float Mid=W*.5f,Base=H*.764f;
    const FLinearColor Amber(1.f,.74f,.38f);
    FCanvasTriangleItem Ribbon(FVector2D::ZeroVector,FVector2D::ZeroVector,FVector2D::ZeroVector,GWhiteTexture);
    Ribbon.BlendMode=SE_BLEND_Translucent;
    auto& Ink=Ribbon.TriangleList;
    Ink.Reset(680);
    const auto Tri=[&](FVector2D P,FVector2D Q,FVector2D R,FLinearColor C,FLinearColor D,FLinearColor E){
        FCanvasUVTri& V=Ink.AddDefaulted_GetRef();
        V.V0_Pos=P;V.V1_Pos=Q;V.V2_Pos=R;
        V.V0_UV=V.V1_UV=V.V2_UV=FVector2D::ZeroVector;
        V.V0_Color=C;V.V1_Color=D;V.V2_Color=E;
    };
    const FLinearColor Deep=Alpha(Navy,.88f*Span),Air=Alpha(Navy,0.f);
    const float Top=H*.47f;
    Tri({0,Top},{W,Top},{W,H},Air,Air,Deep);
    Tri({0,Top},{W,H},{0,H},Air,Deep,Deep);
    const auto Glow=[&](FVector2D P,float Size,FLinearColor Hue){
        const auto Clear=Alpha(Hue,0.f);
        FVector2D Last=P+FVector2D(Size*K,0.);
        for(int32 I=1;I<=16;++I){
            float Sn,Cs;FMath::SinCos(&Sn,&Cs,I*(2.f*PI/16.f));
            const FVector2D Next=P+FVector2D(Cs,Sn)*(Size*K);
            Tri(P,Last,Next,Hue,Clear,Clear);Last=Next;
        }
    };
    for(int32 Side:{-1,1}){
        const FLinearColor Hue=Side<0?Mint:Amber;
        const auto Path=[&](float U){
            const float Rise=Branch*FMath::Sin(PI*U)*FMath::Sin(2.f*PI*U-.75f*Elapsed);
            return FVector2D(Mid+(U-.5f)*302.f*K*(1.f-.92f*Arrival),Base+Side*11.f*K*Rise);
        };
        const float Gain=Span*(1.f-.75f*Arrival);
        const FVector2D Edge(0.,FMath::Max(1.f,1.22f*K));
        const FLinearColor Clear=Alpha(Hue,0.f);
        FVector2D Last=Path(0.f);
        for(int32 J=1;J<=48;++J){
            const float U=J/48.f;
            const FVector2D Next=Path(U);
            const FLinearColor Tone=Alpha(Hue,.7f*Gain*FMath::Sin(PI*U));
            for(int32 Sign:{-1,1}){
                const FVector2D Rim=Edge*double(Sign);
                Tri(Last,Next,Last+Rim,Tone,Tone,Clear);
                Tri(Last+Rim,Next,Next+Rim,Clear,Tone,Clear);
            }
            Last=Next;
        }
        const float U=.5f+Side*.36f*Branch*FMath::Cos(Elapsed*.93f);
        const FVector2D Pearl=Path(U);
        Glow(Pearl,20.f+13.f*Arrival,Alpha(Hue,.48f*Span));
        Glow(Pearl,4.f+2.f*Arrival,Alpha(White,Span));
    }
    Canvas->DrawItem(Ribbon);
    for(const auto& Line:Lines){
        if(Elapsed<Line.Start||Elapsed>=Line.End)continue;
        const float Show=FadeAt(Elapsed,Line.Start,Line.Start+.46f,Line.End-.5f,Line.End);
        const bool Final=Elapsed>=Lines[4].Start;
        Label(Line.Words,Mid,Base-(Final?91.f:80.f)*K,Final?55.f:44.f,
            Alpha(Final?FLinearColor(1.f,.89f,.71f):White,Show),.5f);
        break;
    }
}
