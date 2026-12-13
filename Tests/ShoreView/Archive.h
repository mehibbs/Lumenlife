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

// The three archived encounters, each reconstructed from the new rule.
static void Archive(unsigned Seed,int Tick,int Id,int Reed,LLShoreLight Food,unsigned World,unsigned Tide)
{
    using namespace LumeReach;
    const bool Miss=Seed==71002,Delayed=Seed==709;
    std::vector<unsigned char> Data(ll_size()),Off(ll_size());
    void* Live=Data.data();
    auto P=std::make_unique<LLPicture>();
    auto T=std::make_unique<LLShoreTick>();
    assert(ll_init_rules(Live,Seed,LL_RULE_WORKING_SHORE_V1));
    ll_step(Live,Tick-1);
    LLShoreGrip Before{},After{};
    assert(ll_shore_grip(Live,Id,&Before));
    if(Delayed)assert(!Before.reed.slot&&!Before.activePair);
    ll_view(Live,P.get());
    const auto Prior=P->materials.pieces[Reed-1];
    assert(!Prior.owner||Prior.owner==Id);
    FPoint PriorLight;
    assert(observer_single(Live,Food,&PriorLight.X,&PriorLight.Y));
    const auto Match=[&](const auto& A){return A.id==Id;};
    const auto* Earlier=std::find_if(P->actors,P->actors+P->count,Match);
    assert(Earlier!=P->actors+P->count);
    const LLActor Leading=*Earlier;
    assert(ll_shore_step(Live,T.get())&&T->scope.complete&&T->scope.tick==Tick);
    assert(T->scope.version==LL_SHORE_ABI&&T->scope.rules==LL_RULE_WORKING_SHORE_V1);
    assert(ll_hash(Live)==World&&ll_tide_hash(Live)==Tide);
    assert(ll_shore_grip(Live,Id,&After)&&After.reed.slot==Reed&&After.activePair==Before.boundPair);
    ll_view(Live,P.get());
    const auto& Piece=P->materials.pieces[Reed-1];
    assert((Prior.owner||Piece.grabTick==Tick)&&Piece.born==Prior.born&&Piece.revision==Prior.revision);
    assert(Piece.owner==Id&&Piece.born==After.reed.born);
    const auto Find=[&](LLShoreLight L){return L.slot==Food.slot&&L.born==Food.born&&L.generation==Food.generation;};
    const auto* Effect=std::find_if(T->effect,T->effect+T->effects,[&](const auto& E){return Find(E.light);});
    assert((Effect==T->effect+T->effects)==Miss&&!T->unresolved);
    FPoint Now;
    assert(observer_single(Live,Food,&Now.X,&Now.Y)&&Now.Same(PriorLight)==Miss);
    if(!Miss)assert(Effect->holder==Id&&Effect->reed.slot==Reed&&Effect->contenders==1);
    const auto* Haul=std::find_if(T->haul,T->haul+T->hauls,[&](const auto& H){return H.reed.slot==Reed;});
    assert(Haul!=T->haul+T->hauls&&Haul->release==LL_SHORE_HELD&&Haul->pair==After.activePair);
    const LLShoreEffect E=Miss?LLShoreEffect{}:*Effect;
    const auto Pose=[&](LLShorePose R,LLShoreGrip Grip,FPoint Light){
        const float X=Haul->half*std::cos(R.angle),Y=Haul->half*std::sin(R.angle);
        return FPose{{Grip.loadedX,Grip.loadedY},{R.x-X,R.y-Y},{R.x+X,R.y+Y},Light};
    };
    const FSea Source{{Seed,World,Tide,1},P->seed,T->scope.rules,P->epoch};
    const int Last=Miss?0:Delayed?3:FollowTicks;
    const FWindow W{Source,Tick-1,Tick+Last,true};
    const FSubject Key{Source,{Id,After.birth,After.birth},Reed,Piece.born,Piece.revision,Piece.grabTick,
        After.activePair,Food.slot,Food.born,Food.generation};
    LLShoreGrip PreHaul{};
    PreHaul.loadedX=Haul->before.x+Haul->grabOffset*std::cos(Haul->before.angle);
    PreHaul.loadedY=Haul->before.y+Haul->grabOffset*std::sin(Haul->before.angle);
    const FPass Event{{Key,Tick,Pose(Haul->before,PreHaul,PriorLight),true},
        {Key,Tick,Pose(Haul->after,After,Now),true},Miss?EPass::NearMiss:EPass::Displaced};
    const auto* Holder=std::find_if(P->actors,P->actors+P->count,Match);
    assert(Holder!=P->actors+P->count&&Holder->birthTick==After.birth);
    FPanel Panel;
    ShoreCanvas::FCanvas Surface;
    Surface.Draw(Panel);
    assert(Surface.Offers(ShoreCanvas::EKeys::Escape)&&Surface.Says(L"Finding"));
    Panel.CanSwitch=true;
    Panel.HasContact=!Miss;Panel.Contact={E.contactX,E.contactY};
    Panel.Parent=Holder->parent;Panel.Generation=Holder->gen;
    Panel.Scene.Current=Event.After;
    Panel.Scene.Centre={Holder->x,Holder->y};
    Panel.Scene.Pairs=Holder->pairs;Panel.Scene.Facing=Holder->angle;
    Panel.Scene.Radius=Holder->radius;Panel.Scene.HalfWidth=Piece.width*.5f;
    Panel.Scene.LightRadius=1.f; // flat projection fixture, no engine geometry
    FScene Lead=Panel.Scene;
    Lead.LeadIn=!Prior.owner;
    Lead.Current.Tick=Tick-1;
    if(Lead.LeadIn){
        Lead.Current.Subject.Pair=Lead.Current.Subject.HeldSince=0;
        Lead.Current.HeldAndVerified=false;
    }
    Lead.Current.Pose=Pose({Prior.x,Prior.y,Prior.angle},Before,PriorLight);
    Lead.Centre={Leading.x,Leading.y};Lead.Radius=Leading.radius;Lead.Facing=Leading.angle;
    const auto Snapshot=Data;
    auto& V=Panel.View;
    if(Miss){
        assert(V.Open(EEntry::Home,W,&Event));
        V.Input(EKey::Right);V.Input(EKey::B);
        assert(Panel.HasScene()&&Panel.Camera(16./9.).Valid()&&V.Outline());
        Surface.Draw(Panel);
        assert(Surface.Says(L"stayed in place")&&!Surface.Says(L"moved the light"));
        V.Input(EKey::F7);Surface.Draw(Panel);
        assert(!Surface.Says(L"Contact point")&&Surface.Says(L"Light before")&&Data==Snapshot);
        std::printf("PASS Working Shore %u tick %d, reed %d, light %d, verified near miss\n",Seed,Tick,Reed,Food.slot);
        return;
    }
    observer_without(Off.data(),Live,&E);
    FFollow Follow;
    Follow.Subject=Key;Follow.PassTick=Tick;Follow.Through=W.Through;
    for(int Dt=1;Dt<=Last;Dt++){
        assert(ll_shore_step(Off.data(),T.get())&&T->scope.complete&&T->scope.epoch==Source.Era);
        if(Dt==1)for(int I=0;I<T->mouths;I++){
            const auto& Mouth=T->mouth[I];
            if(Mouth.id!=Id)continue;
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
            assert(Delayed&&T->meal[I].absorbed==13.5803442f);
        }
    }
    if(Delayed){
        assert(Panel.OffMealTick==Tick+3&&Panel.OffEater==Id);
        Off=Snapshot;
        Binding(Off.data(),After);
    }else{
        FPoint Remaining;
        assert(observer_single(Off.data(),Food,&Remaining.X,&Remaining.Y)&&Remaining.Same(PriorLight));
        Panel.OffUneatenThrough=T->scope.tick;
    }
    assert(Snapshot==Data);
    std::vector<unsigned char> On=Snapshot;
    assert(ll_shore_step(On.data(),T.get())&&T->scope.complete);
    for(int I=0;I<T->meals;I++)if(Find(T->meal[I].light)){
        assert(T->meal[I].eater==Id);
        Follow.End=EEnd::Eaten;Follow.Eater=Key.Holder;
        Follow.EndTick=T->scope.tick;Follow.Absorbed=T->meal[I].absorbed;
    }
    assert(Follow.EndTick==Tick+1&&(!Delayed||Follow.Absorbed==13.5803442f));
    assert(Follow.FixedMatch&&Follow.WithMove&&!Follow.WithoutMove);
    for(int Dt=2;Dt<=Last;Dt++){
        assert(ll_shore_step(On.data(),T.get())&&T->scope.complete&&T->scope.epoch==Source.Era);
        assert(T->scope.tick==Tick+Dt);
    }
    assert(V.Open(EEntry::Home,W,&Event,&Follow)&&!Panel.HasScene()&&!Panel.ShowOffMeal());
    const FScene Current=Panel.Scene;
    Panel.Scene=Lead;
    assert(Panel.HasScene()&&Panel.Camera(16./9.).Valid());
    assert(bool(Clasp(W,Lead,true).Pair)==!Lead.LeadIn);
    assert(!V.Facts().HasOutline()&&!V.Selected().Id&&!V.Enabled(EKey::F7));
    assert(CanBlend(W,Lead.Current,Event.After)==!Lead.LeadIn);
    Surface.Draw(Panel);
    assert(!Surface.Says(L"Pair")&&!Surface.Says(L"absorbed"));
    assert(!Surface.Offers(ShoreCanvas::EKeys::B)&&Surface.Offers(ShoreCanvas::EKeys::Tab));
    Panel.Scene=Current;
    V.Input(EKey::Right);
    const auto Close=Panel.Camera(16./9.);
    assert(Close.Valid()&&Panel.HasScene()&&!Panel.ShowOffMeal());
    Surface.Draw(Panel);
    const int Plain=Surface.Lines;
    assert(Plain>0&&Surface.Says(L"Reed #")&&Surface.Says(L"Light #")&&!Surface.Says(L"absorbed"));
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
    assert(!Surface.Lines&&Surface.Says(L"absorbed")&&Surface.Says(L"Only the moved")&&!Surface.Says(L"Without this push"));
    assert(Panel.Camera(16./9.).Distance==Close.Distance);
    V.Input(EKey::V);assert(Panel.Camera(16./9.).Altitude>1.3);
    for(int Dt=2;Dt<=Last;Dt++){
        assert(!Panel.ShowOffMeal()&&!Panel.ShowOffUneaten());
        V.Input(EKey::Right);
    }
    assert(Delayed?Panel.ShowOffMeal():Panel.ShowOffUneaten());
    Surface.Draw(Panel);
    assert(Surface.Says(L"Without this push")&&Surface.Says(Delayed?L"10872":L"no one ate")&&Surface.Says(L"Fixed reach"));
    V.Input(EKey::Left);assert(!Panel.ShowOffMeal()&&!Panel.ShowOffUneaten());
    Surface.Draw(Panel);assert(!Surface.Says(L"Without this push"));
    V.Input(EKey::B);assert(V.Tick()==Tick&&V.Outline()&&!V.Facts().Eater.Id);
    assert(Data==Snapshot&&ll_valid(Live));
    ll_step(Live,Last);assert(Data==On);
    std::printf("PASS Working Shore %u tick %d, reed %d, light %d, holder %d, meal %d, absorbed %.7f, off %s %d. Panel %zu B\n",
        Seed,Tick,Reed,Key.Light,Id,Follow.EndTick,Follow.Absorbed,Delayed?"meal":"uneaten through",Tick+Last,sizeof(FPanel));
}
