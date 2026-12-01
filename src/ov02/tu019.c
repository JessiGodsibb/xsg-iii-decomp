/*
 * OV02 original TU 19: 0x00a88e28..0x00a89128 (6 functions)
 */
#include "common.h"
#include "main/battle_shared.h"
#include "shared.h"
#include "ov02/tu013.h"
#include "ov02/data_vpad.h"
#include "ov02/tu071.h"
#include "ov02/tu019.h"

extern TargetingSlot gTargetingSlotTable[3][5];
extern TargetingSlot D_00ABFA68;
void *memset(void *destination, int value, unsigned int count);

void targetingSlotTablesReset(void) {
    vpadTaskStart();
    memset(gTargetingSlotTable, 0, sizeof(gTargetingSlotTable));
    memset(&D_00ABFA68, 0, sizeof(D_00ABFA68));
}

extern u8 D_004B3786;

s32 targetingSlotsEnabled(void)
{
    return D_004B3786 == 0;
}

void targetingSlotSet(BattleUnit *unit, s32 mode, s32 first, s32 second)
{
    s32 id = unit->stats->tblSlot;

    if (unit->stats->lookupKey >= BATTLE_UNIT_COUNT) {
        return;
    }
    if (mode == 0) {
        gTargetingSlotTable[id][mode].line = first;
        gTargetingSlotTable[id][mode].entryNumber = second;
    } else if (targetingSlotsEnabled() != 0) {
        switch (mode) {
        case 1:
        case 2:
        case 4:
            gTargetingSlotTable[id][mode].line = first;
            gTargetingSlotTable[id][mode].entryNumber = second;
            break;
        case 3:
            D_00ABFA68.line = first;
            D_00ABFA68.entryNumber = second;
            break;
        }
    }
}

extern TargetingSlot gEmptyTargetingSlot;
TargetingSlot *targetingSlotGet(BattleUnit *unit, s32 mode)
{
    s32 id = unit->stats->tblSlot;
    TargetingSlot *shared;

    if (unit->stats->lookupKey >= BATTLE_UNIT_COUNT) {
        return &gEmptyTargetingSlot;
    }
    if (mode == 0) {
        return &gTargetingSlotTable[id][mode];
    }
    if (targetingSlotsEnabled() == 0) {
        return &gEmptyTargetingSlot;
    }
    switch (mode) {
    case 1:
    case 2:
    case 4:
        return &gTargetingSlotTable[id][mode];
    case 3:
        shared = &D_00ABFA68;
        if (ov02ItemCountGet(shared->entryNumber) <= 0) {
            return &gEmptyTargetingSlot;
        }
        return shared;
    }
    return 0;
}

void slotEntryClearIfFlag(BattleUnit *targetingUnit) {
    if ((targetingUnit->stats->lookupKey < BATTLE_UNIT_COUNT) && (targetingSlotsEnabled() != 0)) {
        memset(gTargetingSlotTable[targetingUnit->stats->tblSlot], 0, sizeof(gTargetingSlotTable[0]));
    }
}

void slotEntryClearUnlessFlag(BattleUnit *targetingUnit) {
    if ((targetingUnit->stats->lookupKey < BATTLE_UNIT_COUNT) && (targetingSlotsEnabled() == 0)) {
        memset(gTargetingSlotTable[targetingUnit->stats->tblSlot], 0, sizeof(gTargetingSlotTable[0]));
    }
}
