#pragma once

#include "Chain.hpp"
#include "Effect.hpp"
#include "ZunColor.hpp"
#include "ZunMath.hpp"
#include "ZunResult.hpp"
#include <stdint.h>

enum ParticleEffects
{
    PARTICLE_EFFECT_UNK_0,
    PARTICLE_EFFECT_UNK_1,
    PARTICLE_EFFECT_UNK_2,
    PARTICLE_EFFECT_UNK_3,
    PARTICLE_EFFECT_UNK_4,
    PARTICLE_EFFECT_UNK_5,
    PARTICLE_EFFECT_UNK_6,
    PARTICLE_EFFECT_UNK_7,
    PARTICLE_EFFECT_UNK_8,
    PARTICLE_EFFECT_UNK_9,
    PARTICLE_EFFECT_UNK_10,
    PARTICLE_EFFECT_UNK_11,
    PARTICLE_EFFECT_UNK_12,
    PARTICLE_EFFECT_UNK_13,
    PARTICLE_EFFECT_UNK_14,
    PARTICLE_EFFECT_UNK_15,
    PARTICLE_EFFECT_UNK_16,
    PARTICLE_EFFECT_UNK_17,
    PARTICLE_EFFECT_UNK_18,
    PARTICLE_EFFECT_UNK_19,
};
struct EffectManager
{
    int32_t nextIndex;
    int32_t activeEffects;
    Effect effects[513];

    EffectManager();

    static ZunResult RegisterChain();
    static void CutChain();
    static ChainCallbackResult OnUpdate(EffectManager *mgr);
    static ZunResult AddedCallback(EffectManager *mgr);
    static ZunResult DeletedCallback(EffectManager *mgr);

    static int32_t EffectCallbackRandomSplash(Effect *);
    static int32_t EffectCallbackRandomSplashBig(Effect *);
    static int32_t EffectCallbackStill(Effect *);
    static int32_t EffectUpdateCallback4(Effect *);
    static int32_t EffectCallbackAttract(Effect *);
    static int32_t EffectCallbackAttractSlow(Effect *);

    static ChainCallbackResult OnDraw(EffectManager *mgr);
    void Reset();
    Effect *SpawnParticles(int32_t effectIdx, const ZunVec3 *pos, int32_t count, ZunColor color);
};

extern EffectManager g_EffectManager;
