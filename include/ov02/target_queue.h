/* header_harvest: hand-maintained (the functions of ov02/target_queue). */
#ifndef INCLUDE_OV02_TARGET_QUEUE_H
#define INCLUDE_OV02_TARGET_QUEUE_H

#include "ov02/robo.h"
#include "shared.h"
#include "ov02/tu060.h"
#include "ov02/calc_hit.h"

void battleRecordQueueClear(void);
void recordQueueShowTargets(BattleUnit *unit);
BattleUnit *battleRecordPeekNext(BattleUnit *unit);
void battleRecordNoOp(void);
BattleUnit *recordQueueCursorValue(BattleUnit *unit);
void recordQueueBuildTargets(BattleUnit *unit, CombatCommand *entry);

#endif /* INCLUDE_OV02_TARGET_QUEUE_H */
