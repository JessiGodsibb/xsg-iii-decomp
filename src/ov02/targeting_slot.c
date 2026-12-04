/*
 * OV02 original TU 19: 0x00a88e28..0x00a89128 (6 functions)
 */
#include "common.h"
#include "main/battle_shared.h"
#include "shared.h"
#include "ov02/battle_inventory.h"
#include "ov02/data_vpad.h"
#include "ov02/robo.h"
#include "ov02/targeting_slot.h"

/* Table size: one row per battle unit table slot (tblSlot), one column per targeting mode. */
#define TARGETING_SLOT_ROWS 3
#define TARGETING_SLOT_MODES 5

extern TargetingSlot gTargetingSlotTable[TARGETING_SLOT_ROWS][TARGETING_SLOT_MODES];
extern TargetingSlot gTargetingSharedSlot;
void *memset(void *destination, int value, unsigned int count);

/* Starts the virtual pad task, then clears the per-unit targeting table and the shared slot gTargetingSharedSlot. */
void targetingSlotTablesReset(void) {
    vpadTaskStart();
    memset(gTargetingSlotTable, 0, sizeof(gTargetingSlotTable));
    memset(&gTargetingSharedSlot, 0, sizeof(gTargetingSharedSlot));
}

/* gTargetingSlotsDisabled is a flag: nonzero turns off the modes 1 to 4 targeting slots (see targetingSlotSet). */
extern u8 gTargetingSlotsDisabled;

s32 targetingSlotsEnabled(void)
{
    return gTargetingSlotsDisabled == 0;
}

/* Stores the line and entry number of a targeting slot of a unit. Mode 0 is always stored; mode 3 goes to the shared
 * slot gTargetingSharedSlot; modes 1, 2 and 4 are stored only while targeting is enabled. Other modes are ignored. */
void targetingSlotSet(BattleUnit *battleUnit, s32 targetingMode, s32 line, s32 entryNumber)
{
    s32 slotRow = battleUnit->stats->tblSlot;

    if (battleUnit->stats->lookupKey >= BATTLE_UNIT_COUNT) {
        return;
    }
    if (targetingMode == 0) {
        gTargetingSlotTable[slotRow][targetingMode].line = line;
        gTargetingSlotTable[slotRow][targetingMode].entryNumber = entryNumber;
    } else if (targetingSlotsEnabled() != 0) {
        switch (targetingMode) {
        case 1:
        case 2:
        case 4:
            gTargetingSlotTable[slotRow][targetingMode].line = line;
            gTargetingSlotTable[slotRow][targetingMode].entryNumber = entryNumber;
            break;
        case 3:
            gTargetingSharedSlot.line = line;
            gTargetingSharedSlot.entryNumber = entryNumber;
            break;
        }
    }
}

extern TargetingSlot gEmptyTargetingSlot;

/* Returns the targeting slot of a unit for a mode. Returns gEmptyTargetingSlot when the unit is not in the table, when
 * targeting is disabled (modes 1 to 4), or when mode 3 has no item left in the shared slot. */
TargetingSlot *targetingSlotGet(BattleUnit *battleUnit, s32 targetingMode)
{
    s32 slotRow = battleUnit->stats->tblSlot;
    TargetingSlot *sharedSlot;

    if (battleUnit->stats->lookupKey >= BATTLE_UNIT_COUNT) {
        return &gEmptyTargetingSlot;
    }
    if (targetingMode == 0) {
        return &gTargetingSlotTable[slotRow][targetingMode];
    }
    if (targetingSlotsEnabled() == 0) {
        return &gEmptyTargetingSlot;
    }
    switch (targetingMode) {
    case 1:
    case 2:
    case 4:
        return &gTargetingSlotTable[slotRow][targetingMode];
    case 3:
        sharedSlot = &gTargetingSharedSlot;
        if (battleItemCountGet(sharedSlot->entryNumber) <= 0) {
            return &gEmptyTargetingSlot;
        }
        return sharedSlot;
    }
    return 0;
}

/* Clears the unit's row of the targeting table, but only while targeting is enabled. */
void targetingSlotClearWhenEnabled(BattleUnit *targetingUnit) {
    if ((targetingUnit->stats->lookupKey < BATTLE_UNIT_COUNT) && (targetingSlotsEnabled() != 0)) {
        memset(gTargetingSlotTable[targetingUnit->stats->tblSlot], 0, sizeof(gTargetingSlotTable[0]));
    }
}

/* Clears the unit's row of the targeting table, but only while targeting is disabled (the opposite of
 * targetingSlotClearWhenEnabled). */
void targetingSlotClearWhenDisabled(BattleUnit *targetingUnit) {
    if ((targetingUnit->stats->lookupKey < BATTLE_UNIT_COUNT) && (targetingSlotsEnabled() == 0)) {
        memset(gTargetingSlotTable[targetingUnit->stats->tblSlot], 0, sizeof(gTargetingSlotTable[0]));
    }
}

TargetingSlot gEmptyTargetingSlot = { 0 };
