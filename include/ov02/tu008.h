/* header_harvest: hand-maintained (the functions of ov02/tu008). */
#ifndef INCLUDE_OV02_TU008_H
#define INCLUDE_OV02_TU008_H

#include "ov02/tu071.h"
#include "shared.h"
#include "ov02/tu060.h"
#include "ov02/tu003.h"

void ov02RecordQueueClear(void);
void recordQueueShowTargets(BattleUnit *unit);
BattleUnit *ov02RecordPeekNext(BattleUnit *unit);
void ov02RecordNoOp(void);
BattleUnit *ov02RecordQueueCursorValue(BattleUnit *unit);
void recordQueueBuildTargets(BattleUnit *unit, CombatCommand *entry);

#endif /* INCLUDE_OV02_TU008_H */
