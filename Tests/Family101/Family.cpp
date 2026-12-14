#include "../ShoreReplay/Standalone.h"
#include "../../Source/Lumenlife/LumeClock.cpp"
#include "../../Source/Lumenlife/LifeLedger.cpp"
#include "../../Source/Lumenlife/LessonMemory.cpp"
#include "../../Source/Lumenlife/SiteMemory.cpp"
#include "../../Source/Lumenlife/FamilyBodyReader.h"
#include "LumeLives.h"
#include "LumeShore.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <memory>
#include <vector>
#ifdef NDEBUG
#error Assertions required
#endif

struct FRow
{
    int Id,Parent,Gen,Era,Birth,Entered,Death,Pairs;
    float Gene[6]{};
    float Reach=0,Power=0,Bias=0;
    bool bHasBody=false,bHasBias=false;
};

static void Synthetic()
{
    FRow Rows[]={{1,0,1,2,5,10,201,2,{0,0,.5f},.7f,.4f,.3f,true,true},
                 {2,1,2,2,100,100,301,3,{0,0,.5f},.6f,.4f,-.1f,true,true},
                 {3,2,3,2,300,300,0,4,{0,0,.75f},.5f,.5f,0,true,true}};
    LumeBodies::FLine Line;
    const auto Build=[&](int Id,int Tick){return Line.Build(Rows,3,Id,Tick,17,101);};
    assert(!Build(3,299)&&!Line.Count);
    assert(Build(1,10)&&Line.Count==1&&Line.Members[0].AgeTicks==5&&!Line.MissingParent);
    assert(Build(3,300)&&Line.Count==3&&!Line.MissingParent&&!Line.Members[1].Death);
    assert(Line.Members[0].HasBias&&Line.Members[0].Bias==0&&Line.Members[1].Bias<0);
    const float Actual=Line.Radius(1,false);
    assert(Line.Stage(1,true)==0&&Line.Radius(1,true)<Actual);
    assert(Line.Radius(1,false)==Actual&&Line.Radius(0,true)!=Line.Radius(1,true));
    assert(Build(3,301)&&Line.Members[1].Death==301&&Line.Members[1].AgeTicks==200);
    assert(Build(3,300)&&!Line.Members[1].Death);
    Rows[0].Era=1;
    assert(Build(3,310)&&Line.Count==2&&Line.MissingParent);
    Rows[1].bHasBody=false;
    assert(Build(3,310)&&!Line.Members[1].HasBias&&!Line.Members[1].HasBody);
    Rows[1].Death=300;
    assert(Build(3,310)&&Line.Count==1&&Line.MissingParent);
    Rows[2].Bias=std::numeric_limits<float>::quiet_NaN();
    assert(Build(3,310)&&!Line.Members[0].HasBias);
    Rows[2].Death=301;
    assert(Build(3,310)&&Line.Members[0].AgeTicks==0);
    std::puts("PASS founder, three generations, actual and matched growth, one-tick life, rewind and gaps");
}

static void Diagram()
{
    using namespace LumeBodies;
    FPosture Pose;
    int Feet=0,Grips=0,Paddles=0,Tilts=0;
    const auto Stroke=[&](EStroke Ink,const auto& Points){
        for(const auto& P:Points)
            assert(P.X>=0&&P.X<=286&&P.Y>=0&&P.Y<=160);
        Feet+=Ink==EStroke::Foot&&Points.size()==33;
        Paddles+=Ink==EStroke::Paddle&&Points.size()==3;
        Grips+=Ink==EStroke::Grip&&Points.size()==5;
        if(Ink==EStroke::Tilt&&Points.size()==2){
            assert(Points[1].Y<Points[0].Y);
            ++Tilts;
        }
    };
    Draw(Pose,1,Stroke);
    assert(!Tilts);
    Pose.Radius=9;Pose.Tilt=.28f;Pose.Pair=2;
    Pose.Marks={{1,EUse::Foot,4,12},{1,EUse::Foot,4,-12},
        {2,EUse::Grip,15,0},{3,EUse::Paddle,-10,-8}};
    Draw(Pose,Pose.Extent(),Stroke);
    assert(Feet==2&&Grips==1&&Paddles==1&&Tilts==1);
    std::puts("PASS top and side projections, missing pose, pad and paddle marks, alternate grip");
}

