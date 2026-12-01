/*
 * OV02 original TU 21: 0x00a89f50..0x00a8a110 (7 functions)
 */
#include "common.h"
#include "ov02/tu030.h"
#include "ov02/tu071.h"

typedef int s32;

/* Unit record; the actor handle sits at 0x2B4. */

void stateFlag1000Set(s32);
void stateFlag0040Set(s32);

void sceneEnableBlockFlags(void) {
    stateFlag0040Set(1);
    stateFlag1000Set(1);
}

void sceneFlagsClearSlots(void);

void sceneDisableBlockFlags(void) {
    stateFlag0040Set(0);
    stateFlag1000Set(0);
    sceneFlagsClearSlots();
}

void slotValueSetEnabled(s32, s32);
BattleUnitSide *battleUnitGet(s32 index);
void sceneIndexFlagSet(s32 index);
BattleUnitSide *battleTableCellGet(s32 row, s32 column);
void sceneRecordFlagSet(s32 side);

void vpadUnitPanelHighlight(BattleUnitSide *unit)
{
    s32 number = 0;
    s32 i;
    s32 column;
    BattleUnitSide *other;

    slotValueSetEnabled((s32) unit->motionActor, (unit->stats->lookupKey < 0x12) * 2);
    for (i = 0; i < battleUnitCount(); i++) {
        other = battleUnitGet(i);
        if (other != 0) {
            if (other == unit) {
                sceneIndexFlagSet(number++);
            } else {
                number++;
            }
        }
    }
    for (i = 0; i < 2; i++) {
        for (column = 0; column < 2; column++) {
            other = battleTableCellGet(i, column);
            if (other != 0 && other == unit) {
                sceneRecordFlagSet((unit->stats->lookupKey < 0x12) ^ 1);
            }
        }
    }
}

void sceneResetAndRun(s32 mode) {
    sceneFlagsClearSlots();
    vpadUnitPanelHighlight((BattleUnitSide *) mode);
}

void sceneActorResetFlags(BattleUnitSide *sceneUnit) {
    sceneFlagsClearSlots();
    slotValueSetEnabled((s32) sceneUnit->motionActor, 1);
}

void sceneResetBlockFlags(void) {
    sceneFlagsClearSlots();
}

void sceneRunDefault(BattleUnitSide *unit) {
    vpadUnitPanelHighlight(unit);
}
