#pragma once
#include "BlueprintRecord.h"
#include "BlueprintView.h"
#include "LumeBlueprint.h"
#include "LumeClock.h"

// The player clock supplies a read-only cut. Home has no player clock at
// all. Each comparison replays one step on an independently owned copy.
struct FBlueprintSession
{
    LumeBlueprint::FRecord Record;
    LumeBlueprint::FClip Clip;
    LumeBlueprint::FView View;
    FLumeClock Projector;
    int Subject=0,Through=0,NextGrip=0,Rendered=-1,PreviousId=0;
    bool Failed=false;

    bool Begin(const FLumeClock* Live,int Id,int Tick)
    {
        Subject=Live?Id:56;
        Through=Live?Tick:LumeBlueprint::FRecord::RecordingThrough;
        return Live?Id>0&&Tick>=0&&Tick<=Live->Frame.Tick&&Record.Begin(*Live,Id):Record.BeginRecording();
    }

    bool Prepare(const FLumeClock* Live)
    {
        using namespace LumeBlueprint;
        if(!Record.ReadAt(Through,View,Live)||View.Tick!=Through||View.Count<1||View.Count>3||
           View.Members[0].Life.Id!=Subject||
           (View.Rules!=LL_RULE_WORKING_SHORE_V1&&View.Rules!=LL_RULE_BLUEPRINT))return false;
        const auto& Head=View.Members[0];
        Clip.Sea={{View.Run.A,View.Run.B,View.Run.C,View.Run.D},View.Seed,View.Rules,Head.Life.Era};
        Clip.Archived=!Live;
        Clip.Through=Through;
        const int First=Record.FirstCopyTick();
        Clip.RecordOnly=First<0||Through<First;
        Clip.First=Clip.RecordOnly?Through:First;
        Clip.LostAt=Head.LostAt;
        auto& Line=Clip.Family;
        Line.Seed=View.Seed;Line.Rules=View.Rules;Line.Era=Clip.Sea.Era;
        Line.Tick=Through;Line.Count=View.Count;
        for(int I=0;I<View.Count;++I){
            const auto& R=View.Members[I].Life;
            if(R.Era!=Line.Era)return false;
            Clip.Instructions[I]=View.Members[I].Instruction;
            Clip.Pace[I]=R.Gene[0];
            auto& M=Line.Members[I];
            M.Id=R.Id;M.Parent=R.Parent;M.Gen=R.Gen;M.Birth=R.Birth;
            M.Entered=R.Entered;M.Death=R.Death;M.Pairs=R.Pairs;
            M.AgeTicks=(R.Death?R.Death-1:Through)-R.Birth;
            M.Size=R.Gene[2];M.HasBody=R.bHasBody;M.Reach=R.Reach;M.Power=R.Power;
        }
        Line.MissingParent=Line.Count<3&&Line.Members[Line.Count-1].Parent!=0;
        if(!Live){
            if(View.Seed!=71038||Line.Era!=1||Line.Count!=3||Line.Members[1].Id!=51||
               Line.Members[2].Id!=46||Head.Juvenile.Tick!=5303||Head.Adult.Tick!=5505)return false;
            Clip.Initial=Head.Juvenile.Tick-1;
        }
        return Clip.RecordOnly||Projector.ResetStudy(View.Seed,View.Rules);
    }

    static LumeBlueprint::FTrial Trial(const LLBlueprintTest& T,int Piece,bool LowPressure)
    {
        using LumeBlueprint::EResult;
        const EResult Result=T.winner==Piece||(LowPressure&&T.reachable&&T.centreEligible)?
            EResult::SameReed:T.winner?EResult::OtherReed:
            T.reachable?EResult::Blocked:EResult::Miss;
        return {{T.body.targetX,T.body.targetY},{T.nearestX,T.nearestY},T.body.pickupRadius,T.gap,Result};
    }

    static bool Compare(TArray<uint8>& Data,const LumeBlueprint::FReceipt& R,
                        LLBlueprintSwap Swap,int Donor,LumeBlueprint::FTest& Test,LLShoreTick* Costs,
                        float& Pressure,bool Attempt)
    {
        LLBlueprintPickup P{};
        if(!ll_blueprint_step(Data.GetData(),R.Id,R.Piece,&Swap,&P,Costs)||!P.scope.complete||
           !P.observed||!P.compared||P.scope.tick!=R.Tick||P.scope.seed!=R.Seed||P.scope.epoch!=R.Era||
           P.scope.rules!=R.Rules||P.id!=R.Id||P.actual.body.birth!=R.Birth||P.actual.body.pair!=R.Pair||
           P.actual.body.tip!=R.Tip||P.picked!=(Attempt?0:R.Piece)||P.actual.winner!=P.picked||
           P.disabled||P.holding)return false;
        if(!Costs&&Pressure!=P.grip)return false;
        Pressure=P.grip;
        const auto& S=P.shaft;
        if(S.reed.slot!=R.Piece||S.reed.born!=R.Born||S.revision!=R.Revision||S.owner)return false;
        Test.Shoulder={P.actual.body.shoulderX,P.actual.body.shoulderY};
        Test.A={S.x-S.fx*S.half,S.y-S.fy*S.half};
        Test.B={S.x+S.fx*S.half,S.y+S.fy*S.half};
        Test.Original=Trial(P.actual,R.Piece,P.grip<=.15f);
        Test.Copy=Trial(P.comparison,R.Piece,P.grip<=.15f);
        Test.Donor=Donor;
        Test.Change=Donor?LumeBlueprint::EChange::Reach:LumeBlueprint::EChange::Growth;
        Test.From=Donor?P.actual.body.reach:P.actual.body.d;
        Test.To=Swap.value;
        return true;
    }