static int Record(void* Data,int Tick,int Id,const LLEntry* Entry)
{
    auto& Rows=*static_cast<std::vector<FRow>*>(Data);
    if(!Entry){Rows.at(Id-1).Death=Tick;return 1;}
    assert(Id==int(Rows.size())+1);
    FRow R{Id,Entry->parent,Entry->gen,Entry->epoch,Entry->birth,Tick,0,Entry->pairs};
    R.Gene[2]=Entry->gene[2];
    assert(Entry->shore.version==LL_SHORE_BODY_ABI);
    R.Reach=Entry->shore.reach;R.Power=Entry->shore.power;R.bHasBody=true;
    R.Bias=Entry->shore.bias;R.bHasBias=Entry->shore.hasBias!=0;
    Rows.push_back(R);
    return 1;
}

static void Native()
{
    std::vector<FRow> Rows;
    std::vector<unsigned char> World(ll_size());
    auto History=std::make_unique<LLHistory>();
    auto P=std::make_unique<LLPicture>();
    LLLifeWatch Watch{};
    ll_init_wild(World.data(),709);
    assert(ll_lives_init(World.data(),History.get(),&Watch,Record,&Rows));
    assert(ll_lives_step(World.data(),History.get(),9600,&Watch,Record,&Rows));
    assert(ll_hash(World.data())==3312381551u&&ll_tide_hash(World.data())==3506400662u);
    const auto Before=World;
    ll_view(World.data(),P.get());
    LumeBodies::FLine Line;
    int Young=0,Three=0;
    for(int I=0;I<P->count;I++){
        auto& A=P->actors[I];
        assert(Line.Build(Rows.data(),int(Rows.size()),A.id,P->tick,P->seed,LL_RULE_WILD));
        assert(!Line.MissingParent&&Line.Radius(0,false)==A.radius);
        assert(Line.Members[0].HasBody&&!Line.Members[0].HasBias);
        Young+=Line.Stage(0,false)<1;Three+=Line.Count==3;
        assert(Line.Observe(*P,LL_RULE_WILD));
        assert(Line.Response.HasDecision()==(A.handDecisions>0));
        assert(!Line.Observe(*P,LL_RULE_WORKING_SHORE_V1)&&!Line.Response.Observed);
        ++A.birthTick;assert(!Line.Observe(*P,LL_RULE_WILD));--A.birthTick;
        --P->tick;assert(!Line.Observe(*P,LL_RULE_WILD));++P->tick;
    }
    assert(Three&&Young&&Before==World);
    std::printf("PASS wild 709 through 9600, %d native radii, %d juveniles, %d three-generation comparisons. Line %zu B\n",
        P->count,Young,Three,sizeof(Line));
}

static void Penn()
{
    FLumeClock Clock;
    assert(Clock.Reset(709,true));
    Clock.Seek(9600.75);Clock.Render();
    const auto Run=Clock.Ledger.RunId();
    Clock.Frame.Focus=119;
    TArray<FLifeRow> Rows;
    Clock.Ledger.ReadAt(9600,Rows);
    LumeBodies::FRecord R;
    assert(!LumeBodies::ReadFamily(Clock,Rows,119,9601,R));
    assert(LumeBodies::ReadFamily(Clock,Rows,119,9600,R));
    assert(R.Count==3&&R.Members[0].Id==119&&!R.MissingParent&&R.Response.Observed);
    assert(!R.Current.Valid()&&!R.Earlier.Valid());
    for(const auto& M:R.Members)assert(M.HasBody&&!M.HasBias);
    assert(R.Members[1].Id==R.Members[0].Parent&&R.Members[2].Id==R.Members[1].Parent);
    assert(R.Stage(0,false)==R.Stage(1,true)&&R.Stage(1,false)>R.Stage(1,true));
    assert(R.Radius(0,false)==R.Radius(0,true)&&R.Radius(1,false)>R.Radius(1,true));
    float Size[2]{},BirthRadius[2]{};
    int Dashes[2]{};
    for(int Mode=0;Mode<2;Mode++)LumeBodies::DrawGrowth(R,1,Mode!=0,[&](LumeBodies::EStroke Ink,const auto& Points){
        for(const auto& P:Points)assert(P.X>=0&&P.Y>=0&&P.X<=152&&P.Y<=160);
        if(Ink==LumeBodies::EStroke::Display)Size[Mode]=Points[0].X-76;
        if(Ink==LumeBodies::EStroke::Birth)BirthRadius[Mode]=Points[0].X-76;
        if(Ink==LumeBodies::EStroke::Actual)Dashes[Mode]++;
    });
    assert(Size[0]>Size[1]&&BirthRadius[0]==BirthRadius[1]&&!Dashes[0]&&Dashes[1]==16);
    assert(std::abs(Size[0]/Size[1]-R.Radius(1,false)/R.Radius(1,true))<1.e-5f);
    assert(Clock.Cursor()==9600.75&&Clock.Frame.Focus==119&&Clock.Ledger.RunId()==Run);
    assert(Clock.StateHash()==3312381551u&&Clock.TideHash()==3506400662u);
    std::printf("PASS Penn #119, parent #%d radius %.4f actual / %.4f matched, grandparent #%d, cursor 9600.75\n",
        R.Members[1].Id,R.Radius(1,false),R.Radius(1,true),R.Members[2].Id);
    const int Birth=R.Members[0].Birth;
    assert(!LumeBodies::ReadFamily(Clock,Rows,119,Birth-1,R)&&!R.Count&&!R.Response.Observed);
    assert(LumeBodies::ReadFamily(Clock,Rows,119,Birth,R)&&R.Members[0].AgeTicks==0&&!R.Response.Observed);
    assert(LumeBodies::ReadFamily(Clock,Rows,62,8734,R)&&!R.Members[0].Death);
    assert(LumeBodies::ReadFamily(Clock,Rows,62,8735,R)&&R.Members[0].Death==8735);
    assert(Clock.Cursor()==9600.75&&Clock.Frame.Focus==119&&Clock.Ledger.RunId()==Run);
}

