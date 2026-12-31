#pragma once

#include "AnmVm.hpp"
#include "ReplayData.hpp"
#include "ZunResult.hpp"
#include <stdint.h>

#define TH6K_MAGIC 'K6HT'
#define HSCR_MAGIC 'RCSH'
#define CLRD_MAGIC 'DRLC'
#define PSCR_MAGIC 'RCSP'
#define CATK_MAGIC 'KTAC'

#define HSCR_NUM_CHARS_SHOTTYPES 4
#define HSCR_NUM_DIFFICULTIES 5
#define HSCR_NUM_SCORES_SLOTS 10

#define TH6K_VERSION 16

#define RESULT_KEYBOARD_COLUMNS 16
#define RESULT_KEYBOARD_ROWS 6
#define RESULT_KEYBOARD_CHARACTERS RESULT_KEYBOARD_COLUMNS *RESULT_KEYBOARD_ROWS
#define RESULT_KEYBOARD_SPACE 94
#define RESULT_KEYBOARD_END 95

#define SCORE_DAT_FILE_BUFFER_SIZE 0xa0000

enum ResultScreenState
{
    RESULT_SCREEN_STATE_INIT = 0,
    RESULT_SCREEN_STATE_CHOOSING_DIFFICULTY,
    RESULT_SCREEN_STATE_EXITING,
    RESULT_SCREEN_STATE_BEST_SCORES_EASY,
    RESULT_SCREEN_STATE_BEST_SCORES_NORMAL,
    RESULT_SCREEN_STATE_BEST_SCORES_HARD,
    RESULT_SCREEN_STATE_BEST_SCORES_LUNATIC,
    RESULT_SCREEN_STATE_BEST_SCORES_EXTRA,
    RESULT_SCREEN_STATE_SPELLCARDS,
    RESULT_SCREEN_STATE_WRITING_HIGHSCORE_NAME,
    RESULT_SCREEN_STATE_SAVE_REPLAY_QUESTION,
    RESULT_SCREEN_STATE_CANT_SAVE_REPLAY,
    RESULT_SCREEN_STATE_CHOOSING_REPLAY_FILE,
    RESULT_SCREEN_STATE_WRITING_REPLAY_NAME,
    RESULT_SCREEN_STATE_OVERWRITE_REPLAY_FILE,
    RESULT_SCREEN_STATE_STATS_SCREEN,
    RESULT_SCREEN_STATE_STATS_TO_SAVE_TRANSITION,
    RESULT_SCREEN_STATE_EXIT,
};

enum ResultScreenMainMenuCursor
{
    RESULT_SCREEN_CURSOR_EASY,
    RESULT_SCREEN_CURSOR_NORMAL,
    RESULT_SCREEN_CURSOR_HARD,
    RESULT_SCREEN_CURSOR_LUNATIC,
    RESULT_SCREEN_CURSOR_EXTRA,
    RESULT_SCREEN_CURSOR_SPELLCARDS,
    RESULT_SCREEN_CURSOR_EXIT
};

struct Th6k
{
    Th6k *ShiftOneByte() const
    {
        return (Th6k *)(((uint8_t *)this) + 1);
    };

    Th6k *ShiftBytes(int32_t value) const
    {
        return (Th6k *)(((uint8_t *)this) + value);
    };

    uint32_t magic;
    uint16_t th6kLen;
    uint16_t unkLen;
    uint8_t version;
    uint8_t unk_9;
};

struct Catk
{
    Th6k base;
    int32_t captureScore;
    uint16_t idx;
    uint8_t nameCsum;
    uint8_t characterShotType;
    uint32_t unk_14;
    char name[32];
    uint32_t unk_38;
    uint16_t numAttempts;
    uint16_t numSuccess;
};

struct Clrd
{
    Th6k base;
    uint8_t difficultyClearedWithRetries[5];
    uint8_t difficultyClearedWithoutRetries[5];
    uint8_t characterShotType;
};

struct Pscr
{
    Pscr *ShiftOneByte() const
    {
        return (Pscr *)(((uint8_t *)this) + 1);
    };

    Pscr *ShiftBytes(int32_t value) const
    {
        return (Pscr *)(((uint8_t *)this) + value);
    };

