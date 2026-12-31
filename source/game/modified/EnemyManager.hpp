#pragma once

#include "Chain.hpp"
#include "EclManager.hpp"
#include "Enemy.hpp"
#include "ZunResult.hpp"
#include <stdint.h>
// #include <Windows.h>

struct RunningSpellcardInfo
{
    bool isCapturing;
    uint32_t isActive;
    int32_t captureScore;
    uint32_t idx;
    bool usedBomb;
};

struct EnemyManager
{
    void Initialize();
    EnemyManager();
    static ZunResult RegisterChain(const char *stgEnm1, const char *stgEnm2);
    static void CutChain();
    static ChainCallbackResult OnUpdate(EnemyManager *enemyManager);
    static ChainCallbackResult OnDraw(EnemyManager *enemyManager);
    static ZunResult AddedCallback(EnemyManager *enemyManager);
    static ZunResult DeletedCallback(EnemyManager *enemyManager);

    void RunEclTimeline();
    Enemy *SpawnEnemy(int32_t eclSubId, const ZunVec3 *pos, int16_t life, int16_t itemDrop, int32_t score);

    const char *stgEnmAnmFilename;
    const char *stgEnm2AnmFilename;
    Enemy enemyTemplate;
    Enemy enemies[257];
    Enemy *bosses[8];
    uint16_t randomItemSpawnIndex;
    uint16_t randomItemTableIndex;
    int32_t enemyCount;
    int8_t unk_ee5c0[4];
    RunningSpellcardInfo spellcardInfo;
    int32_t unk_ee5d8;
    const EclTimelineInstr *timelineInstr;
    ZunTimer timelineTime;
};

extern EnemyManager g_EnemyManager;