static void Poses()
{
    FRow Row{1,0,1,1,-4,0,0,2,{0,0,.5f},.6f,.4f,.25f,true,true};
    LumeBodies::FRecord R;
    assert(R.Build(&Row,1,1,25,709,LL_RULE_WORKING_SHORE_V2));
    struct FSource
    {
        LLShoreBody Now{},Previous{};
        int Oldest() const {return 8;}
        bool ReadBodyAt(int Id,int Tick,LLShoreBody& Out) const {Out=Now;return Id==1&&Tick==25;}
        bool ReadOppositeLoad(int Id,int Tick,LLShoreBody& Out) const {Out=Previous;return Id==1&&Tick==25;}
    } Clock;
    auto& Free=Clock.Previous;
    Free.scope={LL_SHORE_BODY_ABI,LL_RULE_WORKING_SHORE_V2,709,1,24,1};
    Free.birth={LL_SHORE_BODY_ABI,.6f,.4f,.25f,1,7,.1f};
    Free.grip.id=1;Free.grip.birth=-4;Free.grip.pairs=2;
    Free.radius=8;Free.poseValid=1;Free.propulsion=1;Free.supportCount=2;
    Free.support=.6f;Free.appliedBias=.25f;
    for(auto& Pair:Free.pair)for(int Side=0;Side<2;Side++){
        Pair.contact[Side]=LL_SHORE_FOOT;
        Pair.y[Side]=Side?-8.f:8.f;
        Pair.support[Side]=.15f;Pair.stroke[Side]=.1f;
    }
    auto& Held=Clock.Now;
    Held=Free;Held.scope.tick=25;Held.grip.activePair=Held.grip.boundPair=2;Held.grip.reed={27,4};
    Held.supportCount=1;Held.support=.3f;Held.load=.7f;Held.tilt=.2f;Held.slip=.1f;Held.propulsion=.43f;
    Held.pair[1]={};
    Held.pair[1].contact[0]=Held.pair[1].contact[1]=LL_SHORE_GRASP;
    R.ReadPosture(Clock);
    assert(R.Current.Valid()&&R.Current.Pair==2&&R.Current.Supports==1&&R.Current.Stroke==.2f);
    assert(R.Earlier.Valid()&&!R.Earlier.Pair&&R.Earlier.Stroke==.4f);
    assert(R.Current.Marks[0].Side==-8&&R.Current.Marks[1].Side==8);
    FLumeBody Actor;
    Actor.Id=1;Actor.Birth=-4;Actor.Pairs=2;
    Actor.bHasShoreBody=true;Actor.ShoreBody=Free;
    FLumeFrame Frame;
    Frame.Rules=Free.scope.rules;Frame.Epoch=1;Frame.Seed=709;Frame.Tick=24;Frame.Time=1.5f;
    FLumeFrond Reed;
    Reed.Id=27;Reed.Born=4;Reed.Owner=1;
    const auto Hand=[&](){return LumeReach::HandFor(Actor,Actor.Holding?&Reed:nullptr,Frame);};
    const auto Pose=[&](){return LumeReach::PoseFor(Actor,Frame,Hand());};
    assert(Pose()&&!Hand().Loaded&&!Hand().Pair&&!Actor.bHasShoreGrip);
    Actor.ShoreBody=Held;Actor.ShoreGrip=Held.grip;Actor.Holding=27;Actor.bHasShoreGrip=true;
    assert(!Pose()); // stale tick
    Frame.Tick=25;Frame.Time=25.f/16;
    assert(Pose()&&Hand().Pair==2&&Hand().Loaded&&Hand().UseSample);
    Frame.Time+=.5f/16;assert(!Hand().UseSample&&Pose());
    ++Reed.Born;assert(!Hand().Loaded&&!Pose());--Reed.Born;
    Reed.Owner=0;assert(!Hand().Loaded&&!Pose());Reed.Owner=1;
    Actor.ShoreGrip.activePair=0;assert(!Hand().Loaded&&!Pose());
    Actor.ShoreGrip=Held.grip;Frame.Rules=LL_RULE_WORKING_SHORE_V1;
    assert(Hand().Pair==2&&Hand().Loaded&&!Pose());
    Free.scope.tick=26;R.ReadPosture(Clock);assert(!R.Earlier.Valid());
    Free.scope.tick=7;R.ReadPosture(Clock);assert(!R.Earlier.Valid());
    Free.scope.tick=24;Free.scope.epoch=2;R.ReadPosture(Clock);assert(!R.Earlier.Valid());
    Held.supportCount=2;R.ReadPosture(Clock);assert(!R.Current.Valid());
    Held.supportCount=1;Held.pair[1].support[0]=.1f;R.ReadPosture(Clock);assert(!R.Current.Valid());
    Held.pair[1].support[0]=0;Held.grip.activePair=0;R.ReadPosture(Clock);assert(!R.Current.Valid());
    Held.grip.activePair=2;Held.scope.complete=0;R.ReadPosture(Clock);assert(!R.Current.Valid());
    std::puts("PASS free unbound hand, held second pair, mixed shoreline, pair counts and excluded transitions");
}

