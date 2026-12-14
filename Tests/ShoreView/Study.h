#pragma once
#include "Canvas.h"
#include "LumenCore.h"
#include <cassert>
#include <cstdio>
#include <memory>
#include <vector>

namespace ShoreStudy
{
using namespace LumeReach;

struct FExample
{
    int First,Piece;
    LLShoreLight Light;
    unsigned World,Tide;
};

inline bool Same(LLShoreLight A,LLShoreLight B)
{
    return A.slot==B.slot&&A.born==B.born&&A.generation==B.generation;
}

inline const LLActor& Actor(const LLPicture& P,int Id)
{
    const auto* Found=std::find_if(P.actors,P.actors+P.count,[=](const auto& A){return A.id==Id;});
    assert(Found!=P.actors+P.count);
    return *Found;
}

inline EPossession Possession(const LLPicture& P,const LLActor& A,int Piece,const LLShoreGrip& Grip)
{
    if(A.holding)return A.holding==Piece?EPossession::Held:EPossession::Other;
    if(Piece)return P.materials.pieces[Piece-1].owner?EPossession::Other:EPossession::Loose;
    for(int I=0;I<P.materials.count;I++){
        const auto& Reed=P.materials.pieces[I];
        if(Reed.owner)continue;
        const double X=Grip.handX-Reed.x,Y=Grip.handY-Reed.y;
        const double C=std::cos(Reed.angle),S=std::sin(Reed.angle);
        const double Offset=std::clamp(X*C+Y*S,-double(Reed.half),double(Reed.half));
        if(std::hypot(X-C*Offset,Y-S*Offset)<6+9*A.reach)return EPossession::Loose;
    }
    return EPossession::Unavailable;
}

inline EMedium Habitat(const unsigned char* Map,FPoint P,int Level)
{
    const double X=P.X/10.,Y=P.Y/10.;
    const int I=int(X),J=int(Y);
    assert(I>=0&&I<180&&J>=0&&J<117);
    const auto At=[&](int Row){return Map[Row*181+I]*(1-(X-I))+Map[Row*181+I+1]*(X-I);};
    const double Z=At(J)*(1-(Y-J))+At(J+1)*(Y-J)-Level;
    return Z< -24?EMedium::Deep:Z<=8?EMedium::Shallows:Z<=32?EMedium::Coast:EMedium::Upland;
}

// Three independently identified starting states in one uninterrupted run.
// Reconstruct positions and effort through each cursor, with no stored paths.
static void Check()
{
    constexpr FExample Cases[]={
        {9405,0,{169,8986,6},909101686u,3255064248u},
        {9621,139,{304,9350,4},89274771u,1696693231u},
        {10064,136,{199,8834,5},3729036376u,3234209776u}
    };
    const FSea Source{{709,104,8735,1},709,LL_RULE_WORKING_SHORE_V1,1};
    std::vector<unsigned char> Data(ll_size()),Map(181*118);
    auto* State=Data.data();
    assert(ll_init_rules(State,Source.Seed,Source.Rules));
    ll_map(State,Map.data());
    auto P=std::make_unique<LLPicture>();
    auto Record=std::make_unique<LLShoreTick>();
    ShoreCanvas::FCanvas Screen;
    FAttempt Previous;
    for(int I=0;I<3;I++){
        const auto& Case=Cases[I];
        const int Begin=Case.First-1,Last=Case.First+FollowTicks;
        assert(ll_tick(State)<=Begin);
        ll_step(State,Begin-ll_tick(State));
        ll_view(State,P.get());
        const auto Initial=Actor(*P,104);
        LLShoreGrip Grip{};
        LLShoreLight Light{};
        FAttempt A;
        A.First=Case.First;A.Index=I;A.Count=3;
        assert(ll_shore_grip(State,104,&Grip)&&Initial.birthTick==8735);
        assert(ll_shore_light(State,Case.Light.slot,&Light,&A.StartLight.X,&A.StartLight.Y)&&Same(Light,Case.Light));
        A.Start=Possession(*P,Initial,Case.Piece,Grip);
        A.HasStartLight=A.HasGap=true;
        A.Gap=std::hypot(Initial.x-A.StartLight.X,Initial.y-A.StartLight.Y)-(Initial.radius+7);
        A.Medium=Habitat(Map.data(),A.StartLight,P->level);
        constexpr float Gaps[]={6.85433f,18.171949f,16.767759f};
        assert(A.Medium==EMedium::Upland&&std::abs(A.Gap-Gaps[I])<.001f);
        if(!Case.Piece)assert(A.Start==EPossession::Unavailable);
        FFollow Follow;
        Follow.PassTick=A.First;Follow.Through=Last;
        FPass Pass;
        int Pushes=0;
        double Paid=0;
        FScene AtPass{};
        for(int T=A.First;T<=Last;T++){
            assert(ll_shore_step(State,Record.get())&&Record->scope.version==LL_SHORE_ABI&&Record->scope.complete);
            assert(Record->scope.tick==T&&Record->scope.seed==Source.Seed&&Record->scope.rules==Source.Rules);
            for(int J=0;J<Record->meals;J++){
                const auto& M=Record->meal[J];
                if(!Same(M.light,Light))continue;
                const auto& Eater=Actor(*P,M.eater);
                assert(!Follow.EndTick);
                Follow.End=EEnd::Eaten;Follow.EndTick=T;Follow.Absorbed=M.absorbed;
                Follow.Eater={M.eater,Eater.birthTick,std::max(0,Eater.birthTick)};
            }
            ll_view(State,P.get());
            const auto& Body=Actor(*P,104);
            assert(ll_shore_grip(State,104,&Grip));
            auto& Step=A.Steps[T-A.First];
            Step.Possession=Possession(*P,Body,Case.Piece,Grip);
            for(int J=0;J<Record->efforts;J++){
                const auto& Cost=Record->effort[J];
                if(Cost.id!=104)continue;
                assert(!Step.HasEffort&&Cost.grip>=0&&Cost.carry>=0);
                Step.HasEffort=true;Step.Grip=Cost.grip;Step.Carry=Cost.carry;
                if(!Follow.EndTick||T<=Follow.EndTick)Paid+=double(Cost.grip)+Cost.carry;
            }
            assert(Step.HasEffort&&!Record->unresolved);
            Step.HasMotion=true;
            if(T==A.First){
                assert(ll_hash(State)==Case.World&&ll_tide_hash(State)==Case.Tide);
                const LLFrond Piece=Case.Piece?P->materials.pieces[Case.Piece-1]:LLFrond{};
                A.Subject={Source,{104,8735,8735},Case.Piece,Piece.born,Piece.revision,Piece.grabTick,
                    Grip.activePair,Light.slot,Light.born,Light.generation};
                Follow.Subject=A.Subject;
                AtPass.Centre={Body.x,Body.y};AtPass.Radius=Body.radius;AtPass.LightRadius=2;
                AtPass.Pairs=Body.pairs;AtPass.Facing=Body.angle;AtPass.HalfWidth=Piece.width*.5f;
                AtPass.Current.Subject=A.Subject;AtPass.Current.Tick=T;
                AtPass.Current.Pose.Light=A.StartLight;AtPass.LeadIn=!Case.Piece;
            }
            for(int J=0;J<Record->effects;J++){
                const auto& E=Record->effect[J];
                if(!Same(E.light,Light))continue;
                assert(!Step.Moved&&E.holder==104&&E.contenders==1&&E.reed.slot==Case.Piece&&
                    E.reed.born==A.Subject.Born&&E.revision==A.Subject.Revision&&E.pair==A.Subject.Pair&&
                    P->materials.pieces[Case.Piece-1].grabTick==A.Subject.HeldSince);
                Step.Moved=std::hypot(E.toX-E.fromX,E.toY-E.fromY);
                ++Pushes;
                if(T!=A.First)continue;
                const auto* H=std::find_if(Record->haul,Record->haul+Record->hauls,
                    [&](const auto& Haul){return Haul.reed.slot==Case.Piece;});
                assert(H!=Record->haul+Record->hauls&&H->release==LL_SHORE_HELD);
                const auto Sample=[&](LLShorePose R,FPoint Food){
                    const float C=std::cos(R.angle),S=std::sin(R.angle);
                    return FSample{A.Subject,T,{{R.x+C*H->grabOffset,R.y+S*H->grabOffset},
                        {R.x-C*H->half,R.y-S*H->half},{R.x+C*H->half,R.y+S*H->half},Food},true};
                };
                Pass={Sample(H->before,{E.fromX,E.fromY}),Sample(H->after,{E.toX,E.toY}),EPass::Displaced};
                Pass.After.Pose.Grip={Grip.loadedX,Grip.loadedY};
                AtPass.Current=Pass.After;
            }
        }
        if(!Follow.EndTick){
            float X,Y;
            assert(ll_shore_light(State,Light.slot,&Light,&X,&Y)&&Same(Light,Case.Light));
            Follow.End=EEnd::Uneaten;Follow.EndTick=Last;
        }
        assert(Pushes==(I==0?0:I==1?1:26));
        if(I)assert(!Previous.SameEpisode(A));
        Previous=A;
        const auto Before=Data;
        FPanel Panel;
        Panel.TextScale=2;Panel.CanSwitch=true;
        assert(Panel.OpenAttempt({Source,Begin,Last,true},A,Case.Piece?&Pass:nullptr,&Follow));
        auto& V=Panel.View;
        Screen.Draw(Panel);
        assert(V.Tick()==Begin&&!Screen.Says(L"absorbed")&&!Screen.Says(L"pushes"));
        assert(Screen.Says(L"Dry uplands")&&Screen.Says(L"outside reach"));
        assert(Screen.Offers(ShoreCanvas::EKeys::PageUp)==(I>0));
        assert(Screen.Offers(ShoreCanvas::EKeys::PageDown)==(I<2));
        V.Input(EKey::Right);Panel.Scene=AtPass;
        assert(Panel.HasScene()&&Panel.Camera(16./9.).Valid());
        Screen.Draw(Panel);
        assert(Screen.Offers(ShoreCanvas::EKeys::B)==bool(Case.Piece));
        assert(Panel.Progress().Pushes==int(bool(Case.Piece)));
        if(I==2){
            for(int T=A.First;T<10089;T++)V.Input(EKey::Right);
            assert(Panel.Progress().Pushes==26&&!Panel.Progress().ReleaseTick&&V.Facts().End==EEnd::Unknown);
            Screen.Draw(Panel);
            assert(Screen.Says(L"26 pushes")&&!Screen.Says(L"After release")&&!Screen.Says(L"absorbed"));
        }
        V.Input(EKey::Space);V.Advance(100);
        assert(V.Tick()==Last&&!V.Running()&&Panel.Progress().Pushes==Pushes);
        assert(std::abs(Panel.Progress().Grip+Panel.Progress().Carry-Paid)<1.e-8);
        Screen.Draw(Panel);
        assert(!Screen.Says(L"Without this push")&&!Screen.Says(L"Fixed reach"));
        assert(Screen.Says(*ShoreCanvas::FString::Printf(L"Grip %.4f",Panel.Progress().Grip)));
        assert(Screen.Says(*ShoreCanvas::FString::Printf(L"Carry %.4f",Panel.Progress().Carry)));
        assert(Screen.Says(*ShoreCanvas::FString::Printf(L"through %d",Follow.EndTick)));
        assert(Screen.Offers(ShoreCanvas::EKeys::SpaceBar)&&Screen.Says(L"\nReplay\n"));
        if(I<2)assert(Screen.Says(L"No one ate")&&Follow.End==EEnd::Uneaten);
        if(I==2)assert(Follow.EndTick==10095&&V.Facts().HolderAte()&&Screen.Says(L"26 pushes")&&Screen.Says(L"After release"));
        while(V.Tick()>=Follow.EndTick)V.Input(EKey::Left);
        assert(V.Facts().End==EEnd::Unknown&&!V.Facts().Eater.Id);
        V.Input(EKey::Space);V.Advance(100);
        assert(V.AtEnd());
        V.Input(EKey::Space);
        assert(V.Tick()==Begin&&V.Running()&&!Panel.Progress().HasEffort&&!V.Facts().Eater.Id);
        V.Input(EKey::Space);assert(!V.Running());
        V.Input(EKey::Escape);assert(V.Current()==EPage::Returning&&Before==Data);
        std::printf("PASS Sea 709 #104 first %d gap %.4f medium %d pushes %d effort %.6f recipient %d through %d\n",
            A.First,A.Gap,int(A.Medium),Pushes,Paid,Follow.Eater.Id,Follow.EndTick);
    }
}
}
