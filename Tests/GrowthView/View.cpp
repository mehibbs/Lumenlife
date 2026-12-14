#include "Primitives.h"
#include "LumenCore.h"
#include "LumeBlueprint.h"
#include "LumeFrame.h"
#include "WithinReachGrip.h"
#include "Arm.inl"

using World=std::vector<uint8>;
static const LLActor& Find(const LLPicture& View,int Id){
    for(int I=0;I<View.count;I++)if(View.actors[I].id==Id)return View.actors[I];
    assert(false);
    return View.actors[0];
}

static float Angle(float A,float B,float T){return A+std::remainder(B-A,Tau)*T;}

// Use native completed records and two adjacent native pictures. As in
// the clock, freeze interpolation at a change of owner, slot or links.
static FLumeFrame FrameFor(World& Data,int Id,float Fraction){
    auto Now=std::make_unique<LLPicture>(),Next=std::make_unique<LLPicture>();
    ll_view(Data.data(),Now.get());
    World Forward=Data;
    ll_step(Forward.data(),1);
    ll_view(Forward.data(),Next.get());
    FLumeFrame F;
    F.Rules=ll_rules(Data.data());F.Tick=Now->tick;F.Seed=Now->seed;
    F.Time=(F.Tick+Fraction)/16.f;F.Epoch=Now->epoch;F.Level=Now->level;F.bWild=true;
    F.Height.resize(181*118);
    ll_map(Data.data(),F.Height.data());
    const LLActor& A=Find(*Now,Id);
    const LLActor& B=Find(*Next,Id);
    float T=A.holding==B.holding&&A.birthTick==B.birthTick&&Now->epoch==Next->epoch?Fraction:0.f;
    F.Fronds.resize(Now->materials.count);
    if(A.holding){
        const int I=A.holding-1;
        const LLFrond& P=Now->materials.pieces[I];
        const LLFrond& Q=Next->materials.pieces[I];
        if(P.born!=Q.born||P.revision!=Q.revision||P.owner!=Q.owner||P.grabTick!=Q.grabTick||
           std::memcmp(P.links,Q.links,sizeof P.links))T=0;
        FLumeFrond& R=F.Fronds[I];
        R.Id=A.holding;R.Owner=P.owner;R.Born=P.born;R.HeldSince=P.grabTick;R.Revision=P.revision;
        R.Half=P.half*10;R.Width=P.width*10;R.GrabOffset=P.grabOffset*10;
        R.Angle=Angle(P.angle,Q.angle,T);
        R.Position.X=10.*FMath::Lerp(P.x,Q.x,T);R.Position.Y=10.*FMath::Lerp(P.y,Q.y,T);
        R.Position.Z=F.Surface(R.Position.X,R.Position.Y);
    }
    F.Bodies.resize(1);
    FLumeBody& V=F.Bodies[0];
    V.Id=Id;V.Birth=A.birthTick;V.Parent=A.parent;V.Pairs=A.pairs;V.Holding=A.holding;
    V.Reach=A.reach;V.Power=A.power;V.Grip=FMath::Lerp(A.grip,B.grip,T);
    V.Radius=10*FMath::Lerp(A.radius,B.radius,T);V.Angle=Angle(A.angle,B.angle,T);
    V.Position.X=10*FMath::Lerp(A.x,B.x,T);V.Position.Y=10*FMath::Lerp(A.y,B.y,T);
    V.Position.Z=F.Surface(V.Position.X,V.Position.Y);
    V.Energy=A.energy;V.Ground=FMath::Lerp(A.ground,B.ground,T);
    V.Stride=FMath::Lerp(A.stride,B.stride,T);V.Juvenile=FMath::Lerp(A.juvenile,B.juvenile,T);
    std::copy_n(A.gene,6,V.Traits);
    V.bHasShoreBody=ll_shore_body(Data.data(),Id,&V.ShoreBody)!=0;
    assert(V.bHasShoreBody&&ll_shore_grip(Data.data(),Id,&V.ShoreGrip));
    V.bHasShoreGrip=V.ShoreGrip.boundPair!=0;
    return F;
}