static LumeBodies::FRecord Observe(FLumeClock& Clock,int Id,int Tick)
{
    Clock.Seek(Tick);Clock.Render();
    auto& F=Clock.Frame;
    F.Focus=Id;
    const auto* B=F.Get(Id);
    assert(B&&B->bHasShoreBody);
    TArray<uint8> Before,After;
    assert(Clock.CopyShore(Before));
    LLShoreBody NativeBody{};
    assert(ll_shore_body(Before.GetData(),Id,&NativeBody)&&NativeBody.poseValid);
    const auto& G=NativeBody.grip;
    assert(!std::memcmp(&NativeBody,&B->ShoreBody,sizeof NativeBody));
    const auto* Reed=B->Holding?&F.Fronds[B->Holding-1]:nullptr;
    const auto Hand=LumeReach::HandFor(*B,Reed,F);
    const auto* Pose=LumeReach::PoseFor(*B,F,Hand);
    assert(Pose&&Hand.Loaded==bool(G.activePair));
    if(Hand.Loaded)assert(Hand.UseSample&&Hand.Pair==G.activePair&&Hand.X==G.loadedX&&Hand.Y==G.loadedY);
    LumeReach::FStance Stance;
    Stance.Set(*Pose,B->Angle);
    assert(std::abs(std::atan2(Stance.Rise,Stance.Along)-NativeBody.tilt)<1.e-6f);
    TArray<FLifeRow> Rows;
    Clock.Ledger.ReadAt(Tick,Rows);
    LumeBodies::FRecord R;
    assert(LumeBodies::ReadFamily(Clock,Rows,Id,Tick,R)&&R.Current.Valid()&&R.Count==3);
    assert(R.Current.Radius==NativeBody.radius&&R.Stage(0,false)==NativeBody.growth);
    assert(R.Current.Tilt==NativeBody.tilt&&R.Current.Slip==NativeBody.slip&&R.Current.Load==NativeBody.load);
    assert(R.Current.Pair==G.activePair&&R.Current.Supports==NativeBody.supportCount);
    assert(R.Members[0].HasBias&&R.Members[0].Bias==NativeBody.birth.bias);
    int Supports=0;
    for(int I=0;I<G.pairs;I++){
        bool Ground=false;
        for(int Half=0;Half<2;Half++){
            const auto& Pair=NativeBody.pair[I];
            const int Side=1-Half;
            const auto Pad=Stance.Place(*B,F,I,Half,B->Radius,-12.);
            const auto& Point=R.Current.Marks.at(I*2+Half);
            if(I+1==G.activePair){
                assert(!Pad.Visible&&Point.Use==LumeBodies::EUse::Grip);
                assert(Pair.x[Side]==Hand.X&&Pair.y[Side]==Hand.Y);
                continue;
            }
            // Paused endpoints must land on the projected XY of this
            // exact completed tick, regardless of pad tessellation.
            assert(Pad.Visible&&std::abs(Pad.X-10.*Pair.x[Side])<.003&&std::abs(Pad.Y-10.*Pair.y[Side])<.003);
            const double C=std::cos(NativeBody.angle),S=std::sin(NativeBody.angle);
            const double FX=NativeBody.x+C*Point.Forward-S*Point.Side;
            const double FY=NativeBody.y+S*Point.Forward+C*Point.Side;
            assert(std::abs(FX-Pair.x[Side])<.001&&std::abs(FY-Pair.y[Side])<.001);
            if(Pair.support[Side]>0){
                Ground=true;
                assert(Pad.Weight>0&&Pad.Z==F.Surface(Pad.X,Pad.Y)+.063f*B->Radius);
            }else assert(!Pad.Weight&&Point.Use==LumeBodies::EUse::Paddle);
        }
        Supports+=Ground;
    }
    assert(Supports==R.Current.Supports);
    assert(Clock.CopyShore(After)&&After==Before&&Clock.Cursor()==Tick&&F.Focus==Id);
    return R;
}

