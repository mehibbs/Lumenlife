#pragma once
// A native receipt stream independent of the game's clock and study reader.
// The two probes each advance their own copy from the same preceding tick.
namespace FormsFixture
{
using namespace LumeBlueprint;
struct FLife
{
    int Id,Parent,Birth,Entered,Death,Era,Gen,Pairs;
    float Gene[6]{},Reach=0,Power=0,Bias=0;
    bool bHasBody=true,bHasBias=false;
    LLBlueprintBirth Instruction{};
};

struct FSource
{
    TArray<uint8> World;
    TArray<FLife> Rows;
    TUniquePtr<LLHistory> History=MakeUnique<LLHistory>();
    LLLifeWatch Watch{};

    static int Admit(void* Data,int Tick,int Id,const LLEntry* E)
    {
        auto& S=*static_cast<FSource*>(Data);
        if(!E){S.Rows[Id-1].Death=Tick;return 1;}
        assert(Id==S.Rows.Num()+1&&E->shore.version==LL_SHORE_BODY_ABI);
        FLife L{Id,E->parent,E->birth,Tick,0,E->epoch,E->gen,E->pairs};
        std::copy_n(E->gene,6,L.Gene);L.Reach=E->shore.reach;L.Power=E->shore.power;
        assert(ll_blueprint_birth(S.World.GetData(),Id,&L.Instruction));
        S.Rows.Add(L);return 1;
    }
    FSource()
    {
        World.SetNumUninitialized(ll_size());
        assert(ll_init_rules(World.GetData(),71038,LL_RULE_BLUEPRINT)&&
               ll_lives_init(World.GetData(),History.Get(),&Watch,Admit,this));
    }
    void Advance(int To)
    {
        const int From=ll_tick(World.GetData());
        assert(To>From&&ll_lives_step(World.GetData(),History.Get(),To-From,&Watch,Admit,this));
    }
    FClip Cut(int Id) const
    {
        FClip C;
        C.Sea={{11,20,12,1},71038,LL_RULE_BLUEPRINT,1};
        C.Through=ll_tick(World.GetData());
        C.Verified=true;
        assert(C.Family.Build(Rows.GetData(),Rows.Num(),Id,C.Through,71038,LL_RULE_BLUEPRINT));
        for(int I=0;I<C.Family.Count;I++){
            const auto& R=Rows[C.Family.Members[I].Id-1];
            C.Instructions[I]=R.Instruction;C.Pace[I]=R.Gene[0];
        }
        assert(C.Valid());return C;
    }
    // Only the current subject and reeds are needed by the projection.
    FLumeFrame Frame(int Id)
    {
        FLumeFrame F;
        auto Picture=MakeUnique<LLPicture>();
        ll_view(World.GetData(),Picture.Get());
        F.Tick=Picture->tick;F.Time=F.Tick/16.f;F.Epoch=Picture->epoch;
        F.Seed=Picture->seed;F.Rules=ll_rules(World.GetData());
        const auto& Row=Rows[Id-1];
        auto& B=F.Bodies.AddDefaulted_GetRef();
        assert(ll_shore_body(World.GetData(),Id,&B.ShoreBody));
        const auto& S=B.ShoreBody;
        B.bHasShoreBody=B.bHasShoreGrip=true;B.ShoreGrip=S.grip;
        B.Id=Id;B.Parent=Row.Parent;B.Generation=Row.Gen;B.Pairs=Row.Pairs;B.Birth=Row.Birth;
        B.Radius=10*S.radius;B.Position=FVector(10*S.x,10*S.y,0);
        std::copy_n(Row.Gene,6,B.Traits);B.Angle=S.angle;B.Reach=Row.Reach;B.Power=Row.Power;
        B.Holding=S.grip.reed.slot;
        for(int I=0;I<Picture->materials.count;I++){
            const auto& R=Picture->materials.pieces[I];
            auto& L=F.Fronds.AddDefaulted_GetRef();
            L.Id=I+1;L.Owner=R.owner;L.Born=R.born;L.Revision=R.revision;L.HeldSince=R.grabTick;
            L.Half=R.half*10;L.Width=R.width*10;L.Angle=R.angle;L.GrabOffset=R.grabOffset*10;
            L.Position=FVector(R.x*10.,R.y*10.,0.);
        }
        return F;
    }
};

FGrip Probe(FSource& S,int Id,int Slot,bool Held)
{
    const auto& Row=S.Rows[Id-1];
    FGrip G;
    TArray<uint8> Copies[2];
    for(int I=0;I<2;I++){
        const LLBlueprintSwap Swap=I?LLBlueprintSwap{LL_BLUEPRINT_GROWTH,0}:
            LLBlueprintSwap{LL_BLUEPRINT_REACH,S.Rows[Row.Parent-1].Reach};
        Copies[I]=S.World;
        LLBlueprintPickup P{};
        auto Step=MakeUnique<LLShoreTick>();
        assert(ll_blueprint_step(Copies[I].GetData(),Id,Slot,&Swap,&P,Step.Get())&&P.observed&&
            P.compared&&P.scope.complete&&P.scope.rules==LL_RULE_BLUEPRINT&&Step->scope.complete&&
            P.grip>.15f&&!P.holding&&!P.disabled&&!P.shaft.owner&&P.shaft.reed.slot==Slot);
        const auto& Reed=P.shaft;
        G.Tick=P.scope.tick;G.Born=Reed.reed.born;G.Piece=Slot;G.Revision=Reed.revision;
        G.Pair=P.actual.body.pair;G.Tip=P.actual.body.tip;G.Pressure=P.grip;
        auto& T=I?G.Growth:G.Test;
        T.Donor=I?0:Row.Parent;T.Change=I?EChange::Growth:EChange::Reach;
        T.From=I?P.actual.body.d:P.actual.body.reach;T.To=Swap.value;
        T.A={Reed.x-Reed.half*Reed.fx,Reed.y-Reed.half*Reed.fy};
        T.B={Reed.x+Reed.half*Reed.fx,Reed.y+Reed.half*Reed.fy};
        T.Shoulder={P.actual.body.shoulderX,P.actual.body.shoulderY};
        const auto Trial=[&](const LLBlueprintTest& A){
            return FTrial{{A.body.targetX,A.body.targetY},{A.nearestX,A.nearestY},A.body.pickupRadius,A.gap,
                A.winner==Slot?EResult::SameReed:A.winner?EResult::OtherReed:
                A.reachable?EResult::Blocked:EResult::Miss};
        };
        T.Original=Trial(P.actual);T.Copy=Trial(P.comparison);
        assert(P.actual.winner==(Held?Slot:0)&&P.picked==P.actual.winner);
        if(I)assert(P.comparison.winner==(Held?0:Slot)&&P.comparison.body.d==0&&P.actual.body.d==.0625f);
        else assert(P.comparison.body.reach==T.To&&P.comparison.body.d==P.actual.body.d);
        for(int N=0;N<Step->efforts;N++)if(Step->effort[N].id==Id){
            G.Grasp=Step->effort[N].grip;G.Carry=Step->effort[N].carry;
        }
        assert(G.Grasp>0&&(G.Carry>0)==Held);
    }
    S.Advance(G.Tick);
    assert(S.World==Copies[0]&&S.World==Copies[1]);
    std::printf("Endless Forms #%d tick %d reed %d actual gap %+.6f neutral %+.6f\n",
        Id,G.Tick,Slot,G.Growth.Original.Gap,G.Growth.Copy.Gap);
    return G;
}

struct FRecording
{
    FClip Child,Founder;
    FLumeFrame Parent,Young,Before,Miss;
    LLBlueprintBody Original{},Juvenile{},Adult{};

