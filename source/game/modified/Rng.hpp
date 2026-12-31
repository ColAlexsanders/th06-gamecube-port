#pragma once

#include <stdint.h>

struct Rng
{
    uint16_t seed;
    uint32_t generationCount;

    uint16_t GetRandomU16();
    uint32_t GetRandomU32();
    float GetRandomF32ZeroToOne();

    void Initialize(uint16_t seed)
    {
        this->seed = seed;
        this->generationCount = 0;
    }

    uint16_t GetRandomU16InRange(uint16_t range)
    {
        return range != 0 ? this->GetRandomU16() % range : 0;
    }

    uint32_t GetRandomU32InRange(uint32_t range)
    {
        return range != 0 ? this->GetRandomU32() % range : 0;
    }

    float GetRandomF32InRange(float range)
    {
        return this->GetRandomF32ZeroToOne() * range;
    }

    void GetRandomF32InBounds(float *res, float min, float max)
    {
        *res += this->GetRandomF32InRange(max - min) + min;
    }
};

extern Rng g_Rng;
