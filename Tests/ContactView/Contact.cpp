#include "../GrowthView/Primitives.h"
#include "LumenCore.h"
#include "LumeFrame.h"
#include "WithinReachGrip.h"
#include "Contact.inl"
#include "Tissue.h"
#ifdef CHECK_RIB
#include "Spine.inl"
#endif

using World=std::vector<uint8>;

static const LLActor* Actor(const LLPicture& Picture, int Id)
{
    for(int I=0; I<Picture.count; ++I)
    {
        if(Picture.actors[I].id==Id) return &Picture.actors[I];
    }
    return nullptr;
}

// The completed picture decides which body and piece exist. Use the
// following picture only for movement permitted by the clock.
static FLumeFrame Project(World& Data, const LLPicture& Now, const LLPicture& Next, int Id, float T)
{
    FLumeFrame Frame;
    Frame.Rules=ll_rules(Data.data());
    Frame.Seed=Now.seed;
    Frame.Epoch=Now.epoch;
    Frame.Tick=Now.tick;
    Frame.Time=(Frame.Tick+T)/16.f;
    Frame.bWild=Now.wild!=0;
    Frame.Level=Now.level;
    Frame.Height.resize(181*118);
    ll_map(Data.data(),Frame.Height.data());
    const LLActor& A=*Actor(Now,Id);
    const auto* Later=Actor(Next,Id);
    const bool Working=Frame.Rules>=LL_RULE_WORKING_SHORE_V1;
    if(!Later || Later->birthTick!=A.birthTick || Next.epoch!=Now.epoch ||
        (Working && Later->holding!=A.holding)) T=0;
    const auto& B=Later ? *Later : A;
    Frame.Fronds.resize(Now.materials.count);
    if(A.holding)
    {
        const int Index=A.holding-1;
        const LLFrond& P=Now.materials.pieces[Index];
        const LLFrond& Q=Next.materials.pieces[Index];
        if(P.born!=Q.born || (Working && (P.owner!=Q.owner || P.revision!=Q.revision ||
            P.grabTick!=Q.grabTick || std::memcmp(P.links,Q.links,sizeof P.links)))) T=0;
        auto& Reed=Frame.Fronds[Index];
        Reed.Id=A.holding;
        Reed.Born=P.born;
        Reed.Owner=P.owner;
        Reed.Revision=P.revision;
        Reed.HeldSince=P.grabTick;
        Reed.GrabOffset=10*P.grabOffset;
        Reed.Width=10*P.width;
        Reed.Half=10*P.half;
        Reed.Angle=P.angle+T*std::remainder(Q.angle-P.angle,Tau);
        Reed.Position.X=10.*FMath::Lerp(P.x,Q.x,T);
        Reed.Position.Y=10.*FMath::Lerp(P.y,Q.y,T);
        Reed.Position.Z=Frame.Surface(Reed.Position.X,Reed.Position.Y);
    }
    Frame.Bodies.resize(1);
    auto& Body=Frame.Bodies.front();
    Body.Id=Id;
    Body.Parent=A.parent;
    Body.Birth=A.birthTick;
    Body.Pairs=A.pairs;
    Body.Holding=A.holding;
    Body.Reach=A.reach;
    Body.Power=A.power;
    Body.Grip=FMath::Lerp(A.grip,B.grip,T);
    Body.Ground=FMath::Lerp(A.ground,B.ground,T);
    Body.Stride=FMath::Lerp(A.stride,B.stride,T);
    Body.Angle=A.angle+T*std::remainder(B.angle-A.angle,Tau);
    Body.Radius=10*FMath::Lerp(A.radius,B.radius,T);
    Body.Position.X=10*FMath::Lerp(A.x,B.x,T);
    Body.Position.Y=10*FMath::Lerp(A.y,B.y,T);
    Body.Position.Z=Frame.Surface(Body.Position.X,Body.Position.Y);
    std::copy_n(A.gene,6,Body.Traits);
    if(Working)
    {
        Body.bHasShoreBody=ll_shore_body(Data.data(),Id,&Body.ShoreBody)!=0;
        Body.ShoreGrip=Body.ShoreBody.grip;
        Body.bHasShoreGrip=Body.ShoreGrip.boundPair!=0;
        assert(Body.bHasShoreBody);
    }
    return Frame;
}

// Each detailed paw emits the pad and three lobes followed by the limb.
// Read the clasp halfway between the single lower and paired upper lobes.
static FVector Endpoint(const FLayer& Skin, int Half, int Detail)
{
    if(!Detail) return Skin.Points[Half];
    const auto* Palm=Skin.Points.data()+5*Half;
    const FVector Upper=(Palm[2]+Palm[Half?3:1])*.5;
    return (Upper+Palm[Half?1:3])*.5;
}