    bool Measure(int Index,const FLumeClock* Live)
    {
        const bool Attempt=Index>=2*View.Count;
        const int I=Attempt?0:Index/2;
        const auto& Member=View.Members[I];
        auto R=Index%2?Member.Adult:Member.Juvenile;
        if(Attempt){
            // Fixed recording bookmarks. Verify the shaft in this step,
            // independently of what the hand will pick on the next one.
            R={};R.Run=View.Run;R.Seed=View.Seed;R.Rules=View.Rules;R.Era=Clip.Sea.Era;
            R.Id=Subject;R.Birth=Member.Life.Birth;R.Pair=R.Tip=1;R.Born=3852;
            R.Tick=Index%2?5504:5302;R.Piece=Index%2?55:68;
        }else{
            if(!R.Tick)return true;
            if(!Record.Resolve(R,Through,Live))return false;
        }
        auto& G=Attempt?Clip.Attempts[Index%2]:Clip.Grips[I][Index%2];
        G.Tick=R.Tick;G.Piece=R.Piece;G.Born=R.Born;G.Revision=R.Revision;
        G.Pair=R.Pair;G.Tip=R.Tip;G.Released=R.Released;G.Cause=R.Cause;
        // The earliest retained frame may already contain a hold. A completed
        // frame alone cannot tell us the pose at pickup.
        if(R.Tick<=Clip.First)return Live!=nullptr;
        TArray<uint8> Before;
        if(!Record.CopyAt(R.Tick-1,Before,Live))return false;
        auto Costs=MakeUnique<LLShoreTick>();
        TArray<uint8> Growth=Before;
        const float Swap=Clip.Instructions[I].applied?0.f:.125f;
        if(!Compare(Growth,R,{LL_BLUEPRINT_GROWTH,Swap},0,G.Growth,Costs.Get(),G.Pressure,Attempt)||
           !Costs->scope.complete||Costs->scope.tick!=R.Tick)return false;
        int Payments=0;
        for(int J=0;J<Costs->efforts;++J){
            const auto& E=Costs->effort[J];
            if(E.id!=R.Id)continue;
            if(E.piece!=(Attempt?0:R.Piece)||E.pair!=(Attempt?0:R.Pair))return false;
            G.Grasp=E.grip;G.Carry=E.carry;++Payments;
        }
        if(Payments!=1)return false;
        if(I+1<View.Count){
            const auto& Parent=Clip.Family.Members[I+1];
            if(Parent.HasBody&&(!Compare(Before,R,{LL_BLUEPRINT_REACH,Parent.Reach},Parent.Id,G.Test,nullptr,G.Pressure,Attempt)||
               Before!=Growth))return false;
        }
        return true;
    }

    bool Advance(LumeBlueprint::FPanel& Panel,const FLumeClock* Live)
    {
        if(!Record.Ready()){
            if(!Record.Advance(Live))return false;
            if(!Record.Ready())return true;
        }
        if(!Clip.Sea.Rules&&!Prepare(Live))return false;
        if(NextGrip<2*View.Count+(Live?0:2))return Measure(NextGrip++,Live);
        Clip.Verified=true;
        return Panel.Open(Clip);
    }

    bool Project(LumeBlueprint::FPanel& Panel,const FLumeClock* Live)
    {
        if(!Panel.NeedsFrame())return true;
        const int T=Panel.Tick();
        if(Rendered==T&&PreviousId==Panel.Id()&&Panel.HasFrame())return true;
        if(!Record.CopyAt(T,Projector.Active,Live))return false;
        Projector.At=T;Projector.LastTick=INDEX_NONE;
        Projector.Render();
        Projector.Frame.Focus=Panel.Id();
        if(Projector.Frame.Tick!=T||!Panel.Present(Clip.Sea,Projector.Frame))return false;
        Rendered=T;PreviousId=Panel.Id();
        return true;
    }
};
