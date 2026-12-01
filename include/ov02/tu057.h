/* header_harvest: hand-maintained (the functions of ov02/tu057). */
#ifndef INCLUDE_OV02_TU057_H
#define INCLUDE_OV02_TU057_H

#include "main/battle_shared.h"
#include "shared.h"
#include "ov02/tu003.h"
#include "ov02/tu060.h"

void ov02BattleCountersClear(void);
Ov02BattleCounterBlock *ov02BattleCountersGet(void);
void counterBlockIncrementBoost(void);
void counterBlockIncrementById(s32 counterId);
void battleCountersAddAction(BattleUnit *actorUnit, CombatCommand *command, s32 id);

#endif /* INCLUDE_OV02_TU057_H */
