#pragma once

// The observer's clock runs in listening seconds, independently of tide ticks.
// Kept free of engine types so the native suite can run long sessions quickly.
namespace LumeScore
{
    enum EPiece { Deep, Dawn, Distance, Satie, Bach, Count };
    enum class EAction { Hold, Start, Release };
    constexpr float Offset[Count]={0,0,0,24.f,76.244f};
    // Leave a guard before the next movement on the shared First Tide wave.
    constexpr float PlayFor[Count]={72.f,74.f,90.f,50.f,73.f};
    constexpr float Tail[Count]={.7f,.7f,.7f,3.8f,4.5f};
    static inline unsigned Mix(unsigned X)
    {
        X^=X>>16;X*=0x7feb352du;X^=X>>15;X*=0x846ca68bu;
        return X^(X>>16);
    }

    struct FSequence
    {
        unsigned Seed=0,Used=0,Visits=0;
        int Last=-1;
        double Remaining=5.;
        bool Active=false;

        void Reset(unsigned Sea){*this=FSequence();Seed=Sea;}

        // Allow an explicit request to shorten either a phrase or its rest.
        // Keep the same history so skipping cannot repeat the last choice.
        void Next(){Active=false;Remaining=.85;}

        int Choose(bool Below,float Light) const
        {
            // Open from one of the three concert pieces. A returning sea may
            // already be in daylight when opened from a save or the atlas.
            if(Visits==0){
                if(Below)return Seed%4u<2u?Deep:(Seed%4u==2u?Distance:Dawn);
                return Light>.5f?Dawn:Distance;
            }
            const int Favoured=Below?Deep:Light>.6f?Dawn:Distance;
            int Pick=-1,Best=-1;
            for(int I=0;I<Count;I++){
                if((Used&(1u<<I))||I==Last)continue;
                int Weight=int(Mix(Seed^Visits*9967u^unsigned(I)*251u)%100u);
                if(I==Favoured)Weight+=40;
                if((I==Satie&&Light<.4f)||(I==Bach&&Light>.5f))Weight+=24;
                if(Weight>Best){Best=Weight;Pick=I;}
            }
            return Pick;
        }

        EAction Step(double Dt,bool InFilm,bool Paused,bool Below,float Light,bool Approaching)
        {
            if(InFilm){
                const bool Interrupt=Active;
                Active=false;
                Remaining=12.+Mix(Seed+Visits)%9;
                return Interrupt?EAction::Release:EAction::Hold;
            }
            if(Paused)return EAction::Hold;
            Remaining-=Dt;
            if(Remaining>0.)return EAction::Hold;
            if(Active){
                Active=false;
                Remaining=Tail[Last]+20.+Mix(Seed+Visits*863u)%36;
                return EAction::Release;
            }
            if(Approaching)return EAction::Hold;
            Last=Choose(Below,Light);
            Used|=1u<<Last;
            if(Used==(1u<<Count)-1u)Used=0;
            ++Visits;Active=true;
            Remaining=PlayFor[Last]-Tail[Last];
            return EAction::Start;
        }
    };
}
