/* header_harvest: hand-maintained (the functions of ov02/unit_target_submit). */
#ifndef INCLUDE_OV02_UNIT_TARGET_SUBMIT_H
#define INCLUDE_OV02_UNIT_TARGET_SUBMIT_H

#include "ov02/tu060.h"
#include "shared.h"

void unitTableUpdateFlagged(void);
void unitTargetFinishScene(void);
void unitTargetApplyIfSet(BattleUnit *targetBattleUnit);
void unitTargetApplyLatched(BattleUnit *targetBattleUnit);
void unitTargetApplyLatchedSecond(BattleUnit *targetBattleUnit);
void unitTargetApplyPrimary(BattleUnit *targetBattleUnit);
void unitTargetApplySecondary(BattleUnit *targetBattleUnit);
void unitTargetApplyTertiary(BattleUnit *targetBattleUnit);

#endif /* INCLUDE_OV02_UNIT_TARGET_SUBMIT_H */
