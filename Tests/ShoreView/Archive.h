#pragma once
#include "../../Source/Lumenlife/WithinReachPanel.h"
#include "../../Source/Lumenlife/WithinReachGrip.h"
#include "LumenCore.h"
#include <cassert>
#include <cstdio>
#include <memory>
#include <vector>
#include "Canvas.h"

extern "C" void observer_without(void* Copy,const void* Source,const LLShoreEffect* Effect);
extern "C" int observer_single(const void* Source,LLShoreLight Id,float* X,float* Y);
extern "C" int observer_rebind(void* Copy,int Id,int Pair,LLShoreGrip* Out);

static void Binding(void* Copy,const LLShoreGrip& G)
{
    using namespace LumeReach;
    struct FBody {int Id,Birth,Pairs,Holding;bool bHasShoreGrip;LLShoreGrip ShoreGrip;};
    struct FReed {int Id,Born,Owner;};
    struct FTime {unsigned Rules;int Tick;float Time;};
    FTime Frame{LL_RULE_WORKING_SHORE_V1,10869,10869.f/16.f};
    FBody B{G.id,G.birth,G.pairs,G.reed.slot,true,G};
    FReed R{G.reed.slot,G.reed.born,G.id};
    const auto Hand=[&](){return HandFor(B,&R,Frame);};
    assert(Hand().Pair==1&&Hand().Loaded&&Hand().UseSample);
    assert(G.pairs>1&&observer_rebind(Copy,G.id,G.pairs,&B.ShoreGrip));
    const auto Other=Hand();
    assert(Other.Loaded&&Other.Pair==G.pairs&&Other.X==G.loadedX&&Other.Y==G.loadedY);
    assert(B.ShoreGrip.handX!=Other.X||B.ShoreGrip.handY!=Other.Y);
    Frame.Time+=.5f/16;
    assert(Hand().Loaded&&!Hand().UseSample&&Hand().Pair==G.pairs);
    ++R.Born;assert(!Hand().Loaded);--R.Born;
    ++R.Owner;assert(!Hand().Loaded);--R.Owner;
    ++B.Holding;assert(!Hand().Loaded);--B.Holding;
    ++B.Birth;assert(!Hand().Pair);--B.Birth;
    B.ShoreGrip.activePair=0;
    assert(!Hand().Loaded&&Hand().Pair==G.pairs);
    B.bHasShoreGrip=false;
    assert(!Hand().Pair&&!Hand().Loaded);
    for(unsigned Rule:{LL_RULE_REFERENCE,LL_RULE_SHORE,LL_RULE_WILD,LL_RULE_SOCIAL}){
        Frame.Rules=Rule;
        assert(Hand().Pair==1&&Hand().Loaded&&!Hand().UseSample);
    }
}