static void CheckGrip(const FLumeFrame& Frame, int Pair)
{
    const auto& Body=Frame.Bodies.front();
    const auto& Reed=Frame.Fronds[Body.Holding-1];
    const FVector Axis(std::cos(Reed.Angle),std::sin(Reed.Angle),0);
    const FVector Grip=Reed.Position+Axis*Reed.GrabOffset;
    FVector Target=Grip;
    if(Body.bHasShoreGrip && Frame.Tick==Frame.Time*16)
    {
        Target.X=10.*Body.ShoreGrip.loadedX;
        Target.Y=10.*Body.ShoreGrip.loadedY;
    }
    FVector First[2];
    for(int Detail : {0,1,2})
    {
        FLayer Skin,Glass,Glow,Eye;
        FShape Shape(Body,Frame,Skin,Glass,Glow,Eye,Detail);
        assert(Shape.HandPair==Pair && Shape.Carry==1 && Shape.Pull>0 && Shape.Recovery==0);
        if(Frame.Rules==LL_RULE_WORKING_SHORE_V2)
        {
            assert(Shape.Pose && Shape.Pose->grip.activePair==Pair);
            assert(std::abs(Shape.Axes.X.Z-std::sin(Shape.Pose->tilt))<1.e-6);
            if(Frame.Tick==3992)
            {
                assert(std::abs(Shape.Pose->tilt-1.120)<.001 && std::abs(Shape.Pose->slip-.701)<.001);
                assert(Shape.Pose->supportCount==1);
            }
            if(Frame.Tick==4116) assert(Shape.Pose->tilt==0 && Shape.Pose->slip==0 && Shape.Pose->supportCount==2);
        }
        else assert(!Shape.Pose);
        Shape.Leg(Pair-1,0);
        Shape.Leg(Pair-1,1);
        FVector Mid;
        for(int Half : {0,1})
        {
            const FVector Tip=Endpoint(Skin,Half,Detail);
            if(Detail) assert((Tip-First[Half]).Size()<.0001);
            else First[Half]=Tip;
            const double Offset=(Tip-Grip)|Axis;
            const FVector Spine=Grip+Axis*Offset;
            assert(std::abs(Tip.X-Spine.X)<.32 && std::abs(Tip.Y-Spine.Y)<.32);
            assert(std::abs(Tip.Z-Frame.Surface(Tip.X,Tip.Y)-.34f*Body.Radius)<.0001);
            if(Shape.Pose)
            {
                assert(std::abs(Tip.X-Target.X)<.0001 && std::abs(Tip.Y-Target.Y)<.0001);
                const auto Contact=LumeReach::ContactFor(*Shape.Pose,Pair-1,Half);
                assert(Contact.Kind==LL_SHORE_GRASP && Contact.Support==0 && Contact.Stroke==0);
            }
#ifdef CHECK_RIB
            const float U=.5f+.5f*float((Tip-Reed.Position)|Axis)/Reed.Half;
            const FVector Rib=FReed(Frame,Reed,0).Spine(std::clamp(U,0.f,1.f));
            // Perspective at 1080p, 55 degree vertical FOV, at six radii.
            // Compare actual points, including vertical drape, from both sides.
            for(double Side : {-1.,1.})
            {
                const auto ProjectPoint=[&](FVector P)
                {
                    const FVector D=P-Grip;
                    const double Depth=6*Body.Radius+Side*D.Y;
                    return FVector(D.X,D.Z,0)*(540/std::tan(55*Tau/720.)/Depth);
                };
                assert((ProjectPoint(Rib)-ProjectPoint(Tip)).Size()<=2.);
            }
#endif
            Mid+=Tip*.5;
        }
        assert(std::abs(Mid.X-Target.X)<.0001 && std::abs(Mid.Y-Target.Y)<.0001);
    }
}

static void Reject(FLumeFrame Frame)
{
    const auto RejectHeld=[](const FLumeFrame& Bad)
    {
        FLayer Skin,Glass,Glow,Eye;
        FShape Shape(Bad.Bodies.front(),Bad,Skin,Glass,Glow,Eye,1);
        assert(Shape.Carry==0 && Shape.Pull==0);
    };
    auto& Body=Frame.Bodies.front();
    auto& Reed=Frame.Fronds[Body.Holding-1];
    ++Reed.Owner;
    RejectHeld(Frame);
    --Reed.Owner;
    if(Body.bHasShoreGrip)
    {
        ++Reed.Born;
        RejectHeld(Frame);
        --Reed.Born;
        ++Frame.Epoch;
        RejectHeld(Frame);
        --Frame.Epoch;
    }
    Reed.HeldSince=Frame.Tick+1;
    RejectHeld(Frame);
}

// Synthetic routing checks. These rules expose either the ordinary
// reciprocal frond or the same measured front binding as Working Shore.
static void OtherRules(FLumeFrame Frame)
{
    auto& Body=Frame.Bodies.front();
    if(Frame.Rules==LL_RULE_WILD)
    {
        for(auto Rule : {LL_RULE_SHORE,LL_RULE_SOCIAL,LL_RULE_RENEWAL})
        {
            Frame.Rules=Rule;
            CheckGrip(Frame,1);
            Reject(Frame);
        }
    }
    else if(Frame.Rules==LL_RULE_WORKING_SHORE_V1)
    {
        for(auto Rule : {LL_RULE_FLOW,LL_RULE_FLOW_CURRENT,LL_RULE_FLOW_UNTOUCHED,
                         LL_RULE_FOOTING,LL_RULE_FOOTING_FLOW})
        {
            Frame.Rules=Rule;
            Body.ShoreBody.scope.rules=Rule;
            CheckGrip(Frame,1);
            Reject(Frame);
        }
    }
}

