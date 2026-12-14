static bool SameLight(LLShoreLight A,LLShoreLight B)
{
    return A.slot==B.slot&&A.born==B.born&&A.generation==B.generation;
}

static FVector LightXY(const FWorld& Data,LLShoreLight Expected)
{
    float X,Y;
    LLShoreLight Key;
    assert(ll_shore_light(Data.data(),Expected.slot,&Key,&X,&Y)&&SameLight(Key,Expected));
    return {10*X,10*Y,0};
}

static FVector ProjectFood(FLumeFrame Frame,FVector Target,FVector XY,bool Present)
{
    FVector Anchor;
    const float Time=Frame.Time;
    for(float Fraction:{0.f,.25f,.75f,.99f})
    {
        Frame.Time=Time+Fraction/16.f;
        const float Phase=float(XY.X*.00213+XY.Y*.00173);
        const float Lift=19.f+4.7f*std::sin(Frame.Time*1.7f+Phase);
        const FVector Centre=XY+Up*(Frame.Surface(XY.X,XY.Y)+Lift);
        for(const FLens& Lens:{FLens(Target,1250,90,0),FLens(Target,1250,20,30),FLens(Target,1250,20,210)})
        {
            FPatch Batch;
            const int Vertices=Drift(Batch,Frame,Lens.Eye);
            Validate(Batch);
            int Matches=0;
            int Start=0;
            for(const auto& Food:Frame.Food)
            {
                if(Food.Type==1&&Batch.P[Start].X==XY.X&&Batch.P[Start].Y==XY.Y)
                {
                    ++Matches;
                    if(Fraction==0.f)Anchor=Batch.P[Start];
                    for(int Height:{720,1080,1440,2160})
                    {
                        const FVector Pixel=Lens.Pixel(Batch.P[Start],Height);
                        assert((Pixel-Lens.Pixel(Centre,Height)).Size()<.01);
                        assert(Pixel.X>.05*Height*16/9&&Pixel.X<.95*Height*16/9);
                        assert(Pixel.Y>.05*Height&&Pixel.Y<.95*Height);
                    }
#ifndef REFERENCE
                    assert(Batch.Colours[Start].A>.94f);
                    assert(std::abs((Batch.P[Start+1]-Batch.P[Start]).Size()-6.2)<.001);
                    assert((Batch.P[Start+2]-Batch.P[Start]).Size()<16.);
#endif
                }
                Start+=Food.Type==2?63:21;
            }
            assert(Start==Vertices&&Matches==int(Present));
        }
    }
    return Anchor;
}

// Authority comes from the recorded native slot, birth, generation and
// effects. Use compact indices only to walk the batch of rendered discs.
static void Sweep(uint32 Seed,int Tick,int Holder,int Reed,LLShoreLight Light,bool Push)
{
    auto Sea=World(Seed,LL_RULE_WORKING_SHORE_V1,Tick-1);
    auto Plain=Sea;
    const auto Before=Read(Sea);
    const FVector From=LightXY(Sea,Light);
    const FVector Target=From+Up*(Before.Surface(From.X,From.Y)+19.f);
    const FVector OldCore=ProjectFood(Before,Target,From,true);
    auto Record=std::make_unique<LLShoreTick>();
    assert(ll_shore_step(Sea.data(),Record.get())&&Record->scope.complete&&!Record->unresolved);
    ll_step(Plain.data(),1);
    assert(Plain==Sea);
    const auto At=Read(Sea);
    assert(ll_hash(Sea.data())==(Push?3203702752u:2976901230u));
    assert(ll_tide_hash(Sea.data())==(Push?522732108u:1975200785u));
    const FVector To=LightXY(Sea,Light);
    bool Held=false;
    for(int I=0;I<Record->hauls;++I)
    {
        const auto& Haul=Record->haul[I];
        if(Haul.reed.slot==Reed&&Haul.holder==Holder&&Haul.release==LL_SHORE_HELD)Held=true;
    }
    int Effects=0;
    for(int I=0;I<Record->effects;++I)
    {
        const auto& Effect=Record->effect[I];
        if(!SameLight(Effect.light,Light))continue;
        ++Effects;
        assert(Effect.holder==Holder&&Effect.reed.slot==Reed);
        assert(From.X==10*Effect.fromX&&From.Y==10*Effect.fromY);
        assert(To.X==10*Effect.toX&&To.Y==10*Effect.toY);
    }
    assert(Held&&Effects==int(Push)&&((From-To).Size()>0.)==Push);
    const FVector NewCore=ProjectFood(At,Target,To,true);
    assert(ll_shore_step(Sea.data(),Record.get())&&Record->scope.complete);
    ll_step(Plain.data(),1);
    assert(Plain==Sea);
    int Eater=0;
    for(int I=0;I<Record->meals;++I)
        if(SameLight(Light,Record->meal[I].light))Eater=Record->meal[I].eater;
    assert(Eater==(Push?Holder:0));
    ProjectFood(Read(Sea),Target,To,!Push);
    const FLens Lens(Target,1250,90,0);
    const double Shift=(Lens.Pixel(NewCore)-Lens.Pixel(OldCore)).Size();
    assert(Push?Shift>2.:Shift<.01);
    std::printf("PASS light %d tick=%d measured XY shift=%.4f cm overhead=%.3f px next eater=%d\n",
        Light.slot,Tick,(From-To).Size(),Shift,Eater);
}

#ifndef REFERENCE
static void Pearl()
{
    FLumeFrame Frame;
    Frame.Time=330.f;
    Frame.Food.Add({FVector(7200,4400,0),2});
    const auto Centre=Frame.Food[0].Position;
    FPatch Patch;
    for(const auto& Lens:{FLens(Centre,2000,90,0),FLens(Centre,8400,17,90)})
    {
        assert(Drift(Patch,Frame,Lens.Eye)==63);
        assert(Patch.P[0].X==Centre.X&&Patch.P[0].Y==Centre.Y);
        assert(((Patch.P[21]+Patch.P[42])*.5-Patch.P[0]).Size()<.001);
        assert((Patch.P[21]-Patch.P[42]).Size()>23.);
        assert(Patch.Colours[0].A<Patch.Colours[21].A);
        assert(Patch.Colours[21].A==Patch.Colours[42].A);
    }
}
#endif
