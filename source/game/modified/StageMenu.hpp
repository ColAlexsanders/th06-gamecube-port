#pragma once

#include "AnmVm.hpp"
#include <stdint.h>

struct StageMenu
{
    StageMenu();

    int32_t OnUpdateGameMenu();
    int32_t OnUpdateRetryMenu();

    void OnDrawGameMenu();
    void OnDrawRetryMenu();

    // Current state of this menu.
    uint32_t curState;
    // Number of frames since last state change. Used to delay certain actions
    // until an animation is finished.
    int32_t numFrames;
    AnmVm menuSprites[6];
};
