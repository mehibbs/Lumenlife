#include "../ShoreReplay/Standalone.h"
#include "../../Source/Lumenlife/LumeClock.cpp"
#include "../../Source/Lumenlife/LifeLedger.cpp"
#include "../../Source/Lumenlife/LessonMemory.cpp"
#include "../../Source/Lumenlife/SiteMemory.cpp"
#include "../../Source/Lumenlife/BlueprintView.cpp"
#define UE_ARRAY_COUNT(A) std::size(A)
#include "../../Source/Lumenlife/LumeNames.h"
#include "Canvas.h"
#ifdef NDEBUG
#error Assertions required
#endif

namespace
{
using namespace LumeBlueprint;

// This fixture uses only the released Working Shore public views. The
// centre before movement, heading after the turn, radius this tick and
// the unhauled shaft are distinct from the completed camera sample.
FTest Measure(const LLShoreBody& Before,const LLShoreBody& After,const LLShoreHaul& H,
              const FLifeRow& Life,const FLifeRow* Donor)
{
    const float X=Before.x,Y=Before.y;
    const float S=ShaftSine(After.angle),C=ShaftSine(After.angle+1.5707963f);
    const float U=ShaftSine(H.before.angle+1.5707963f),V=ShaftSine(H.before.angle);
    const float Hip=.49f+.105f*Life.Gene[0],R=After.radius;
    const auto Axis=[&](float T){return FPoint{H.before.x+T*U,H.before.y+T*V};};
    FTest T;
    T.A=Axis(-H.half);T.B=Axis(H.half);T.Shoulder={X+R*Hip*C,Y+R*Hip*S};
    T.Change=Donor?EChange::Reach:EChange::Growth;
    T.Donor=Donor?Donor->Id:0;
    T.From=Donor?Life.Reach:0;T.To=Donor?Donor->Reach:.125f;
    for(auto* Trial:{&T.Original,&T.Copy}){
        const bool Original=Trial==&T.Original;
        const float Reach=Original||!Donor?Life.Reach:Donor->Reach;
        const float D=Original||Donor?0:.125f;
        const float Scale=1+D*After.growth;
        const float Arm=D?R*Hip+R*(1.06f+.52f*Reach-Hip)*Scale:R*(1.06f+.52f*Reach);
        Trial->Radius=(6+9*Reach)/std::sqrt(Scale);
        Trial->Hand={X+Arm*C,Y+Arm*S};
        const float DX=Trial->Hand.X-H.before.x,DY=Trial->Hand.Y-H.before.y;
        const float Offset=std::clamp(DX*U+DY*V,-H.half,H.half);
        Trial->Nearest=Axis(Offset);
        const float A=DX-Offset*U,B=DY-Offset*V;
        Trial->Gap=std::sqrt(A*A+B*B)-Trial->Radius;
        Trial->Result=A*A+B*B<Trial->Radius*Trial->Radius?EResult::SameReed:EResult::Miss;
        if(Original&&H.holder)assert(Trial->Result==EResult::SameReed&&Offset==H.grabOffset);
    }
    return T;
}

FClip Recording(FLumeClock& Clock,TArray<FLifeRow>& Rows)
{
    FClip Clip;
    Clip.Sea={{1,2,3,4},71038,LL_RULE_WORKING_SHORE_V1,1};
    Clip.Through=5700;Clip.Initial=5302;Clip.First=2263;
    Clip.Archived=true;
    assert(Clock.ResetRules(Clip.Sea.Seed,Clip.Sea.Rules));
    Clock.Seek(Clip.Through);Clock.Render();
    Clock.Ledger.ReadAt(Clip.Through,Rows);
    assert(Clock.Ledger.Complete()&&Clip.Family.Build(Rows.GetData(),Rows.Num(),56,Clip.Through,71038,100));
    assert(Clip.Family.Count==3&&Clip.Family.Members[1].Id==51&&Clip.Family.Members[2].Id==46);
    assert(LumeName(56,71038)=="Fenn"&&LumeName(51,71038)=="Kit"&&LumeName(46,71038)=="Uma");
    TArray<uint8> Data,Endpoint;
    assert(Clock.CopyShoreAt(Clip.First,Data)&&Clock.CopyShore(Endpoint));
    auto Step=MakeUnique<LLShoreTick>();
    LLShoreBody Prior[3]{};
    for(int Tick=Clip.First+1;Tick<=Clip.Through;++Tick){
        for(int I=0;I<3;I++)ll_shore_body(Data.GetData(),Clip.Family.Members[I].Id,&Prior[I]);
        const int Loose=Tick==5302?68:Tick==5504?55:0;
        const LLFrond Earlier=Loose?ll_materials(Data.GetData())->pieces[Loose-1]:LLFrond{};
        assert(ll_shore_step(Data.GetData(),Step.Get())&&Step->scope.complete&&Step->scope.tick==Tick);
        const auto& Materials=*ll_materials(Data.GetData());
        if(Loose){
            LLShoreBody Body;
            assert(ll_shore_body(Data.GetData(),56,&Body)&&!Body.grip.activePair&&Body.grip.boundPair==1);
            const auto& R=Materials.pieces[Loose-1];
            assert(R.born==3852&&R.revision==0&&!R.owner&&!Earlier.owner&&Earlier.born==R.born&&
                   Earlier.revision==R.revision&&Earlier.x==R.x&&Earlier.y==R.y&&Earlier.angle==R.angle);
            LLShoreHaul Free{};
            Free.before={R.x,R.y,R.angle};Free.half=R.half;
            auto& G=Clip.Attempts[Tick==5504];
            G.Tick=Tick;G.Piece=Loose;G.Born=R.born;G.Revision=R.revision;G.Pair=1;
            G.Growth=Measure(Prior[0],Body,Free,Rows[55],nullptr);
            G.Test=Measure(Prior[0],Body,Free,Rows[55],&Rows[50]);
            auto Picture=MakeUnique<LLPicture>();
            ll_view(Data.GetData(),Picture.Get());
            for(int I=0;I<Picture->count;I++)if(Picture->actors[I].id==56)G.Pressure=Picture->actors[I].grip;
            for(int J=0;J<Step->efforts;J++)if(Step->effort[J].id==56){
                G.Grasp=Step->effort[J].grip;G.Carry=Step->effort[J].carry;
            }
            std::printf("#56 free at %d reed %d pressure %+.6f gap %+.6f parent %+.6f growth %+.6f\n",
                Tick,Loose,G.Pressure,G.Test.Original.Gap,G.Test.Copy.Gap,G.Growth.Copy.Gap);
            assert(G.Carry==0&&G.Grasp>=0&&G.Pressure>=-1);
            if(Tick==5302)assert(G.Pressure<=.15f&&G.Test.Original.Result==EResult::SameReed);
            else assert(G.Pressure>.15f&&G.Test.Original.Result==EResult::Miss&&
                        G.Test.Copy.Result==EResult::SameReed&&G.Growth.Copy.Result==EResult::SameReed);
        }
        for(int K=0;K<Step->hauls;K++){
            const auto& H=Step->haul[K];
            const auto& R=Materials.pieces[H.reed.slot-1];
            for(int I=0;I<3;I++){
                const auto& M=Clip.Family.Members[I];
                if(H.holder!=M.Id)continue;
                if(H.release!=LL_SHORE_HELD){
                    for(auto& Event:Clip.Grips[I]){
                        if(Event.Tick==R.grabTick&&Event.Piece==H.reed.slot&&Event.Born==H.reed.born){
                            assert(!Event.Released&&Event.Pair==H.pair);
                            Event.Released=Tick;Event.Cause=H.release;
                        }
                    }
                    continue;
                }
                if(R.grabTick!=Tick)continue;
                auto& G=Clip.Grips[I][Tick-M.Birth>=M.Maturity()];
                if(G.Tick)continue;
                assert(R.owner==M.Id&&H.reed.born==3852&&H.pair==1&&R.revision==H.revision);
                assert(Prior[I].scope.tick==Tick-1&&Prior[I].grip.id==M.Id&&!Prior[I].grip.activePair);
                LLShoreBody Body;
                assert(ll_shore_body(Data.GetData(),M.Id,&Body)&&Body.grip.reed.slot==H.reed.slot);
                G.Tick=Tick;G.Piece=H.reed.slot;G.Born=H.reed.born;G.Pair=H.pair;G.Revision=H.revision;
                for(int J=0;J<Step->efforts;J++){
                    const auto& E=Step->effort[J];
                    if(E.id!=M.Id)continue;
                    assert(E.piece==G.Piece&&E.pair==G.Pair);
                    G.Grasp=E.grip;G.Carry=E.carry;
                }
                assert(G.Grasp>0&&G.Carry>0);
                const auto& Row=Rows[M.Id-1];
                if(I<2)G.Test=Measure(Prior[I],Body,H,Row,&Rows[M.Parent-1]);
                G.Growth=Measure(Prior[I],Body,H,Row,nullptr);
            }
        }
    }
    assert(Data==Endpoint);
    const int Ticks[3][2]={{5303,5505},{3992,4665},{0,3854}};
    const int Reeds[3][2]={{68,55},{81,87},{0,76}};
    int Seen=0;
    for(int I=0;I<3;I++)for(int J=0;J<2;J++){
        const auto& G=Clip.Grips[I][J];
        assert(G.Tick==Ticks[I][J]&&G.Piece==Reeds[I][J]);
        if(!G.Tick)continue;
        ++Seen;
        std::printf("#%d at %d reed %d born %d rev %d pair %d released %d costs %.7f + %.7f gap %+.6f",
            Clip.Family.Members[I].Id,G.Tick,G.Piece,G.Born,G.Revision,G.Pair,G.Released,
            G.Grasp,G.Carry,G.Growth.Original.Gap);
        if(G.Test.Donor)std::printf(" parent %+.6f",G.Test.Copy.Gap);
        std::printf(" growth %+.6f\n",G.Growth.Copy.Gap);
    }
    Clip.Verified=true;
    assert(Seen==5&&Clip.Valid());
    return Clip;
}

void Project(FLumeClock& Clock,FPanel& P)
{
    assert(P.NeedsFrame());
    Clock.Seek(P.Tick());Clock.Render();
    assert(P.Present(P.Sea(),Clock.Frame)&&P.HasFrame());
    const auto& F=P.Frame();
    const auto& G=Clock.Frame.Get(P.Id())->ShoreGrip;
    assert(F.Pair==G.boundPair&&F.Target.X==G.handX&&F.Target.Y==G.handY);
    if(F.Piece)assert(F.Hand.X==G.loadedX&&F.Hand.Y==G.loadedY&&OnShaft(F.A,F.B,F.Hand));
    else assert(F.Hand.Same(F.Target));
}

void CheckShot(const FPanel& P)
{
    const auto& Scene=P.Frame();
    assert(!P.Camera(0).Valid());
    for(const double Aspect:{4./3.,16./9.,3440./1440.}){
        const auto Shot=P.Camera(Aspect);
        assert(Shot.Valid());
        const double C=std::cos(Shot.Heading),S=std::sin(Shot.Heading);
        const double U=std::sin(Shot.Altitude),F=std::cos(Shot.Altitude);
        const auto Point=[&](FPoint XY,double Z,bool Pinned=false){
            const double X=XY.X-Shot.X,Y=XY.Y-Shot.Y,H=Z-Shot.Z;
            const double Along=X*C+Y*S,Depth=Shot.Distance+Along*F-H*U;
            const double Half=std::tan(.5*Shot.Fov)*Depth;
            const double Across=.5+.5*(Y*C-X*S)/Half;
            const double High=.5-.5*(Along*U+H*F)*Aspect/Half;
            assert(Depth>0&&Across>P.Split()&&Across<1&&High>.18&&High<.82);
            if(Pinned)assert(std::abs(Across-(1.+P.Split())*.5)<1.e-6&&std::abs(High-.5)<1.e-6);
        };
        Point(Scene.Shoulder,Scene.BodyZ,true);
        Point(Scene.Centre,Scene.BodyZ);Point(Scene.Hand,Scene.HandZ);
        if(P.Piece()){Point(Scene.A,Scene.AZ);Point(Scene.B,Scene.BZ);}
    }
}

void Watch(FLumeClock& Clock,const FClip& Clip)
{
    FPanel P;
    assert(P.Open(Clip)&&!P.Open(Clip)&&P.Id()==56&&P.Tick()==5302&&!P.Bodies());
    assert(!P.Observed(0,false)&&!P.Observed(0,true)&&P.Observed(1,true)==4665);
    for(int I=0;I<3;++I)for(const auto& G:Clip.Grips[I]){
        if(!G.Tick)continue;
        auto C=Clip;C.Initial=0;
        FPanel View;
        assert(View.Open(C));View.Handle(EKey::B);
        View.Handle(EKey(int(EKey::One)+I));
        View.Handle(G.Tick<C.Family.Members[I].Birth+C.Family.Members[I].Maturity()?EKey::J:EKey::A);
        assert(View.Tick()==G.Tick&&View.Id()==C.Family.Members[I].Id);
        View.Handle(EKey::Left);
        assert(!View.HasFrame()&&!View.Camera(16./9.).Valid()&&!View.Grip().Tick);
        Project(Clock,View);
        assert(!View.Piece()&&View.Enabled(EKey::C)==(I==0)&&View.Enabled(EKey::G)==(I==0));
        if(!I){
            const auto Free=View.Attempt();
            assert(Free.Piece==G.Piece&&Free.Tick==View.Tick()&&!Free.Released&&!View.Grip().Tick);
            View.Handle(EKey::C);assert(View.Comparing()&&!View.Growing());
            View.Handle(EKey::G);assert(View.Growing()&&!View.Grip().Tick);
        }
        CheckShot(View);
        View.Handle(EKey::Right);Project(Clock,View);
        assert(View.Piece()==G.Piece&&View.Grip().Tick==G.Tick&&!View.Grip().Released&&!View.Attempt().Tick&&!View.Comparing());
        for(bool Reduced:{false,true})for(float Scale:{1.f,2.f}){
            View.Reduced=Reduced;View.TextScale=Scale;
            CheckShot(View);View.Handle(EKey::V);CheckShot(View);View.Handle(EKey::V);
        }
        const auto World=Clock.StateHash();
        const auto Hand=View.Frame().Hand;
        View.Handle(EKey::C);
        assert(View.Comparing()==bool(G.Test.Donor)&&!View.Growing());
        View.Handle(EKey::G);
        assert(View.Comparing()&&View.Growing()&&Hand.Same(View.Frame().Hand));
        View.Handle(EKey::G);
        assert(!View.Comparing()&&View.Tick()==G.Tick&&World==Clock.StateHash());
        if(G.Released){
            View.Handle(EKey::R);
            assert(View.Tick()==G.Released&&View.Grip().Cause==G.Cause);
            if(View.NeedsFrame()){Project(Clock,View);assert(!View.Piece());}
        }
        View.Handle(EKey::Escape);assert(View.Returning()&&!View.NeedsFrame()&&!View.HasFrame());
    }
    Project(Clock,P);
    P.Handle(EKey::Space);P.Advance(5);
    assert(!P.Running()&&P.Tick()==5303&&!P.HasFrame());
    Project(Clock,P);
    assert(P.Family().Stage(0,false)<1&&P.Family().Stage(1,false)==1);
    P.Handle(EKey::B);P.Handle(EKey::M);
    assert(P.Matched()&&P.Family().Stage(1,true)==P.Family().Stage(0,false));
    P.Handle(EKey::A);Project(Clock,P);
    assert(P.Tick()==5505&&P.Piece()==55&&P.Family().Stage(0,false)==1&&P.Observed(0,true)==5505);
    P.Handle(EKey::C);P.Handle(EKey::Left);
    assert(P.Tick()==5504&&!P.Comparing()&&!P.Grip().Tick&&!P.Observed(0,true));
    Project(Clock,P);
    P.Handle(EKey::Right);Project(Clock,P);
    auto Bad=Clock.Frame;
    Bad.Fronds[54].Born++;
    assert(!P.Present(P.Sea(),Bad)&&!P.HasFrame());
    Bad=Clock.Frame;Bad.Fronds[54].Owner++;
    assert(!P.Present(P.Sea(),Bad));
    Bad=Clock.Frame;Bad.Fronds[54].Revision++;
    assert(!P.Present(P.Sea(),Bad));
    Bad=Clock.Frame;Bad.Time+=.015625f;
    assert(!P.Present(P.Sea(),Bad));
    FSea Wrong=Clip.Sea;Wrong.Run[0]++;
    assert(!P.Present(Wrong,Clock.Frame)&&!P.Camera(16./9.).Valid());
    Project(Clock,P);
    P.Handle(EKey::B);P.Handle(EKey::Two);
    assert(P.Tick()==4665&&P.Family().Count==2&&P.Family().Members[0].Id==51);
    P.Handle(EKey::B);P.Handle(EKey::Two);
    assert(P.Tick()==3854&&P.Family().Count==1&&P.Id()==46);
    P.Handle(EKey::J);
    assert(P.Missing()==EKey::J&&P.Bodies());
    P.Handle(EKey::Tab);
    assert(P.Tick()==Clip.Through&&P.Id()==56&&P.Bodies());
    P.Handle(EKey::End);
    assert(P.Returning()&&!P.HasFrame());
    std::puts("PASS recorded grips, 10 poses, shoulder framing, swaps, release, cursor masking and stale frames");
}

FClip Lost(const FClip& C,const TArray<FLifeRow>& Rows)
{
    // Find a dead, childless life in this same recording, by serial.
    for(const auto& R:Rows){
        if(!R.Parent||!R.Death||R.Death<=C.First||Rows.FindByPredicate([&](const auto& K){return K.Parent==R.Id;}))continue;
        FClip L;
        L.Verified=true;L.RecordOnly=true;
        L.First=C.First;L.Through=C.Through;L.Sea=C.Sea;L.LostAt=R.Death;
        assert(L.Family.Build(Rows.GetData(),Rows.Num(),R.Id,C.Through,C.Sea.Seed,C.Sea.Rules)&&L.Valid());
        return L;
    }
    assert(false);return {};
}

void Boundaries(const FClip& Clip,const TArray<FLifeRow>& Rows)
{
    const auto Bad=[&](auto Change){
        auto C=Clip;
        Change(C);
        FPanel P;
        assert(!P.Open(C)&&!P.Active()&&!P.HasFrame());
    };
    Bad([](auto& C){C.Verified=false;});
    Bad([](auto& C){C.Sea.Run={};});
    Bad([](auto& C){++C.Sea.Era;});
    Bad([](auto& C){++C.Family.Seed;});
    Bad([](auto& C){++C.Family.Tick;});
    Bad([](auto& C){C.Family.Members[0].Parent=46;});
    Bad([](auto& C){C.Grips[0][0].Tick=5496;});
    Bad([](auto& C){C.Grips[0][0].Released=C.Through+1;});
    Bad([](auto& C){C.Grips[0][1].Pair=2;});
    Bad([](auto& C){C.Grips[0][1].Tip=0;});
    Bad([](auto& C){C.Grips[0][1].Test.Donor=46;});
    Bad([](auto& C){C.Grips[0][1].Growth.Copy.Nearest.X+=1;});
    Bad([](auto& C){C.Grips[0][1].Growth.Original.Gap+=.1f;});
    Bad([](auto& C){C.Grips[0][1].Growth.Shoulder.X+=1;});
    Bad([](auto& C){C.Attempts[0].Released=5303;});
    Bad([](auto& C){C.Attempts[0].Pressure=-3;});
    Bad([](auto& C){C.Grips[0][1].Grasp=std::numeric_limits<float>::quiet_NaN();});
    Bad([](auto& C){C.LostAt=5303;});
    FPanel Pending;
    Pending.Handle(EKey::Escape);
    assert(Pending.Returning()&&!Pending.Open(Clip));
    FClip Empty;
    Empty.Sea=Clip.Sea;Empty.Through=Clip.Through;Empty.Verified=true;
    FPanel Missing;
    assert(Missing.Open(Empty)&&Missing.Bodies()&&!Missing.NeedsFrame()&&!Missing.Id());
    assert(!Missing.Enabled(EKey::One)&&!Missing.Enabled(EKey::B)&&!Missing.Enabled(EKey::J));
    Missing.Handle(EKey::Escape);assert(Missing.Returning());
    auto L=Lost(Clip,Rows);
    FPanel Ended;
    assert(Ended.Open(L)&&Ended.Bodies()&&!Ended.NeedsFrame()&&Ended.LostAt()==L.LostAt);
    const auto Before=Ended.Family().Members[0];
    Ended.Handle(EKey::M);
    assert(Ended.Matched()&&Ended.Family().Members[0].AgeTicks==L.LostAt-1-Before.Birth);
    Ended.Handle(EKey::Escape);assert(Ended.Returning());
    L.Initial=L.LostAt-1;
    FPanel Earlier;
    assert(Earlier.Open(L)&&!Earlier.LostAt()&&!Earlier.Family().Members[0].Death);
    FPanel Short;
    auto Quiet=Empty;Quiet.Through=5290;
    assert(Quiet.Family.Build(Rows.GetData(),Rows.Num(),56,Quiet.Through,71038,100));
    assert(Short.Open(Quiet)&&Short.Bodies());
    Short.Handle(EKey::A);
    assert(Short.Missing()==EKey::A&&Short.Tick()==5290&&!Short.Observed(0,true));
    Short.Handle(EKey::End);assert(Short.Returning());
    std::printf("PASS missing records, quiet cut, lost #%d at %d, cancellation and invalid comparisons\n",
                Before.Id,Before.Death);
}

void Layout(FLumeClock& Clock,const FClip& Clip,const TArray<FLifeRow>& Rows,int Width,int Height,float Scale)
{
    BlueprintCanvas::FCanvas Canvas(Width,Height);
    const bool Capture=Width==1280&&Scale==2;
    FPanel P;
    P.TextScale=Scale;
    Canvas.Render(P);assert(Canvas.Has("Cancel"));
    assert(P.Open(Clip));
    const auto HasButton=[&](EKey Key,const char* Caption){
        for(const auto& Hit:Canvas.Hits){
            if(Hit.Key!=Key)continue;
            for(size_t Index=0;Index<Canvas.Captions.size();++Index){
                if(Canvas.Captions[Index]==Caption&&Hit.Area.Contains(Canvas.Labels.at(Index)))return true;
            }
        }
        return false;
    };
    const auto Show=[&](){
        if(P.NeedsFrame())Project(Clock,P);
        Canvas.Render(P);
        assert(HasButton(EKey::Escape,"Return"));
    };
    const auto Click=[&](EKey Key){Canvas.Click(P,Key);Show();};
    Show();
    assert(Canvas.Has("Fenn #56")&&Canvas.Has("too low")&&!Canvas.Has("5303")&&!Canvas.Has("5505"));
    assert(!Canvas.Has("Inheritance")&&!P.Enabled(EKey::I));
    if(Capture)Canvas.Save(L"Young.png");
    Click(EKey::C);assert(Canvas.Has("too low")&&!Canvas.Has("5303"));
    Click(EKey::G);assert(Canvas.Has("too low")&&!Canvas.Has("5303"));
    Click(EKey::Right);
    assert(Canvas.Has("Held since tick 5303")&&Canvas.Has("Pickup cost")&&!Canvas.Has("5351"));
    if(Capture)Canvas.Save(L"Grip.png");
    Click(EKey::B);
    assert(Canvas.Has("Actual ages")&&Canvas.Has("Uma #46")&&Canvas.Has("Kit #51")&&!Canvas.Has("5505"));
    assert(HasButton(EKey::I,"Inheritance")&&P.Enabled(EKey::I));
    Click(EKey::I);assert(P.Tick()==5303&&P.Bodies()&&!P.Matched());
    if(Capture)Canvas.Save(L"Ages.png");
    Click(EKey::M);
    assert(Canvas.Has("Modelled")&&P.Matched());
    if(Capture)Canvas.Save(L"Matched.png");
    Click(EKey::A);assert(P.Tick()==5505);
    Click(EKey::Left);
    assert(Canvas.Has("outside")&&!Canvas.Has("5505")&&!Canvas.Has("5507"));
    if(Capture)Canvas.Save(L"Miss.png");
    Click(EKey::C);
    assert(Canvas.Has("Kit")&&Canvas.Has("Only the copy")&&!Canvas.Has("cost")&&!Canvas.Has("5505"));
    if(Capture)Canvas.Save(L"Reach.png");
    Click(EKey::G);
    assert(Canvas.Has("CONSTRUCTED")&&Canvas.Has("Only the copy")&&!Canvas.Has("cost"));
    if(Capture)Canvas.Save(L"Growth.png");
    Click(EKey::Right);Click(EKey::C);
    assert(Canvas.Has("Both reach")&&!Canvas.Has("5507"));
    Click(EKey::V);assert(P.Overhead());
    Click(EKey::R);assert(P.Tick()==5507&&Canvas.Has("Released reed 55"));
    if(Capture)Canvas.Save(L"Release.png");
    Click(EKey::B);Click(EKey::Three);assert(P.Id()==46&&P.Tick()==3854);
    Click(EKey::J);assert(Canvas.Has("No young grip"));
    if(Capture)Canvas.Save(L"NoMatch.png");
    Click(EKey::Tab);assert(P.Id()==56&&P.Bodies());
    Canvas.Click(P,EKey::Escape);assert(P.Returning());
    FPanel Gone,Missing;
    Gone.TextScale=Missing.TextScale=Scale;
    assert(Gone.Open(Lost(Clip,Rows)));
    Canvas.Render(Gone);assert(Canvas.Has("line ended")&&!Canvas.Has("Inheritance")&&!Gone.Enabled(EKey::I));
    if(Capture)Canvas.Save(L"Lost.png");
    Canvas.Click(Gone,EKey::Escape);assert(Gone.Returning());
    FClip Empty;
    Empty.Sea=Clip.Sea;Empty.Verified=true;Empty.Through=5302;
    assert(Missing.Open(Empty));
    Canvas.Render(Missing);assert(Canvas.Has("No verified life"));
    if(Capture)Canvas.Save(L"Missing.png");
    Canvas.Click(Missing,EKey::Escape);assert(Missing.Returning());
    assert(Canvas.MinFit>.97f);
    std::printf("PASS %dx%d at %.0f%% software HUD, labelled controls and hit rectangles, minimum text fit %.1f%%\n",
        Width,Height,100.*Scale,100.*Canvas.MinFit);
}
}

#include "Forms.h"

int main()
{
    FLumeClock Clock;
    TArray<FLifeRow> Rows;
    const auto C=Recording(Clock,Rows);
    Watch(Clock,C);
    Boundaries(C,Rows);
    Gdiplus::GdiplusStartupInput Setup;
    ULONG_PTR Token=0;
    assert(Gdiplus::GdiplusStartup(&Token,&Setup,nullptr)==Gdiplus::Ok);
    for(float Size:{1.f,2.f}){
        Layout(Clock,C,Rows,1280,720,Size);
        Layout(Clock,C,Rows,1920,1080,Size);
    }
    FormsFixture::Run();
    Gdiplus::GdiplusShutdown(Token);
    std::printf("PASS panel %zu bytes\n",sizeof(LumeBlueprint::FPanel));
}
