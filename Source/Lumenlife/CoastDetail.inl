// Low scree follows the same split triangles as BuildBed. A crystal embedded
// in a steep bank should not float when the tide translates the shelf.
static float ShelfPoint(const FLumeFrame& F,double X,double Y)
{
    const double A=50.*FMath::FloorToDouble(X*.02),B=50.*FMath::FloorToDouble(Y*.02);
    const float U=float((X-A)*.02),V=float((Y-B)*.02);
    const float East=F.Elevation(A+50.,B),North=F.Elevation(A,B+50.);
    const float H=U+V<1.f ? (1.f-U-V)*F.Elevation(A,B)+U*East+V*North
        : (U+V-1.f)*F.Elevation(A+50.,B+50.)+(1.f-V)*East+(1.f-U)*North;
    return 8.7f*(H-136.f);
}

static FVector ShelfNormal(const FLumeFrame& F,const FVector& P)
{
    return FVector(ShelfPoint(F,P.X-13.,P.Y)-ShelfPoint(F,P.X+13.,P.Y),
                   ShelfPoint(F,P.X,P.Y-13.)-ShelfPoint(F,P.X,P.Y+13.),26.).GetSafeNormal();
}

// Fracture outlines run anticlockwise. The bevel catches a thin highlight
// along the scarp, with a darker recessed edge where the rock meets silt.
static void Basalt(FPatch& M,const FLumeFrame& F,const FVector& P,const FVector& Dir,
                   int32 Kind,float Scale,float Height,FLinearColor Dye,FRandomStream& Rng)
{
    static constexpr float Shapes[][6][2]={
        {{1,.17f},{.51f,.53f},{-.73f,.40f},{-1,-.28f},{-.62f,-.51f},{.89f,-.37f}},
        {{.96f,.28f},{.18f,.78f},{-.71f,.53f},{-.98f,-.32f},{-.16f,-.69f},{.51f,-.5f}},
        {{1,.06f},{.62f,.24f},{-.82f,.30f},{-1,-.15f},{-.64f,-.31f},{.79f,-.20f}}
    };
    const FVector Left(-Dir.Y,Dir.X,0),N=ShelfNormal(F,P);
    const int32 Start=M.P.Num();
    const float Taper=Rng.FRandRange(.64f,.89f);
    const float Slant=Rng.FRandRange(-.28f,.28f);
    FLinearColor Base=Dye*.36f;
    Base.A=.17f;Dye.A=.22f;
    const auto Add=[&](FVector V,double Rise,const FVector& Normal,FLinearColor C)
    {
        V.Z=ShelfPoint(F,V.X,V.Y)+Rise;
        M.V(V,Normal,C,FVector2D(V.X/320.,V.Y/320.));
    };
    for(int32 K=0;K<6;++K)
    {
        const auto& Corner=Shapes[Kind][K];
        const FVector Offset=(Dir*Corner[0]+Left*Corner[1])*(Scale*Rng.FRandRange(.88f,1.09f));
        const FVector Wall=Offset.GetSafeNormal();
        const FVector Top=(N+.38*Wall).GetSafeNormal();
        Add(P+Offset,-.42f*Height-1.f,(Wall+.17*N).GetSafeNormal(),Base);
        Add(P+Offset*Taper,Height*(.74f+Corner[0]*Slant),Top,Mix(Dye,Base,Rng.FRandRange(.05f,.39f)));
    }
    Add(P,Height,N,Dye);
    for(int32 K=0;K<6;++K)
    {
        const int32 A=Start+2*K,B=Start+2*((K+1)%6);
        M.Face(A,A+1,B); M.Face(B,A+1,B+1); M.Face(Start+12,B+1,A+1);
    }
}

static void Scree(const FLumeFrame& F,FPatch& M,bool Showcase)
{
    FRandomStream Rng(int32(F.Seed^0x665d259fu));
    // Scatter groups along a shared fault direction. Near-flat surfaces get
    // thin flakes, while the edges of steeper shelves expose thicker blocks.
    for(int32 K=0;K<(Showcase?5200:3650);++K)
    {
        const float X=Rng.FRandRange(155.f,FLumeFrame::Width-155.f);
        const float Y=Rng.FRandRange(155.f,FLumeFrame::Depth-155.f);
        const float H=F.Elevation(X,Y);
        const float Fault=Grain(X*.0023,Y*.0031);
        if(H<103.f||Fault<-.30f)continue;
        const float Dry=Fade(150.f,209.f,H);
        const FVector P(X,Y,0.);
        const FVector N=ShelfNormal(F,P);
        const float Cliff=Fade(.06f,.42f,1.f-float(N.Z));
        const float Angle=-.46f+.94f*Fault+Rng.FRandRange(-.31f,.31f);
        const FVector Line=Azimuth(Angle), Across(-Line.Y,Line.X,0);
        const float Scale=Rng.FRandRange(16.f,52.f)*(.84f+.29f*Cliff);
        FLinearColor Tone=Mix(FLinearColor(.042f,.039f,.069f),FLinearColor(.142f,.126f,.161f),Rng.FRand());
        if(F.bWild)Tone=Mix(Tone,FLinearColor(.27f,.108f,.071f),Dry*.69f);
        const int32 Chips=Rng.RandRange(2,5);
        for(int32 J=0;J<Chips;++J)
        {
            const float Along=Rng.FRandRange(-1.48f,1.48f);
            const float Cross=Rng.FRandRange(-.68f,.68f);
            const FVector At=J?P+Scale*(Line*Along+Across*Cross):P;
            const float Size=J?Scale*Rng.FRandRange(.13f,.47f):Scale;
            const float Rise=FMath::Min(4.7f+Cliff*4.9f,Size*(.122f+.105f*Cliff));
            const float Tint=Rng.FRandRange(.62f,1.32f);
            Basalt(M,F,At,Azimuth(Angle+Rng.FRandRange(-.21f,.21f)),(K+J)%3,Size,Rise,Tone*Tint,Rng);
        }
    }
}

