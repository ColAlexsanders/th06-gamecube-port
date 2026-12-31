#pragma once

// #include <Windows.h>
// #include <d3d8types.h>
// #include <string.h>

#include "Chain.hpp"
#include "ZunColor.hpp"
#include "ZunResult.hpp"
#include "ZunTimer.hpp"
#include <stdint.h>

struct ZunRect
{
    float left;
    float top;
    float right;
    float bottom;
};

enum ScreenEffects
{
    SCREEN_EFFECT_FADE_IN,
    SCREEN_EFFECT_SHAKE,
    SCREEN_EFFECT_FADE_OUT,
};

struct ScreenEffect
{
    // In fade effects, effectParam1 is an RGB color to fade to
    // In shake effects, effectParam1 controls the "base" view offset, and effectParam2 controls the shakiness
    // multiplier over time
    static ScreenEffect *RegisterChain(int32_t effect, uint32_t ticks, uint32_t effectParam1, uint32_t effectParam2,
                                       uint32_t unusedEffectParam);

    static ZunResult AddedCallback(ScreenEffect *effect);
    static ZunResult DeletedCallback(ScreenEffect *effect);

    static ChainCallbackResult DrawFadeIn(ScreenEffect *effect);
    static ChainCallbackResult CalcFadeIn(ScreenEffect *effect);
    static ChainCallbackResult ShakeScreen(ScreenEffect *effect);
    static ChainCallbackResult DrawFadeOut(ScreenEffect *effect);
    static ChainCallbackResult CalcFadeOut(ScreenEffect *effect);

    static void DrawSquare(const ZunRect *rect, ZunColor rectColor);
    static void Clear(ZunColor color);
    static void SetViewport(ZunColor color);

    ScreenEffects usedEffect;
    ChainElem *calcChainElement;
    ChainElem *drawChainElement;
    uint32_t unused;
    int32_t fadeAlpha;
    int32_t effectLength;
    int32_t genericParam;   // effectParam1
    int32_t shakinessParam; // effectParam2
    int32_t unusedParam;
    ZunTimer timer;
};
