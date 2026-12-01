/* header_harvest: hand-maintained (the functions of ov02/tu057). */
#ifndef INCLUDE_OV02_TU057_H
#define INCLUDE_OV02_TU057_H

#include "main/battle_shared.h"

void ov02BattleCountersClear(void);
Ov02BattleCounterBlock *ov02BattleCountersGet(void);
void counterBlockIncrementEventA(void);

#endif /* INCLUDE_OV02_TU057_H */
