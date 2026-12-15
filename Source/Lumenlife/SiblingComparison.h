#pragma once

#include "LumenCore.h"
#include <algorithm>
#include <vector>

// A single cut through the family ledger. The same value-only projection
// runs in Slate and in the standalone tests. No slots or actor pointers survive.
namespace LumeSiblings
{
    struct FMember
    {
        int Id=0, Birth=0, Entered=0, Death=0, Children=0;
        float Learning=0, Imitation=0;
        int Decisions=0, Lessons=0;
        float Preference=0, Command=0;
        bool Observed=false;

        float Step() const {return .014f+.054f*Learning;}
        float CopyChance() const {return .12f+.64f*Imitation;}
        bool HasTurn() const {return Observed&&Decisions>0;}
    };

    struct FGroup
    {
        unsigned Seed=0;
        int Tick=0, Era=0, Parent=0;
        bool Wild=false, Social=false;
        std::vector<FMember> Members; // selected first, then siblings in admission order

        template<class Row>
        bool Build(const Row* Rows,int Count,int Id,int Through,unsigned WorldSeed,bool IsWild,bool IsSocial)
        {
            Members.clear();
            if(!Rows||Id<1||Id>Count||Through<0||(!IsWild&&IsSocial))return false;
            const auto& Subject=Rows[Id-1];
            if(Subject.Id!=Id||Subject.Entered>Through||Subject.Era<1)return false;
            Tick=Through;Seed=WorldSeed;Wild=IsWild;Social=IsSocial;
            Parent=Subject.Parent;Era=Subject.Era;
            if(Parent&&(Parent<1||Parent>=Id||Rows[Parent-1].Id!=Parent||
                Rows[Parent-1].Era!=Era||Rows[Parent-1].Entered>Subject.Entered))return false;
            int Selected=-1;
            for(int I=Parent;I<Count;I++){
                const auto& R=Rows[I];
                if(R.Entered>Tick||R.Era>Era)break;
                if(R.Era!=Era)continue;
                // Founders share a zero parent ID but have no known siblings.
                if(R.Id==Id||(Parent&&R.Parent==Parent)){
                    if(R.Id==Id)Selected=int(Members.size());
                    Members.push_back({R.Id,R.Birth,R.Entered,R.Death<=Tick?R.Death:0,0,R.Gene[3],R.Gene[4]});
                }else if(!Members.empty()&&R.Parent>=Members.front().Id){
                    auto It=std::lower_bound(Members.begin(),Members.end(),R.Parent,
                        [](const FMember& M,int Key){return M.Id<Key;});
                    if(It!=Members.end()&&It->Id==R.Parent)++It->Children;
                }
            }
            if(Selected<0){Members.clear();return false;}
            std::rotate(Members.begin(),Members.begin()+Selected,Members.begin()+Selected+1);
            return true;
        }

        // A missing observation must never be read as a lifetime total of zero.
        bool Observe(const LLPicture& Picture,bool IsSocial)
        {
            for(auto& M:Members){M.Observed=false;M.Decisions=M.Lessons=0;M.Preference=M.Command=0;}
            if(Picture.seed!=Seed||Picture.tick!=Tick||Picture.epoch!=Era||
               bool(Picture.wild)!=Wild||IsSocial!=Social||Picture.count<0||
               Picture.count>int(sizeof Picture.actors / sizeof Picture.actors[0]))return false;
            for(auto& M:Members){
                if(M.Death)continue;
                for(int I=0;I<Picture.count;I++){
                    const LLActor& A=Picture.actors[I];
                    if(A.id!=M.Id)continue;
                    if(A.parent==Parent&&A.birthTick==M.Birth&&A.gene[3]==M.Learning&&
                       A.gene[4]==M.Imitation&&A.children==M.Children){
                        M.Observed=true;M.Decisions=A.decisions;M.Lessons=A.lessons;
                        if(M.HasTurn()){M.Preference=A.prob[0];M.Command=A.motor[0];}
                    }
                    break;
                }
            }
            return true;
        }

        int Pages(int Width) const
        {
            return Members.size()<2?1:1+(int(Members.size())-2)/Width;
        }

        bool InRecording(int Oldest,int Latest) const {return Tick>=Oldest&&Tick<=Latest;}
    };
}
