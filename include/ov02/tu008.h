/* header_harvest: hand-maintained (the functions of ov02/tu008). */
#ifndef INCLUDE_OV02_TU008_H
#define INCLUDE_OV02_TU008_H

#include "ov02/tu071.h"

void ov02RecordQueueClear(void);
void recordQueueShowTargets(BattleUnitSide *unit);
BattleUnitSide *ov02RecordPeekNext(BattleUnitSide *unit);
void ov02RecordNoOp(void);

#endif /* INCLUDE_OV02_TU008_H */
