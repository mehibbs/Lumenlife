#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

// The same aggregation runs on the native test fixtures and the Slate view.
// Entered is the observation tick, even if a founder is already several seconds old.
namespace LumePopulation
{
    struct FChange
    {
        int Tick=0, Alive=0, InLine=0, Founders=0, Births=0, Deaths=0;
    };
    struct FLine
    {
        int Id=0, Era=0, Alive=0, Total=0;
    };
    struct FSeries
    {
        std::vector<FChange> Changes;
        std::vector<FLine> Lines;
        std::array<std::array<int,10>,5> Bins{};
        int Through=0, Root=0, Alive=0, Births=0, Deaths=0;
        int Peak=0, PeakTick=0, Highest=0, HighestAlive=0, LivingLines=0;
        int LastLost=0, FirstEmpty=-1;

        static constexpr int Low(int Bin) {return Bin*10;}
        static constexpr int High(int Bin) {return Bin==9?100:Bin*10+9;}

        // Unit-aware intervals keep adjacent labels distinct without
        // stretching the final, potentially partial, interval to a grid line.
        int PopulationStep() const
        {
            for(int Step:{1,2,5,10,20,25,50})if(Peak<=5*Step)return Step;
            return 100; // 256 live slots
        }
        int TimeStep(int Intervals) const
        {
            Intervals=std::clamp(Intervals,1,12);
            for(int Seconds:{1,2,5,10,15,20,30,60,90,120,180,300,600,900,1200,1800,
                3600,7200,10800,21600,43200})
                if(int64_t(Seconds)*16*Intervals>=Through)return Seconds*16;
            constexpr int64_t Day=86400*16;
            const int64_t Days=(Through+Day*Intervals-1)/(Day*Intervals);
            return Days*Day>Through?Through:int(Days*Day);
        }

        // The input is in serial order, which is also admission order. Only
        // exits need sorting. Group both directions before reading a peak.
        template<class Records,class Percentage>
        void Build(const Records& Rows,int Tick,int RequestedRoot,Percentage Percent)
        {
            *this=FSeries{};
            Through=Tick;
            struct FExit {int Tick,Root;};
            std::vector<FExit> Exits;
            const auto Begin=Rows.begin();
            auto End=Begin;
            int LastDeath=0;
            for(const auto& Row:Rows)
            {
                if(Row.Entered>Tick)break;
                ++End;
                if(Row.Gen>Highest)Highest=Row.Gen;
                if(Row.Parent)++Births;
                else
                {
                    Lines.push_back({Row.Id,Row.Era});
                    if(Row.Id==RequestedRoot)Root=Row.Id;
                }
                if(Row.Death>0 && Row.Death<=Tick)
                {
                    Exits.push_back({Row.Death,Row.Root});
                    if(Row.Death>=LastDeath){LastDeath=Row.Death;LastLost=Row.Id;}
                    ++Deaths;
                }
                else
                {
                    if(Row.Gen>HighestAlive)HighestAlive=Row.Gen;
                    ++Alive;
                    for(int I=0;I<5;++I)
                    {
                        const int Value=std::clamp(Percent(Row,I),0,100);
                        ++Bins[I][Value==100?9:Value/10];
                    }
                }
            }
            if(!Root && !Lines.empty())Root=Lines.front().Id;

            // Even an extinct line remains available in the ranking. A
            // founder is a real member of its own line.
            for(auto It=Begin;It!=End;++It)
            {
                auto Line=std::lower_bound(Lines.begin(),Lines.end(),It->Root,
                    [](const FLine& A,int Id){return A.Id<Id;});
                if(Line==Lines.end()||Line->Id!=It->Root)continue;
                ++Line->Total;
                if((It->Death<=0 || It->Death>Tick) && ++Line->Alive==1)++LivingLines;
            }
            std::sort(Exits.begin(),Exits.end(),[](const FExit& A,const FExit& B){return A.Tick<B.Tick;});
            Changes.reserve(static_cast<size_t>(Alive)+Exits.size()*2+1);
            auto In=Begin;
            auto Out=Exits.begin();
            int Sea=0, Family=0;
            do
            {
                FChange Delta;
                if(!Changes.empty())
                {
                    Delta.Tick=Out==Exits.end() || (In!=End && In->Entered<=Out->Tick)?In->Entered:Out->Tick;
                }
                while(In!=End && In->Entered==Delta.Tick)
                {
                    if(In->Parent)++Delta.Births;else ++Delta.Founders;
                    if(In->Root==Root)++Family;
                    ++Sea;
                    ++In;
                }
                while(Out!=Exits.end() && Out->Tick==Delta.Tick)
                {
                    ++Delta.Deaths;
                    if(Out->Root==Root)--Family;
                    --Sea;
                    ++Out;
                }
                Delta.Alive=Sea;
                Delta.InLine=Family;
                Changes.push_back(Delta);
                if(Sea>Peak){Peak=Sea;PeakTick=Delta.Tick;}
                if(!Sea && Delta.Deaths && FirstEmpty<0)FirstEmpty=Delta.Tick;
            }while(In!=End || Out!=Exits.end());
        }

        int IndexAt(int Tick) const
        {
            auto After=std::upper_bound(Changes.begin(),Changes.end(),Tick,
                [](int T,const FChange& A){return T<A.Tick;});
            return After==Changes.begin()?0:int(After-Changes.begin())-1;
        }
        const FChange& At(int Tick) const {return Changes[IndexAt(Tick)];}

        // Reduce only the painted path. Retain the chronological endpoints
        // and extrema of both lines per pixel, plus reseeds and extinctions.
        std::vector<int> Columns(int Width) const
        {
            std::vector<int> Keep;
            if(!Through || Width<=0)return {0};
            const auto Column=[this,Width](int I){return int64_t(Changes[I].Tick)*Width/Through;};
            const int Count=int(Changes.size());
            int First=0;
            while(First<Count)
            {
                const auto X=Column(First);
                int Lo=First,Hi=First,LineLo=First,LineHi=First,End=First+1;
                while(End<Count && Column(End)==X)
                {
                    const FChange& C=Changes[End];
                    if(C.Alive<Changes[Lo].Alive)Lo=End;
                    if(C.Alive>Changes[Hi].Alive)Hi=End;
                    if(C.InLine<Changes[LineLo].InLine)LineLo=End;
                    if(C.InLine>Changes[LineHi].InLine)LineHi=End;
                    ++End;
                }
                for(int I=First;I<End;++I)
                    if(I==First || I==End-1 || I==Lo || I==Hi || I==LineLo || I==LineHi
                        || Changes[I].Founders || !Changes[I].Alive)Keep.push_back(I);
                First=End;
            }
            return Keep;
        }
    };
}