// Leaves have a creased rib, a curved opposing face and a glancing edge.
// Rosettes start buried. Short growth hugs the slope on exposed banks.
static void Rosette(FPatch& Leaves,FPatch& Lanterns,FRandomStream& Rng,
                    const FVector& Root,const FVector& Ground,float Scale,float Heading,int32 Kind,bool Flower)
{
    const int32 Count=Kind==0?9:Kind==1?7:5;
    const FVector Drift=Azimuth(Heading)*Rng.FRandRange(.07f,.29f);
    const FVector Out=(Ground*.68+Up*.32).GetSafeNormal();
    const FLinearColor Base(.016f,.028f,.037f);
    const FLinearColor Rim=Kind==0?Mix(FLinearColor(.041f,.164f,.19f),FLinearColor(.34f,.43f,.23f),Rng.FRand())
         : Kind==1?Mix(FLinearColor(.052f,.226f,.245f),FLinearColor(.233f,.15f,.316f),Rng.FRand())
                  :Mix(FLinearColor(.018f,.13f,.139f),FLinearColor(.058f,.355f,.283f),Rng.FRand());
    for(int32 K=0;K<Count;++K)
    {
        const float Bud=K/float(Count-1);
        const FVector Radial=Azimuth(Heading+K*2.39996f);
        const FVector Side=FVector::CrossProduct(Out,Radial).GetSafeNormal();
        const FVector Forward=FVector::CrossProduct(Side,Out);
        const float Length=Scale*Rng.FRandRange(.74f,1.04f)*(1.f-.39f*Bud);
        const float Rise=Rng.FRandRange(.28f,.50f)+.49f*Bud;
        const float Creep=(Kind==1?.67f:.78f)*(1.f-.46f*Bud);
        const float Curl=Kind==0?.14f:Kind==1?.63f:.23f;
        const float Bend=Rng.FRandRange(-.23f,.23f);
        const float Breadth=Kind==0?.184f:Kind==1?.125f:.245f;
        static constexpr float Widths[3][5]={{.16f,.67f,.96f,.86f,.13f},{.12f,.64f,.92f,.62f,.035f},{.35f,.79f,.88f,.54f,.19f}};
        const FLinearColor Tip=Mix(Base,Rim,Rng.FRandRange(.55f,1.f));
        for(int32 J=0;J<=4;++J)
        {
            const float T=J*.25f;
            const float Width=Length*Breadth*Widths[Kind][J];
            const FVector P=Root+(Out*(T*(Rise+Curl*(1.f-T)))+Forward*(Creep*T*T)
                                    +Drift*(T*.35f)+Side*(Bend*T*T))*Length;
            const FVector V=Forward*(.11f+2.f*Creep*T)+Out*(Rise+Curl*(1.f-2.f*T));
            const FVector N=FVector::CrossProduct(V,Side).GetSafeNormal();
            const FVector Edge=Side*Width+N*(Bend*Width*T);
            const FLinearColor C=Mix(Base,Tip,.07f+.93f*T);
            const int32 I=Leaves.V(P-Edge,(N-.39*Side).GetSafeNormal(),C,FVector2D(0,T));
            Leaves.V(P+N*(Width*.38f),N,Mix(C,Rim,.18f*T),FVector2D(.5,T));
            Leaves.V(P+Edge,(N+.39*Side).GetSafeNormal(),C,FVector2D(1,T));
            if(J){Leaves.ReverseStrip(I-3,3);Leaves.ReverseStrip(I-2,3);}
        }
    }
    if(!Flower) return;
    const FLinearColor Tip=Mix(FLinearColor(.69f,.141f,.044f),FLinearColor(.96f,.51f,.132f),Rng.FRand());
    const FVector Stem=Up+Drift;
    const FVector Bud=Root+Stem*Scale;
    Leaves.Spore(Root+Stem*(Scale*.5f),FVector::CrossProduct(Up,Drift).GetSafeNormal(),Stem*(Scale*.54f),Scale*.015f,Rim);
    for(int32 K=0;K<6;++K)
    {
        const FVector D=Azimuth(K*Tau/6.f+Heading);
        Leaves.Spore(Bud+D*(Scale*.079f),FVector::CrossProduct(Up,D),
                     (D*.086f+Up*.057f)*Scale,.042f*Scale,Tip);
    }
    Lanterns.Spore(Bud+Up*(Scale*.027f),FVector::ForwardVector,Up*(.036f*Scale),Scale*.043f,
                   FLinearColor(.98f,.62f,.20f,.43f));
}

