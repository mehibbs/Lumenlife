// Film highlights touch the same displaced triangles as the main ocean.
// A phase is read from the viewed time, so seeking never respawns a splash.
static void Swash(FPatch& M,const FSurface& Sea,const FLumeFrame& F,const FLumeBody& B,
                  TConstArrayView<FVector4> Pads,bool Showcase)
{
    M.Reset();
    const float R=B.Radius;
    if(R<=0.f)return;
    const float Wet=Unit(1.f-B.Ground);
    const FVector Motion(B.Velocity.X,B.Velocity.Y,0.);
    const float Speed=Fade(8.f,340.f,float(Motion.Size()));
    if(Wet<=.001f||Speed<=0.f)return;
    const FVector Heading=Motion.GetSafeNormal();
    const FVector Side(-Heading.Y,Heading.X,0.);
    const float Power=.44f+.56f*F.Daylight;
    const int32 Segments=Showcase?32:20;
    const auto Band=[&](int32 K,FVector P,const FVector& Axis,float Width,float Bright)
    {
        const float Z=Sea.At(P.X,P.Y);
        const float A=Power*Bright*Fade(.25f,6.f,FMath::Min(0.f,Z)-F.Bed(P.X,P.Y));
        const int32 Start=M.P.Num();
        for(int32 I=-1;I<=1;++I)
        {
            FVector V=P+Axis*(Width*I);
            V.Z=Sea.At(V.X,V.Y)+.63f;
            M.V(V,Up,FLinearColor(.50f,.80f,.93f,I?0.f:A));
        }
        if(K){M.Strip(Start-3,3);M.Strip(Start-2,3);}
    };
    // Follow the logged 8 Hz course rather than projecting a straight trail
    // from the current heading. Stop at a birth or a gap in the observation.
    const float Fraction=FMath::Frac(F.Time*8.f);
    const auto History=[&](float Steps)
    {
        const int32 J=FMath::FloorToInt(Steps);
        if(J+1>=B.TrailCount)
        {
            const FVector2D& Last=B.Trail[B.TrailCount-1];
            return FVector(Last.X,Last.Y,0.);
        }
        const FVector2D Q=FMath::Lerp(B.Trail[J],B.Trail[J+1],double(Steps-J));
        return FVector(Q.X,Q.Y,0.);
    };
    if(B.TrailCount>=2)
    {
        for(int32 Half=0;Half<2;++Half)
        {
            const float Sign=Half?1.f:-1.f;
            for(int32 K=0;K<=Segments;++K)
            {
                const float T=K/float(Segments);
                const float Steps=T*7.f-Fraction;
                const float Recorded=1.f-Fade(B.TrailCount-2.f,B.TrailCount-1.f,Steps);
                const FVector CentreLine=Steps<0.f?
                    FMath::Lerp(B.Position,History(0.f),double(T*7.f/Fraction)):History(Steps);
                const FVector Outward=Side*Sign;
                const float Phase=Tau*(T*2.15f-.87f*F.Time)+1.47f*Half;
                const float Span=.74f+.82f*T+.036f*FMath::Sin(Phase);
                const FVector P=CentreLine+Outward*(Span*R)-Heading*(.39f*T*R);
                const float A=Wet*Speed*Recorded*Fade(0.f,.13f,T)*(1.f-Fade(.25f,1.f,T));
                Band(K,P,Outward,R*(.034f+.052f*T),A*(.14f+.062f*FMath::Sin(Phase*2.f)));
            }
            // Short-lived, backlit droplets from the two wet shoulders.
            const int32 Drops=Showcase?11:7;
            for(int32 K=0;K<Drops;++K)
            {
                const float U=FMath::Frac(F.Time*(2.73f+.045f*K)+.611f*K+.31f*Half);
                const float Lift=U*(1.f-U)*4.f;
                FVector P=B.Position+Side*(Sign*R*(.64f+.48f*U+.06f*FMath::Sin(K*13.f)))
                         +Heading*(R*(.39f-.96f*U+.063f*FMath::Cos(K*7.f)));
                const float Z=Sea.At(P.X,P.Y);
                const float BedHeight=F.Bed(P.X,P.Y);
                const float A=Speed*Wet*Lift*Fade(1.f,12.f,FMath::Min(0.f,Z)-BedHeight);
                P.Z=Z+Lift*R*Speed*(.105f+.009f*K);
                const FVector Axis=Up*(1.f-2.f*U)-Heading*.63f;
                M.Spore(P,Side,Axis*(.015f*R),.008f*R,FLinearColor(.49f,.79f,.99f,.24f*A*Power));
            }
        }
    }
    for(const FVector4& Pad:Pads)
    {
        const float Z=Sea.At(Pad.X,Pad.Y);
        const float Weight=Unit(float(Pad.W)/R);
        const float Water=Fade(.25f,4.f,FMath::Min(0.f,Z)-F.Bed(Pad.X,Pad.Y));
        const float Contact=Weight*Water*Speed*(1.f-Fade(.018f,.105f,float(Pad.Z-Z)/R));
        if(Contact<.007f)continue;
        for(int32 K=0;K<=Segments;++K)
        {
            const float Angle=K*Tau/Segments;
            const float Pulse=FMath::Sin(2.f*Angle+F.Time*5.3f);
            const FVector Axis=Azimuth(Angle);
            const FVector P=FVector(Pad.X,Pad.Y,0)+Axis*(R*(.184f+.067f*Weight+.012f*Pulse));
            Band(K,P,Axis,R*.031f,Contact*(.195f+.087f*Pulse));
        }
    }
}
