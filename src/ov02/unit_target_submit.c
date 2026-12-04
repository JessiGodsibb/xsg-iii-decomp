/*
 * OV02 original TU 42: 0x00a8ed30..0x00a8ee98 (8 functions)
 */
#include "common.h"
#include "shared.h"
#include "ov02/tu060.h"
#include "ov02/robo.h"
#include "ov02/unit_target_submit.h"
#include "ov02/unit_tbl.h"

s32 textSubmitEntry0408(s16 targetId);

/* Submits the unit's table slot to textSubmitEntry0408. */
void unitTargetApplyPrimary(BattleUnit *targetBattleUnit) {
    textSubmitEntry0408(targetBattleUnit->stats->tblSlot);
}

s32 textSubmitTargetSecondary(s16 targetId);

/* Submits the unit's table slot to textSubmitTargetSecondary. */
void unitTargetApplySecondary(BattleUnit *targetBattleUnit) {
    textSubmitTargetSecondary(targetBattleUnit->stats->tblSlot);
}

s32 textSubmitEntry1100(s16 targetId);

/* Submits the unit's table slot to textSubmitEntry1100. */
void unitTargetApplyLatched(BattleUnit *targetBattleUnit) {
    textSubmitEntry1100(targetBattleUnit->stats->tblSlot);
}

s32 textSubmitTargetLatchedSecond(s16 targetId);

/* Submits the unit's table slot to textSubmitTargetLatchedSecond. */
void unitTargetApplyLatchedSecond(BattleUnit *targetBattleUnit) {
    textSubmitTargetLatchedSecond(targetBattleUnit->stats->tblSlot);
}

s32 textSubmitTargetIfSet(s16 targetId);

/* Submits the unit's table slot to textSubmitTargetIfSet, when the unit is not null. */
void unitTargetApplyIfSet(BattleUnit *targetBattleUnit) {
    if (targetBattleUnit != 0) {
        textSubmitTargetIfSet(targetBattleUnit->stats->tblSlot);
    }
}

s32 textSubmitNotAllFlagged(void);
s32 textSubmitAllFlagged(void);

/* Submits textSubmitAllFlagged when every non-null unit of side 0 has targeting flag 0x4000, else textSubmitNotAllFlagged. */
void unitTableUpdateFlagged(void) {
    BattleUnit **units;
    s32 battleUnitCount;
    s32 allFlagged;
    BattleUnit **cursor;
    s32 remaining;
    BattleUnit *battleUnit;

    battleUnitCount = unitTblGet(0, &units);
    allFlagged = 1;
    if (battleUnitCount > 0) {
        cursor = units;
        remaining = battleUnitCount;
        do {
            battleUnit = *cursor;
            cursor += 1;
            if (battleUnit != 0) {
                allFlagged = !(battleUnit->targetingFlags & 0x4000) ? 0 : allFlagged;
            }
            remaining -= 1;
        } while (remaining != 0);
    }
    if (allFlagged != 0) {
        textSubmitAllFlagged();
        return;
    }
    textSubmitNotAllFlagged();
}

s32 textFinishScene(void);

/* Finishes the scene through textFinishScene. */
void unitTargetFinishScene(void) {
    textFinishScene();
}

s32 textSubmitTargetTertiary(s16 targetId);

/* Submits the unit's table slot to textSubmitTargetTertiary. */
void unitTargetApplyTertiary(BattleUnit *targetBattleUnit) {
    textSubmitTargetTertiary(targetBattleUnit->stats->tblSlot);
}
