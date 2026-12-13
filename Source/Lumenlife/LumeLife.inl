// Included in LumeAnatomy. The dynamic anatomy and its light are rebuilt from
// the current frame alone. A jump or reversal needs no particle checkpoint.
void FShape::Anatomy() const
{
    // Overlapping plates grow up from the membrane in three scalloped tiers.
    // Vary both depth and arc so lightly armoured siblings retain a soft back.
    if(Shield>.025f && (Detail || Shield>.55f))
    {
        const int32 Sides=Detail==2?22:(Detail?8:4);
        const int32 Rows=Detail==2?8:3;
        const FLinearColor Enamel=Tint(Base,FLinearColor(.173f,.18f,.32f),.53f);
        const FLinearColor Edge=Tint(Pale,FLinearColor(.98f,.78f,.38f),.33f);
        for(int32 K=0;K<3;++K)
        {
            const int32 Begin=Skin.Points.Num();
            FJoint Lip[23];
            for(int32 J=0;J<=Rows;++J)
            {
                const float V=float(J)/Rows;
                const float Arch=FMath::Sin(.5f*Tau*V);
                for(int32 I=0;I<=Sides;++I)
                {
                    const float U=float(I)/Sides;
                    // A rounded leading shoulder and a lobed trailing lip
                    // meet at the sides, including on the transparent bell.
                    const float Span=1.f-FMath::Square(2.f*U-1.f);
                    const float Round=FMath::Sqrt(FMath::Max(0.f,Span));
                    const float Az=(2.f*U-1.f)*(.27f+.96f*Shield)*(.85f+.15f*Arch);
                    float Sn,Cs; FMath::SinCos(&Sn,&Cs,Az);
                    const float Spine=Span*Span;
                    const float X=FMath::Lerp(.258f+.154f*Round,.197f-.211f*Round-.102f*Spine,V)-.313f*K;
                    const float Shell=(1.f+.11f*X)*FMath::Sqrt(1.f-X*X);
                    const float Wrap=Ease(FMath::Min(U,1.f-U),0.f,.19f)*Ease(V,0.f,.36f);
                    const float Crest=(.06f+.09f*Arch+.116f*V+.12f*Spine*V)*Shield;
                    const float Ridge=FMath::Lerp(-.123f,Crest,Wrap);
                    const FVector P=At(X*L,(Shell+Ridge)*W*Sn,(Shell+Ridge)*H*Cs);
                    const float RimRoll=.29f*Ease(V,.78f,1.f);
                    const float Roll=Az*(1.f+.21f*(1.f-Wrap));
                    const FVector N=Axes.Dir((X+.21f*(1.f-V)-.26f*Arch*Shield-RimRoll)/L,
                        Shell*FMath::Sin(Roll)/W,Shell*FMath::Cos(Roll)/H).GetSafeNormal();
                    const FVector T=Axes.Dir(0.,Cs,-Sn);
                    const float Relief=Wrap*Ease(V,.10f,.51f);
                    const FLinearColor C=Tint(Enamel,Edge,J==Rows?.58f:.045f+.20f*Spine+.105f*Arch);
                    Skin.Push(P,N,T,Dye(C,.78f+.22f*Ease(V,.03f,.45f)),U,V,2.f,Relief);
                    if(J==Rows)Lip[I]={P,R*(.006f+.009f*Spine),Dye(Edge,.75f,(.06f+.26f*Strength)*Shield)};
                }
            }
            Skin.Grid(Begin,Sides,Rows);
            if(Detail)Tendril(Glow,Lip,Sides+1,3);
        }
    }

    // Mobile labial palps. The outer hinge lengthens with drain efficiency.
    // Separate, finer combs remain visible on a broad carrion filter.
    const float Open=Action.Swallow;
    if((Frame.bWild && (Detail || Fangs>.53f || Frill>.58f)) || Open>.015f)
    {
        const int32 Steps=Detail==2?10:5;
        for(float Sign : {-1.f,1.f})
        {
            FJoint Palp[11];
            for(int32 I=0;I<=Steps;++I)
            {
                const float U=float(I)/Steps;
                const float Curl=FMath::Sin(.5f*Tau*U);
                const float Along=.78f*L+(.34f+.39f*Fangs+.23f*Open)*U;
                const float Sideways=.264f+.111f*Curl+.12f*Frill*U-.193f*U*U-.093f*Open*U;
                const float Drop=.076f+.105f*Curl+.1f*U-.079f*Open+.028f*FMath::Sin(Phase*3.f+3.4f*U)*U;
                const FVector P=At(Along,Sign*Sideways,-Drop);
                const FLinearColor C=Tint(Dye(Base,.36f),Tint(Pale,FLinearColor(1.f,.59f,.236f),.62f*Fangs),U);
                Palp[I]={P,R*(.013f+(.069f+.076f*Fangs)*(1.f-U*U)),C};
                if(Detail && Frill>.12f && I>0 && I<Steps && (Detail==2 || I%2))
                {
                    const float Reach=Frill*Curl*(.22f+.09f*Open);
                    const FJoint Comb[]={
                        {P,.024f*R,Dye(Base,.52f,.75f)},
                        {P+Axes.Dir(.017f,.48f*Sign,-.51f)*(R*Reach),.018f*R,Dye(Pale,.71f,.7f)},
                        {P+Axes.Dir(.14f,Sign,-.61f)*(R*Reach),.004f*R,Dye(Nectar(EBeat::Carrion),.79f,.64f)}};
                    Tendril(Glass,Comb,3,4);
                }
            }
            Tendril(Skin,Palp,Steps+1,Detail==2?7:4);
        }
    }

    // Gullet beneath the transparent outer mantle, above the opaque body.
    // The two chambers are lateral so that either shore camera can see one.
    if(Action.Digest>.001f || Action.Cradle>.001f || Action.Recoil>.001f)
    {
        const float Intake=Action.Digest;
        const float BudGlow=Action.Cradle;
        const float Shock=Action.Recoil;
        const FLinearColor C=Tint(Tint(Action.Meal,Nectar(EBeat::Birth),BudGlow),Nectar(EBeat::Drain),Shock);
        const float Bloom=FMath::Max(Intake,FMath::Max(BudGlow,Shock));
        if(Intake>.001f)
        {
            const float Width=R*(.079f+.163f*Intake);
            const FVector Behind=At(-.16f,0.f,.84f*H);
            Oval(Glow,Behind,Axes,FVector(1.42,1.,.57)*Width,
                 Dye(Action.Meal,.63f,.23f*Intake),Dye(Action.Meal,.86f,.43f*Intake),Detail==2?14:7,Detail==2?7:4);
            // A contracting spiral carries the last light into the gut.
            if(Detail)
            {
                FJoint Coil[21];
                for(int32 I=0;I<21;++I)
                {
                    const float U=I*.05f;
                    const float A=1.37f*Tau*U+Phase;
                    const FVector P=Behind+Axes.Dir(1.38f*(1.f-U)*FMath::Cos(A),(1.f-U)*FMath::Sin(A),.59f)*Width;
                    Coil[I]={P,R*(.012f+.019f*(1.f-U)),Dye(Action.Meal,.94f,.48f*Intake)};
                }
                Tendril(Glow,Coil,21,4);
            }
        }
        for(float Sign : {-1.f,1.f})
        {
            const float Widen=R*(.08f+.118f*Bloom);
            const FVector Organ=At(-.14f,Sign*.934f*W,.10f);
            Oval(Glow,Organ,Axes,FVector(1.49,.53,.91)*Widen,
                 Dye(C,.57f,.35f*Bloom),Dye(C,.87f,.56f*Bloom),Detail==2?12:7,Detail==2?7:4);
            if(!Detail)continue;
            FJoint Ripple[17];
            for(int32 I=0;I<17;++I)
            {
                const float U=I/16.f;
                const float X=.94f-1.84f*U;
                const float Arc=(1.f+.11f*X)*FMath::Sqrt(1.f-X*X);
                const float Lift=.54f+.17f*FMath::Cos(Tau*U);
                const FVector P=At(X*L,Sign*W*Arc*FMath::Cos(Lift),H*Arc*FMath::Sin(Lift));
                const float Flash=.5f+.5f*FMath::Sin(1.6f*Tau*U-Frame.Time*13.7f);
                Ripple[I]={P,(.007f+.015f*Flash)*R,Dye(C,.82f,Bloom*(.14f+.26f*Flash))};
            }
            Tendril(Glow,Ripple,17,4);
        }
    }
}