static void Observe(World& Data, int Tick, int Id, int Piece=0, int Pair=1)
{
    ll_step(Data.data(),Tick-ll_tick(Data.data()));
    const World Saved=Data;
    World Forward=Data;
    ll_step(Forward.data(),1);
    auto Now=std::make_unique<LLPicture>();
    auto Next=std::make_unique<LLPicture>();
    ll_view(Data.data(),Now.get());
    ll_view(Forward.data(),Next.get());
    const auto* A=Actor(*Now,Id);
    assert(A && A->holding==Piece);
    std::printf("native %u %u %d #%d grip %.3f piece %d %08x %08x\n",
        Now->seed,ll_rules(Data.data()),Tick,Id,A->grip,A->holding,ll_hash(Data.data()),ll_tide_hash(Data.data()));
    for(float Fraction : {0.f,.25f,.5f,.75f})
    {
        auto Frame=Project(Data,*Now,*Next,Id,Fraction);
        const auto& Body=Frame.Bodies.front();
        if(Piece)
        {
            CheckGrip(Frame,Pair);
            Reject(Frame);
            if(Tick==9410 || Tick==5505) OtherRules(Frame);
            continue;
        }
        FLayer Skin,Glass,Glow,Eye;
        FShape Shape(Body,Frame,Skin,Glass,Glow,Eye,1);
        assert(Shape.Carry==0 && Shape.Pull==0);
        if(Tick==5504 || Tick==5302)
        {
            assert(Shape.FreeTarget && (Tick==5504 ? Body.Grip>.15f : Body.Grip<0));
            Shape.Leg(0,0);
            Shape.Leg(0,1);
            const FVector Middle=(Skin.Points[2]+Skin.Points[7])*.5;
            assert(std::abs(Middle.X-Shape.Grasp.X)<.0001 && std::abs(Middle.Y-Shape.Grasp.Y)<.0001);
            if(!Fraction)
            {
                assert(std::abs(Middle.X-10.*Body.ShoreGrip.handX)<.002);
                assert(std::abs(Middle.Y-10.*Body.ShoreGrip.handY)<.002);
            }
        }
        if(Tick==4154 || Tick==3894)
        {
            const auto& Source=Now->materials.pieces[Tick==4154 ? 17 : 156];
            assert(Source.maker==Id && Source.placed==Tick && !Source.owner);
            FLumeFrond Reed;
            Reed.Maker=Id;
            Reed.Revision=Source.revision;
            Reed.Born=Source.born;
            Reed.Placed=Tick;
            Reed.HeldSince=Source.grabTick;
            assert((ReleaseFlex(Frame,Reed)>0)==(Fraction>0));
            Frame.Tick+=7;
            Frame.Time=Frame.Tick/16.f;
            assert(ReleaseFlex(Frame,Reed)==0);
        }
    }
    if(Tick==12584)
    {
        const LLFrond& Before=Now->materials.pieces[Piece-1];
        const LLFrond& After=Next->materials.pieces[Piece-1];
        assert(!Actor(*Next,Id) && Next->tick==12585 && !After.owner && After.maker==Id);
        assert(Before.born==After.born && Before.x==After.x && Before.y==After.y);
        assert(Before.revision+1==After.revision && After.placed==Next->tick);
        assert(std::find(std::begin(After.links),std::end(After.links),115)!=std::end(After.links));
        bool Died=false;
        for(int I=0; I<Next->numBeats; ++I)
        {
            const auto& Beat=Next->beats[I];
            if(Beat.kind==LL_LOSS && Beat.tick==Next->tick && Beat.a==Id) Died=true;
        }
        assert(Died);
        std::puts("PASS #118 death release, same centre, new revision and join to #115");
    }
    assert(Data==Saved);
}

int main()
{
    CheckTissue();
#ifdef RECORDED_EVENTS
    RecordedEvents();
#endif
    World Data(ll_size());
    assert(ll_init_rules(Data.data(),709,101));
    Observe(Data,3987,52);
    Observe(Data,3988,52,104);
    Observe(Data,3992,52,104);
    Observe(Data,3997,52);
    Observe(Data,4111,51);
    Observe(Data,4116,51,18,2);
    Observe(Data,4154,51);
    assert(ll_init_rules(Data.data(),71038,100));
    Observe(Data,5302,56);
    Observe(Data,5303,56,68);
    Observe(Data,5504,56);
    Observe(Data,5505,56,55);
    Observe(Data,5507,56);
    assert(ll_init_rules(Data.data(),71003,3));
    Observe(Data,9410,105,118);
    Observe(Data,12584,105,118);
    assert(ll_init_rules(Data.data(),71038,110));
    Observe(Data,3857,47,157);
    Observe(Data,3894,47);
    assert(ll_init_rules(Data.data(),71038,112));
    Observe(Data,3989,41,13);
    std::puts("PASS three detail tiers, four fractional samples, native controls, free, miss, hold, release and stale grips");
}
