// The title is drawn over the recorded camera, never into the simulation.
if(A->AgeFilm>=0.){
    const float T=float(A->AgeFilm);
    const auto Fade=[T](float Start,float In,float Out,float End){
        return FMath::SmoothStep(Start,In,T)*(1.f-FMath::SmoothStep(Out,End,T));
    };
    const auto& Site=Sim.Site;
    const float Letter=H*.068f*Fade(0.f,1.4f,21.5f,24.f);
    DrawRect(FLinearColor(.001f,.002f,.005f),0,0,W,Letter);
    DrawRect(FLinearColor(.001f,.002f,.005f),0,H-Letter,W,Letter);
    const float Title=Fade(16.1f,17.95f,20.75f,22.76f);
    const float First=Fade(.55f,1.5f,4.47f,5.53f);
    const float Visit=Fade(11.26f,12.21f,14.58f,15.95f);
    const float Caption=First+Visit;
    const float Shade=FMath::Max(Title,Caption);
    if(Shade>.002f){
        for(int32 J=0;J<78;J++){
            const float V=(J+.5f)/78;
            const float Top=FMath::RoundToFloat(H*(.48f+.52f*J/78));
            DrawRect(Alpha(Navy,.87f*Shade*FMath::SmoothStep(.01f,.8f,V)),0,Top,W,
                FMath::RoundToFloat(H*(.48f+.52f*(J+1)/78))-Top);
        }
    }
    if(Caption>.002f){
        const bool Hand=First>0.f;
        const int32 Gen=Hand?A->WeaveGen:A->VisitGen;
        const bool Known=Hand?(Site.HasLink&&Gen>0):(Site.HasUse&&Gen>0);
        const float X=W*.083f,Y=H*.735f;
        DrawRect(Alpha(Gold,Caption),X,Y,37*K,1.5f*K);
        FString TitleLine=Known?FString::Printf(TEXT("GENERATION   %02d"),Gen):FString(TEXT("THE   FIRST   SHELTER"));
        if(Known&&!Hand&&A->bSecondGeneration)TitleLine+=TEXT("     /     CHILD OF ")+LumeName(A->WeaveHand,F.Seed).ToUpper();
        Label(TitleLine,X+51*K,Y-9*K,15,Alpha(Gold,Caption));
        FString Words=Hand?FString(TEXT("A frond catches on another.")):FString(TEXT("The shade remains."));
        if(Known)Words=Hand?LumeName(A->WeaveHand,F.Seed)+TEXT(" draws a frond across the shore."):
            LumeName(Site.Guest,F.Seed)+TEXT(" finds shelter by the fronds.");
        if(Known&&!Hand&&A->bSecondGeneration&&A->WeaveHand==Site.Maker)Words=LumeName(Site.Maker,F.Seed)+TEXT("'s frond now shelters ")+LumeName(Site.Guest,F.Seed)+TEXT(".");
        Label(Words,X,Y+16*K,34,Alpha(White,Caption));
    }
    if(Title>.002f){
        const float CX=.5f*W,CY=H*.739f;
        const float Width=FMath::Min(W*.47f,H*.84f)*(1.f+.045f*FMath::SmoothStep(16.2f,22.5f,T));
        Label(TEXT("P H A S E     I I I"),CX,CY-.092f*H,16,Alpha(Gold,Title),.5f);
        for(int32 D:{-1,1})DrawRect(Alpha(Gold,.73f*Title),CX+(D<0?-150:79)*K,CY-.092f*H+10*K,71*K,K);
        DrawWeaveTitle(Canvas,CX,CY,Width,Title,T);
        Label(FString(TEXT("The first shared shelter")),
             CX,CY+.069f*H,18,Alpha(White,Title),.5f);
    }
    if(T<4.f)Label(TEXT("ENTER   Skip"),W-28*K,H-38*K,15,Alpha(Gray,Fade(.5f,1.2f,3.1f,4.f)),1);
    if(A->bFreeze)Label(TEXT("PAUSED"),W*.5f,24*K,16,White,.5f);
    if(!A->bHelp&&!A->bMixOpen)return;
}