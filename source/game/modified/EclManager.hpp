#pragma once

#include "ItemManager.hpp"
#include "SoundPlayer.hpp"
#include "ZunColor.hpp"
#include "ZunEndian.hpp"
#include "ZunMath.hpp"
#include "ZunResult.hpp"
#include <stdint.h>
// #include <Windows.h>
// #include <d3dx8math.h>

// Forward declaration to avoid include loop.
struct Enemy;
struct EnemyEclContext;
struct EnemyManager;

enum EclVarId : int32_t
{
    ECL_VAR_I32_0 = -10001,
    ECL_VAR_I32_1 = -10002,
    ECL_VAR_I32_2 = -10003,
    ECL_VAR_I32_3 = -10004,
    ECL_VAR_F32_0 = -10005,
    ECL_VAR_F32_1 = -10006,
    ECL_VAR_F32_2 = -10007,
    ECL_VAR_F32_3 = -10008,
    ECL_VAR_I32_4 = -10009,
    ECL_VAR_I32_5 = -10010,
    ECL_VAR_I32_6 = -10011,
    ECL_VAR_I32_7 = -10012,
    ECL_VAR_DIFFICULTY = -10013,
    ECL_VAR_RANK = -10014,
    ECL_VAR_ENEMY_POS_X = -10015,
    ECL_VAR_ENEMY_POS_Y = -10016,
    ECL_VAR_ENEMY_POS_Z = -10017,
    ECL_VAR_PLAYER_POS_X = -10018,
    ECL_VAR_PLAYER_POS_Y = -10019,
    ECL_VAR_PLAYER_POS_Z = -10020,
    ECL_VAR_PLAYER_ANGLE = -10021,
    ECL_VAR_ENEMY_TIMER = -10022,
    ECL_VAR_PLAYER_DISTANCE = -10023,
    ECL_VAR_ENEMY_LIFE = -10024,
    ECL_VAR_PLAYER_SHOT = -10025,
};

struct EclTimelineInstrArgs
{
    LE<uint32_t> uintVar1;
    LE<uint32_t> uintVar2;
    LE<uint32_t> uintVar3;
    LE<uint16_t> ushortVar1;
    LE<uint16_t> ushortVar2;
    LE<uint32_t> uintVar4;

    const ZunVec3Raw *Var1AsVec() const
    {
        return (const ZunVec3Raw *)&this->uintVar1;
    }
};

struct EclTimelineInstr
{
    LE<int16_t> time;
    LE<int16_t> arg0;
    LE<int16_t> opCode;
    LE<int16_t> size;
    EclTimelineInstrArgs args;
};

union EclRawInstrArg {
    struct
    {
        int8_t a;
        int8_t b;
        int8_t c;
        int8_t d;
    } by;
    struct
    {
        LE<int16_t> lo;
        LE<int16_t> hi;
    } sh;
    LE<float> f32Param;
    LE<int32_t> i32Param;
    LE<EclVarId> id;
};

struct EclRawInstrAluArgs
{
    LE<EclVarId> res;
    EclRawInstrArg arg1;
    EclRawInstrArg arg2;
    EclRawInstrArg arg3;
    EclRawInstrArg arg4;
};

struct EclRawInstrJumpArgs
{
    LE<int32_t> time;
    LE<int32_t> offset;
    LE<EclVarId> var;
};

struct EclRawInstrCallArgs
{
    LE<int32_t> eclSub;
    LE<int32_t> var0;
    LE<float> float0;
    LE<EclVarId> cmpLhs;
    LE<int32_t> cmpRhs;
};

struct EclRawInstrCmpArgs
{
    EclRawInstrArg lhs;
    EclRawInstrArg rhs;
};

struct EclRawInstrMoveArgs
{
    ZunVec3Raw pos;
};

struct EclRawInstrAnmSetMainArgs
{
    LE<int32_t> scriptIdx;
};

struct EclRawInstrAnmSetSlotArgs
{
    LE<int32_t> vmIdx;
    LE<int32_t> scriptIdx;
};

