#pragma once

#include "AnmVm.hpp"
#include "ZunResult.hpp"
#include <stdint.h>

struct EnemyBulletShooter;
struct EnemyLaserShooter;

enum BulletAimMode
{
    FAN_AIMED,
    FAN,
    CIRCLE_AIMED,
    CIRCLE,
    OFFSET_CIRCLE_AIMED,
    OFFSET_CIRCLE,
    RANDOM_ANGLE,
    RANDOM_SPEED,
    RANDOM,
};

struct BulletTypeSprites
{
    AnmVm spriteBullet;
    AnmVm spriteSpawnEffectFast;
    AnmVm spriteSpawnEffectNormal;
    AnmVm spriteSpawnEffectSlow;
    AnmVm spriteSpawnEffectDonut;

    ZunVec3 grazeSize;
    uint8_t unk_55c;
    uint8_t bulletHeight;
};

struct Bullet
{
    BulletTypeSprites sprites;
    ZunVec3 pos;
    ZunVec3 velocity;
    ZunVec3 ex4Acceleration;
    float speed;
    float ex5Float0;
    float dirChangeSpeed;
    float angle;
    float ex5Float1;
    float dirChangeRotation;
    ZunTimer timer;
    int32_t ex5Int0;
    int32_t dirChangeInterval;
    int32_t dirChangeNumTimes;
    int32_t dirChangeMaxTimes;
    uint16_t exFlags;
    int16_t spriteOffset;
    uint16_t unk_5bc;
    uint16_t state;
    uint16_t unk_5c0;
    uint8_t unk_5c2;
    uint8_t isGrazed;
};

struct Laser
{
    AnmVm vm0;
    AnmVm vm1;
    ZunVec3 pos;
    float angle;
    float startOffset;
    float endOffset;
    float startLength;
    float width;
    float speed;
    int32_t startTime;
    int32_t grazeDelay;
    int32_t duration;
    int32_t endTime;
    int32_t grazeInterval;
    int32_t inUse;
    ZunTimer timer;
    uint16_t flags;
    int16_t color;
    uint8_t state;
};

struct BulletManager
{
    BulletManager();
    static ZunResult RegisterChain(const char *bulletAnmPath);
    static void CutChain();
    static ZunResult AddedCallback(BulletManager *mgr);
    static ZunResult DeletedCallback(BulletManager *mgr);
    static ChainCallbackResult OnUpdate(BulletManager *mgr);
    static ChainCallbackResult OnDraw(BulletManager *mgr);

    static void DrawBulletNoHwVertex(Bullet *bullet);
    static void DrawBullet(Bullet *bullet);

    void RemoveAllBullets(bool turnIntoItem);
    void InitializeToZero();

    void TurnAllBulletsIntoPoints();

    int32_t DespawnBullets(int32_t maxBonusScore, bool awardPoints);
    ZunResult SpawnBulletPattern(const EnemyBulletShooter *bulletProps);
    Laser *SpawnLaserPattern(const EnemyLaserShooter *bulletProps);
    uint32_t SpawnSingleBullet(const EnemyBulletShooter *bulletProps, int32_t bulletIdx1, int32_t bulletIdx2, float angle);
    BulletTypeSprites bulletTypeTemplates[16];
    Bullet bullets[640];
    Laser lasers[64];
    int32_t nextBulletIndex;
    int32_t bulletCount;
    ZunTimer time;
    const char *bulletAnmPath;
};

extern const uint32_t *g_EffectsColor;
extern BulletManager g_BulletManager;
