// Native Journey projector rows. The site test below is separate from
// simulated shade, which Tests/JourneyStudy verifies from guest receipts.
static FLumeFrame Grace()
{
    struct FStop
    {
        int Tick;
        uint32 Hash,Tide;
        double X,Y;
        int Site;
    };
    constexpr FStop Stops[]={
        {22017,908631804u,552554427u,1543.65613,529.027954,4},
        {22151,2490772682u,1359482424u,1561.43201,441.852448,4},
        {22152,1898250837u,3748457354u,1561.04333,441.181061,0},
        {22197,3848260511u,3799038565u,1541.38245,411.188263,0},
        {22198,1685277817u,66173584u,1540.97864,410.517883,3},
        {22270,1306306965u,3726853840u,1519.90198,375.748718,3}
    };
    auto Sea=World(71014,LL_RULE_WILD,4412);
    const auto High=Read(Sea);
    assert(High.Level==136&&High.Epoch==1);
    assert(ll_hash(Sea.data())==3092567147u&&ll_tide_hash(Sea.data())==3075095918u);
    FLumeFrame Frame;
    for(const auto& Stop:Stops)
    {
        ll_step(Sea.data(),Stop.Tick-ll_tick(Sea.data()));
        Frame=Read(Sea);
        assert(Frame.Epoch==2&&Frame.Level==120);
        assert(ll_hash(Sea.data())==Stop.Hash&&ll_tide_hash(Sea.data())==Stop.Tide);
        const auto* Visitor=Frame.Get(312);
        assert(Visitor&&Visitor->Birth==21331);
        const auto& P=Visitor->Position;
        assert(std::abs(P.X-10*Stop.X)<.002&&std::abs(P.Y-10*Stop.Y)<.002);
        const FVector XY(P.X,P.Y,0);
        assert(((XY-FVector(14637.804,3537.06787,0)).Size()<=960)==(Stop.Site==3));
        assert(((XY-FVector(15918.3997,5321.97144,0)).Size()<=960)==(Stop.Site==4));
    }
    assert(High.Height==Frame.Height);
#ifndef REFERENCE
    Inlet(High,Frame);
#endif
    return Frame;
}

#ifndef REFERENCE
static bool BedVisible(const FLumeFrame& Frame,const FLens& Lens,FVector Tip)
{
    for(int Step=1;Step<1000;++Step)
    {
        const FVector Sample=Tip+(Lens.Eye-Tip)*(Step*.001);
        if(Sample.Z<ShelfPoint(Frame,Sample.X,Sample.Y)+8.7*(136-Frame.Level))return false;
    }
    return true;
}

static void RegisterLips(const FLumeFrame& Frame,const FPatch& Ridges)
{
    auto Reload=Frame;
    Reload.Daylight=.115f;
    Reload.Time+=180.f;
    FPatch Stone,Plants,Lamps;
    Outcrops(Reload,Stone,Plants,Lamps);
    assert(Stone.P.Num()==Ridges.P.Num());
    const FVector Target(15400,4500,0);
    // Shelter side, near lip of the small inlet, opposite shoulder.
    const FVector Marks[]={{15000,3500,0},{15700,4300,0},{16400,3800,0}};
    for(FVector Mark:Marks)
    {
        int Index=-1;
        for(int I=12;I<Ridges.P.Num();I+=13)
        {
            const FVector Delta=Ridges.P[I]-Mark;
            if(std::hypot(Delta.X,Delta.Y)<84.)Index=I;
        }
        assert(Index>=0);
        const FVector Offset=Up*((136.f-Frame.Level)*8.7f);
        const FVector P=Ridges.P[Index]+Offset;
        assert(!BedVisible(Frame,FLens(Target,5900,10,0),P));
        for(const auto& Lens:{FLens(Target,6900,85,0),FLens(Target,5900,20,0),
                              FLens(Target,7600,85,140),FLens(Target,5900,20,140)})
        {
            assert(BedVisible(Frame,Lens,P));
            const auto Pixel=Lens.Pixel(P);
            assert(Pixel.X>96&&Pixel.Y>54&&Pixel.X<1824&&Pixel.Y<1026);
            assert((Pixel-Lens.Pixel(Stone.P[Index]+Offset)).Size()<.001);
            // A rotated lens must fail the same-location registration check.
            assert((Pixel-FLens(Target,5900,20,27).Pixel(P)).Size()>2.);
        }
        std::printf("lip %.2f %.2f %.2f cm drift <0.001 px, visible at 85/20 deg, blocked at 10\n",P.X,P.Y,P.Z);
    }
    const FVector Pool(16400,4200,0);
    assert(Frame.Bed(Pool.X,Pool.Y)<0);
    assert(!BedVisible(Frame,FLens(Target,5900,20,0),Pool));
    assert(BedVisible(Frame,FLens(Target,5900,20,140),Pool));
    // A level bed has no projecting lip, even with the same seed and date.
    std::fill(Reload.Height.begin(),Reload.Height.end(),uint8(147));
    Stone.Reset();
    Plants.Reset();
    Outcrops(Reload,Stone,Plants,Lamps);
    assert(Stone.P.IsEmpty()&&Plants.P.IsEmpty()&&Lamps.P.IsEmpty());
}
#endif

static void Terrain(const FLumeFrame& Frame,bool Showcase)
{
    FPatch Soil,Plants,Lamps;
    BuildBed(Frame,Soil);
    const int BedVertices=Soil.P.Num();
    assert(BedVertices==389*263);
    for(const FVector& P:Soil.P)
    {
        if(P.X<0||P.Y<0||P.X>Frame.Width||P.Y>Frame.Depth)continue;
        const double WorldZ=P.Z+8.7*(136-Frame.Level);
        assert(std::abs(WorldZ-Frame.Bed(P.X,P.Y))<.001);
    }
#ifndef REFERENCE
    FPatch Ridges;
    Outcrops(Frame,Ridges,Plants,Lamps);
    assert(Ridges.P.Num()>0&&Plants.P.Num()>0&&Lamps.P.IsEmpty());
    for(int I=0;I<Ridges.P.Num();++I)
    {
        const auto& P=Ridges.P[I];
        const double Distance=P.Z-ShelfPoint(Frame,P.X,P.Y);
        assert(Distance>=-5.&&Distance<=9.2);
        const int Corner=I%13;
        if(Corner<12&&Corner%2==0)assert(Distance<0.);
    }
    if(Frame.Seed==71014&&!Showcase)RegisterLips(Frame,Ridges);
    Plants.Reset();
    Outcrops(Frame,Soil,Plants,Lamps);
    for(int I=0;I<Ridges.P.Num();++I)assert((Ridges.P[I]-Soil.P[I+BedVertices]).Size()==0.);
#endif
    const int Flakes=(Soil.P.Num()-BedVertices)/13;
    Scree(Frame,Soil,Showcase);
    Grow(Frame,Plants,Lamps,Showcase);
    Validate(Soil);
    Validate(Plants);
    Validate(Lamps);
    const int Vertices=Soil.P.Num()+Plants.P.Num()+Lamps.P.Num();
    const int Triangles=(Soil.Tri.Num()+Plants.Tri.Num()+Lamps.Tri.Num())/3;
    std::printf("terrain %u showcase=%d static vertices=%d triangles=%d lip flakes=%d\n",
        Frame.Seed,Showcase,Vertices,Triangles,Flakes);
}
