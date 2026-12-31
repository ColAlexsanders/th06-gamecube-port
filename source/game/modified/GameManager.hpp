#pragma once

// #include <Windows.h>
// #include <d3d8.h>
// #include <d3dx8math.h>

#include "Chain.hpp"
#include "ResultScreen.hpp"
#include "ZunResult.hpp"
#include <stdint.h>

enum Difficulty
{
    EASY,
    NORMAL,
    HARD,
    LUNATIC,
    EXTRA,
};

enum StageNumber
{
    STAGE1,
    STAGE2,
    STAGE3,
    STAGE4,
    STAGE5,
    FINAL_STAGE,
    EXTRA_STAGE,
};

#define PSCR_NUM_CHARS_SHOTTYPES 4
#define PSCR_NUM_STAGES 6
#define PSCR_NUM_DIFFICULTIES 4

#define CLRD_NUM_CHARACTERS 4

#define CATK_NUM_CAPTURES 64

#define GAME_REGION_TOP 16.0
#define GAME_REGION_LEFT 32.0

#define GAME_REGION_WIDTH 384.0
#define GAME_REGION_HEIGHT 448.0

#define GAME_REGION_RIGHT (GAME_REGION_LEFT + GAME_REGION_WIDTH)
#define GAME_REGION_BOTTOM (GAME_REGION_TOP + GAME_REGION_HEIGHT)

struct GameManager;

extern GameManager g_GameManager;
struct GameManager
{
    GameManager();
    static ZunResult RegisterChain();
    static void CutChain();
    static ChainCallbackResult OnUpdate(GameManager *gameManager);
    static ChainCallbackResult OnDraw(GameManager *gameManager);
    static ZunResult AddedCallback(GameManager *gameManager);
    static ZunResult DeletedCallback(GameManager *gameManager);
    static void SetupCamera(float);
    static void SetupCameraStageBackground(float);

    int32_t HasReachedMaxClears(int32_t character, int32_t shottype) const;
    void IncreaseSubrank(int32_t amount);
    void DecreaseSubrank(int32_t amount);
    int32_t IsInBounds(float x, float y, float width, float height) const;

    void AddScore(int32_t points)
    {
        this->score += points;
    }

    static int32_t CharacterShotType()
    {
        return g_GameManager.shotType + g_GameManager.character * 2;
    }

    uint32_t guiScore;
    uint32_t score;
    uint32_t nextScoreIncrement;
    uint32_t highScore;
    Difficulty difficulty;
    int32_t grazeInStage;
    int32_t grazeInTotal;
    uint32_t isInReplay;
    int32_t deaths;
    int32_t bombsUsed;
    int32_t spellcardsCaptured;
    int8_t isTimeStopped;
    Catk catk[CATK_NUM_CAPTURES];
    Clrd clrd[CLRD_NUM_CHARACTERS];
    Pscr pscr[PSCR_NUM_CHARS_SHOTTYPES][PSCR_NUM_STAGES][PSCR_NUM_DIFFICULTIES];
    uint16_t currentPower;
    int8_t unk_1812;
    int8_t unk_1813;
    uint16_t pointItemsCollectedInStage;
    uint16_t pointItemsCollected;
    uint8_t numRetries;
    int8_t powerItemCountForScore;
    int8_t livesRemaining;
    int8_t bombsRemaining;
    int8_t extraLives;
    uint8_t character;
    uint8_t shotType;
    uint8_t isInGameMenu;
    uint8_t isInRetryMenu;
    uint8_t isInMenu;
    uint8_t isGameCompleted;
    uint8_t isInPracticeMode;
    uint8_t demoMode;
    int8_t unk_1825;
    int8_t unk_1826;
    int8_t unk_1827;
    int32_t demoFrames;
    int8_t replayFile[256];
    int8_t unk_192c[256];
    uint16_t randomSeed;
    uint32_t gameFrames;
    int32_t currentStage;
    uint32_t menuCursorBackup;
    ZunVec2 arcadeRegionTopLeftPos;
    ZunVec2 arcadeRegionSize;
    ZunVec2 playerMovementAreaTopLeftPos;
    ZunVec2 playerMovementAreaSize;
    float cameraDistance;
    ZunVec3 stageCameraFacingDir;
    int32_t counat;
    int32_t rank;
    int32_t maxRank;
    int32_t minRank;
    int32_t subRank;
};
