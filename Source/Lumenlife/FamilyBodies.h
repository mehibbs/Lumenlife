#pragma once
#include "LumenCore.h"
#include "LumeShore.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>

// A small read-only cut from the current run's ledger. This code is shared
// by the Family sheet and the native tests. No simulation slot survives.
namespace LumeBodies
{
struct FMember
{
    int Id=0,Parent=0,Gen=0,Birth=0,Entered=0,Death=0,Pairs=0;
    int AgeTicks=0;
    float Size=0,Reach=0,Power=0,Bias=0;
    bool HasBody=false,HasBias=false,Reference=false;

    // Same maturity boundary and radius as the native shore body. A matched
    // radius is a model value, never a claim that this life reached that age.
    int Maturity() const {return int((23+13*Size)*16);}
    float Stage() const
    {
        if(Reference)return std::min(1.f,(AgeTicks/16.f)/(23+13*Size));
        return std::min(1.f,float(AgeTicks)/Maturity());
    }
    float Radius(float Growth) const
    {
        const float Adult=Reference?11.25f+13.5f*Size:7.4f+9*Size;
        return Adult*(.65f+.35f*Growth);
    }
};

struct FResponse
{
    bool Observed=false;
    int Decisions=0;
    float Birth=0,Current=0,Command=0;
    bool HasDecision() const {return Observed&&Decisions>0;}
};

struct FLine
{
    unsigned Seed=0,Rules=0;
    int Tick=0,Era=0,Count=0;
    bool MissingParent=false;
    std::array<FMember,3> Members{}; // selected life, parent, grandparent
    FResponse Response;

    float Stage(int Index,bool Matched) const {return Members[Matched?0:Index].Stage();}
    float Radius(int Index,bool Matched) const {return Members[Index].Radius(Stage(Index,Matched));}

    template<class Row>
    bool Build(const Row* Rows,int Length,int Id,int Cursor,unsigned Sea,unsigned Rule)
    {
        *this={};
        if(!Rows||Cursor<0||Id<=0||Id>Length)return false;
        Tick=Cursor;Seed=Sea;Rules=Rule;Era=Rows[Id-1].Era;
        if(Era<=0)return false;
        while(Id>0&&Id<=Length&&Count<int(Members.size())){
            const auto& R=Rows[Id-1];
            const int Death=R.Death<=Tick?R.Death:0;
            if(R.Id!=Id||R.Era!=Era||R.Gen<1||R.Entered<0||R.Entered>Tick||
               R.Birth>R.Entered||R.Birth< -24*16||(Death&&Death<=R.Entered)||
               !(R.Gene[2]>=0&&R.Gene[2]<=1)||R.Pairs<1)break;
            if(Count){
                const auto& Child=Members[Count-1];
                if(Id>=Child.Id||R.Gen!=Child.Gen-1||R.Entered>Child.Birth||(Death&&Death<=Child.Birth))break;
            }
            auto& M=Members[Count++];
            M.Id=Id;M.Parent=R.Parent;M.Gen=R.Gen;M.Birth=R.Birth;M.Entered=R.Entered;
            M.Reference=Rule==LL_RULE_REFERENCE;
            M.Death=Death;M.Pairs=R.Pairs;M.Size=R.Gene[2];
            M.AgeTicks=(Death?Death-1:Tick)-M.Birth;
            M.HasBody=R.bHasBody&&R.Reach>=0&&R.Reach<=1&&R.Power>=0&&R.Power<=1;
            if(M.HasBody){M.Reach=R.Reach;M.Power=R.Power;}
            M.HasBias=M.HasBody&&R.bHasBias&&R.Bias>=-1&&R.Bias<=1;
            if(M.HasBias)M.Bias=R.Bias;
            Id=R.Parent;
        }
        MissingParent=Count>0&&Count<int(Members.size())&&(Id!=0||Members[Count-1].Gen!=1);
        return Count>0;
    }

    // Birth and current hand preferences use the same last decision inputs.
    // Learning, exploration and a successful meal remain separate questions.
    bool Observe(const LLPicture& Picture,unsigned Rule)
    {
        Response={};
        const auto& M=Members[0];
        if(!Count||M.Death||Picture.seed!=Seed||Rule!=Rules||Picture.tick!=Tick||
           Picture.epoch!=Era||Picture.count<0||Picture.count>int(std::size(Picture.actors)))return false;
        for(int I=0;I<Picture.count;I++){
            const LLActor& A=Picture.actors[I];
            if(A.id!=M.Id)continue;
            if(A.birthTick!=M.Birth||A.parent!=M.Parent||A.gen!=M.Gen||A.pairs!=M.Pairs||
               A.gene[2]!=M.Size||A.handDecisions<0||
               (M.HasBody&&(A.reach!=M.Reach||A.power!=M.Power)))return false;
            if(A.handDecisions){
                if(!(std::abs(A.handBirth)<=1&&std::abs(A.handNow)<=1&&std::abs(A.grip)<=1))return false;
                Response={true,A.handDecisions,A.handBirth,A.handNow,A.grip};
            }else Response.Observed=true;
            return true;
        }
        return false;
    }
};
}
