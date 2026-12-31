#pragma once

#include "AnmManager.hpp"
#include "AnmVm.hpp"
#include "BulletManager.hpp"
#include "Chain.hpp"
#include "GameManager.hpp"
#include "ZunMath.hpp"
#include "ZunResult.hpp"
#include <stdint.h>

struct Player;

enum PlayerDirection
{
    MOVEMENT_NONE,
    MOVEMENT_UP,
    MOVEMENT_DOWN,
    MOVEMENT_LEFT,
    MOVEMENT_RIGHT,
    MOVEMENT_UP_LEFT,
    MOVEMENT_UP_RIGHT,
    MOVEMENT_DOWN_LEFT,
    MOVEMENT_DOWN_RIGHT
};

enum Character
{
    CHARA_REIMU,
    CHARA_MARISA,
};

enum ShotType
{
    SHOT_TYPE_A,
    SHOT_TYPE_B,
};

enum BulletType
{
    BULLET_TYPE_0,
    BULLET_TYPE_1,
    BULLET_TYPE_2,
    BULLET_TYPE_LASER
};

enum PlayerState
{
    PLAYER_STATE_ALIVE,
    PLAYER_STATE_SPAWNING,
    PLAYER_STATE_DEAD,
    PLAYER_STATE_INVULNERABLE,
};

enum OrbState
{
    ORB_HIDDEN,
    ORB_UNFOCUSED,
    ORB_FOCUSING,
    ORB_FOCUSED,
    ORB_UNFOCUSING,
};

enum BulletState
{
    BULLET_STATE_UNUSED,
    BULLET_STATE_FIRED,
    BULLET_STATE_COLLIDED,
};
struct PlayerRect
{
    float posX;
    float posY;
    float sizeX;
    float sizeY;
};

struct PlayerBullet
{
    AnmVm sprite;
    ZunVec3 position;
    ZunVec3 size;
    ZunVec2 velocity;
    float sidewaysMotion;
    ZunVec3 unk_134;
    ZunTimer unk_140;
    int16_t damage;
    int16_t bulletState;
    int16_t bulletType;
    int16_t unk_152;
    int16_t spawnPositionIdx;

    void MoveHorizontal(float *position)
    {
        *position += this->velocity.x * g_Supervisor.effectiveFramerateMultiplier;
        this->sprite.pos.x = *position;
    }

    void MoveVertical(float *position)
    {
        *position += this->velocity.y * g_Supervisor.effectiveFramerateMultiplier;
        this->sprite.pos.y = *position;
    }
};

struct PlayerBombInfo
{
    uint32_t isInUse;
    int32_t duration;
    ZunTimer timer;
    void (*calc)(Player *p);
    void (*draw)(Player *p);
    int32_t reimuABombProjectilesState[8];
    float reimuABombProjectilesRelated[8];
    ZunVec3 bombRegionPositions[8];
    ZunVec3 bombRegionVelocities[8];
    AnmVm sprites[8][4];
};

typedef int32_t FireBulletResult;
#define FBR_STOP_SPAWNING (-2)
#define FBR_SPAWN_MORE (-1)

typedef FireBulletResult (*FireBulletCallback)(Player *, PlayerBullet *, uint32_t, uint32_t);
struct CharacterData
{
    float orthogonalMovementSpeed;
    float orthogonalMovementSpeedFocus;
    float diagonalMovementSpeed;
    float diagonalMovementSpeedFocus;
    FireBulletCallback fireBulletCallback;
    FireBulletCallback fireBulletFocusCallback;
};

struct CharacterPowerBulletData
{
    int16_t waitBetweenBullets;
    int16_t bulletFrame;
    ZunVec2 motion;
    ZunVec2 size;
    float direction;
    float velocity;
    uint16_t unk_1c;
    uint8_t spawnPositionIdx;
    uint8_t bulletType;
    int16_t anmFileIdx;
    int16_t bulletSoundIdx;
};

struct CharacterPowerData
{
    int32_t numBullets;
    int32_t power;
    const CharacterPowerBulletData *bullets;
};

struct Player
{
    Player();

