/* header_harvest: hand-maintained (the functions of ov02/tu061). */
#ifndef INCLUDE_OV02_TU061_H
#define INCLUDE_OV02_TU061_H

#include "ov02/tu060.h"
#include "ov02/tu006.h"
#include "main/res_get_path.h"

void unitReleaseResources(BattleUnit *battleUnit);
int unitCommandQueueDone(BattleUnit *battleUnit);
void unitCommandQueueReset(BattleUnit *battleUnit);
void unitCommandQueuePush(BattleUnit *battleUnit, BattleUnitCommand *command);

#endif /* INCLUDE_OV02_TU061_H */