    FRecording()
    {
        FSource S;
        Founder=S.Cut(1);Founder.RecordOnly=true;
        S.Advance(3856);
        auto Replay=S.World;
        auto Win=Probe(S,47,157,true);
        assert(ll_hash(S.World.GetData())==980691589u);
        Parent=S.Frame(47);assert(ll_blueprint_body(S.World.GetData(),47,&Original));
        auto Follow=S.World;
        auto Step=MakeUnique<LLShoreTick>();
        while(!Win.Released&&ll_tick(Follow.GetData())<3894){
            assert(ll_shore_step(Follow.GetData(),Step.Get())&&Step->scope.complete);
            for(int I=0;I<Step->hauls;I++){
                const auto& H=Step->haul[I];
                if(H.holder!=47)continue;
                assert(H.reed.slot==157&&H.reed.born==Win.Born);
                if(H.release!=LL_SHORE_HELD){Win.Released=Step->scope.tick;Win.Cause=H.release;}
            }
        }
        assert(Win.Released==3894);
        S.Advance(4310);
        Young=S.Frame(52);assert(ll_blueprint_body(S.World.GetData(),52,&Juvenile)&&Juvenile.stage<1);
        S.Advance(4698);Before=S.Frame(52);
        auto Loss=Probe(S,52,111,false);
        assert(ll_hash(S.World.GetData())==4223637421u);
        Miss=S.Frame(52);assert(ll_blueprint_body(S.World.GetData(),52,&Adult)&&Adult.stage==1);
        Child=S.Cut(52);Child.First=3856;
        Child.Grips[1][1]=Win;Child.Attempts[1]=Loss;
        // Populate all the other dates from this cut too, so a dash on a
        // captured card is an observed absence in the indicated interval.
        while(ll_tick(Replay.GetData())<Child.Through){
            assert(ll_shore_step(Replay.GetData(),Step.Get())&&Step->scope.complete);
            const int Tick=Step->scope.tick;
            for(int K=0;K<Step->hauls;K++){
                const auto& H=Step->haul[K];
                if(H.release!=LL_SHORE_HELD)continue;
                const auto& R=ll_materials(Replay.GetData())->pieces[H.reed.slot-1];
                if(R.grabTick!=Tick)continue;
                for(int I=0;I<Child.Family.Count;I++){
                    const auto& Member=Child.Family.Members[I];
                    if(H.holder!=Member.Id)continue;
                    auto& G=Child.Grips[I][Tick-Member.Birth>=Member.Maturity()];
                    if(G.Tick)continue;
                    G.Tick=Tick;G.Piece=H.reed.slot;G.Born=R.born;G.Revision=H.revision;G.Pair=H.pair;
                }
            }
        }
        assert(Replay==S.World);
        assert(Child.Family.Count==3&&Child.Instructions[0].id==52&&Child.Instructions[1].id==47&&
               Child.Instructions[2].id==39&&Child.Instructions[2].inherited==1&&Child.Valid());
        for(const auto& Birth:Child.Instructions)assert(Birth.units==2&&Birth.origin==39);
    }
};

void CheckShape(const FPanel& View,const LLBlueprintBody& Body)
{
    const auto Shape=View.Shape(0,false),Neutral=View.Shape(0,false,EKey::G);
    const auto& Pose=View.Frame();
    assert(Shape.Stage==Body.stage&&Shape.Radius==Body.radius&&Shape.Extension==Body.extension&&
        Shape.PickupRadius==Body.pickupRadius&&Shape.Width()==2*Body.pickupRadius&&
        Shape.Units==2&&Neutral.Units==0&&Neutral.Extension<Shape.Extension&&Neutral.Width()>Shape.Width());
    assert(Pose.Target.X==Body.targetX&&Pose.Target.Y==Body.targetY&&
        Pose.Shoulder.X==Body.shoulderX&&Pose.Shoulder.Y==Body.shoulderY);
}

void Layout(const FRecording& R,int W,int H,float Size)
{
    BlueprintCanvas::FCanvas Canvas(W,H);
    const bool Capture=W==1280&&Size==2;
    FPanel P;P.TextScale=Size;
    auto Cut=R.Child;Cut.Initial=4310;
    assert(P.Open(Cut)&&P.Present(Cut.Sea,R.Young)&&P.Endless()&&P.Bodies());
    CheckShape(P,R.Juvenile);
    const auto Show=[&](){
        Canvas.Render(P);
        assert(Canvas.Has("Endless Forms")&&!Canvas.Has("Inheritance")&&!Canvas.Has("Working Shore"));
    };
    const auto Click=[&](EKey Key){Canvas.Click(P,Key);Show();};
    Show();
    assert(Canvas.Has("Origin #39")&&Canvas.Has("Copied +2/32 from #47")&&Canvas.Has("From #32")&&
           Canvas.Has("Width")&&!Canvas.Has("4699")&&!Canvas.Has("111")&&!P.Enabled(EKey::I));
    if(Capture)Canvas.Save(L"FormsFamily.png");
    const auto Actual=P.Shape(1,false);
    Click(EKey::M);
    assert(Canvas.Has("Modelled")&&P.Shape(1,true).Stage==R.Juvenile.stage&&
           P.Shape(1,true).Extension<Actual.Extension&&P.Shape(1,false).Extension==Actual.Extension);
    if(Capture)Canvas.Save(L"FormsMatched.png");
    Click(EKey::G);assert(P.Growing()&&Canvas.Has("Neutral copy"));
    Click(EKey::B);assert(!P.Comparing()&&!P.Bodies()&&Canvas.Has("Free hand"));
    Click(EKey::G);
    assert(Canvas.Has("No reed tested")&&Canvas.Has("Contact width")&&!Canvas.Has("Gap"));
    if(Capture)Canvas.Save(L"FormsFree.png");
    Click(EKey::C);assert(Canvas.Has("reach")&&Canvas.Has("No reed tested"));
    Click(EKey::B);Canvas.Click(P,EKey::Two);
    assert(P.Id()==47&&P.Tick()==3857&&P.Present(Cut.Sea,R.Parent));
    CheckShape(P,R.Original);
    assert(P.Instruction(0).id==47&&P.Instruction(1).id==39&&!P.Instruction(2).version&&!P.Grip().Released);
    Show();assert(!Canvas.Has("#52")&&!Canvas.Has("3894"));
    Click(EKey::G);assert(Canvas.Has("copy misses")&&Canvas.Has("NEUTRAL")&&!Canvas.Has("cost"));
    if(Capture)Canvas.Save(L"FormsGain.png");
    Canvas.Click(P,EKey::Tab);
    assert(P.Tick()==4699&&P.Present(Cut.Sea,R.Miss));CheckShape(P,R.Adult);
    Show();Click(EKey::B);Click(EKey::G);
    assert(P.Growing()&&Canvas.Has("Only the copy")&&Canvas.Has("+2/32 to +0/32"));
    if(Capture)Canvas.Save(L"FormsLoss.png");
    Click(EKey::C);assert(!P.Growing()&&Canvas.Has("PARENT REACH COPY"));
    Canvas.Click(P,EKey::Left);
    assert(P.Present(Cut.Sea,R.Before)&&!P.Attempt().Tick&&!P.Comparing());
    Show();assert(!Canvas.Has("4699")&&!Canvas.Has("reed 111"));
    Canvas.Click(P,EKey::Escape);assert(P.Returning()&&!P.Instruction(0).version);
    FPanel Founder;Founder.TextScale=Size;
    assert(Founder.Open(R.Founder)&&Founder.Shape(0,false).Units==0&&
           Founder.Shape(0,false,EKey::G).Units==4);
    Canvas.Render(Founder);Canvas.Click(Founder,EKey::G);Canvas.Render(Founder);
    assert(Canvas.Has("Constructed copy")&&!Canvas.Has("Neutral copy"));
    assert(Canvas.MinFit>.97f);
    std::printf("PASS Endless Forms %dx%d %.0f%% HUD, minimum text fit %.1f%%\n",W,H,Size*100.,Canvas.MinFit*100.);
}

void Run()
{
    FRecording R;
    const auto Reject=[&](auto Change){auto C=R.Child;Change(C);assert(!C.Valid());};
    Reject([](auto& C){C.Instructions[1].id++;});
    Reject([](auto& C){C.Instructions[0].parentOrigin++;});
    Reject([](auto& C){C.Instructions[2].units++;});
    Reject([](auto& C){C.Instructions[0].seed++;});
    Reject([](auto& C){C.Instructions[0].version=0;});
    Reject([](auto& C){C.Instructions[1].operation=LL_BLUEPRINT_CHANGE;});
    Reject([](auto& C){C.Instructions[2].applied=0;});
    Reject([](auto& C){C.Pace[1]=-1;});
    Reject([](auto& C){C.Attempts[1].Growth.From=0;});
    Reject([](auto& C){C.Attempts[1].Growth.To=.125f;});
    Reject([](auto& C){C.Grips[1][1].Growth.Copy.Radius+=.1f;});
    FPanel P;assert(P.Open(R.Child));
    auto Stale=R.Miss;
    Stale.Bodies[0].Traits[0]+=.01f;
    assert(!P.Present(R.Child.Sea,Stale));
    Stale=R.Miss;
    Stale.Bodies[0].ShoreGrip.handX=++Stale.Bodies[0].ShoreBody.grip.handX;
    assert(!P.Present(R.Child.Sea,Stale));
    for(float Size:{1.f,2.f}){
        Layout(R,1280,720,Size);Layout(R,1920,1080,Size);
    }
}
}
