#pragma once
#include "LumenCore.h"
#include <vector>

namespace LumePlaces
{
// A temporary companion to the existing Places readback. A repair reduces
// wear on a pair. It need not restore their previous link, and the first
// builder field never tells us who made a new connection.
struct FPlacement
{
    int Tick,Id,Piece,Born,Revision,Partner;
    float X,Y;
};
struct FDeath
{
    int Tick,Id;
    float X,Y;
};
struct FEvents
{
    static constexpr int Limit=8192;
    std::vector<FPlacement> Moves;
    std::vector<FDeath> Deaths;
    bool Complete=true;

    void Observe(const LLPicture& P,int FirstId)
    {
        if(!Complete)return;
        const LLMaterials& M=P.materials;
        if(M.placements!=Placements){
            for(int I=0;I<M.count;I++){
                const LLFrond& A=M.pieces[I];
                if(A.placed!=P.tick||!A.placed||A.maker<FirstId)continue;
                if(Moves.size()>=Limit){Complete=false;return;}
                int Partner=0;
                if(A.fixed==P.tick&&M.repairs==Repairs+1){
                    // With two releases on this tick either could have made
                    // the join. Credit a repair only if its mover is certain.
                    for(int Link:A.links)if(Link>0&&Link<=M.count){
                        const LLFrond& B=M.pieces[Link-1];
                        if(B.fixed==P.tick&&B.placed!=P.tick&&
                           (B.links[0]==I+1||B.links[1]==I+1||B.links[2]==I+1))Partner=Link;
                    }
                }
                Moves.push_back({P.tick,A.maker,I+1,A.born,A.revision,Partner,A.x,A.y});
            }
        }
        Placements=M.placements;Repairs=M.repairs;
        // The ring also contains old observations. Only a death at the
        // completed tick is new, including a release and death together.
        if(P.numBeats<0||P.numBeats>LL_BEATS){Complete=false;return;}
        for(int I=P.numBeats-1;I>=0&&P.beats[I].tick==P.tick;--I){
            const LLBeat& Beat=P.beats[I];
            if(Beat.kind!=LL_LOSS||Beat.a<FirstId)continue;
            if(Deaths.size()>=Limit){Complete=false;return;}
            Deaths.push_back({P.tick,Beat.a,Beat.x,Beat.y});
        }
    }
private:
    int Placements=0,Repairs=0;
};
}