static void Near(double A,double B){assert(std::abs(A-B)<.0001);}
static const FLumeFrond* Piece(const FLumeFrame& F){
    int Slot=F.Bodies.front().Holding;
    return Slot>0&&Slot<=F.Fronds.Num()?&F.Fronds[Slot-1]:nullptr;
}
static LumeReach::FGrowthHand Project(const FLumeFrame& F){
    return LumeReach::GrowthHandFor(F.Bodies.front(),Piece(F),F);
}

// At reduced detail a limb ends at the contact. In the two higher levels
// measure the middle digit or the midpoint of the opposing clasp digits.
static FVector Contact(const FLayer& Skin,int Detail,int Half,bool Held){
    if(!Detail)return Skin.Points[Half];
    const FVector* Palm=Skin.Points.data()+5*Half;
    assert((Palm[0]-Palm[4]).Size()<.0001);
    if(!Held)return Palm[2];
    const FVector Upper=(Palm[2]+Palm[Half?3:1])*.5;
    return (Upper+Palm[Half?1:3])*.5;
}

static void Render(const FLumeFrame& F){
    const auto& B=F.Bodies.front();
    for(int Detail=0;Detail<=2;Detail++){
        FLayer Skin,Glass,Glow,Eye;
        FShape Shape(B,F,Skin,Glass,Glow,Eye,Detail);
        const auto& H=Shape.GrowthHand;
        assert(H.Valid&&H.Loaded==bool(B.Holding)&&Shape.HandPair==1&&!Shape.Pose);
        assert(Shape.Carry==float(H.Loaded));
        if(Shape.Unfold<1.f)Shape.Metamorphosis(Shape.Unfold);
        else for(int Half=0;Half<=1;Half++)Shape.Leg(0,Half);
        assert(Skin.Points.Num()==(Detail?10:2));
        FVector Mid;
        for(int Half=0;Half<=1;Half++){
            FVector P=Contact(Skin,Detail,Half,H.Loaded);
            const auto Tip=H.Tip(F,B.Radius,Half);
            Near(P.X,Tip.X);Near(P.Y,Tip.Y);Near(P.Z,Tip.Z);
            Near(P.Z,F.Surface(Tip.X,Tip.Y)+.34f*B.Radius);
            Mid+=P*.5;
        }
        Near(Mid.X,H.X);Near(Mid.Y,H.Y);
    }
}

