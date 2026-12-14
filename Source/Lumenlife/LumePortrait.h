#pragma once

#include "LumeFrame.h"

namespace LumePortrait
{
    // Cosmetic variation only. A founder's birth can predate tick zero.
    struct FLife
    {
        uint32 Rules, Seed;
        int32 Era, Serial, Birth;

        bool operator==(const FLife& Other) const
        {
            return Rules==Other.Rules && Seed==Other.Seed && Era==Other.Era &&
                Serial==Other.Serial && Birth==Other.Birth;
        }

        uint32 Pigment() const
        {
            constexpr uint32 Version=1;
            uint32 Hash=2166136261u;
            for(uint32 Word : {Version,Rules,Seed,uint32(Era),uint32(Serial),uint32(Birth)})
            {
                Hash=(Hash^Word)*16777619u;
            }
            // Mix the high bits back down before sampling separate fields.
            Hash^=Hash>>16;
            Hash*=0x7feb352du;
            Hash^=Hash>>15;
            Hash*=0x846ca68bu;
            return Hash^(Hash>>16);
        }
    };

    enum class EMark { Saddle, Fork, Crescents };

    struct FBand
    {
        float U, V, HalfWidth;
    };

    struct FPattern
    {
        EMark Mark;
        float Span, Rise, Width, Break, Asymmetry, Phase;

        static FPattern From(const FLife& Life)
        {
            const uint32 Hash=Life.Pigment();
            const auto Sample=[Hash](int Shift)
            {
                return float((Hash>>Shift)&31u)/31.f;
            };
            return {EMark(Hash%3u),.204f+.048f*Sample(0),.135f+.074f*Sample(5),
                .035f+.017f*Sample(10),.41f+.18f*Sample(15),.014f*(Sample(20)-.5f),
                6.2831853f*Sample(25)};
        }

        // Two tapered strokes in the existing mantle UVs. U runs around
        // the body from the nose. V runs from belly to crown.
        FBand Band(float Side, bool Second, float T) const
        {
            float Along=T;
            const float Arch=4.f*T*(1.f-T);
            float Height=0.f;
            switch(Mark)
            {
            case EMark::Saddle:
                Along=Second ? Break+.06f+(.94f-Break)*T : (Break-.06f)*T;
                Height=.52f+Rise*4.f*Along*(1.f-Along);
                break;
            case EMark::Fork:
                Along=Second ? Break+(.92f-Break)*T : T;
                Height=.52f+.09f*Along+.044f*Arch;
                if(Second) Height+=.04f+Rise*.83f*T;
                break;
            case EMark::Crescents:
                Along=Second ? Break*.82f+(1.f-Break*.82f)*T : .60f*T;
                Height=(Second?.49f:.625f)+Rise*.60f*Arch;
                break;
            }
            const float Azimuth=.25f+Span*(.62f-Along);
            return {Side>0.f ? Azimuth : 1.f-Azimuth,Height+Side*Asymmetry,Width*(.15f+.85f*Arch)};
        }
    };

    // One cache entry per live body. Reordering, reuse and reverse seeks
    // all revalidate the full key before a pattern can be borrowed.
    struct FCacheEntry
    {
        FLife Life{};
        FPattern Pattern{};

        const FPattern& Resolve(const FLumeFrame& Frame, const FLumeBody& Body)
        {
            const FLife Current{Frame.Rules,Frame.Seed,Frame.Epoch,Body.Id,Body.Birth};
            if(!(Life==Current))
            {
                Life=Current;
                Pattern=FPattern::From(Life);
            }
            return Pattern;
        }
    };

    struct FStroke
    {
        float Phase, Drive, Wake;

        static FStroke At(const FLumeBody& Body, float Seconds, const FVector& Side, float Offset)
        {
            constexpr int32 SpeedTrait=0;
            // Velocity is cm/s. Only amplitude follows current speed, so
            // acceleration cannot jump the phase at a late replay cursor.
            const float Rate=2.65f+2.4f*Body.Traits[SpeedTrait]+.85f*Body.Burst;
            const float Speed=float(Body.Velocity.Size())/Body.Radius;
            const float Drive=FMath::SmoothStep(0.f,3.4f,Speed)*(1.f-Body.Ground);
            float Wake=0.f;
            constexpr int32 Delay=2;
            if(Body.TrailCount>Delay)
            {
                // A quarter second behind the head, on the 8 Hz path.
                const float Sample=Seconds*8.f;
                const auto Point=FMath::Lerp(Body.Trail[Delay],Body.Trail[Delay-1],Sample-FMath::FloorToFloat(Sample));
                const FVector Delta(Point.X-Body.Position.X,Point.Y-Body.Position.Y,0.);
                Wake=Drive*FMath::Clamp(float((Delta|Side)/Body.Radius),-.6f,.6f);
            }
            return {Seconds*Rate+Offset,Drive,Wake};
        }
    };
}