    Th6k base;
    int32_t score;
    uint8_t character;
    uint8_t difficulty;
    uint8_t stage;
};

struct Hscr
{
    Hscr *ShiftBytes(int32_t value) const
    {
        return (Hscr *)(((uint8_t *)this) + value);
    };

    Th6k base;
    uint32_t score;
    uint8_t character;
    uint8_t difficulty;
    uint8_t stage;
    char name[9];
};

struct ScoreListNode
{
    ScoreListNode()
    {
        this->prev = NULL;
        this->next = NULL;
        this->data = NULL;
    }

    ScoreListNode *prev;
    ScoreListNode *next;
    Hscr *data;
};

struct ScoreRaw
{
    Th6k *ShiftOneByte() const
    {
        return (Th6k *)(((uint8_t *)this) + 1);
    };

    Th6k *ShiftBytes(int32_t value) const
    {
        return (Th6k *)(((uint8_t *)this) + value);
    };

    uint8_t xorseed[2];
    uint16_t csum;
    uint16_t unk_8;
    uint8_t unk[2];
    uint32_t dataOffset;
    uint32_t padding; // Originally used as space for a ScoreListNode pointer, but that caused obvious ABI issues
    uint32_t fileLen;
};

struct ScoreDat
{
    ScoreRaw *rawScoreFile;
    ScoreListNode *scores;
};

struct ResultScreen
{
    ResultScreen();
    ~ResultScreen()
    {
        ScoreDat *sd = this->scoreDat;
        free(sd);
    };

    static ZunResult RegisterChain(int32_t unk);
    static ChainCallbackResult OnUpdate(ResultScreen *r);
    static ChainCallbackResult OnDraw(ResultScreen *r);
    static ZunResult AddedCallback(ResultScreen *r);
    static ZunResult DeletedCallback(ResultScreen *r);

    static ScoreDat *OpenScore(const char *path);
    static ZunResult ParseCatk(ScoreDat *s, Catk *catk);
    static ZunResult ParseClrd(ScoreDat *s, Clrd *out);
    static ZunResult ParsePscr(ScoreDat *s, Pscr *out);

    static void WriteScore(ResultScreen *r);
    void FreeScore(int32_t difficulty, int32_t character);
    static uint32_t GetHighScore(ScoreDat *s, ScoreListNode *node, uint32_t character, uint32_t difficulty);
    static void ReleaseScoreDat(ScoreDat *s);

    static void MoveCursor(ResultScreen *r, int32_t len);
    static bool MoveCursorHorizontally(ResultScreen *r, int32_t len);

    static void FreeAllScores(ScoreListNode *scores);

    int32_t HandleResultKeyboard();
    int32_t HandleReplaySaveKeyboard();
    ZunResult CheckConfirmButton();

    static int32_t LinkScore(ScoreListNode *, Hscr *);
    int32_t LinkScoreEx(Hscr *out, int32_t difficulty, int32_t character);
    uint32_t DrawFinalStats() const;

    ScoreDat *scoreDat;
    int32_t frameTimer;
    int32_t resultScreenState;
    int32_t lastResultScreenState;
    int32_t cursor;
    int32_t lastBestScoresCursor;
    int32_t previousCursor;
    int32_t replayNumber;
    int32_t selectedCharacter;
    int32_t charUsed;
    int32_t lastSpellcardSelected;
    int32_t diffSelected;
    int32_t cheatCodeStep;
    char replayName[8];
    int32_t unk_3c;
    AnmVm unk_40[38];
    AnmVm unk_28a0[16];
    AnmVm unk_39a0;
    ScoreListNode scores[HSCR_NUM_DIFFICULTIES][HSCR_NUM_CHARS_SHOTTYPES];
    Hscr defaultScore[HSCR_NUM_DIFFICULTIES][HSCR_NUM_CHARS_SHOTTYPES][HSCR_NUM_SCORES_SLOTS];
    Hscr hscr;
    Th6k fileHeader;
    ChainElem *calcChain;
    ChainElem *drawChain;
    ReplayHeader replays[15];
    ReplayHeader defaultReplay;
};