static void Malformed(const FLumeFrame& Source){
    int Rejected=0;
    const auto Reject=[&](auto Damage){
        auto F=Source;
        auto& B=F.Bodies[0];
        Damage(F,B,B.ShoreBody,B.ShoreGrip);
        const auto Hand=Project(F);
        assert(!Hand.Valid&&!Hand.Loaded&&!Hand.X&&!Hand.Y);
        ++Rejected;
    };
    Reject([](auto& F,auto&,auto&,auto&){++F.Seed;});
    Reject([](auto& F,auto&,auto&,auto&){++F.Tick;});
    Reject([](auto& F,auto&,auto&,auto&){++F.Epoch;});
    Reject([](auto& F,auto&,auto&,auto&){F.Time=NAN;});
    Reject([](auto&,auto& B,auto&,auto&){B.bHasShoreBody=false;});
    Reject([](auto&,auto& B,auto&,auto&){B.bHasShoreGrip=false;});
    Reject([](auto&,auto& B,auto&,auto&){++B.Birth;});
    Reject([](auto&,auto& B,auto&,auto&){++B.Pairs;});
    Reject([](auto&,auto& B,auto&,auto&){B.Grip=NAN;});
    Reject([](auto&,auto& B,auto&,auto&){B.Position.X=INFINITY;});
    Reject([](auto&,auto&,auto& P,auto&){P.scope.complete=0;});
    Reject([](auto&,auto&,auto& P,auto&){++P.scope.version;});
    Reject([](auto&,auto&,auto& P,auto&){P.scope.rules=100;});
    Reject([](auto&,auto&,auto& P,auto&){P.radius=0;});
    Reject([](auto&,auto&,auto& P,auto&){P.growth=1.1f;});
    Reject([](auto&,auto&,auto& P,auto&){++P.grip.id;});
    Reject([](auto&,auto&,auto&,auto& H){H.boundPair=2;});
    Reject([](auto&,auto&,auto&,auto& H){H.handX+=1;});
    Reject([](auto&,auto&,auto& P,auto& H){P.grip.handY=H.handY=NAN;});
    Reject([](auto&,auto&,auto& P,auto& H){P.grip.slipX=H.slipX=INFINITY;});
    Reject([](auto&,auto&,auto& P,auto& H){P.grip.activePair=H.activePair=!H.activePair;});
    if(Source.Bodies.front().Holding){
        const auto BadReed=[&](auto Damage){
            Reject([&](auto& F,auto& B,auto&,auto&){Damage(F.Fronds[B.Holding-1]);});
        };
        Reject([](auto& F,auto&,auto&,auto&){F.Fronds.clear();});
        Reject([](auto&,auto&,auto& P,auto& H){P.grip.loadedX=H.loadedX=INFINITY;});
        Reject([](auto&,auto&,auto& P,auto& H){P.grip.loadedY=H.loadedY+100;H.loadedY=P.grip.loadedY;});
        BadReed([](auto& R){++R.Id;});
        BadReed([](auto& R){++R.Owner;});
        BadReed([](auto& R){++R.Born;});
        BadReed([](auto& R){R.Revision=-1;});
        BadReed([](auto& R){R.HeldSince=R.Born-1;});
        BadReed([](auto& R){R.GrabOffset+=1;});
        BadReed([](auto& R){R.Position.X=NAN;});
        BadReed([](auto& R){R.Angle=NAN;});
        BadReed([](auto& R){R.Half=0;});
    }
    std::printf("PASS %d malformed %s records rejected\n",Rejected,Piece(Source)?"grip":"free hand");
}

static void EndStops(FLumeFrame F){
    auto& B=F.Bodies[0];
    auto& G=B.ShoreGrip;
    auto& R=F.Fronds[B.Holding-1];
    R.Angle=0;R.Half=200;
    for(float Side:{-1.f,1.f}){
        G.grabOffset=20.f*Side;
        G.loadedX=float(R.Position.X*.1)+G.grabOffset;
        G.loadedY=float(R.Position.Y*.1);
        B.ShoreBody.grip=G;
        R.GrabOffset=10.f*G.grabOffset;
        auto H=Project(F);
        assert(H.Valid&&H.Loaded&&!H.SpanX&&!H.SpanY);
        Render(F);
    }
}

