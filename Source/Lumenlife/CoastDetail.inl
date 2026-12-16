// Low scree follows the same split triangles as BuildBed. A crystal embedded
// in a steep bank should not float when the tide translates the shelf.
static float ShelfPoint(const FLumeFrame& F,double X,double Y)
{
    const double A=50.*FMath::FloorToDouble(X*.02),B=50.*FMath::FloorToDouble(Y*.02);
    const float U=float((X-A)*.02),V=float((Y-B)*.02);
    const float East=F.Elevation(A+50.,B),North=F.Elevation(A,B+50.);
    const float H=U+V<1.f ? (1.f-U-V)*F.Elevation(A,B)+U*East+V*North
        : (U+V-1.f)*F.Elevation(A+50.,B+50.)+(1.f-V)*East+(1.f-U)*North;
    return 8.7f*(H-ShelfDatum);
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

// Short, fluted cups grow in colonies along the fractures. The mouth
// slopes into a dark centre. Each foot is buried in the actual bed triangle.
static void ReefCup(FPatch& M,const FLumeFrame& F,const FVector& Root,float Radius,
                    float Heading,FLinearColor Lip,FRandomStream& Rng)
{
    constexpr int32 Sides=7;
    const FVector N=ShelfNormal(F,Root);
    const FVector Side=FVector::CrossProduct(N,Azimuth(Heading)).GetSafeNormal();
    const FVector Along=FVector::CrossProduct(Side,N);
    const FVector Axis=(N+Along*Rng.FRandRange(-.33f,.33f)).GetSafeNormal();
    const float Height=Radius*Rng.FRandRange(.83f,1.62f);
    const FLinearColor Shade(.056f,.034f,.058f,.19f);
    const auto Add=[&](FVector P,FVector Normal,FLinearColor Dye)
    {
        return M.V(P,Normal,Dye,FVector2D(P.X/320.,P.Y/320.));
    };
    const int32 CentreIndex=Add(Root+Axis*(Height*.51f),Axis,Shade);
    for(int32 K=0;K<Sides;++K)
    {
        const float Angle=Tau*K/Sides;
        const FVector D=Along*FMath::Cos(Angle)+Side*FMath::Sin(Angle);
        const float Width=Radius*Rng.FRandRange(.86f,1.09f);
        const FVector Top=Root+Axis*(Height+Radius*.16f*FMath::Sin(3.f*Angle));
        FVector Foot=Root+D*(Width*.65f);
        Foot.Z=ShelfPoint(F,Foot.X,Foot.Y)-1.5;
        Add(Foot,D,Shade);
        Add(Top+D*Width,(D+.62*N).GetSafeNormal(),Mix(Shade,Lip,K%2?.67f:.91f));
        Add(Top+D*(Width*.68f),(.84*N-D*.37).GetSafeNormal(),Lip);
    }
    for(int32 K=0;K<Sides;++K)
    {
        const int32 A=CentreIndex+1+3*K;
        const int32 B=CentreIndex+1+3*((K+1)%Sides);
        M.ReverseStrip(A,B-A);
        M.ReverseStrip(A+1,B-A);
        M.Face(CentreIndex,B+2,A+2);
    }
}

static void Scree(const FLumeFrame& F,FPatch& M,bool Showcase)
{
    FRandomStream Sites(int32(F.Seed^0x665d259fu));
    // Keep site selection independent of the detail at each fracture.
    for(int32 K=0;K<(Showcase?5490:3520);++K)
    {
        const float X=Sites.FRandRange(155.f,FLumeFrame::Width-155.f);
        const float Y=Sites.FRandRange(155.f,FLumeFrame::Depth-155.f);
        const float H=F.Elevation(X,Y);
        const float Fault=Grain(X*.0023,Y*.0031);
        if(H<103.f||Fault<-.30f)continue;
        FRandomStream Rng(int32(F.Seed^(uint32(K)*0x85ebca6bu)));
        const float Dry=Fade(150.f,209.f,H);
        const FVector P(X,Y,0.);
        const FVector N=ShelfNormal(F,P);
        const float Cliff=Fade(.06f,.42f,1.f-float(N.Z));
        const float Angle=-.46f+.94f*Fault+Rng.FRandRange(-.31f,.31f);
        const FVector Line=Azimuth(Angle), Across(-Line.Y,Line.X,0);
        const float Scale=Rng.FRandRange(19.f,64.f)*(.84f+.29f*Cliff);
        FLinearColor Tone=Mix(FLinearColor(.045f,.055f,.085f),FLinearColor(.203f,.18f,.187f),Rng.FRand());
        if(F.bWild)Tone=Mix(Tone,FLinearColor(.27f,.108f,.071f),Dry*.69f);

        // One broken slab, a partly exposed sister slab and a tapering
        // spray of loose chips beyond their shared edge.
        const float Edge=Rng.FRand()<.5f?-1.f:1.f;
        const int32 Chips=Rng.RandRange(3,7);
        for(int32 J=0;J<Chips;++J)
        {
            const float Along=J<2?Rng.FRandRange(-.34f,.34f):Rng.FRandRange(-1.24f,1.24f);
            const float Cross=Edge*(J<2?.42f:Rng.FRandRange(.56f,1.31f));
            const FVector At=J?P+Scale*(Line*Along+Across*Cross):P;
            const float Size=Scale*(J==0?1.f:J==1?Rng.FRandRange(.44f,.79f):Rng.FRandRange(.085f,.34f));
            const float Rise=FMath::Min(5.8f+Cliff*3.3f,Size*(.16f+.13f*Cliff+.06f*J));
            const float Tint=Rng.FRandRange(.76f,1.35f);
            const float Skew=Rng.FRandRange(-.16f,.16f)*(1.f+.75f*J);
            Basalt(M,F,At,Azimuth(Angle+Skew),(K+J)%3,Size,Rise,Tone*Tint,Rng);
        }
        if(H<118.f||H>164.f||N.Z<.78||Rng.FRand()>.14f)continue;
        const int32 Cups=Rng.RandRange(3,6);
        const float Radius=Rng.FRandRange(5.f,10.f);
        const FLinearColor Lip=Mix(FLinearColor(.47f,.17f,.119f,.25f),FLinearColor(.43f,.34f,.27f,.25f),Rng.FRand());
        for(int32 J=0;J<Cups;++J)
        {
            const float A=Angle+2.4f*J;
            FVector Root=P-Across*(Scale*.47f*Edge)+Azimuth(A)*(1.2f*Radius*FMath::Sqrt(float(J)));
            Root.Z=ShelfPoint(F,Root.X,Root.Y);
            if(ShelfNormal(F,Root).Z>.72)ReefCup(M,F,Root,Radius/(1.f+.19f*J),A,Lip,Rng);
        }
    }
}

enum EShoreLeaf { CupLeaf, FanLeaf, PaddleLeaf, ShootLeaf };

// A neighbourhood shares its pigments. Raised ridges carry plum and
// apricot, while most of the pools grade from peacock blue into sea glass.
static FLinearColor LeafDye(const FVector& Root,EShoreLeaf Kind)
{
    const float Band=Fade(-.32f,.32f,Grain(Root.X*.0017+31.,Root.Y*.0022));
    if(Kind==CupLeaf)return Mix(FLinearColor(.274f,.103f,.207f),FLinearColor(.57f,.275f,.143f),Band);
    if(Kind==FanLeaf)return Mix(FLinearColor(.222f,.15f,.411f),FLinearColor(.069f,.387f,.328f),Band);
    return Mix(FLinearColor(.044f,.245f,.267f),FLinearColor(.225f,.473f,.304f),Band);
}

// Mature leaves have a folded midrib and a twisting blade. Lower offsets
// share the same tissue UVs but use a single strip across the blade.
static void Rosette(FPatch& Leaves,FPatch& Lanterns,FRandomStream& Rng,
                    const FVector& Root,const FVector& Ground,float Scale,float Heading,EShoreLeaf Kind,bool Flower)
{
    const bool Small=Kind==ShootLeaf;
    const int32 Count=Small?Rng.RandRange(3,5):Rng.RandRange(5,8);
    const FVector Drift=Azimuth(Heading)*Rng.FRandRange(.07f,.29f);
    const FVector Out=(Ground*.75+Up*.25).GetSafeNormal();
    const FLinearColor Base(.022f,.043f,.061f);
    const FLinearColor Rim=LeafDye(Root,Kind);
    const FLinearColor EdgeDye=Mix(Rim,FLinearColor(.69f,.427f,.25f),Kind==CupLeaf?.58f:.17f);
    // Profiles from root to tip for cups, fans, paddles and short shoots.
    static constexpr float Widths[][6]={
        {.09f,.41f,.79f,1.f,.81f,.28f},
        {.14f,.81f,.93f,.64f,.31f,.032f},
        {.11f,.31f,.69f,.89f,1.f,.42f},
        {.16f,.73f,.92f,.70f,.42f,.044f}
    };
    for(int32 K=0;K<Count;++K)
    {
        const float Bud=K/float(Count-1);
        const float Spread=2.f*Bud-1.f;
        const float Angle=Kind==FanLeaf?Spread*1.36f:K*2.39996f;
        const FVector Radial=Azimuth(Heading+Angle+Rng.FRandRange(-.21f,.21f));
        const FVector Side=FVector::CrossProduct(Out,Radial).GetSafeNormal();
        const FVector Forward=FVector::CrossProduct(Side,Out);
        const float Length=Scale*Rng.FRandRange(.77f,1.13f)*(Kind==FanLeaf?1.f-.24f*Spread*Spread:1.f-.37f*Bud);
        const float Rise=Kind==FanLeaf?.82f-.36f*Spread*Spread:Rng.FRandRange(.21f,.43f)+.64f*Bud;
        const float Creep=Kind==FanLeaf?.31f+.49f*FMath::Abs(Spread):.92f-.63f*Bud;
        const float Curl=Kind==CupLeaf?-.13f:Kind==FanLeaf?.61f:Small?.37f:.27f;
        const float Bend=Rng.FRandRange(-.33f,.33f);
        const float Breadth=Kind==CupLeaf?.237f:Kind==FanLeaf?.106f:Small?.112f:.197f;
        const float Twist=Rng.FRandRange(-.88f,.88f);
        const FLinearColor Tip=Mix(Base,Rim,Rng.FRandRange(.69f,1.f));
        const FVector Sweep=Forward*Creep+Side*Bend;
        for(int32 J=0;J<=5;++J)
        {
            // Three segments suffice for the short, uncreased shoots.
            if(Small&&(J==1||J==3))continue;
            const float T=J*.2f;
            const float Width=Length*Breadth*Widths[Kind][J];
            const FVector P=Root+(Out*(T*(Rise+Curl*(1.f-T)))+Sweep*T*T+Drift*(T*.46f))*Length;
            const FVector V=Sweep*(2.f*T)+Out*(Rise+Curl*(1.f-2.f*T))+Drift*.46;
            const FVector Across=(Side+FVector::CrossProduct(V,Side).GetSafeNormal()*(Twist*T)).GetSafeNormal();
            const FVector N=FVector::CrossProduct(V,Across).GetSafeNormal();
            const FVector Edge=Across*Width;
            const FLinearColor C=Mix(Base,Tip,.11f+.89f*T);
            const FLinearColor Margin=Mix(C,EdgeDye,T*T*.58f);
            const int32 I=Leaves.V(P-Edge,(N-.36*Across).GetSafeNormal(),Margin,FVector2D(0,T));
            if(!Small)Leaves.V(P+N*(Width*.35f),N,Mix(C,Rim,.23f*T),FVector2D(.5,T));
            Leaves.V(P+Edge,(N+.36*Across).GetSafeNormal(),Margin,FVector2D(1,T));
            if(!J)continue;
            if(Small)Leaves.ReverseStrip(I-2,2);
            else
            {
                Leaves.ReverseStrip(I-3,3);
                Leaves.ReverseStrip(I-2,3);
            }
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

// A sparse set of natural points, chosen once per terrain. Keep the same
// outlines in Showcase and normal play, including across a tide change.
static void Outcrops(const FLumeFrame& F,FPatch& Stone,FPatch& Leaves,FPatch& Lamps)
{
    constexpr int32 Columns=181;
    constexpr int32 Rows=118;
    constexpr int32 Span=3;
    constexpr int32 Margin=2*Span;
    const auto& Bed=F.Height;
    const auto Relief=[&](int32 I)
    {
        if(Bed[I]<124||Bed[I]>194)return 0;
        const int32 West=Bed[I-Span];
        const int32 East=Bed[I+Span];
        const int32 South=Bed[I-Span*Columns];
        const int32 North=Bed[I+Span*Columns];
        if(FMath::Square(West-East)+FMath::Square(South-North)<=16)return 0;
        return 4*Bed[I]-West-East-South-North;
    };
    const auto Prominent=[&](int32 I,int32 Score)
    {
        for(int32 Row=-Span;Row<=Span;++Row)
        for(int32 Col=-Span;Col<=Span;++Col)
        {
            const int32 Other=I+Row*Columns+Col;
            const int32 Nearby=Relief(Other);
            if(Nearby>Score||(Nearby==Score&&Other<I))return false;
        }
        return true;
    };
    for(int32 Row=Margin;Row<Rows-Margin;++Row)
    for(int32 Col=Margin;Col<Columns-Margin;++Col)
    {
        const int32 I=Row*Columns+Col;
        const int32 Score=Relief(I);
        if(Score<26||!Prominent(I,Score))continue;
        const FVector Root(100.*Col,100.*Row,0.);
        const FVector Fall=FVector(Bed[I-Span]-Bed[I+Span],Bed[I-Span*Columns]-Bed[I+Span*Columns],0.).GetSafeNormal();
        const FVector Along(-Fall.Y,Fall.X,0.);
        FRandomStream Rng(int32(F.Seed^(uint32(I)*0x9e3779b9u)));
        const float Exposure=Fade(26.f,69.f,float(Score));
        const FLinearColor Dye=Mix(FLinearColor(.25f,.206f,.164f),FLinearColor(.36f,.166f,.076f),Exposure);
        // Overlapping flakes follow the contour. Even the broadest flake
        // hugs the bed, with less than ten centimetres of vertical relief.
        const int32 Count=Rng.RandRange(2,4);
        for(int32 K=0;K<Count;++K)
        {
            const FVector Point=Root+Along*Rng.FRandRange(-72.f,72.f)+Fall*(31.f*K);
            const FVector Axis=(Along+Fall*Rng.FRandRange(-.3f,.3f)).GetSafeNormal();
            const float Scale=Rng.FRandRange(70.f,114.f)/(1.f+.24f*K);
            Basalt(Stone,F,Point,Axis,2,Scale,5.f+4.f*Exposure,Dye,Rng);
        }
        // Leave some points bare. A tuft at the back of the others can
        // break the skyline without tracing a line of flowers at the rim.
        if(Rng.FRand()<.38f)continue;
        FVector Tuft=Root-Fall*48.+Along*Rng.FRandRange(-65.f,65.f);
        Tuft.Z=ShelfPoint(F,Tuft.X,Tuft.Y)-2.6;
        const FVector Normal=ShelfNormal(F,Tuft);
        if(Normal.Z<.61)continue;
        const float Size=Rng.FRandRange(67.f,94.f)+26.f*Exposure;
        Rosette(Leaves,Lamps,Rng,Tuft,Normal,Size,Rng.FRand()*Tau,Exposure>.5f?CupLeaf:PaddleLeaf,false);
    }
}

static void Grow(const FLumeFrame& F,FPatch& Leaves,FPatch& Lamps,bool Showcase)
{
    FRandomStream Sites(static_cast<int32>(F.Seed^0x49de182eu));
    for(int32 K=0;K<(Showcase?3770:2600);++K)
    {
        const float X=Sites.FRandRange(150.f,FLumeFrame::Width-150.f);
        const float Y=Sites.FRandRange(150.f,FLumeFrame::Depth-150.f);
        const float H=F.Elevation(X,Y);
        const float Patch=Grain(X*.0027,Y*.0027);
        if(H<118.f||Patch<-.19f)continue;
        FRandomStream Rng(int32(F.Seed^(uint32(K)*0xc2b2ae35u)));
        const float Dry=Fade(149.f,190.f,H);
        const float Scale=Rng.FRandRange(45.f,94.f)*(1.f-.21f*Dry);
        const bool Flower=Rng.FRand()<.061f*(1.f-Dry);
        const int32 Count=Patch>.19f?Rng.RandRange(4,6):Rng.RandRange(2,4);
        const EShoreLeaf Form=Flower?FanLeaf:Dry>.49f?CupLeaf:Patch>.11f?PaddleLeaf:FanLeaf;
        const float Angle=Rng.FRand()*Tau;
        const FVector Line=Azimuth(Angle);
        const FVector Across(-Line.Y,Line.X,0.);
        // Offsets run in a crooked seam with taller growth at one end.
        // Anchor each root separately, even under the outermost leaves.
        for(int32 J=0;J<Count;++J)
        {
            const float Along=J==0?0.f:Rng.FRandRange(.32f,.69f)+.21f*(J-1);
            const float Cross=J==0?0.f:Rng.FRandRange(.12f,.56f)*(J%2?1.f:-1.f);
            FVector Root=FVector(X,Y,0.)+(Line*Along+Across*Cross)*Scale;
            const FVector Ground=ShelfNormal(F,Root);
            if(Ground.Z<.59)continue;
            Root.Z=ShelfPoint(F,Root.X,Root.Y)-2.6;
            const float Size=J==0?Scale:Scale*Rng.FRandRange(.65f,1.04f)/(1.f+.27f*J);
            const EShoreLeaf Kind=J==0?Form:J==1&&Patch>.11f?FanLeaf:ShootLeaf;
            const float Heading=Angle+Rng.FRandRange(-.76f,.76f);
            Rosette(Leaves,Lamps,Rng,Root,Ground,Size,Heading,Kind,Flower&&J==0);
        }
    }
}

// The exposed edge holds a thin blue-black film. Rebuild only when the
// integer tide changes. Keep the stone, its scree and its shadows static.
struct FWetBank
{
    struct FSample
    {
        float Height;
        float DryAt;
    };
    TArray<FSample> Samples;
    FPatch Film;
    TArray<FVector2D> Tissue;

    void Cache(const FPatch& Soil)
    {
        Samples.SetNumUninitialized(ShelfRows*ShelfColumns);
        for(int32 I=0;I<Samples.Num();++I)
        {
            // Sheltered, porous faces stay damp farther up the bank.
            const float Retention=Soil.Colours[I].A*float(Soil.N[I].Z);
            Samples[I]={float(Soil.P[I].Z),32.f+54.f*Retention};
        }
    }

    void Build(int32 Level)
    {
        Film.Reset();
        Tissue.Reset();
        if(Level>=256)return;
        const float Datum=(Level-ShelfDatum)*8.7f;
        int32 Indices[2][ShelfColumns];
        float Opacity[2][ShelfColumns];
        const auto Vertex=[&](int32 Row,int32 Col)
        {
            int32& Index=Indices[Row%2][Col];
            if(Index>=0)return Index;
            const FSample& Sample=Samples[Row*ShelfColumns+Col];
            const float Height=Sample.Height-Datum;
            const FVector Point(ShelfCoordinate(Col),ShelfCoordinate(Row),Height+.36f);
            Index=Film.V(Point,Up,FLinearColor(.009f,.029f,.039f,Opacity[Row%2][Col]),FVector2D(.5,.5));
            // Glass8 UV1.x=4 selects the existing soft contact material.
            Tissue.Emplace(4.,0.);
            return Index;
        };
        for(int32 Row=0;Row<ShelfRows;++Row)
        {
            const int32 Current=Row%2;
            const int32 Previous=1-Current;
            for(int32 Col=0;Col<ShelfColumns;++Col)
            {
                const FSample& Sample=Samples[Row*ShelfColumns+Col];
                const float Height=Sample.Height-Datum;
                float Alpha=0.f;
                if(Height>-16.f&&Height<Sample.DryAt)
                    Alpha=.39f*Fade(-16.f,-2.f,Height)*(1.f-Fade(6.f,Sample.DryAt,Height));
                Opacity[Current][Col]=Alpha<1.f/255.f?0.f:Alpha;
                Indices[Current][Col]=-1;
            }
            if(!Row)continue;
            for(int32 Col=1;Col<ShelfColumns;++Col)
            {
                // A triangle fades to nothing if all three corners are dry
                // or submerged. Only the shared diagonal needs both sides.
                const bool Diagonal=Opacity[Previous][Col]>0.f||Opacity[Current][Col-1]>0.f;
                const bool Lower=Diagonal||Opacity[Previous][Col-1]>0.f;
                const bool Upper=Diagonal||Opacity[Current][Col]>0.f;
                if(!Lower&&!Upper)continue;
                const int32 SE=Vertex(Row-1,Col);
                const int32 NW=Vertex(Row,Col-1);
                if(Lower)Film.Face(Vertex(Row-1,Col-1),NW,SE);
                if(Upper)Film.Face(SE,NW,Vertex(Row,Col));
            }
        }
    }

    void Draw(UProceduralMeshComponent* Mesh,int32 Level)
    {
        Build(Level);
        if(Film.Tri.IsEmpty())
        {
            if(Mesh->GetNumSections())Mesh->ClearAllMeshSections();
            return;
        }
        // Equal counts at two levels do not imply the same triangle list.
        const TArray<FVector2D> Empty;
        Mesh->CreateMeshSection_LinearColor(0,Film.P,Film.Tri,Film.N,Film.UV,Tissue,Empty,Empty,
            Film.Colours,Film.Tangents,false,false);
    }
};

// Broken, low ledges sit in front of the more distant watershed. A tilted
// shelf falls away at its seaward edge and breaks into small terraces.
static void Ledge(FPatch& M,const FVector& Origin,const FVector& Along,
                  float HalfLength,float Width,float Height)
{
    constexpr int32 Rows=13,Columns=23;
    const FVector Across(-Along.Y,Along.X,0.);
    for(int32 I=0;I<Columns;++I)
    for(int32 J=0;J<Rows;++J)
    {
        const float U=2.f*I/(Columns-1.f)-1.f,V=2.f*J/(Rows-1.f)-1.f;
        FVector P=Origin+Along*(U*HalfLength)+Across*(V*Width);
        const float Fault=Grain(P.X*.00083,P.Y*.0013);
        const float Break=Grain(P.X*.0034,P.Y*.0037);
        const float Cut=FMath::Abs(Grain(P.X*.0016,P.Y*.0024));
        const float Edge=U*U+V*V+.17f*Fault;
        const float Mass=(1.f-Fade(.19f,.82f,Edge))*(.91f+.29f*Fault+.14f*Break-.24f*Cut-.27f*V);
        const float Bench=Mass+.028f*FMath::Sin(Mass*22.f+U*3.f);
        P.Z=Height*(Bench-.17f);
        FLinearColor C=Mix(FLinearColor(.055f,.06f,.091f),FLinearColor(.187f,.218f,.257f),
                           .36f+.28f*Mass+.23f*Fault+.22f*Break);
        C.A=.07f;
        const int32 Id=M.V(P,Up,C,FVector2D(U,V));
        if(I&&J)M.ReverseStrip(Id-Rows-1,Rows);
    }
}

static void Reefs(FPatch& M)
{
    FRandomStream Rng(81048);
    for(int32 I=0;I<38;++I)
    {
        const float Bearing=Rng.FRand()*Tau;
        if(Bearing>.115f&&Bearing<.764f)continue;
        const FVector P=Centre+Azimuth(Bearing)*Rng.FRandRange(17700.f,24600.f);
        const float Size=Rng.FRandRange(1240.f,3690.f);
        const float Width=Size*Rng.FRandRange(.31f,.64f);
        const float Height=Size*Rng.FRandRange(.096f,.269f);
        Ledge(M,P,Azimuth(Bearing+1.57f+Rng.FRandRange(-.59f,.59f)),Size,Width,Height);
    }
}