struct EclRawInstrAnmSetDeathArgs
{
    int8_t deathAnm1;
    int8_t deathAnm2;
    int8_t deathAnm3;
};

struct EclRawInstrBulletArgs
{
    LE<int16_t> sprite;
    LE<int16_t> color;
    LE<EclVarId> count1;
    LE<EclVarId> count2;
    LE<float> speed1;
    LE<float> speed2;
    LE<float> angle1;
    LE<float> angle2;
    LE<int32_t> flags;
};

struct EclRawInstrLaserArgs
{
    LE<int16_t> sprite;
    LE<int16_t> color;
    LE<float> angle;
    LE<float> speed;
    LE<float> startOffset;
    LE<float> endOffset;
    LE<float> startLength;
    LE<float> width;
    LE<int32_t> startTime;
    LE<int32_t> duration;
    LE<int32_t> stopTime;
    LE<int32_t> grazeDelay;
    LE<int32_t> grazeDistance;
    LE<int32_t> flags;
};

struct EclRawInstrLaserOpArgs
{
    LE<int32_t> laserIdx;
    ZunVec3Raw arg1;
};

struct EclRawInstrBulletEffectsArgs
{
    LE<EclVarId> ivar1;
    LE<EclVarId> ivar2;
    LE<EclVarId> ivar3;
    LE<EclVarId> ivar4;
    LE<float> fvar1;
    LE<float> fvar2;
    LE<float> fvar3;
    LE<float> fvar4;
};

struct EclRawInstrSetInt
{
    LE<int32_t> i32Param;
};

struct EclRawInstrSpellcardEffectArgs
{
    LE<int32_t> effectColorId;
    ZunVec3Raw pos;
    LE<float> effectDistance;
};

struct EclRawInstrMoveBoundSetArgs
{
    ZunVec2Raw lowerMoveLimit;
    ZunVec2Raw upperMoveLimit;
};

struct EclRawInstrAnmSetPosesArgs
{
    LE<int16_t> anmExDefault;
    LE<int16_t> anmExFarLeft;
    LE<int16_t> anmExFarRight;
    LE<int16_t> anmExLeft;
    LE<int16_t> anmExRight;
};

struct EclRawInstrSetInterruptArgs
{
    LE<int32_t> interruptSub;
    LE<int32_t> interruptId;
};

struct EclRawInstrSpellcardStartArgs
{
    LE<int16_t> spellcardSprite;
    LE<int16_t> spellcardId;
    char spellcardName[1];
};

struct EclRawInstrEffectParticleArgs
{
    LE<int32_t> effectId;
    LE<int32_t> numParticles;
    LE<ZunColor> particleColor;
};

struct EclRawInstrTimeSetArgs
{
    LE<EclVarId> timeToSet;
};

struct EclRawInstrDropItemArgs
{
    LE<ItemType> itemId;
};

struct EclRawInstrEnemyCreateArgs
{
    LE<int32_t> subId;
    ZunVec3Raw pos;
    LE<int16_t> life;
    LE<int16_t> itemDrop;
    LE<int32_t> score;
};

struct EclRawInstrAnmInterruptSlotArgs
{
    LE<int32_t> vmId;
    LE<int32_t> interruptId;
};

struct EclRawInstrBulletSoundArgs
{
    LE<SoundIdx> bulletSfx;
};

struct EclRawInstrBulletRankInfluenceArgs
{
    LE<float> bulletRankSpeedLow;
    LE<float> bulletRankSpeedHigh;
    LE<int32_t> bulletRankAmount1Low;
    LE<int32_t> bulletRankAmount1High;
    LE<int32_t> bulletRankAmount2Low;
    LE<int32_t> bulletRankAmount2High;
};

struct EclRawInstrExInstrArgs
{
    LE<uint32_t> exInstrIndex;
    union {
        LE<int32_t> i32Param;
        uint8_t u8Param;
    };
};