static void Grow(const FLumeFrame& F,FPatch& Leaves,FPatch& Lamps,bool Showcase)
{
    FRandomStream Rng(static_cast<int32>(F.Seed^0x49de182eu));
    for(int32 K=0;K<(Showcase?3550:2590);++K)
    {
        const float X=Rng.FRandRange(130.f,FLumeFrame::Width-130.f);
        const float Y=Rng.FRandRange(130.f,FLumeFrame::Depth-130.f);
        const float H=F.Elevation(X,Y);
        const float Patch=Grain(X*.0027,Y*.0027);
        if(H<118.f||Patch<-.19f)continue;
        const float Dry=Fade(149.f,190.f,H);
        const float Scale=Rng.FRandRange(29.f,83.f)*(1.f-.34f*Dry);
        const bool Flower=Rng.FRand()<.13f*(1.f-Dry);
        const int32 Count=Patch>.21f?4:2;
        const int32 Form=Flower?1:Dry>.52f?0:Patch>.18f?2:1;
        const float Angle=Rng.FRand()*Tau;
        for(int32 J=0;J<Count;++J)
        {
            const FVector Off=Azimuth(Angle+J*2.12f)*(Scale*.64f*FMath::Sqrt(float(J)));
            FVector Root=FVector(X,Y,0.)+Off;
            const FVector Ground=ShelfNormal(F,Root);
            if(Ground.Z<.59)continue;
            Root.Z=ShelfPoint(F,Root.X,Root.Y)-2.6;
            const float Size=Scale/(1.f+.61f*J);
            Rosette(Leaves,Lamps,Rng,Root,Ground,Size,Angle+J,J>1?2:Form,Flower&&J==0);
        }
    }
}

// Columns break up the abrupt transition from the open sea to distant
// ridges. Their basalt joints have a common dip within each isolated stack.
static void Stacks(FPatch& M)
{
    FRandomStream Rng(81048);
    constexpr int32 Sides=9,Rows=6;
    for(int32 I=0;I<74;++I)
    {
        const float Bearing=I*Tau/74.f+Rng.FRandRange(-.022f,.022f);
        if(Bearing>.123f&&Bearing<.725f)continue; // keep the arch and sun path open
        const FVector Radial=Azimuth(Bearing),Along=FVector::CrossProduct(Up,Radial);
        const FVector P=Centre+Radial*Rng.FRandRange(16600.f,23400.f);
        const float Size=Rng.FRandRange(360.f,1310.f);
        const float Dip=Rng.FRandRange(-.52f,.52f),Strike=Rng.FRand()*Tau;
        for(int32 J=0;J<8;++J)
        {
            const float R=Size*Rng.FRandRange(.22f,.58f);
            const float U=(J-3.5f)*.43f;
            const float H=Size*Rng.FRandRange(.58f,1.37f)*(1.f-.37f*FMath::Abs(U));
            const FVector Foot=P+Along*(U*Size)+Radial*Rng.FRandRange(-R,R);
            for(int32 K=0;K<Rows;++K)
            {
                static constexpr float Height[]={-.49f,.04f,.31f,.86f,1.f,1.06f};
                static constexpr float Span[]={1.46f,1.19f,.94f,.80f,.54f,.021f};
                for(int32 L=0;L<Sides;++L)
                {
                    const float A=Tau*(L%(Sides-1))/(Sides-1.f)+Strike;
                    const FVector D=Azimuth(A);
                    const float V=Grain(2.7*D.X+J,2.7*D.Y+I*.36);
                    const float Offset=Grain(.003*Foot.X+D.X,.004*Foot.Y+D.Y+.28*K);
                    const float T=Height[K];
                    const float Top=T*(1.f+.24f*Offset+.14f*V+.13f*float(D.Y));
                    const FVector Q=Foot+Along*(Dip*T*H)+D*(R*Span[K]*(1.f+.25f*V))+Up*(H*Top);
                    FLinearColor C=Mix(FLinearColor(.034f,.034f,.063f),FLinearColor(.126f,.155f,.226f),.48f*T+.42f*V+.29f);
                    C.A=.07f;
                    const int32 Id=M.V(Q,Up,C,FVector2D(A,T));
                    if(K&&L)M.Strip(Id-Sides-1,Sides);
                }
            }
            const int32 Crown=M.P.Num()-Sides;
            for(int32 L=1;L<Sides-2;++L)M.Face(Crown,Crown+L+1,Crown+L);
        }
    }
}