static void Archive()
{
    using namespace LumeReach;
    constexpr int Tick=10869;
    std::vector<unsigned char> Data(ll_size()),Off(ll_size());
    void* Live=Data.data();
    auto P=std::make_unique<LLPicture>();
    auto T=std::make_unique<LLShoreTick>();
    assert(ll_init_rules(Live,709,LL_RULE_WORKING_SHORE_V1));
    ll_step(Live,Tick-1);
    LLShoreGrip Before{},After{};
    assert(ll_shore_grip(Live,107,&Before)&&!Before.reed.slot&&!Before.activePair);
    ll_view(Live,P.get());
    const auto Prior=P->materials.pieces[26];
    assert(!Prior.owner);
    FPoint PriorLight;
    assert(observer_single(Live,{270,10568,4},&PriorLight.X,&PriorLight.Y));
    const auto* Earlier=std::find_if(P->actors,P->actors+P->count,[](const auto& A){return A.id==107;});
    assert(Earlier!=P->actors+P->count);
    const LLActor Leading=*Earlier;
    assert(ll_shore_step(Live,T.get())&&T->scope.complete&&T->scope.tick==Tick);
    assert(T->scope.version==LL_SHORE_ABI&&T->scope.rules==LL_RULE_WORKING_SHORE_V1);
    assert(ll_shore_grip(Live,107,&After)&&After.reed.slot==27&&After.activePair==Before.boundPair);
    ll_view(Live,P.get());
    const auto& Piece=P->materials.pieces[26];
    assert(Piece.grabTick==Tick&&Piece.born==Prior.born&&Piece.revision==Prior.revision);
    assert(Piece.owner==107&&Piece.born==After.reed.born);
    const auto Find=[&](LLShoreLight Id){return Id.slot==270&&Id.born==10568&&Id.generation==4;};
    const auto* Effect=std::find_if(T->effect,T->effect+T->effects,[&](const auto& E){return Find(E.light);});
    assert(Effect!=T->effect+T->effects&&Effect->holder==107&&Effect->reed.slot==27);
    const auto* Haul=std::find_if(T->haul,T->haul+T->hauls,[](const auto& H){return H.reed.slot==27;});
    assert(Haul!=T->haul+T->hauls&&Haul->release==LL_SHORE_HELD&&Haul->pair==After.activePair);
    const LLShoreEffect E=*Effect;
    const auto Pose=[&](LLShorePose R,LLShoreGrip Grip,FPoint Food){
        const float X=Haul->half*std::cos(R.angle),Y=Haul->half*std::sin(R.angle);
        return FPose{{Grip.loadedX,Grip.loadedY},{R.x-X,R.y-Y},{R.x+X,R.y+Y},Food};
    };
    const FSea Source{{7,0,9,1},P->seed,T->scope.rules,P->epoch};
    const FWindow W{Source,Tick-1,Tick+3,true};
    const FSubject Key{Source,{107,After.birth,After.birth},27,Piece.born,Piece.revision,Piece.grabTick,
        After.activePair,E.light.slot,E.light.born,E.light.generation};
    LLShoreGrip PreHaul{};
    PreHaul.loadedX=Haul->before.x+Haul->grabOffset*std::cos(Haul->before.angle);
    PreHaul.loadedY=Haul->before.y+Haul->grabOffset*std::sin(Haul->before.angle);
    const FPass Event{{Key,Tick,Pose(Haul->before,PreHaul,{E.fromX,E.fromY}),true},
        {Key,Tick,Pose(Haul->after,After,{E.toX,E.toY}),true},EPass::Displaced};
    const auto* Holder=std::find_if(P->actors,P->actors+P->count,[](const auto& A){return A.id==107;});
    assert(Holder!=P->actors+P->count&&Holder->birthTick==After.birth);
    FPanel Panel;
    ShoreCanvas::FCanvas Surface;
    Surface.Draw(Panel);
    assert(Surface.Offers(ShoreCanvas::EKeys::Escape)&&Surface.Says(L"Finding"));
    Panel.CanSwitch=true;
    Panel.HasContact=true;Panel.Contact={E.contactX,E.contactY};
    Panel.Parent=Holder->parent;Panel.Generation=Holder->gen;
    Panel.Scene.Current=Event.After;
    Panel.Scene.Centre={Holder->x,Holder->y};
    Panel.Scene.Pairs=Holder->pairs;Panel.Scene.Facing=Holder->angle;
    Panel.Scene.Radius=Holder->radius;Panel.Scene.HalfWidth=Piece.width*.5f;
    Panel.Scene.LightRadius=1.f; // flat projection fixture, no engine geometry
    FScene Lead=Panel.Scene;
    Lead.LeadIn=true;
    Lead.Current.Tick=Tick-1;
    Lead.Current.Subject.Pair=Lead.Current.Subject.HeldSince=0;
    Lead.Current.HeldAndVerified=false;
    Lead.Current.Pose=Pose({Prior.x,Prior.y,Prior.angle},Before,PriorLight);
    Lead.Centre={Leading.x,Leading.y};Lead.Radius=Leading.radius;Lead.Facing=Leading.angle;
    observer_without(Off.data(),Live,&E);
    const auto Snapshot=Data;
    FFollow Follow;
    Follow.Subject=Key;Follow.PassTick=Tick;Follow.Through=W.Through;
    for(int Dt=1;Dt<=3;Dt++){
        assert(ll_shore_step(Off.data(),T.get())&&T->scope.complete&&T->scope.epoch==Source.Era);
        if(Dt==1)for(int I=0;I<T->mouths;I++){
            const auto& Mouth=T->mouth[I];
            if(Mouth.id!=107)continue;
            const auto Inside=[&](float X,float Y){
                const float U=X-Mouth.x,V=Y-Mouth.y;
                return U*U+V*V<Mouth.radius*Mouth.radius;
            };
            Follow.FixedMatch=true;
            Follow.WithMove=Inside(E.toX,E.toY);Follow.WithoutMove=Inside(E.fromX,E.fromY);
        }
        for(int I=0;I<T->effects;I++)assert(!Find(T->effect[I].light));
        for(int I=0;I<T->meals;I++)if(Find(T->meal[I].light)){
            Panel.OffMealTick=T->scope.tick;Panel.OffEater=T->meal[I].eater;
            assert(T->meal[I].absorbed==13.5803442f);
        }
    }
    assert(Panel.OffMealTick==Tick+3&&Panel.OffEater==107&&Snapshot==Data);
    Off=Snapshot;
    Binding(Off.data(),After);
    std::vector<unsigned char> On=Snapshot;
    assert(ll_shore_step(On.data(),T.get())&&T->scope.complete);
    for(int I=0;I<T->meals;I++)if(Find(T->meal[I].light)){
        assert(T->meal[I].eater==107);
        Follow.End=EEnd::Eaten;Follow.Eater=Key.Holder;
        Follow.EndTick=T->scope.tick;Follow.Absorbed=T->meal[I].absorbed;
    }
    assert(Follow.EndTick==Tick+1&&Follow.Absorbed==13.5803442f);
    assert(Follow.FixedMatch&&Follow.WithMove&&!Follow.WithoutMove);
    auto& V=Panel.View;
    assert(V.Open(EEntry::Home,W,&Event,&Follow)&&!Panel.HasScene()&&!Panel.ShowOffMeal());
    const FScene Current=Panel.Scene;
    Panel.Scene=Lead;
    assert(Panel.HasScene()&&Panel.Camera(16./9.).Valid()&&!Clasp(W,Lead,true).Pair);
    assert(!V.Facts().HasOutline()&&!V.Selected().Id&&!V.Enabled(EKey::F7));
    assert(!CanBlend(W,Lead.Current,Event.After));
    Surface.Draw(Panel);
    assert(Surface.Says(L"10868")&&!Surface.Says(L"107")&&!Surface.Says(L"absorbed"));
    assert(!Surface.Offers(ShoreCanvas::EKeys::B)&&Surface.Offers(ShoreCanvas::EKeys::Tab));
    Panel.Scene=Current;
    V.Input(EKey::Right);
    const auto Close=Panel.Camera(16./9.);
    assert(Close.Valid()&&Panel.HasScene()&&!Panel.ShowOffMeal());
    Surface.Draw(Panel);
    const int Plain=Surface.Lines;
    assert(Plain>0&&Surface.Says(L"Reed #27")&&Surface.Says(L"Light #270")&&!Surface.Says(L"10870"));
    assert(Surface.Offers(ShoreCanvas::EKeys::B)&&Surface.Offers(ShoreCanvas::EKeys::F5));
    assert(std::count_if(Surface.Hits.begin(),Surface.Hits.end(),[](auto H){return H.Key==ShoreCanvas::EKeys::B;})>2);
    V.Input(EKey::B);
    assert(V.Outline()&&Close.Distance==Panel.Camera(16./9.).Distance);
    for(const auto Size:{std::pair{1280,720},std::pair{1920,1080},std::pair{3440,1440},std::pair{3840,2160}}){
        Surface.W=float(Size.first);Surface.H=float(Size.second);
        for(float Scale:{1.f,1.5f,2.f}){
            Panel.TextScale=Scale;
            Surface.Draw(Panel);
            assert(Surface.Lines>Plain&&Surface.Says(L"Dashed")&&Surface.Says(L"WORKING SHORE"));
            V.Input(EKey::F5);Surface.Draw(Panel);
            assert(Surface.Says(L"FAMILY")&&Surface.Says(L"Parent")&&!Surface.Lines);
            V.Input(EKey::F7);Surface.Draw(Panel);
            assert(Surface.Says(L"Contact point")&&!Surface.Says(L"ate the light"));
            V.Input(EKey::Escape);V.Input(EKey::Escape);
            assert(V.Tick()==Tick&&V.Outline());
        }
    }
    V.Input(EKey::Right);
    Panel.Scene.Current.HeldAndVerified=false;
    assert(!Panel.HasScene()&&!V.Outline()&&V.Facts().HolderAte()&&V.Facts().Reach==EReach::Gained);
    Surface.Draw(Panel);
    assert(!Surface.Lines&&Surface.Says(L"13.58 energy")&&Surface.Says(L"Only the moved")&&!Surface.Says(L"10872"));
    assert(Panel.Camera(16./9.).Distance==Close.Distance);
    V.Input(EKey::V);assert(Panel.Camera(16./9.).Altitude>1.3);
    V.Input(EKey::Right);assert(!Panel.ShowOffMeal());
    V.Input(EKey::Right);assert(Panel.ShowOffMeal());
    Surface.Draw(Panel);
    assert(Surface.Says(L"Without this push")&&Surface.Says(L"10872")&&Surface.Says(L"Fixed reach"));
    V.Input(EKey::Left);assert(!Panel.ShowOffMeal());
    Surface.Draw(Panel);assert(!Surface.Says(L"10872"));
    V.Input(EKey::B);assert(V.Tick()==Tick&&V.Outline()&&!V.Facts().Eater.Id);
    assert(Data==Snapshot&&ll_valid(Live));
    ll_step(Live,1);assert(Data==On);
    std::printf("PASS Working Shore 709 tick %d, reed %d, light %d, holder %d, meal %d vs %d, absorbed %.7f. Panel %zu B\n",
        Tick,Key.Piece,Key.Light,Key.Holder.Id,Follow.EndTick,Panel.OffMealTick,Follow.Absorbed,sizeof(FPanel));
}
