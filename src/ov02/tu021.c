/*
 * OV02 original TU 21: 0x00a89f50..0x00a8a110 (7 functions)
 */
#include "common.h"
#include "main/battle_shared.h"
#include "shared.h"
#include "ov02/tu030.h"
#include "ov02/tu071.h"
#include "ov02/tu021.h"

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
void sceneIndexFlagSet(s32 index);
void sceneRecordFlagSet(s32 side);

void vpadUnitPanelHighlight(BattleUnit *unit)
{
    s32 number = 0;
    s32 i;
    s32 column;
    BattleUnit *other;

    slotValueSetEnabled((s32) unit->motionActor, (unit->stats->lookupKey < BATTLE_UNIT_COUNT) * 2);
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
                sceneRecordFlagSet((unit->stats->lookupKey < BATTLE_UNIT_COUNT) ^ 1);
            }
        }
    }
}

void sceneResetAndRun(BattleUnit *unit) {
    sceneFlagsClearSlots();
    vpadUnitPanelHighlight(unit);
}

void sceneActorResetFlags(BattleUnit *sceneUnit) {
    sceneFlagsClearSlots();
    slotValueSetEnabled((s32) sceneUnit->motionActor, 1);
}

void sceneResetBlockFlags(void) {
    sceneFlagsClearSlots();
}

void sceneRunDefault(BattleUnit *unit) {
    vpadUnitPanelHighlight(unit);
}
