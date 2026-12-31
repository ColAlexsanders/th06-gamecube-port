#pragma once

#include "ZunColor.hpp"
#include "ZunMath.hpp"
#include "ZunResult.hpp"
#include "ZunTimer.hpp"
#include <stdint.h>
#include <cstring>

struct AnmLoadedSprite
{
    int32_t sourceFileIndex;
    ZunVec2 startPixelInclusive;
    ZunVec2 endPixelInclusive;
    float textureHeight;
    float textureWidth;
    ZunVec2 uvStart;
    ZunVec2 uvEnd;
    float heightPx;
    float widthPx;
    int32_t spriteId;
};

#define AnmOpcode_Exit 0
#define AnmOpcode_SetActiveSprite 1
#define AnmOpcode_SetScale 2
#define AnmOpcode_SetAlpha 3
#define AnmOpcode_SetColor 4
#define AnmOpcode_Jump 5
#define AnmOpcode_Nop 6
#define AnmOpcode_FlipX 7
#define AnmOpcode_FlipY 8
#define AnmOpcode_SetRotation 9
#define AnmOpcode_SetAngleVel 10
#define AnmOpcode_SetScaleSpeed 11
#define AnmOpcode_Fade 12
#define AnmOpcode_SetBlendAdditive 13
#define AnmOpcode_SetBlendDefault 14
#define AnmOpcode_ExitHide 15
#define AnmOpcode_SetRandomSprite 16
#define AnmOpcode_SetPosition 17
#define AnmOpcode_PosTimeLinear 18
#define AnmOpcode_PosTimeDecel 19
#define AnmOpcode_PosTimeAccel 20
#define AnmOpcode_Stop 21
#define AnmOpcode_InterruptLabel 22
#define AnmOpcode_AnchorTopLeft 23
#define AnmOpcode_StopHide 24
#define AnmOpcode_UsePosOffset 25
#define AnmOpcode_SetAutoRotate 26
#define AnmOpcode_UVScrollX 27
#define AnmOpcode_UVScrollY 28
#define AnmOpcode_SetVisibility 29
#define AnmOpcode_ScaleTime 30
#define AnmOpcode_SetZWriteDisable 31

struct AnmRawInstr
{
    LE<int16_t> time;
    uint8_t opcode;
    uint8_t argsCount;
    uint32_t args[10];
};

enum AnmVmBlendMode
{
    AnmVmBlendMode_InvSrcAlpha,
    AnmVmBlendMode_One,
};

enum AnmVmColorOp
{
    AnmVmColorOp_Modulate,
    AnmVmColorOp_Add,
};

enum AnmVmAnchor
{
    AnmVmAnchor_Center,
    AnmVmAnchor_Left,
    AnmVmAnchor_Top,
    AnmVmAnchor_TopLeft,
};

struct AnmVmFlags
{
    uint32_t isVisible : 1;
    uint32_t flag1 : 1;
    uint32_t blendMode : 1;
    uint32_t colorOp : 1;
    uint32_t flag4 : 1;
    uint32_t usePosOffset : 1;
    uint32_t flip : 2;
    uint32_t anchor : 2;
    uint32_t posTime : 2;
    uint32_t zWriteDisable : 1;
    uint32_t isStopped : 1;
};

struct AnmVm
{
    void Initialize()
    {
        this->uvScrollPos.y = 0.0;
        this->uvScrollPos.x = 0.0;
        this->scaleInterpFinalX = 0.0;
        this->scaleInterpFinalY = 0.0;
        this->angleVel.z = 0.0;
        this->angleVel.y = 0.0;
        this->angleVel.x = 0.0;
        this->rotation.z = 0.0;
        this->rotation.y = 0.0;
        this->rotation.x = 0.0;
        this->scaleX = 1.0;
        this->scaleY = 1.0;
        this->scaleInterpEndTime = 0;
        this->alphaInterpEndTime = 0;
        this->color = TH06_COLOR_WHITE;
        this->matrix.Identity();
        std::memset(&this->flags, 0, sizeof(this->flags));
        this->flags.isVisible = 1;
        this->flags.flag1 = 1;
        this->autoRotate = 0;
        this->pendingInterrupt = 0;
        this->posInterpEndTime = 0;
        this->currentTimeInScript.Initialize();
    }

    AnmVm()
    {
        this->activeSpriteIndex = -1;
    }

    void SetInvisible()
    {
        this->flags.isVisible = 0;
    }

    ZunVec3 rotation;
    ZunVec3 angleVel;
    float scaleY;
    float scaleX;
    float scaleInterpFinalY;
    float scaleInterpFinalX;
    ZunVec2 uvScrollPos;
    ZunTimer currentTimeInScript;
    ZunMatrix matrix;
    ZunColor color;
    AnmVmFlags flags;

    int16_t alphaInterpEndTime;
    int16_t scaleInterpEndTime;
    int16_t autoRotate;
    int16_t pendingInterrupt;
    int16_t posInterpEndTime;
    // Two padding bytes
    ZunVec3 pos;
    float scaleInterpInitialY;
    float scaleInterpInitialX;
    ZunTimer scaleInterpTime;
    int16_t activeSpriteIndex;
    int16_t baseSpriteIndex;
    int16_t anmFileIndex;
    // Two padding bytes
    const AnmRawInstr *beginingOfScript;
    const AnmRawInstr *currentInstruction;
    const AnmLoadedSprite *sprite;
    ZunColor alphaInterpInitial;
    ZunColor alphaInterpFinal;
    ZunVec3 posInterpInitial;
    ZunVec3 posInterpFinal;
    ZunVec3 posOffset;
    ZunTimer posInterpTime;
    int32_t timeOfLastSpriteSet;
    ZunTimer alphaInterpTime;
    uint8_t fontWidth;
    uint8_t fontHeight;
    // Two final padding bytes
};
