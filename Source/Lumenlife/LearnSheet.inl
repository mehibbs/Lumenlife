// A modal owns this frame's hit list. All diagram coordinates below are
// local to the same 1000 x 300 drawing surface, in viewport design units.
if(A->Learning()){
    const ELearnTopic Topic=A->LearnTopic;
    const bool bTry=A->bLearnTry;
    const FLinearColor Sky(.40f,.67f,1.f),Ink(.003f,.012f,.028f),Faint(.035f,.098f,.129f);
    const float Left=W*.5f-540*K,Top=H*.5f-362*K;
    const auto XAt=[&](float U){return Left+U*K;};
    const auto YAt=[&](float V){return Top+V*K;};
    DrawRect(FLinearColor(.001f,.005f,.013f,.68f),0,0,W,H);
    Box(Left,Top,1080,724,FLinearColor(.006f,.024f,.043f,.99f));
    Box(Left,Top,1080,2,Mint);
    Box(XAt(24),YAt(214),1032,320,Ink);
    Box(XAt(24),YAt(214),1032,1,Faint);
    const float GraphX=XAt(40),GraphY=YAt(224);
    const auto Text=[&](const FString& Caption,float X,float Y,float Size,float Span,FLinearColor Colour,float Align=.5f){
        Fit(Caption,GraphX+X*K,GraphY+Y*K,Size,Span,Colour,Align);
    };
    const auto Rect=[&](float X,float Y,float Width,float Height,FLinearColor Colour){
        if(Width>0&&Height>0)Box(GraphX+X*K,GraphY+Y*K,Width,Height,Colour);
    };
    const auto Line=[&](float X1,float Y1,float X2,float Y2,FLinearColor Colour,float Thickness=2.f){
        DrawLine(GraphX+X1*K,GraphY+Y1*K,GraphX+X2*K,GraphY+Y2*K,Colour,FMath::Max(1.f,Thickness*K));
    };
    const auto Arrow=[&](float X1,float Y1,float X2,float Y2,FLinearColor Colour,float Thickness=2.f){
        const float Angle=FMath::Atan2(Y2-Y1,X2-X1);
        const float DX=FMath::Cos(Angle),DY=FMath::Sin(Angle);
        Line(X1,Y1,X2,Y2,Colour,Thickness);
        for(float Side:{-1.f,1.f})
            Line(X2,Y2,X2-10*DX+Side*6*DY,Y2-10*DY-Side*6*DX,Colour,Thickness);
    };
    const auto Ring=[&](float X,float Y,float Radius,FLinearColor Colour,float Thickness=2.f){
        const int32 Sides=Radius>20?60:24;
        float PrevX=X+Radius,PrevY=Y;
        for(int32 J=1;J<=Sides;J++){
            const float Angle=UE_TWO_PI*J/Sides;
            const float U=X+Radius*FMath::Cos(Angle),V=Y+Radius*FMath::Sin(Angle);
            Line(PrevX,PrevY,U,V,Colour,Thickness);
            PrevX=U;PrevY=V;
        }
    };
    FCanvasTriangleItem Disc(FVector2D::ZeroVector,FVector2D::ZeroVector,FVector2D::ZeroVector,GWhiteTexture);
    Disc.BlendMode=SE_BLEND_Translucent;
    const auto Dot=[&](float X,float Y,float Radius,FLinearColor Colour){
        const FVector2D Centre(GraphX+X*K,GraphY+Y*K);
        const int32 Sides=Radius>20?60:16;
        FVector2D Prev=Centre+FVector2D(Radius*K,0.);
        Disc.TriangleList.Reset(Sides);
        for(int32 J=1;J<=Sides;J++){
            const float Angle=UE_TWO_PI*J/Sides;
            FCanvasUVTri& Tri=Disc.TriangleList.AddDefaulted_GetRef();
            Tri.V0_Pos=Centre;Tri.V1_Pos=Prev;
            Tri.V2_Pos=Centre+FVector2D(FMath::Cos(Angle),FMath::Sin(Angle))*(Radius*K);
            Tri.V0_UV=Tri.V1_UV=Tri.V2_UV=FVector2D::ZeroVector;
            Tri.V0_Color=Tri.V1_Color=Tri.V2_Color=Colour;
            Prev=Tri.V2_Pos;
        }
        Canvas->DrawItem(Disc);
    };

    // The keycap is part of the same hit target as the lesson or example.
    const auto TopicLabel=[&](const FString& Caption,int32 Number,float U,float Span,FLinearColor Colour){
        Fit(Caption,XAt(U+12),YAt(76),21,Span-54,Colour);
        Box(XAt(U+Span-34),YAt(77),24,22,Alpha(Gray,.17f));
        Fit(FString::FromInt(Number),XAt(U+Span-22),YAt(79),14,20,Gray,.5f);
    };
    const auto TryLabel=[&](const FString& Caption){
        Fit(Caption,XAt(505),YAt(664),23,304,Ink,.5f);
        Box(XAt(666),YAt(665),62,26,Ink);
        Fit(TEXT("Space"),XAt(697),YAt(668),16,54,White,.5f);
    };
#include "LightHistory.inl"
    const TCHAR* Tabs[]={TEXT("Neural nets"),TEXT("Memory"),TEXT("Reward"),TEXT("Credit"),TEXT("Imitation"),TEXT("Evidence")};
    static_assert(UE_ARRAY_COUNT(Tabs)==int32(ELearnTopic::None));
    Label(TEXT("HOW LUMES LEARN"),XAt(38),YAt(22),21,Mint);
    Button(TEXT("7    Light history"),XAt(274),YAt(15),174,EKeys::Seven);
    Button(TEXT("Esc    Close"),XAt(919),YAt(15),136,EKeys::Escape);
    for(int32 J=0;J<UE_ARRAY_COUNT(Tabs);J++){
        const float U=24+172*J;
        const bool Selected=int32(Topic)==J;
        const bool Hot=Target(XAt(U),YAt(66),172,44,A->LearnKey(J));
        Box(XAt(U),YAt(66),172,44,Selected||Hot?Petrol:Ink);
        if(Selected)Box(XAt(U+10),YAt(108),152,2,Mint);
        TopicLabel(Tabs[J],J+1,U,172,Selected||Hot?Mint:White);
    }
    const auto Card=[&](const FString& Question,const FString& Intro,const FString& Source,const FString& Action,
                        const FString& Finding,const FString& Detail){
        Fit(Source,XAt(884),YAt(23),19,422,Gray,1);
        Fit(Question,XAt(38),YAt(121),38,1004,White);
        Fit(Intro,XAt(40),YAt(171),22,1000,Gray);
        Box(XAt(40),YAt(557),3,55,bTry?Gold:Mint);
        Fit(Finding,XAt(61),YAt(549),23,977,bTry?Gold:White);
        Fit(Detail,XAt(61),YAt(583),22,977,bTry?White:Mint);
        Box(XAt(24),YAt(634),1032,1,Faint);
        Button(TEXT("Left    Previous"),XAt(36),YAt(660),178,EKeys::Left);
        Button(TEXT("Right    Next"),XAt(866),YAt(660),178,EKeys::Right);
        const bool Hot=Target(XAt(339),YAt(651),402,55,EKeys::SpaceBar);
        Box(XAt(339),YAt(651),402,55,Hot?White:Mint);
        TryLabel(Action);
    };

    // Never combine the lesson film's displayed body with the live world's
    // controller. Only a verified review may supply the paired decisions.
    const FLessonClip* Clip=Sim.Review.Get();
    const FLumeBody* Body=Clip?nullptr:Hero;
    const FString Name=Body?LumeName(Body->Id,F.Seed):FString();
    LLMind Snapshot{};
    const LLMind* Mind=Body&&Sim.Mind(Body->Id,Snapshot)?&Snapshot:nullptr;
#include "LearnMind.inl"
#include "LearnReward.inl"
#include "LearnEvidence.inl"
    return;
}