using FAnchors=TArray<FAnchor,TInlineAllocator<256>>;

// A trail of particles follows the first speck of food into the gullet.
// Gifts travel in a high arc. Drains use a short, asymmetric tug and an
// immediate recoil, even when the other animal receives nothing at the cap.
static void Transfer(FLayer& Glow, FLayer& Glass, const FAnchor& To,
                     const FVector& Origin, EBeat Kind, float Age, bool Close, int32 Lane=0)
{
    const bool Tear=IsDrain(Kind), Offer=Kind==EBeat::Gift;
    const float Progress=Age/(Tear?.53f:Offer?.97f:.68f);
    if(Progress>=1.f)return;
    const float R=To.R;
    const FVector End=Offer?To.Centre+FVector::UpVector*(.5f*R):To.Throat;
    const FVector Delta=End-Origin;
    const double Span=Delta.Size();
    if(Span<.001 || Span>15.*R)return;
    const FVector Side=FVector::CrossProduct(FVector::UpVector,Delta).GetSafeNormal();
    // A single shallow curve carries each pulse. Reciprocal withdrawals
    // rise to different heights and bend away from one another, with no
    // change to their shared start tick or the order of the recorded events.
    const float Reach=FMath::Clamp(float(Span)/R,.43f,1.72f);
    const float Bow=(Offer?.35f:Tear?(Lane?.38f:.16f):.20f)*Reach;
    const float Rise=Tear?(.70f+.237f*Lane):Offer?1.23f:1.03f;
    const FLinearColor Hue=Nectar(Kind);
    const float Alpha=1.f-Ease(Progress,.67f,1.f);
    const auto Path=[&](float T)
    {
        const float Arch=4.f*T*(1.f-T);
        const float Curl=(Offer?.23f:.14f)*(2.f*T-1.f);
        return Origin+Delta*T+(FVector::UpVector*(Rise-Curl)+Side*(Bow+Curl))*(R*Arch);
    };
    const auto Along=[&](float Time){return Ease(Time,-.065f,.92f);};
    const float Head=Along(Progress);
    const int32 N=Close?26:9;
    FJoint Track[27];
    for(int32 I=0;I<=N;++I)
    {
        const float T=float(I)/N;
        const float Tail=Ease(T,Head-.47f,Head)*(1.f-Ease(T,Head,Head+.045f));
        const float Swell=1.f-Ease(FMath::Abs(T-Head),0.f,.079f);
        const float Width=.009f+(Tear?.026f:.019f)*Tail+.023f*Swell;
        Track[I]={Path(T),R*Width,Dye(Hue,.86f,Alpha*(.127f+.32f*Tail+.22f*Swell))};
    }
    Tendril(Glow,Track,N+1,Close?5:3);
    const FAxes Axis{FVector::ForwardVector,FVector::RightVector,FVector::UpVector};
    for(int32 I=0;I<(Close?4:2);++I)
    {
        const float T=Along(Progress-.076f*I);
        const FVector P=Path(T);
        const float Size=(I?.046f-.008f*I:.083f)*R*(1.f-.38f*T);
        const float Visible=I?Ease(Progress,.061f*I,.091f*I):1.f;
        const FLinearColor Light=Dye(Tint(Hue,FLinearColor::White,I?.05f:.42f),.93f,Visible*Alpha*(I?.38f:.79f));
        Oval(Glow,P,Axis,FVector(Size),Light,Light,Close?10:5,Close?6:3);
        if(Close && !I)
            Oval(Glass,P,Axis,FVector(Size*1.51f),Dye(Hue,.9f,.61f*Alpha),Dye(Light,.78f,.47f*Alpha),10,5);
    }
}