union EclRawInstrArgs {
    EclRawInstrAluArgs alu;
    EclRawInstrCmpArgs cmp;
    EclRawInstrJumpArgs jump;
    EclRawInstrCallArgs call;
    EclRawInstrAnmSetMainArgs anmSetMain;
    EclRawInstrAnmSetPosesArgs anmSetPoses;
    EclRawInstrAnmSetSlotArgs anmSetSlot;
    EclRawInstrAnmSetDeathArgs anmSetDeath;
    EclRawInstrMoveArgs move;
    EclRawInstrBulletArgs bullet;
    EclRawInstrLaserArgs laser;
    EclRawInstrLaserOpArgs laserOp;
    EclRawInstrBulletEffectsArgs bulletEffects;
    EclRawInstrSpellcardEffectArgs spellcardEffect;
    EclRawInstrMoveBoundSetArgs moveBoundSet;
    EclRawInstrSetInterruptArgs setInterrupt;
    EclRawInstrSpellcardStartArgs spellcardStart;
    EclRawInstrEffectParticleArgs effectParticle;
    EclRawInstrTimeSetArgs timeSet;
    EclRawInstrDropItemArgs dropItem;
    EclRawInstrEnemyCreateArgs enemyCreate;
    EclRawInstrAnmInterruptSlotArgs anmInterruptSlot;
    EclRawInstrBulletSoundArgs bulletSound;
    EclRawInstrBulletRankInfluenceArgs bulletRankInfluence;
    EclRawInstrExInstrArgs exInstr;
    LE<int32_t> setInt;

    int32_t GetBossLifeCount() const
    {
        return this->setInt;
    }
};

struct EclRawInstr
{
    LE<int32_t> time;
    LE<int16_t> opCode;
    LE<int16_t> offsetToNext;
    uint8_t unk_8;
    // Bitfield where each bit tells us whether we should skip this instruction
    // on that difficulty (1) or run it (0).
    uint8_t skipForDifficulty;
    uint8_t unk_a;
    uint8_t unk_b;
    EclRawInstrArgs args;
};

struct EclRawHeader
{
    LE<int16_t> subCount;
    LE<int16_t> mainCount;
    LE<uint32_t> timelineOffsets[3];
    LE<uint32_t> subOffsets[0];
};