static void Growth(){
    World Data(ll_size());
    assert(ll_init_rules(Data.data(),71038,LL_RULE_BLUEPRINT));
    const int Cases[][3]={{3855,47,0},{3856,47,0},{3857,47,157},{3875,47,157},{3893,47,157},
                          {3894,47,0},{4133,52,0},{4134,52,0},{4699,52,0}};
    for(const auto& Row:Cases){
        int Tick=Row[0],Id=Row[1],Held=Row[2];
        ll_step(Data.data(),Tick-ll_tick(Data.data()));
        World Original=Data;
        LLBlueprintBody Native{};
        assert(ll_blueprint_body(Data.data(),Id,&Native)&&Native.d==.0625f);
        for(float T:{0.f,.25f,.5f,.75f}){
            auto F=FrameFor(Data,Id,T);
            const FLumeBody& B=F.Bodies.front();
            const auto& G=B.ShoreGrip;
            auto H=Project(F);
            assert(B.Holding==Held&&H.Valid&&H.Loaded==bool(Held)&&!B.ShoreBody.poseValid);
            assert(G.handX==Native.targetX&&G.handY==Native.targetY);
            if(!T){
                Near(H.X,10.*(Held?G.loadedX:Native.targetX));
                Near(H.Y,10.*(Held?G.loadedY:Native.targetY));
                std::printf("71038 rule 110 t%d #%d stage %.5f radius %.3f centre (%.3f,%.3f) heading %.4f hand (%.3f,%.3f) reed %d\n",
                    Tick,Id,Native.stage,Native.radius,Native.x,Native.y,Native.angle,H.X*.1,H.Y*.1,Held);
                if(Tick==3856||Tick==3857)Malformed(F);
                if(Tick==3857)EndStops(F);
            }else if(Tick==3893){
                // The upcoming release freezes the body and the shaft.
                Near(H.X,10.*G.loadedX);Near(H.Y,10.*G.loadedY);
            }else if(Held){
                const auto& R=*Piece(F);
                double C=std::cos(double(R.Angle)),S=std::sin(double(R.Angle));
                Near(H.X,R.Position.X+C*R.GrabOffset);
                Near(H.Y,R.Position.Y+S*R.GrabOffset);
                for(int Half=0;Half<=1;Half++){
                    auto Tip=H.Tip(F,B.Radius,Half);
                    double X=Tip.X-R.Position.X,Y=Tip.Y-R.Position.Y;
                    Near(X*S-Y*C,0);
                    assert(std::abs(X*C+Y*S)<=R.Half+.0001);
                }
            }else{
                double Length=std::hypot(Native.targetX-Native.x,Native.targetY-Native.y);
                Near(std::hypot(H.X-B.Position.X,H.Y-B.Position.Y),B.Radius*Length/Native.radius);
                if(Tick==3856){
                    Near(H.X,10.*Native.targetX);Near(H.Y,10.*Native.targetY);
                }else{
                    double Direction=std::atan2(Native.targetY-Native.y,Native.targetX-Native.x);
                    double Turn=Direction+B.Angle-Native.angle;
                    Near(H.X,B.Position.X+Length*B.Radius/Native.radius*std::cos(Turn));
                    Near(H.Y,B.Position.Y+Length*B.Radius/Native.radius*std::sin(Turn));
                }
            }
            Render(F);
        }
        assert(Original==Data);
    }
}

static void Earlier(){
    for(unsigned int Rule:{100u,101u}){
        World Data(ll_size());
        assert(ll_init_rules(Data.data(),Rule==100?71038:709,Rule));
        const int Id=Rule==100?56:51;
        ll_step(Data.data(),Rule==100?5505:4116);
        for(float T:{0.f,.5f}){
            auto F=FrameFor(Data,Id,T);
            auto& B=F.Bodies.front();
            int Pair=Rule==100?1:2;
            assert(!Project(F).Valid&&B.Holding==(Rule==100?55:18));
            FLayer Skin,Glass,Glow,Eye;
            FShape Shape(B,F,Skin,Glass,Glow,Eye,0);
            assert(Shape.HandPair==Pair&&Shape.Carry==1.f&&bool(Shape.Pose)==(Rule==101));
            for(int Half=0;Half<2;Half++)Shape.Leg(Pair-1,Half);
            assert(Skin.Points.Num()==2);
            const FVector P=(Skin.Points[0]+Skin.Points[1])*.5;
            Near(P.X,Shape.Grasp.X);Near(P.Y,Shape.Grasp.Y);
            if(!T){Near(P.X,B.ShoreGrip.loadedX*10.);Near(P.Y,B.ShoreGrip.loadedY*10.);}
        }
    }
    std::puts("PASS original rule 100 front and 101 middle grips");
}

int main(){
    Growth();
    Earlier();
    std::puts("PASS native 110 free, held, interpolated and released contacts at detail 0, 1 and 2");
}