static void Budding(FLayer& Glass, FLayer& Glow, const FAnchor& Bud,
                    const FAnchor* Parent, float Age, bool Close)
{
    if(Age>1.35f)return;
    const float R=Bud.R;
    const FAxes Axis{FVector::ForwardVector,FVector::RightVector,FVector::UpVector};
    const FLinearColor Silk=Nectar(EBeat::Birth);
    const FLinearColor Pearl(.99f,.9f,.71f);
    const float Breakup=Ease(Age,.52f,1.34f);
    const float Fade=1.f-Breakup;
    // A shrinking heart shows through a membrane which thins as limbs open.
    const FVector Heart=Bud.Centre+FVector::UpVector*(.49f*R);
    Oval(Glass,Bud.Centre,Axis,FVector(1.24,1.11,.87)*(R*(1.f+.32f*Breakup)),
         Dye(Silk,.86f,.58f*Fade),Dye(Pearl,.72f,.55f*Fade),Close?20:9,Close?10:5);
    Oval(Glow,Heart,Axis,FVector(R*(.16f+.06f*FMath::Cos(2.f*Tau*Age))),
         Dye(Silk,.77f,.47f*Fade),Dye(Pearl,.86f,.74f*Fade),10,6);
    if(Close)
    {
        for(int32 I=0;I<11;++I)
        {
            const float A=Tau*I/11.f+.77f*Age;
            const FVector P=Bud.Centre+Axis.Dir(1.18f*FMath::Cos(A),1.08f*FMath::Sin(A),
                .18f+.67f*Breakup+.14f*FMath::Sin(3.f*A))*(R*(1.f+.39f*Breakup));
            Oval(Glow,P,Axis,FVector(.041f*R),Dye(Silk,.8f,.38f*Fade),Dye(Pearl,.91f,.55f*Fade),6,4);
        }
    }
    if(!Parent || Age>.88f)return;
    const FVector Start=Parent->Centre+FVector::UpVector*(.54f*Parent->R);
    const FVector Span=Heart-Start;
    const float Scale=FMath::Min(Parent->R,1.35f*R);
    const float Pull=1.f-Ease(float(Span.Size())/Parent->R,3.f,6.f);
    if(Pull<=0.f)return;
    const float Seal=Pull*(1.f-Ease(Age,.45f,.88f));
    const int32 N=Close?16:8;
    FJoint Skin[17],Cord[17];
    for(int32 I=0;I<=N;++I)
    {
        const float U=float(I)/N;
        const float Pinch=FMath::Square(2.f*U-1.f);
        const float Pulse=1.f-Ease(FMath::Abs(U-1.47f*Age),0.f,.21f);
        const FVector P=Start+Span*U+FVector::UpVector*(.39f*Scale*(1.f-Pinch));
        Skin[I]={P,Scale*(.018f+.24f*Pinch+.105f*Seal),Dye(Silk,.8f,.69f*Seal)};
        Cord[I]={P,Scale*(.017f+.043f*Pulse),Dye(Tint(Silk,Pearl,Pulse),.85f,(.51f+.34f*Pulse)*Seal)};
    }
    Tendril(Glass,Skin,N+1,Close?10:5);
    Tendril(Glow,Cord,N+1,Close?5:3);
}

