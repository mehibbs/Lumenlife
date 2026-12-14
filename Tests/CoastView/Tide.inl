#ifndef REFERENCE
static void Film(const FLumeFrame& Frame,FWetBank& Bank,UProceduralMeshComponent& Mesh)
{
    Bank.Draw(&Mesh,Frame.Level);
    const auto& Wet=Bank.Film;
    Validate(Wet);
    assert(Bank.Tissue.Num()==Wet.P.Num());
    assert(Mesh.GetNumSections()==int(!Wet.P.IsEmpty()));
    int Active=0;
    for(int I=0;I<Wet.P.Num();++I)
    {
        const FVector& P=Wet.P[I];
        const double Z=8.7*(Shelf(Frame,float(P.X),float(P.Y))-Frame.Level);
        assert(std::abs(P.Z-Z-.36)<.001);
        assert(Bank.Tissue[I].X==4&&Wet.UV[I].X==.5&&Wet.UV[I].Y==.5);
        const float Alpha=Wet.Colours[I].A;
        assert(Alpha>=0.f&&Alpha<=.39f);
        if(Alpha>0.f)
        {
            assert(Z>=-16.&&Z<=66.);
            ++Active;
        }
    }
    for(int I=0;I<Wet.Tri.Num();I+=3)
    {
        const float Opacity=Wet.Colours[Wet.Tri[I]].A+Wet.Colours[Wet.Tri[I+1]].A+Wet.Colours[Wet.Tri[I+2]].A;
        assert(Opacity>0.f);
        const auto& A=Wet.P[Wet.Tri[I]];
        const auto B=Wet.P[Wet.Tri[I+1]]-A;
        const auto C=Wet.P[Wet.Tri[I+2]]-A;
        assert(FVector::CrossProduct(B,C).Z==-2500.);
    }
    std::printf("bank %u level=%d wet=%d vertices=%d triangles=%d\n",
        Frame.Seed,Frame.Level,Active,Wet.P.Num(),Wet.Tri.Num()/3);
    if(Frame.Level==256)assert(Active==0&&Wet.P.IsEmpty());
    else assert(Active>0&&Wet.P.Num()<18000);
}
// In 71014 a sheltered lip dries as a smaller pool separates from the
// bay. Compare two real levels without changing the cached height field.
static void Inlet(const FLumeFrame& High,const FLumeFrame& Low)
{
    FPatch Soil;
    BuildBed(High,Soil);
    FWetBank Bank;
    Bank.Cache(Soil);
    UProceduralMeshComponent Mesh;
    const auto Wet=[&](int X,int Y)
    {
        for(int I=0;I<Bank.Film.P.Num();++I)
        {
            const auto& P=Bank.Film.P[I];
            if(P.X==X&&P.Y==Y)return Bank.Film.Colours[I].A>.01f;
        }
        return false;
    };
    Film(High,Bank,Mesh);
    assert(Wet(16400,3800)&&!Wet(16300,4100));
    Film(Low,Bank,Mesh);
    assert(!Wet(16400,3800)&&Wet(16300,4100));
    const auto Triangles=Bank.Film.Tri;
    Bank.Build(High.Level);
    assert(Bank.Film.Tri!=Triangles);
    Bank.Build(Low.Level);
    assert(Bank.Film.Tri==Triangles);
}
#endif

static void Ebb()
{
    // Use live levels from the first receding sea. Keep the same terrain
    // for the later join, visitation and a backward jump out of the water.
    auto Sea=World(71003,LL_RULE_WILD,2880);
    const auto High=Read(Sea);
    FPatch Soil;
    BuildBed(High,Soil);
#ifndef REFERENCE
    FWetBank Bank;
    UProceduralMeshComponent Mesh;
    Bank.Cache(Soil);
    Film(High,Bank,Mesh);
#endif
    for(int Tick:{3400,3900,4300,5500,12584,12585,13881,13894})
    {
        ll_step(Sea.data(),Tick-ll_tick(Sea.data()));
        const FLumeFrame Frame=Read(Sea);
        assert(Frame.Height==High.Height);
#ifndef REFERENCE
        Film(Frame,Bank,Mesh);
#endif
        if(Tick<12584)continue;
        constexpr int FinnsFrond=118;
        const auto& Leaf=ll_materials(Sea.data())->pieces[FinnsFrond-1];
        assert(Leaf.born==4058&&Leaf.owner==(Tick==12584?105:0));
        assert(Leaf.revision==(Tick==12584?1:2));
        assert(Leaf.x==721.081238f&&Leaf.y==1053.60962f);
        assert((Frame.Get(148)!=nullptr)==(Tick>=13881));
        assert((Frame.Get(105)!=nullptr)==(Tick==12584));
    }
    assert(ll_hash(Sea.data())==1435487098u&&ll_tide_hash(Sea.data())==1323086949u);
#ifndef REFERENCE
    Film(High,Bank,Mesh);
    assert(!Mesh.GetNumSections());
#endif
    std::puts("PASS receding shelf, fixed frond centre at death and later visitor");
}
