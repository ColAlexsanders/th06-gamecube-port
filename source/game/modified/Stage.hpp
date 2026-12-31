#pragma once

#include "AnmVm.hpp"
#include "Chain.hpp"
#include "ZunTimer.hpp"
#include <stdint.h>
// #include "zwave.hpp"
// #include <d3d8.h>
// #include <d3dx8math.h>

struct RawStageHeader
{
    LE<int16_t> nbObjects;
    LE<int16_t> nbFaces;
    LE<int32_t> facesOffset;
    LE<int32_t> scriptOffset;
    LE<int32_t> unk_c;
    char stageName[128];
    char songNames[4][128];
    char songPaths[4][128];
};

struct RawStageQuadBasic
{
    LE<int16_t> type;
    LE<int16_t> byteSize;
    LE<int16_t> anmScript;
    LE<int16_t> vmIdx;
    ZunVec3Raw position;
    ZunVec2Raw size;
};

struct RawStageObject
{
    LE<int16_t> id;
    int8_t zLevel;
    int8_t flags;
    ZunVec3Raw position;
    ZunVec3Raw size;
    RawStageQuadBasic firstQuad;
};

struct RawStageObjectInstance
{
    LE<int16_t> id;
    LE<int16_t> unk2;
    ZunVec3Raw position;
};

struct RawStageInstr
{
    LE<int32_t> frame;
    LE<int16_t> opcode;
    LE<int16_t> size;
    int32_t args[3];
};

struct StageCameraSky
{
    float nearPlane;
    float farPlane;
    ZunColor color;
};

enum SpellcardState
{
    NOT_RUNNING,
    RUNNING,
    RAN_FOR_60_FRAMES
};

struct StageFile
{
    const char *anmFile;
    const char *stdFile;
};

enum StageOpcode
{
    STDOP_CAMERA_POSITION_KEY,
    STDOP_FOG,
    STDOP_CAMERA_FACING,
    STDOP_CAMERA_FACING_INTERP_LINEAR,
    STDOP_FOG_INTERP,
    STDOP_PAUSE,
};

struct Stage
{
    Stage();
    static ZunResult RegisterChain(uint32_t stage);
    static void CutChain();
    static ChainCallbackResult OnUpdate(Stage *stage);
    static ChainCallbackResult OnDrawHighPrio(Stage *stage);
    static ChainCallbackResult OnDrawLowPrio(Stage *stage);
    static ZunResult AddedCallback(Stage *stage);
    static ZunResult DeletedCallback(Stage *stage);

    ZunResult LoadStageData(const char *anmpath, const char *stdpath);
    ZunResult UpdateObjects();
    ZunResult RenderObjects(int32_t zLevel);

    AnmVm *quadVms;
    const RawStageHeader *stdData;
    int32_t quadCount;
    int32_t objectsCount;
    RawStageObject **objects;
    const RawStageObjectInstance *objectInstances;
    const RawStageInstr *beginningOfScript;
    ZunTimer scriptTime;
    int32_t instructionIndex;
    ZunTimer timer;
    uint32_t stage;
    ZunVec3 position;
    StageCameraSky skyFog;
    StageCameraSky skyFogInterpInitial;
    StageCameraSky skyFogInterpFinal;
    int32_t skyFogInterpDuration;
    ZunTimer skyFogInterpTimer;
    int8_t skyFogNeedsSetup;
    SpellcardState spellcardState;
    int32_t ticksSinceSpellcardStarted;
    AnmVm spellcardBackground;
    AnmVm unk2;
    uint8_t unpauseFlag;
    ZunVec3 facingDirInterpInitial;
    ZunVec3 facingDirInterpFinal;
    int32_t facingDirInterpDuration;
    ZunTimer facingDirInterpTimer;
    ZunVec3 positionInterpFinal;
    int32_t positionInterpEndTime;
    ZunVec3 positionInterpInitial;
    int32_t positionInterpStartTime;
};

extern Stage g_Stage;