static void Exchanges(FLayer& Glass, FLayer& Glow, const FLumeFrame& Frame, const FAnchors& Poses)
{
    const auto Anchor=[&](int32 Id)->const FAnchor*
    {
        return Id?Poses.FindByPredicate([Id](const FAnchor& P){return P.Id==Id;}):nullptr;
    };
    for(int32 I=Frame.Beats.Num()-1;I>=0;--I)
    {
        const FLumeBeat& Event=Frame.Beats[I];
        if(Frame.Tick-Event.Tick>22)break;
        const float Age=Frame.Time-Event.Tick/16.f;
        if(Age<0.f)continue;
        const EBeat Kind=EBeat(Event.Kind);
        if(Kind==EBeat::Death)continue;
        const FAnchor* A=Anchor(Event.A);
        const FAnchor* B=Anchor(Event.B);
        if(!A&&!B)continue;
        const bool Close=(A && A->Detail) || (B && B->Detail);
        if(Kind==EBeat::Birth)
        {
            if(A)Budding(Glass,Glow,*A,B,Age,Close);
            continue;
        }
        if(Age>=1.f)continue;
        if(Kind==EBeat::Gift || IsDrain(Kind))
        {
            const FAnchor* From=Kind==EBeat::Gift?A:B;
            const FAnchor* To=Kind==EBeat::Gift?B:A;
            if(From && To)
            {
                int32 Lane=0;
                if(IsDrain(Kind) && Close)
                {
                    // Look only inside this tick, including if stepping in
                    // reverse. Stable IDs decide which path clears the other.
                    int32 J=I;
                    while(J>0 && Frame.Beats[J-1].Tick==Event.Tick)--J;
                    for(;J<Frame.Beats.Num() && Frame.Beats[J].Tick==Event.Tick;++J)
                    {
                        const FLumeBeat& Back=Frame.Beats[J];
                        if(Back.A==Event.B && Back.B==Event.A && IsDrain(EBeat(Back.Kind)))
                        {
                            Lane=Event.A<Event.B?1:-1;
                            break;
                        }
                    }
                }
                Transfer(Glow,Glass,*To,From->Centre+FVector::UpVector*(.55f*From->R),Kind,Age,Close,Lane);
            }
            else if(To && IsDrain(Kind))
            {
                // A fatal contact has no living anchor on this tick.
                for(const FLumeRemains& Remnant:Frame.Remains)if(Remnant.Id==Event.B)
                {
                    Transfer(Glow,Glass,*To,Remnant.Position+FVector::UpVector*(.41f*Remnant.Radius),Kind,Age,Close);
                    break;
                }
            }
            continue;
        }
        const FVector Source=Event.Position+FVector::UpVector*(Kind==EBeat::Pair?47.f:19.f);
        if(A)Transfer(Glow,Glass,*A,Source,Kind,Age,Close);
        if(Kind==EBeat::Pair && B)Transfer(Glow,Glass,*B,Source,Kind,Age,Close);
    }
}

