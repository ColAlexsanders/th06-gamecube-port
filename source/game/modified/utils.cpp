#include <cstdarg>
#include <cstdio>

#include "platform_utils.h"

#include "ZunMath.hpp"
#include "i18n.hpp"
#include "utils.hpp"

namespace utils
{
void DebugPrint(const char *fmt, ...)
{
    char tmpBuffer[512];
    std::va_list args;

    va_start(args, fmt);
    std::vsnprintf(tmpBuffer, 511, fmt, args);
    va_end(args);

    /* Send debug output through the platform debug channel. */
    platform_debugPrint(tmpBuffer);
}

float AddNormalizeAngle(float a, float b)
{
    int32_t i;

    i = 0;
    a += b;
    while (a > ZUN_PI)
    {
        a -= ZUN_2PI;
        if (i++ > 16)
            break;
    }
    while (a < -ZUN_PI)
    {
        a += ZUN_2PI;
        if (i++ > 16)
            break;
    }
    return a;
}

void Rotate(ZunVec3 *outVector, const ZunVec3 *point, float angle)
{
    float sinOut;
    float cosOut;

    sinOut = ZUN_SINF(angle);
    cosOut = ZUN_COSF(angle);
    outVector->x = cosOut * point->x + sinOut * point->y;
    outVector->y = cosOut * point->y - sinOut * point->x;
}

void DebugPrint2(const char *fmt, ...)
{
    char tmpBuffer[512];
    std::va_list args;

    va_start(args, fmt);
    std::vsnprintf(tmpBuffer, 511, fmt, args);
    va_end(args);

    platform_debugPrint(tmpBuffer);
}
}; // namespace utils
