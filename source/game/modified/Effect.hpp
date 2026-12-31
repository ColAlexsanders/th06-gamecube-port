#pragma once

#include "AnmVm.hpp"
#include "ZunMath.hpp"
#include "ZunTimer.hpp"
#include <stdint.h>

enum EffectCallbackResult
{
    EFFECT_CALLBACK_RESULT_STOP = 0,
    EFFECT_CALLBACK_RESULT_DONE = 1
};

struct Effect;

typedef int32_t (*EffectUpdateCallback)(Effect *);
struct Effect
{
    AnmVm vm;
    ZunVec3 pos1;
    ZunVec3 unk_11c;
    ZunVec3 unk_128;
    ZunVec3 position;
    ZunVec3 pos2;
    ZunVec4 quaternion;
    float unk_15c;
    float angleRelated;
    ZunTimer timer;
    int32_t unk_170;
    EffectUpdateCallback updateCallback;
    int8_t inUseFlag;
    int8_t effectId;
    int8_t unk_17a;
    int8_t unk_17b;
};

struct EffectInfo
{
    int32_t anmIdx;
    EffectUpdateCallback updateCallback;
};