// A soft shell collapses around the final pulse. The seed and ID determine
// the desiccated folds. The amount still available determines their size.
static void Remnants(FLayer& Glass, FLayer& Glow, const FLumeFrame& Frame,
                     const FVector& Camera, const FVector& Look)
{
    const FAxes Flat{FVector::ForwardVector,FVector::RightVector,FVector::UpVector};
    for(const FLumeRemains& Body : Frame.Remains)
    {
        const float Fresh=FMath::Clamp(Body.Fresh,0.f,1.f);
        const float R=Body.Radius*(.24f+.76f*FMath::Sqrt(Fresh));
        if(R<1.f || Fresh<=0.f)continue;
        const FVector Delta=Body.Position-Camera;
        const double Dist=Delta.Size()/R;
        if(Dist>126. || (Delta|Look)<R*(.48*Dist-3.))continue;
        const bool Close=Dist<32.;
        const FLinearColor Rose=Tint(FLinearColor(.34f,.16f,.29f),Body.Colour,Fresh*.64f);
        const FLinearColor Pale=Tint(Rose,FLinearColor(.85f,.68f,.87f),.51f);
        const float AgeFade=Ease(Fresh,0.f,.19f);
        const float Height=.08f+.24f*Fresh*Fresh;
        const FVector Centre=Body.Position+FVector::UpVector*(Height*R);
        Oval(Glass,Centre,Flat,FVector(.91,.79,Height)*R,Dye(Rose,.69f,.83f*AgeFade),
             Dye(Pale,.81f,.62f*AgeFade),Close?16:8,Close?8:4);
        Oval(Glow,Centre,Flat,FVector(.29,.24,Height*.94f)*R,Dye(Rose,.44f,.19f*AgeFade),
             Dye(Nectar(EBeat::Carrion),.61f,.34f*AgeFade),Close?9:5,Close?5:3);
        if(!Close)continue;
        // Fading radial ribs leave the same scalloped outline as the bell.
        for(int32 I=0;I<8;++I)
        {
            const float A=I*Tau/8.f+float(Body.Id%41)*.23f;
            FJoint Rib[6];
            for(int32 J=0;J<6;++J)
            {
                const float U=.2f*J;
                const FVector D=Flat.Dir(.96f*FMath::Cos(A+.39f*U),.86f*FMath::Sin(A+.39f*U),0.);
                FVector P=Body.Position+D*(U*R);
                P.Z=Frame.Surface(P.X,P.Y)+R*(.05f+Height*(1.f+FMath::Cos(.5f*Tau*U)));
                Rib[J]={P,R*(.018f+.017f*U),Dye(Pale,.66f,(.32f-.17f*U)*AgeFade)};
            }
            Tendril(Glow,Rib,6,3);
            const float Drift=FMath::Frac(Frame.Time*.46f+I*.373f);
            const FVector Dust=Rib[4].P+Flat.Dir(.13f*FMath::Sin(A+Drift*4.f),.17f*FMath::Cos(A),.79f*Drift)*R;
            const float Alpha=AgeFade*FMath::Sin(Drift*.5f*Tau);
            Oval(Glow,Dust,Flat,FVector(.037f*R),Dye(Rose,.6f,.39f*Alpha),Dye(Pale,.78f,.66f*Alpha),5,3);
        }
    }

    // Even in a historical world without edible remains the final exhalation
    // stays visible for a moment. The ring rises, opens and dissipates.
    for(int32 I=Frame.Beats.Num()-1;I>=0;--I)
    {
        const FLumeBeat& Event=Frame.Beats[I];
        if(Frame.Tick-Event.Tick>24)break;
        if(EBeat(Event.Kind)!=EBeat::Death)continue;
        const float T=(Frame.Time-Event.Tick/16.f)/1.5f;
        if(T<0.f || T>=1.f)continue;
        const FVector Delta=Event.Position-Camera;
        if((Delta|Look)<.42*Delta.Size()-260.)continue;
        const float Fade=1.f-Ease(T,.15f,1.f);
        const FLinearColor C=Tint(FLinearColor(.81f,.97f,1.f),Nectar(EBeat::Carrion),T);
        for(int32 J=0;J<14;++J)
        {
            const float A=J*Tau/14.f+.61f*T;
            const float Rise=.79f+.24f*FMath::Cos(3.f*A);
            const float Arc=38.f+78.f*Ease(T,0.f,.86f);
            const FVector P=Event.Position+Flat.Dir(Arc*FMath::Cos(A),Arc*FMath::Sin(A),39.f+T*131.f*Rise);
            Oval(Glow,P,Flat,FVector(1.,1.,1.51)*(3.f+5.f*Fade),Dye(C,.68f,.28f*Fade),Dye(C,.8f,.49f*Fade),5,4);
        }
    }
}