    static ZunResult RegisterChain(uint8_t unk);
    static void CutChain();
    static ChainCallbackResult OnUpdate(Player *p);
    static ChainCallbackResult OnDrawHighPrio(Player *p);
    static ChainCallbackResult OnDrawLowPrio(Player *p);
    static ZunResult AddedCallback(Player *p);
    static ZunResult DeletedCallback(Player *p);

    static FireBulletResult FireSingleBullet(Player *, PlayerBullet *bullet, int32_t bullet_idx, int32_t framesSinceLastBullet,
                                             const CharacterPowerData *powerData);

    static FireBulletResult FireBulletReimuA(Player *, PlayerBullet *, uint32_t, uint32_t);
    static FireBulletResult FireBulletReimuB(Player *, PlayerBullet *, uint32_t, uint32_t);
    static FireBulletResult FireBulletMarisaA(Player *, PlayerBullet *, uint32_t, uint32_t);
    static FireBulletResult FireBulletMarisaB(Player *, PlayerBullet *, uint32_t, uint32_t);

    static void StartFireBulletTimer(Player *);
    ZunResult HandlePlayerInputs();
    static void UpdatePlayerBullets(Player *);
    static ZunResult UpdateFireBulletsTimer(Player *);

    static void SpawnBullets(Player *, uint32_t timer);
    static void DrawBullets(Player *p);
    static void DrawBulletExplosions(Player *p);

    float AngleFromPlayer(const ZunVec3 *pos) const;
    float AngleToPlayer(const ZunVec3 *pos) const;
    int32_t CheckGraze(const ZunVec3 *center, const ZunVec3 *size) const;
    int32_t CalcKillBoxCollision(const ZunVec3 *bulletCenter, const ZunVec3 *bulletSize);
    int32_t CalcLaserHitbox(const ZunVec3 *laserCenter, const ZunVec3 *laserSize, const ZunVec3 *rotation, float angle,
                        int32_t canGraze);
    int32_t CalcDamageToEnemy(const ZunVec3 *enemyPos, const ZunVec3 *enemySize, bool *unk);
    int32_t CalcItemBoxCollision(const ZunVec3 *center, const ZunVec3 *size) const;
    void ScoreGraze(const ZunVec3 *center) const;
    void Die();

    AnmVm playerSprite;
    AnmVm orbsSprite[3];
    ZunVec3 positionCenter;
    ZunVec3 unk_44c;
    ZunVec3 hitboxTopLeft;
    ZunVec3 hitboxBottomRight;
    ZunVec3 grabItemTopLeft;
    ZunVec3 grabItemBottomRight;
    ZunVec3 hitboxSize;
    ZunVec3 grabItemSize;
    ZunVec3 orbsPosition[2];
    ZunVec3 bombRegionPositions[32];
    ZunVec3 bombRegionSizes[32];
    int32_t bombRegionDamages[32];
    int32_t unk_838[32];
    PlayerRect bombProjectiles[16];
    ZunTimer laserTimer[2];
    float horizontalMovementSpeedMultiplierDuringBomb;
    float verticalMovementSpeedMultiplierDuringBomb;
    int32_t respawnTimer;
    int32_t bulletGracePeriod;
    int8_t playerState;
    uint8_t unk_9e1;
    int8_t orbState;
    int8_t isFocus;
    uint8_t unk_9e4;
    ZunTimer focusMovementTimer;
    CharacterData characterData;
    PlayerDirection playerDirection;
    float previousHorizontalSpeed;
    float previousVerticalSpeed;
    int16_t previousFrameInput;
    ZunVec3 positionOfLastEnemyHit;
    PlayerBullet bullets[80];
    ZunTimer fireBulletTimer;
    ZunTimer invulnerabilityTimer;
    FireBulletCallback fireBulletCallback;
    FireBulletCallback fireBulletFocusCallback;
    PlayerBombInfo bombInfo;
    ChainElem *chainCalc;
    ChainElem *chainDraw1;
    ChainElem *chainDraw2;

    inline void SetToTopLeftPos(AnmVm *sprite) const
    {

        float *x = &sprite->pos.x;
        *x += g_GameManager.arcadeRegionTopLeftPos.x;
        float *y = &sprite->pos.y;
        *y += g_GameManager.arcadeRegionTopLeftPos.y;
        sprite->pos.z = 0.0;
    };
};

extern Player g_Player;
