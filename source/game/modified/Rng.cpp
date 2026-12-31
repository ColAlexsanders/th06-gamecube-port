#include "Rng.hpp"
#include "ZunMath.hpp"

Rng g_Rng;

uint16_t Rng::GetRandomU16(void)
{
    uint16_t a = (this->seed ^ 0x9630) - 0x6553;

    this->seed = RotateLeft16(a, 2) & 0xFFFF;
    this->generationCount++;
    return this->seed;
}

uint32_t Rng::GetRandomU32(void)
{
    return GetRandomU16() << 16 | GetRandomU16();
}

float Rng::GetRandomF32ZeroToOne(void)
{
    return (float)GetRandomU32() / (float)0xFFFFFFFFu;
}
