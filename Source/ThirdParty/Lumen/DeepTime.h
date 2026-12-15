#pragma once
#include "LumenCore.h"
#include "LumeLives.h"

// Local Windows x64, Wild only. This is a single-use in-memory exchange
// between matching programs, never a general-purpose save importer.
namespace DeepTime
{
    constexpr unsigned Version = 140003;
    constexpr int MaxTicks = 7 * 24 * 60 * 60 * 16;
    constexpr int MaxLives = 200000;
    constexpr int MapBytes = 24 * 1024 * 1024;
    enum Phase { Building, Offered, Opening, Exploring, Returned, Rejected };

    struct Life
    {
        int Parent, Root, Era, Gen, Entered, Birth, Death, Clan, Pairs;
        float Hue, Gene[6], Wild[5], Reach, Power;
    };

    struct Packet
    {
        int Status;
        unsigned Schema, ContextBytes, Seed;
        int Start, Focus;
        LLHistory History;
        LLLifeWatch Watch;
        unsigned char* Context() { return reinterpret_cast<unsigned char*>(this + 1); }
        Life* Lives() { return reinterpret_cast<Life*>(Context() + ContextBytes); }
    };

    static_assert(sizeof(Life) == 92);
    static_assert(sizeof(Packet) + 3000000 + MaxLives * sizeof(Life) < MapBytes);
}
