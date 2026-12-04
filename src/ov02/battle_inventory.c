/*
 * OV02 original TU 13: 0x00a86508..0x00a86638 (4 functions)
 */
#include "common.h"
#include "shared.h"
#include "main/tu060.h"
#include "main/battle_shared.h"
#include "ov02/battle_inventory.h"

/* Item counts run 0..INVENTORY_ITEM_MAX; the add path stops below INVENTORY_ITEM_MAX + 1. */
#define INVENTORY_ITEM_MAX 99

extern u16 gBattleUnitRowMasks[];

/* Returns the bit of the battle unit row (rows count from 1), 0 for a row past BATTLE_UNIT_COUNT. */
u16 battleGetU16Entry(s32 tableRow) {
    if (!(tableRow < BATTLE_UNIT_COUNT)) {
        return 0;
    }
    return gBattleUnitRowMasks[tableRow - 1];
}

/* Item count seen in battle: INVENTORY_ITEM_MAX while gBattleStatusBlock.statusWords[0] is 1. */
s32 battleItemCountGet(s32 itemId) {
    if (gBattleStatusBlock.statusWords[0] == 1) {
        return INVENTORY_ITEM_MAX;
    }
    return itemCountGet(0, itemId);
}

/* Uses one item of the category (1-based) when the count is above zero. */
void battleInventoryTakeOne(s32 category, s32 itemId) {
    s32 categoryIndex;
    s32 battleItemTotal;

    categoryIndex = category - 1;
    battleItemTotal = itemCountGet(categoryIndex, itemId) - 1;
    if (battleItemTotal >= 0) {
        itemCountSet(categoryIndex, itemId, battleItemTotal);
    }
}

/* Adds one item of the category (1-based) while the count stays at or below INVENTORY_ITEM_MAX. */
void battleInventoryAddOne(s32 category, s32 itemId) {
    s32 categoryIndex;
    s32 battleItemTotal;

    categoryIndex = category - 1;
    battleItemTotal = itemCountGet(categoryIndex, itemId) + 1;
    if (battleItemTotal < INVENTORY_ITEM_MAX + 1) {
        itemCountSet(categoryIndex, itemId, battleItemTotal);
    }
}

/* .data: the bit of each battle unit row; rows count from 1. */
u16 gBattleUnitRowMasks[18] = {
    1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, 0x100, 0x200, 0, 0, 0x1000, 0x2000, 0x4000, 0x8000, 0, 0
};
