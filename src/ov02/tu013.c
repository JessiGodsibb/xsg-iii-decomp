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

s32 ov02ItemCountGet(s32 dropId)
{
    if (D_004CC320.statusWords[0] == 1) {
        return 99;
    }
    return Get_Rnd_001B8CD0(0, dropId);
}

void ov02AdjustRollDown(s32 dropCategory, s32 dropId) {
    s32 dropCategoryIndex;
    s32 dropChancePercent;

    dropCategoryIndex = dropCategory - 1;
    dropChancePercent = Get_Rnd_001B8CD0(dropCategoryIndex, dropId) - 1;
    if (dropChancePercent >= 0) {
        func_001B8D08(dropCategoryIndex, dropId, dropChancePercent);
    }
}

void ov02AdjustRollUp(s32 dropCategory, s32 dropId) {
    s32 dropCategoryIndex;
    s32 dropChancePercent;

    dropCategoryIndex = dropCategory - 1;
    dropChancePercent = Get_Rnd_001B8CD0(dropCategoryIndex, dropId) + 1;
    if (dropChancePercent < 0x64) {
        func_001B8D08(dropCategoryIndex, dropId, dropChancePercent);
    }
}
