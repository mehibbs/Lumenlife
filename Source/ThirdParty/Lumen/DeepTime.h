#pragma once
#include "LumenCore.h"
#include "LumeLives.h"

// Matching Windows x64 builds, Wild only. An observation is a packet, the
// complete read-only context and Life rows [from, History.serial). A death
// changes an earlier row, so request from zero to refresh the full ledger.
namespace DeepTime
{
    constexpr unsigned Version = 140004;

    struct Life
    {
        int Parent, Root, Era, Gen, Entered, Birth, Death, Clan, Pairs;
        float Hue, Gene[6], Wild[5], Reach, Power;
    };

    struct Packet
    {
        int Status; // Reserved, zero.
        unsigned Schema, ContextBytes, Seed;
        int Start, Focus; // Completed tick and a reserved zero.
        LLHistory History;
        LLLifeWatch Watch;
        const unsigned char* Context() const { return reinterpret_cast<const unsigned char*>(this + 1); }
        const Life* Lives() const { return reinterpret_cast<const Life*>(Context() + ContextBytes); }
        unsigned char* Context() { return reinterpret_cast<unsigned char*>(this + 1); }
        Life* Lives() { return reinterpret_cast<Life*>(Context() + ContextBytes); }
    };

    static_assert(sizeof(Life) == 92);
    static_assert(sizeof(Packet) == 54716);
}
