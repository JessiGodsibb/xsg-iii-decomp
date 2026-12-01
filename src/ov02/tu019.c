/*
 * OV02 original TU 19: 0x00a88e28..0x00a89128 (6 functions)
 */
#include "common.h"
#include "ov02/tu013.h"
#include "ov02/data_vpad.h"
#include "ov02/tu071.h"

typedef int s32;
typedef signed char s8;
typedef short s16;
typedef unsigned char u8;

typedef struct TargetingSlot {
    s32 unk_00;
    s32 unk_04;
} TargetingSlot;

extern TargetingSlot gTargetingSlotTable[3][5];
extern TargetingSlot D_00ABFA68;
s32 memset();

void targetingSlotTablesReset(void) {
    vpadTaskStart();
    memset(&gTargetingSlotTable, 0, 0x78);
    memset(&D_00ABFA68, 0, 8);
}

extern u8 D_004B3786;

s32 targetingSlotsEnabled(void)
{
    return D_004B3786 == 0;
}

void targetingSlotSet(BattleUnitSide *unit, s32 mode, s32 first, s32 second)
{
    s32 id = unit->stats->targetId;

    if (unit->stats->lookupKey >= 0x12) {
        return;
    }
    if (mode == 0) {
        gTargetingSlotTable[id][mode].unk_00 = first;
        gTargetingSlotTable[id][mode].unk_04 = second;
    } else if (targetingSlotsEnabled() != 0) {
        switch (mode) {
        case 1:
        case 2:
        case 4:
            gTargetingSlotTable[id][mode].unk_00 = first;
            gTargetingSlotTable[id][mode].unk_04 = second;
            break;
        case 3:
            D_00ABFA68.unk_00 = first;
            D_00ABFA68.unk_04 = second;
            break;
        }
    }
}

extern TargetingSlot gEmptyTargetingSlot;
TargetingSlot *targetingSlotGet(BattleUnitSide *unit, s32 mode)
{
    s32 id = unit->stats->targetId;
    TargetingSlot *shared;

    if (unit->stats->lookupKey >= 0x12) {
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
        if (ov02BattleSlotCountGet(shared->unk_04) <= 0) {
            return &gEmptyTargetingSlot;
        }
        return shared;
    }
    return 0;
}

void slotEntryClearIfFlag(BattleUnitSide *targetingUnit) {
    if ((targetingUnit->stats->lookupKey < 0x12) && (targetingSlotsEnabled() != 0)) {
        memset(gTargetingSlotTable[targetingUnit->stats->targetId], 0, 0x28);
    }
}

void slotEntryClearUnlessFlag(BattleUnitSide *targetingUnit) {
    if ((targetingUnit->stats->lookupKey < 0x12) && (targetingSlotsEnabled() == 0)) {
        memset(gTargetingSlotTable[targetingUnit->stats->targetId], 0, 0x28);
    }
}
