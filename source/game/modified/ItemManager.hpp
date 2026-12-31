#pragma once

#include "AnmVm.hpp"
#include "ZunTimer.hpp"
#include <stdint.h>

// #include <d3dx8math.h>

enum ItemType // This enum is 1 byte in size on Enemy
{
    ITEM_POWER_SMALL,
    ITEM_POINT,
    ITEM_POWER_BIG,
    ITEM_BOMB,
    ITEM_FULL_POWER,
    ITEM_LIFE,
    ITEM_POINT_BULLET,
    ITEM_NO_ITEM = 0xffffffff,
};

struct Item
{
    AnmVm sprite;
    ZunVec3 currentPosition;
    ZunVec3 startPosition;
    ZunVec3 targetPosition;
    ZunTimer timer;
    int8_t itemType;
    int8_t isInUse;
    int8_t unk_142;
    int8_t state;
};

struct ItemManager
{
    ItemManager();
    void SpawnItem(const ZunVec3 *position, ItemType type, int32_t state);
    void OnUpdate();
    void OnDraw();
    void RemoveAllItems();

    Item items[513];
    int32_t nextIndex;
    uint32_t itemCount;
};

extern ItemManager g_ItemManager;
