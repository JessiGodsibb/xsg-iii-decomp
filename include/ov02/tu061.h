/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_OV02_TU061_H
#define INCLUDE_OV02_TU061_H

/* The command queue of a battle unit, as ov02/tu061 hands it out. */

#include "main/res_get_path.h"

void unitCommandQueuePush(BattleUnit *battleUnit, BattleUnitCommand *command);
void unitCommandQueueReset(BattleUnit *battleUnit);
int unitCommandQueueDone(BattleUnit *battleUnit);

#endif /* INCLUDE_OV02_TU061_H */