static void Carry(FLumeClock& Clock,int Id,int Parent,int Grandparent,int Free,int Tick,int Release,int Piece,int Pair)
{
    const auto Before=Observe(Clock,Id,Free);
    assert(!Before.Current.Pair);
    const auto Held=Observe(Clock,Id,Tick);
    assert(Held.Members[1].Id==Parent&&Held.Members[2].Id==Grandparent);
    assert(Held.Current.Pair==Pair&&Held.Current.Piece==Piece&&Held.Current.Load>0);
    assert(Held.Earlier.Valid()&&Held.Earlier.Tick==Free&&!Held.Earlier.Pair);
    assert(Held.Earlier.Tilt==Before.Current.Tilt&&Held.Earlier.Supports==Before.Current.Supports);
    const auto Released=Observe(Clock,Id,Release);
    assert(!Released.Current.Pair&&Released.Earlier.Valid()&&Released.Earlier.Tick==Release-1);
    assert(Released.Earlier.Pair==Pair&&Released.Earlier.Piece==Piece);
    for(int I=0;I<3;I++)assert(Held.Members[I].Bias==Before.Members[I].Bias&&
        Held.Members[I].Bias==Released.Members[I].Bias);
    if(Id==52)assert(Held.Current.Tilt>1&&Held.Current.Slip>.6f&&Released.Current.Tilt<Held.Current.Tilt);
    if(Id==51)assert(Held.Current.Tilt==0);
    std::printf("PASS 709 rule 101 #%d reed %d pair %d/%d ticks %d %d %d, tilt %.6f / %.6f / %.6f, supporting pairs %d / %d / %d\n",
        Id,Piece,Pair,Held.Members[0].Pairs,Free,Tick,Release,Before.Current.Tilt,Held.Current.Tilt,Released.Current.Tilt,
        Before.Current.Supports,Held.Current.Supports,Released.Current.Supports);
}

int main()
{
    Synthetic();Diagram();Native();Penn();Poses();
    FLumeClock Clock;
    assert(Clock.ResetRules(709,LL_RULE_WORKING_SHORE_V2));
    Clock.Seek(4154);Clock.Render();
    const auto Run=Clock.Ledger.RunId();
    Carry(Clock,52,40,23,3987,3992,3997,104,1);
    Carry(Clock,51,48,39,4111,4116,4154,18,2);
    assert(Clock.Present()==4154&&Clock.Ledger.RunId()==Run);
}
