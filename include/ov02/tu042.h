/* header_harvest: hand-maintained (the functions of ov02/tu042). */
#ifndef INCLUDE_OV02_TU042_H
#define INCLUDE_OV02_TU042_H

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

#endif /* INCLUDE_OV02_TU042_H */
