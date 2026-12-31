#pragma once

// #include <D3D8.h>

#include "AnmVm.hpp"
#include "Chain.hpp"
#include "ReplayData.hpp"
#include "ZunColor.hpp"
#include "ZunResult.hpp"
#include <stdint.h>

enum GameState
{
    STATE_STARTUP,
    STATE_PRE_INPUT,
    STATE_MAIN_MENU,
    STATE_OPTIONS,
    STATE_QUIT,
    STATE_KEYCONFIG,
    STATE_DIFFICULTY_LOAD,
    STATE_DIFFICULTY_SELECT,
    STATE_CHARACTER_LOAD,
    STATE_CHARACTER_SELECT,
    STATE_SCORE,
    STATE_SHOT_SELECT,
    STATE_REPLAY_LOAD,
    STATE_REPLAY_ANIM,
    STATE_REPLAY_UNLOAD,
    STATE_REPLAY_SELECT,
    STATE_MUSIC_ROOM,
    STATE_PRACTICE_LVL_SELECT,
};

enum CursorMovement
{
    CURSOR_MOVE_UP = -1,
    CURSOR_DONT_MOVE = 0,
    CURSOR_MOVE_DOWN = 1,
};

enum OptionsCursorPosition
{
    CURSOR_OPTIONS_POS_LIFECOUNT,
    CURSOR_OPTIONS_POS_BOMBCOUNT,
    CURSOR_OPTIONS_POS_COLORMODE,
    CURSOR_OPTIONS_POS_MUSICMODE,
    CURSOR_OPTIONS_POS_PLAYSOUNDS,
    CURSOR_OPTIONS_POS_SCREENMODE,
    CURSOR_OPTIONS_POS_SETDEFAULT,
    CURSOR_OPTIONS_POS_KEYCONFIG,
    CURSOR_OPTIONS_POS_EXIT,
};

struct MainMenu
{
    MainMenu();
    ZunResult BeginStartup();
    ZunResult DrawStartMenu();
    uint32_t OnUpdateOptionsMenu();
    ZunResult DrawReplayMenu() const;
    ZunResult ChoosePracticeLevel() const;
    bool WeirdSecondInputCheck();
    void ColorMenuItem(AnmVm *, int32_t, int32_t, int32_t) const;

    static ZunResult LoadTitleAnm(MainMenu *menu);
    static CursorMovement MoveCursor(MainMenu *menu, int32_t menuLength);
    static void DrawMenuItem(AnmVm *vm, int32_t itemNumber, int32_t cursor, ZunColor activeItemColor,
                             ZunColor inactiveItemColor, int32_t spriteIdx /* I think*/);
    static void SwapMapping(MainMenu *menu, int16_t btnPressed, int16_t oldMapping, bool unk);

    int32_t ReplayHandling();
    static ZunResult LoadReplayMenu(MainMenu *menu);

    static ZunResult RegisterChain(uint32_t isDemo);
    static ChainCallbackResult OnUpdate(MainMenu *s);
    static ChainCallbackResult OnDraw(MainMenu *s);
    static ZunResult AddedCallback(MainMenu *s);
    static ZunResult DeletedCallback(MainMenu *s);
    static ZunResult LoadDiffCharSelect(MainMenu *s);

    static void ReleaseTitleAnm();

    AnmVm vm[122];
    int32_t cursor;
    int8_t padding[0x40];
    uint32_t unk_81e4;
    int32_t chosenReplay;
    int32_t replayFilesNum;
    GameState gameState;
    int32_t stateTimer;
    int32_t idleFrames;
    ZunColor minimumOpacity;
    ZunColor menuTextColor;
    ZunColor color2;
    ZunColor color1;
    int32_t numFramesSinceActive;
    uint32_t framesActive;
    uint32_t framesInactive;
    int8_t padding2[4];
    int16_t controlMapping[9];
    int8_t padding3[2];
    uint8_t colorMode16bit;
    uint8_t windowed;
    uint8_t frameskipConfig;
    int8_t padding4;
    ChainElem *chainCalc;
    ChainElem *chainDraw;
    char replayFilePaths[60][512];
    char replayFileName[60][8];
    ReplayData replayFileData[60];
    ReplayData *currentReplay;
    int32_t timeRelatedArrSize;
    float timeRelatedArr[16];
    uint32_t unk_10f24;
    uint32_t unk_10f28;
    int32_t frameCountForRefreshRateCalc;
    uint32_t lastFrameTime;
};

extern MainMenu g_MainMenu;
