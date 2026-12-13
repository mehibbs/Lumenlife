// Film highlights touch the same displaced triangles as the main ocean.
// A phase is read from the viewed time, so seeking never respawns a splash.
static void Swash(FPatch& M,const FSurface& Sea,const FLumeFrame& F,const FLumeBody& B,
                  TConstArrayView<FVector4> Pads,bool Showcase)
{
    M.Reset();
    const float R=B.Radius;
    if(R<=0.f)return;
    const float Wet=Unit(1.f-B.Ground);
    const float Speed=Fade(32.f,570.f,float(B.Velocity.Size()));
    const FVector Heading=Azimuth(B.Angle),Side(-Heading.Y,Heading.X,0.);
    const float Power=.65f+.35f*F.Daylight;
    const int32 Segments=Showcase?32:20;
    const auto Band=[&](int32 K,FVector P,const FVector& Axis,float Width,float Bright)
    {
        const float Z=Sea.At(P.X,P.Y);
        const float A=Power*Bright*Fade(.25f,6.f,Z-F.Bed(P.X,P.Y));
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
        if(J<0||J+1>=B.TrailCount)return B.Position;
        const FVector2D Q=FMath::Lerp(B.Trail[J],B.Trail[J+1],double(Steps-J));
        return FVector(Q.X,Q.Y,0.);
    };
    if(Wet>.001f)
    {
        for(int32 Half=0;Half<2;++Half)
        {
            const float Sign=Half?1.f:-1.f;
            for(int32 K=0;K<=Segments;++K)
            {
                const float T=K/float(Segments);
                const float Steps=T*7.f-Fraction;
                const float Blend=Fade(0.f,1.f,Steps)*(1.f-Fade(B.TrailCount-2.f,B.TrailCount-1.f,Steps));
                FVector CentreLine=B.Position-Heading*(Speed*R*1.9f*T);
                const FVector Past=History(Steps);
                CentreLine+=(Past-CentreLine).GetClampedToMaxSize(R*1.45f)*Blend;
                const FVector Outward=Side*Sign;
                const float Phase=Tau*(T*2.15f-.87f*F.Time)+1.47f*Half;
                const float Span=.57f+.86f*T+.045f*FMath::Sin(Phase);
                const FVector P=CentreLine+Outward*(Span*R)+Heading*((.68f-1.1f*T)*R);
                const float A=Wet*(.063f+.19f*Speed)*Fade(0.f,.13f,T)*(1.f-Fade(.25f,1.f,T));
                Band(K,P,Outward,R*(.035f+.05f*T),A*(.71f+.29f*FMath::Sin(Phase*2.f)));
            }
            // Short-lived, backlit droplets from the two wet shoulders.
            for(int32 K=0;K<11;++K)
            {
                const float U=FMath::Frac(F.Time*(2.73f+.045f*K)+.611f*K+.31f*Half);
                const float Lift=U*(1.f-U)*4.f;
                FVector P=B.Position+Side*(Sign*R*(.64f+.48f*U+.06f*FMath::Sin(K*13.f)))
                         +Heading*(R*(.39f-.96f*U+.063f*FMath::Cos(K*7.f)));
                const float Z=Sea.At(P.X,P.Y);
                const float A=Speed*Wet*Lift*Fade(1.f,12.f,Z-F.Bed(P.X,P.Y));
                P.Z=Z+Lift*R*Speed*(.105f+.009f*K);
                M.Spore(P,Side,Up*(.013f*R),.009f*R,FLinearColor(.49f,.79f,.99f,.33f*A*Power));
            }
        }
    }
    for(const FVector4& Pad:Pads)
    {
        const float Z=Sea.At(Pad.X,Pad.Y);
        const float Weight=Unit(float(Pad.W)/R);
        const float Water=Fade(.25f,4.f,Z-F.Bed(Pad.X,Pad.Y));
        const float Contact=Weight*Water*(1.f-Fade(.018f,.105f,float(Pad.Z-Z)/R));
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
