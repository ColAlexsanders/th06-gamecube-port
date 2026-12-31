#pragma once

#include "AnmVm.hpp"
#include "Chain.hpp"
#include "Enemy.hpp"
#include "ZunEndian.hpp"
#include "ZunTimer.hpp"
#include <stdint.h>
// #include <Windows.h>

enum MsgOps
{
    MSG_OPCODE_MSGDELETE,
    MSG_OPCODE_PORTRAITANMSCRIPT,
    MSG_OPCODE_PORTRAITANMSPRITE,
    MSG_OPCODE_TEXTDIALOGUE,
    MSG_OPCODE_WAIT,
    MSG_OPCODE_ANMINTERRUPT,
    MSG_OPCODE_ECLRESUME,
    MSG_OPCODE_MUSIC,
    MSG_OPCODE_TEXTINTRO,
    MSG_OPCODE_STAGERESULTS,
    MSG_OPCODE_MSGHALT,
    MSG_OPCODE_STAGEEND,
    MSG_OPCODE_MUSICFADEOUT,
    MSG_OPCODE_WAITSKIPPABLE,
};

struct MsgRawInstrArgPortraitAnmScript
{
    LE<int16_t> portraitIdx;
    LE<int16_t> anmScriptIdx;
};
struct MsgRawInstrArgText
{
    LE<int16_t> textColor;
    LE<int16_t> textLine;
    char text[1];
};
struct MsgRawInstrArgAnmInterrupt
{
    LE<int16_t> unk1;
    uint8_t unk2;
};
union MsgRawInstrArgs {
    MsgRawInstrArgPortraitAnmScript portraitAnmScript;
    MsgRawInstrArgText text;
    LE<int32_t> dialogueSkippable;
    LE<int32_t> wait;
    MsgRawInstrArgAnmInterrupt anmInterrupt;
    LE<int32_t> music;
};
struct MsgRawInstr
{
    LE<uint16_t> time;
    uint8_t opcode;
    uint8_t argSize;
    MsgRawInstrArgs args;
};

struct MsgRawHeader
{
    LE<int32_t> numInstrs;
    LE<uint32_t> instrsOffsets[1];
};

struct GuiMsgVm
{
    const MsgRawHeader *msgFile;
    const MsgRawInstr **instrs;
    const MsgRawInstr *currentInstr;
    int32_t currentMsgIdx;
    ZunTimer timer;
    int32_t framesElapsedDuringPause;
    AnmVm portraits[2];
    AnmVm dialogueLines[2];
    AnmVm introLines[2];
    ZunColor textColorsA[4];
    ZunColor textColorsB[4];
    uint32_t fontSize;
    uint32_t ignoreWaitCounter;
    uint8_t dialogueSkippable;
};

struct GuiFormattedText
{
    ZunVec3 pos;
    int32_t fmtArg;
    int32_t isShown;
    ZunTimer timer;
};

struct GuiImpl
{
    GuiImpl();
    ZunResult RunMsg();
    ZunResult DrawDialogue() const;
    void MsgRead(int32_t msgIdx);

    AnmVm vms[26];
    uint8_t bossHealthBarState;
    AnmVm stageNameSprite;
    AnmVm songNameSprite;
    AnmVm playerSpellcardPortrait;
    AnmVm enemySpellcardPortrait;
    AnmVm bombSpellcardName;
    AnmVm enemySpellcardName;
    AnmVm bombSpellcardBackground;
    AnmVm enemySpellcardBackground;
    AnmVm loadingScreenSprite;
    GuiMsgVm msg;
    uint32_t finishedStage;
    uint32_t stageScore;
    GuiFormattedText bonusScore;
    GuiFormattedText fullPowerMode;
    GuiFormattedText spellCardBonus;
};
struct GuiFlags
{
    uint32_t flag0 : 2;
    uint32_t flag1 : 2;
    uint32_t flag2 : 2;
    uint32_t flag3 : 2;
    uint32_t flag4 : 2;
};

struct Gui
{
    static ZunResult RegisterChain();
    static void CutChain();
    static ZunResult AddedCallback(Gui *);
    static ZunResult DeletedCallback(Gui *);
    static ChainCallbackResult OnUpdate(Gui *);
    static ChainCallbackResult OnDraw(Gui *);

    ZunResult ActualAddedCallback();
    ZunResult LoadMsg(const char *path) const;
    void FreeMsgFile() const;

    bool IsStageFinished() const;

    void UpdateStageElements();
    bool HasCurrentMsgIdx() const;

    void DrawStageElements() const;
    void DrawGameScene();

    void MsgRead(int32_t msgIdx) const;
    bool MsgWait() const;

    void ShowSpellcard(int32_t spellcardSprite, const char *spellcardName);
    void ShowSpellcardBonus(uint32_t spellcardScore) const;
    void ShowBombNamePortrait(uint32_t sprite, const char *bombName);
    void ShowBonusScore(uint32_t bonusScore) const;
    void EndEnemySpellcard() const;
    void EndPlayerSpellcard() const;
    bool IsDialogueSkippable() const;

    void ShowFullPowerMode(int32_t fmtArg) const;

    void SetBossHealthBar(float val)
    {
        this->bossHealthBar1 = val;
    }

    bool BossPresent() const
    {
        return this->bossPresent;
    }

    void SetSpellcardSeconds(int32_t val)
    {
        this->spellcardSecondsRemaining = val;
    }

    int32_t SpellcardSecondsRemaining() const
    {
        return this->spellcardSecondsRemaining;
    }

    void TickTimer(ZunTimer *timer)
    {
        timer->NextTick();
    }

    GuiFlags flags;
    GuiImpl *impl;
    float bombSpellcardBarLength;
    float blueSpellcardBarLength;
    uint32_t bossUIOpacity;
    int32_t eclSetLives;
    int32_t spellcardSecondsRemaining;
    int32_t lastSpellcardSecondsRemaining;
    bool bossPresent;
    float bossHealthBar1;
    float bossHealthBar2;
};

extern Gui g_Gui;
