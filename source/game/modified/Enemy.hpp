#pragma once

#include "AnmVm.hpp"
#include "BulletManager.hpp"
#include "EclManager.hpp"
#include "Effect.hpp"
#include "ItemManager.hpp"
#include "SoundPlayer.hpp"
#include "ZunMath.hpp"
#include "ZunResult.hpp"
#include "ZunTimer.hpp"
#include <stdint.h>
// #include <Windows.h>
// #include <d3d8.h>
// #include <d3dx8math.h>
#include <cstring>

struct Enemy;

struct EnemyBulletShooter
{
    EnemyBulletShooter()
    {
        memset(this, 0, sizeof(EnemyBulletShooter));
    }
    int16_t sprite;
    int16_t spriteOffset;
    ZunVec3 position;
    float angle1;
    float angle2;
    float speed1;
    float speed2;
    float exFloats[4];
    int32_t exInts[4];
    int32_t unk_40;
    int16_t count1;
    int16_t count2;
    uint16_t aimMode;
    uint16_t unk_4a;
    uint32_t flags;
    SoundIdx sfx;
};

struct EnemyLaserShooter
{
    EnemyLaserShooter()
    {
        memset(this, 0, sizeof(EnemyLaserShooter));
    }
    int16_t sprite;
    int16_t spriteOffset;
    ZunVec3 position;
    float angle;
    uint32_t unk_14;
    float speed;
    uint32_t unk_1c;
    float startOffset;
    float endOffset;
    float startLength;
    float width;
    int32_t startTime;
    int32_t duration;
    int32_t stopTime;
    int32_t grazeDelay;
    int32_t grazeDistance;
    uint32_t unk_44;
    uint16_t type;
    uint32_t flags;
    uint32_t unk_50;
};

struct EnemyEclContext
{
    EclRawInstr *currentInstr;
    ZunTimer time;
    void (*funcSetFunc)(Enemy *, EclRawInstr *);
    int32_t var0;
    int32_t var1;
    int32_t var2;
    int32_t var3;
    float float0;
    float float1;
    float float2;
    float float3;
    int32_t var4;
    int32_t var5;
    int32_t var6;
    int32_t var7;
    int32_t compareRegister;
    uint16_t subId;
};

struct EnemyFlags
{
    // First byte
    uint8_t unk1 : 2;
    uint8_t unk2 : 3;
    uint8_t unk3 : 1;
    uint8_t unk4 : 1;
    uint8_t active : 1;

    // Second byte
    uint8_t unk6 : 1;
    uint8_t unk7 : 1;
    uint8_t unk8 : 1;
    uint8_t isBoss : 1;
    uint8_t unk10 : 1;
    uint8_t unk11 : 3;

    // Third byte
    bool shouldClampPos : 1;
    uint8_t unk13 : 1;
    uint8_t unk14 : 1;
    uint8_t unk15 : 1;
    uint8_t unk16 : 1;

    // Rest is padding.
};

enum EclValueType
{
    ECL_VALUE_TYPE_INT,
    ECL_VALUE_TYPE_FLOAT,
    ECL_VALUE_TYPE_READONLY,
    ECL_VALUE_TYPE_UNDEFINED,
};

struct Enemy
{
    Enemy()
    {
    }

    void Move();
    void ClampPos();
    bool HandleLifeCallback();
    bool HandleTimerCallback();
    void Despawn();

    static void ResetEffectArray(Enemy *enemy);
    static void UpdateEffects(Enemy *enemy);

    float LifePercent() const
    {
        return (float)this->life / (float)this->maxLife;
    }

    ZunVec3 HitboxDimensions(float shrinkFactor) const
    {
        return this->hitboxDimensions * (1.0f / shrinkFactor);
    }

    bool HasBossTimerFinished() const
    {
        return this->bossTimer.current >= this->timerCallbackThreshold;
    }

    static int32_t BulletRankAmountInner(int32_t low, int32_t high, int32_t scaleFactor)
    {
        return scaleFactor * (high - low) / 32 + low;
    }

    int32_t BulletRankAmount1(int32_t scaleFactor) const
    {
        return Enemy::BulletRankAmountInner(this->bulletRankAmount1Low, this->bulletRankAmount1High, scaleFactor);
    }

    int32_t BulletRankAmount2(int32_t scaleFactor) const
    {
        return Enemy::BulletRankAmountInner(this->bulletRankAmount2Low, this->bulletRankAmount2High, scaleFactor);
    }

    static float BulletRankSpeedInner(float low, float high, float scaleFactor)
    {
        return scaleFactor * (high - low) / 32 + low;
    }

    float BulletRankSpeed(float scaleFactor) const
    {
        return Enemy::BulletRankSpeedInner(this->bulletRankSpeedLow, this->bulletRankSpeedHigh, scaleFactor);
    }

    static int32_t ShootIntervalInner(int32_t low, int32_t high, int32_t scaleFactor)
    {
        return scaleFactor * (high - low) / 32 + low;
    }

    int32_t ShootInterval(int32_t scaleFactor) const
    {
        return Enemy::ShootIntervalInner(this->shootInterval / 5, -this->shootInterval / 5, scaleFactor);
    }

    AnmVm primaryVm;
    AnmVm vms[8];
    EnemyEclContext currentContext;
    EnemyEclContext savedContextStack[8];
    int32_t stackDepth;
    int32_t unk_c40;
    int32_t deathCallbackSub;
    int32_t interrupts[8];
    int32_t runInterrupt;
    ZunVec3 position;
    ZunVec3 hitboxDimensions;
    ZunVec3 axisSpeed;
    float angle;
    float angularVelocity;
    float speed;
    float acceleration;
    ZunVec3 shootOffset;
    ZunVec3 moveInterp;
    ZunVec3 moveInterpStartPos;
    ZunTimer moveInterpTimer;
    int32_t moveInterpStartTime;
    float bulletRankSpeedLow;
    float bulletRankSpeedHigh;
    int16_t bulletRankAmount1Low;
    int16_t bulletRankAmount1High;
    int16_t bulletRankAmount2Low;
    int16_t bulletRankAmount2High;
    int32_t life;
    int32_t maxLife;
    int32_t score;
    ZunTimer bossTimer;
    ZunColor color;
    EnemyBulletShooter bulletProps;
    int32_t shootInterval;
    ZunTimer shootIntervalTimer;
    EnemyLaserShooter laserProps;
    Laser *lasers[32]; // This looks like a structure
    int32_t laserStore;
    uint8_t deathAnm1;
    uint8_t deathAnm2;
    uint8_t deathAnm3;
    int8_t itemDrop;
    uint8_t bossId;
    uint8_t unk_e41;
    ZunTimer exInsFunc10Timer;
    EnemyFlags flags;
    uint8_t anmExFlags;
    int16_t anmExDefaults;
    int16_t anmExFarLeft;
    int16_t anmExFarRight;
    int16_t anmExLeft;
    int16_t anmExRight;
    ZunVec2 lowerMoveLimit;
    ZunVec2 upperMoveLimit;
    Effect *effectArray[12];
    uint32_t effectIdx;
    float effectDistance;
    int32_t lifeCallbackThreshold;
    int32_t lifeCallbackSub;
    int32_t timerCallbackThreshold;
    int32_t timerCallbackSub;
    float exInsFunc6Angle;
    ZunTimer exInsFunc6Timer;
};
