/*
 * OV02 original TU 13: 0x00a86508..0x00a86638 (4 functions)
 */
#include "common.h"
#include "shared.h"
#include "main/tu060.h"
#include "main/battle_shared.h"
#include "ov02/tu013.h"

extern u16 D_00AB7AAE[];

u16 ov02GetU16Entry(s32 tableRow) {
    if (!(tableRow < BATTLE_UNIT_COUNT)) {
        return 0;
    }
    return D_00AB7AAE[tableRow];
}

s32 ov02ItemCountGet(s32 itemId)
{
    if (D_004CC320.statusWords[0] == 1) {
        return 99;
    }
    return itemCountGet(0, itemId);
}

void ov02InventoryTakeOne(s32 category, s32 itemId) {
    s32 categoryIndex;
    s32 itemCount;

    categoryIndex = category - 1;
    itemCount = itemCountGet(categoryIndex, itemId) - 1;
    if (itemCount >= 0) {
        itemCountSet(categoryIndex, itemId, itemCount);
    }
}

void ov02InventoryAddOne(s32 category, s32 itemId) {
    s32 categoryIndex;
    s32 itemCount;

    categoryIndex = category - 1;
    itemCount = itemCountGet(categoryIndex, itemId) + 1;
    if (itemCount < 0x64) {
        itemCountSet(categoryIndex, itemId, itemCount);
    }
}
