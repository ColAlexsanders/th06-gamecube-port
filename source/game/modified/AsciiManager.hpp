#pragma once

// #include <d3dx8math.h>

#include "AnmManager.hpp"
#include "Chain.hpp"
#include "StageMenu.hpp"
#include "ZunColor.hpp"
#include "ZunMath.hpp"
#include "ZunResult.hpp"
#include "ZunTimer.hpp"
#include <stdint.h>

#define TEXT_RIGHT_ARROW 0x7f

struct AsciiManagerString
{
    char text[64];
    ZunVec3 position;
    ZunColor color;
    ZunVec2 scale;
    // If true, we are drawing the currently selected element of the MainMenu
    // class.
    uint32_t isSelected;
    // If true, we are drawing an element of the Gui class.
    uint32_t isGui;
};

struct AsciiManagerPopup
{
    char digits[8];
    ZunVec3 position;
    ZunColor color;
    ZunTimer timer;
    uint8_t inUse;
    uint8_t characterCount;
};

struct WeirdPadding
{
    uint32_t unk;
};

// The AsciiManager is responsible for drawing various textual elements on the
// screen:
//
// - The FPS counter
// - The in-game menus
// - Various text elements such as the "Stage clear" prompt.
struct AsciiManager
{
    AsciiManager();

    static ZunResult RegisterChain();
    static void CutChain();

    static ChainCallbackResult OnUpdate(AsciiManager *s);
    static ChainCallbackResult OnDrawMenus(AsciiManager *s);
    static ChainCallbackResult OnDrawPopups(AsciiManager *s);
    static ZunResult AddedCallback(AsciiManager *s);
    static ZunResult DeletedCallback(AsciiManager *s);

    void InitializeVms();

    void DrawStrings();
    void DrawPopupsWithHwVertexProcessing();
    void DrawPopupsWithoutHwVertexProcessing();

    void AddString(const ZunVec3 *position, const char *text);
    void AddFormatText(const ZunVec3 *position, const char *fmt, ...);
    void CreatePopup1(const ZunVec3 *position, int32_t value, ZunColor color);
    void CreatePopup2(const ZunVec3 *position, int32_t value, ZunColor color);

    void SetColor(ZunColor color)
    {
        this->color = color;
    }

    AnmVm vm0;
    AnmVm vm1;
    AsciiManagerString strings[256];
    int32_t numStrings;
    ZunColor color;
    ZunVec2 scale;
    // If true, we are drawing an element of the Gui class.
    uint32_t isGui;
    // If true, we are drawing the currently selected element of the MainMenu
    // class.
    bool isSelected;
    int32_t nextPopupIndex1;
    int32_t nextPopupIndex2;
    // Seems unused
    WeirdPadding unk3;
    // Menu that shows up when the player presses the menu button while in-game.
    StageMenu gameMenu;
    // Menu that shows up when the player dies after losing their last life.
    StageMenu retryMenu;
    AsciiManagerPopup popups[515];
};
extern AsciiManager g_AsciiManager;