enum EclRawInstrOpcode
{
    ECL_OPCODE_NOP,
    ECL_OPCODE_UNIMP,
    ECL_OPCODE_JUMP,
    ECL_OPCODE_JUMPDEC,
    ECL_OPCODE_SETINT,
    ECL_OPCODE_SETFLOAT,
    ECL_OPCODE_SETINTRAND,
    ECL_OPCODE_SETINTRANDMIN,
    ECL_OPCODE_SETFLOATRAND,
    ECL_OPCODE_SETFLOATRANDMIN,
    ECL_OPCODE_SETVARSELFX,
    ECL_OPCODE_SETVARSELFY,
    ECL_OPCODE_SETVARSELFZ,
    ECL_OPCODE_MATHINTADD,
    ECL_OPCODE_MATHINTSUB,
    ECL_OPCODE_MATHINTMUL,
    ECL_OPCODE_MATHINTDIV,
    ECL_OPCODE_MATHINTMOD,
    ECL_OPCODE_MATHINC,
    ECL_OPCODE_MATHDEC,
    ECL_OPCODE_MATHFLOATADD,
    ECL_OPCODE_MATHFLOATSUB,
    ECL_OPCODE_MATHFLOATMUL,
    ECL_OPCODE_MATHFLOATDIV,
    ECL_OPCODE_MATHFLOATMOD,
    ECL_OPCODE_MATHATAN2,
    ECL_OPCODE_MATHNORMANGLE,
    ECL_OPCODE_CMPINT,
    ECL_OPCODE_CMPFLOAT,
    ECL_OPCODE_JUMPLSS,
    ECL_OPCODE_JUMPLEQ,
    ECL_OPCODE_JUMPEQU,
    ECL_OPCODE_JUMPGRE,
    ECL_OPCODE_JUMPGEQ,
    ECL_OPCODE_JUMPNEQ,
    ECL_OPCODE_CALL,
    ECL_OPCODE_RET,
    ECL_OPCODE_CALLLSS,
    ECL_OPCODE_CALLLEQ,
    ECL_OPCODE_CALLEQU,
    ECL_OPCODE_CALLGRE,
    ECL_OPCODE_CALLGEQ,
    ECL_OPCODE_CALLNEQ,
    ECL_OPCODE_MOVEPOSITION,
    ECL_OPCODE_MOVEAXISVELOCITY,
    ECL_OPCODE_MOVEVELOCITY,
    ECL_OPCODE_MOVEANGULARVELOCITY,
    ECL_OPCODE_MOVESPEED,
    ECL_OPCODE_MOVEACCELERATION,
    ECL_OPCODE_MOVERAND,
    ECL_OPCODE_MOVERANDINBOUND,
    ECL_OPCODE_MOVEATPLAYER,
    ECL_OPCODE_MOVEDIRTIMEDECELERATE, // 0x34 / 52
    ECL_OPCODE_MOVEDIRTIMEDECELERATEFAST,
    ECL_OPCODE_MOVEDIRTIMEACCELERATE,
    ECL_OPCODE_MOVEDIRTIMEACCELERATEFAST,
    ECL_OPCODE_MOVEPOSITIONTIMELINEAR,
    ECL_OPCODE_MOVEPOSITIONTIMEDECELERATE,
    ECL_OPCODE_MOVEPOSITIONTIMEDECELERATEFAST,
    ECL_OPCODE_MOVEPOSITIONTIMEACCELERATE,
    ECL_OPCODE_MOVEPOSITIONTIMEACCELERATEFAST,
    ECL_OPCODE_MOVETIMEDECELERATE,
    ECL_OPCODE_MOVETIMEDECELERATEFAST,
    ECL_OPCODE_MOVETIMEACCELERATE,
    ECL_OPCODE_MOVETIMEACCELERATEFAST,
    ECL_OPCODE_MOVEBOUNDSSET,
    ECL_OPCODE_MOVEBOUNDSDISABLE,
    ECL_OPCODE_BULLETFANAIMED,          // 0x43 / 67
    ECL_OPCODE_BULLETFAN,               // 0x44 / 68
    ECL_OPCODE_BULLETCIRCLEAIMED,       // 0x45 / 69
    ECL_OPCODE_BULLETCIRCLE,            // 0x46 / 70
    ECL_OPCODE_BULLETOFFSETCIRCLEAIMED, // 0x47 / 71
    ECL_OPCODE_BULLETOFFSETCIRCLE,      // 0x48 / 72
    ECL_OPCODE_BULLETRANDOMANGLE,       // 0x49 / 73
    ECL_OPCODE_BULLETRANDOMSPEED,       // 0x4a / 74
    ECL_OPCODE_BULLETRANDOM,            // 0x4b / 75
    ECL_OPCODE_SHOOTINTERVAL,           // 0x4c / 76
    ECL_OPCODE_SHOOTINTERVALDELAYED,    // 0x4d / 77
    ECL_OPCODE_SHOOTDISABLED,           // 0x4e / 78
    ECL_OPCODE_SHOOTENABLED,            // 0x4f / 79
    ECL_OPCODE_SHOOTNOW,                // 0x50 / 80
    ECL_OPCODE_SHOOTOFFSET,             // 0x51 / 81
    ECL_OPCODE_BULLETEFFECTS,           // 0x52 / 82
    ECL_OPCODE_BULLETCANCEL,
    ECL_OPCODE_BULLETSOUND,
    ECL_OPCODE_LASERCREATE,           // 0x55 / 85
    ECL_OPCODE_LASERCREATEAIMED,      // 0x56 / 86
    ECL_OPCODE_LASERINDEX,            // 0x57 / 87
    ECL_OPCODE_LASERROTATE,           // 0x58 / 88
    ECL_OPCODE_LASERROTATEFROMPLAYER, // 0x59 / 89
    ECL_OPCODE_LASEROFFSET,           // 0x5a / 90
    ECL_OPCODE_LASERTEST,             // 0x5b / 91
    ECL_OPCODE_LASERCANCEL,           // 0x5c / 92
    ECL_OPCODE_SPELLCARDSTART,        // 0x5d / 93
    ECL_OPCODE_SPELLCARDEND,          // 0x5e / 94
    ECL_OPCODE_ENEMYCREATE,
    ECL_OPCODE_ENEMYKILLALL,
    ECL_OPCODE_ANMSETMAIN,             // 0x61 / 97
    ECL_OPCODE_ANMSETPOSES,            // 0x62 / 98
    ECL_OPCODE_ANMSETSLOT,             // 0x63 / 99
    ECL_OPCODE_ANMSETDEATH,            // 0x64 / 100
    ECL_OPCODE_BOSSSET,                // 0x65 / 101
    ECL_OPCODE_SPELLCARDEFFECT,        // 0x66 / 102
    ECL_OPCODE_ENEMYSETHITBOX,         // 0x67 / 103
    ECL_OPCODE_ENEMYFLAGCOLLISION,     // 0x68 / 104
    ECL_OPCODE_ENEMYFLAGCANTAKEDAMAGE, // 0x69 / 105
    ECL_OPCODE_EFFECTSOUND,            // 0x6a / 106
    ECL_OPCODE_ENEMYFLAGDEATH,         // 0x6b / 107
    ECL_OPCODE_DEATHCALLBACKSUB,       // 0x6c / 108
    ECL_OPCODE_ENEMYINTERRUPTSET,      // 0x6d / 109
    ECL_OPCODE_ENEMYINTERRUPT,         // 0x6e / 110
    ECL_OPCODE_ENEMYLIFESET,           // 0x6f / 111
    ECL_OPCODE_BOSSTIMERSET,           // 0x70 / 112
    ECL_OPCODE_LIFECALLBACKTHRESHOLD,
    ECL_OPCODE_LIFECALLBACKSUB,
    ECL_OPCODE_TIMERCALLBACKTHRESHOLD,
    ECL_OPCODE_TIMERCALLBACKSUB,
    ECL_OPCODE_ENEMYFLAGINTERACTABLE,
    ECL_OPCODE_EFFECTPARTICLE,
    ECL_OPCODE_DROPITEMS,
    ECL_OPCODE_ANMFLAGROTATION,
    ECL_OPCODE_EXINSCALL,
    ECL_OPCODE_EXINSREPEAT,
    ECL_OPCODE_TIMESET,
    ECL_OPCODE_DROPITEMID,
    ECL_OPCODE_STDUNPAUSE,
    ECL_OPCODE_BOSSSETLIFECOUNT,
    ECL_OPCODE_DEBUGWATCH,
    ECL_OPCODE_ANMINTERRUPTMAIN,
    ECL_OPCODE_ANMINTERRUPTSLOT,
    ECL_OPCODE_ENEMYFLAGDISABLECALLSTACK,
    ECL_OPCODE_BULLETRANKINFLUENCE,
    ECL_OPCODE_ENEMYFLAGINVISIBLE,
    ECL_OPCODE_BOSSTIMERCLEAR,
    ECL_OPCODE_LASERCLEARALL,
    ECL_OPCODE_SPELLCARDFLAGTIMEOUT,
};

struct EclManager
{
    ZunResult Load(const char *ecl);
    void Unload();
    ZunResult RunEcl(Enemy *enemy);
    ZunResult CallEclSub(EnemyEclContext *enemyEcl, int16_t subId) const;

    const EclRawHeader *eclFile;
    const EclTimelineInstr *timelinePtrs[3];
    EclRawInstr **subTable;
    const EclTimelineInstr *timeline;
};

extern EclManager g_EclManager;
