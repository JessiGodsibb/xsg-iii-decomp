/* header_harvest: hand-maintained (the functions of ov02/battle_drop_action). */
#ifndef INCLUDE_OV02_BATTLE_DROP_ACTION_H
#define INCLUDE_OV02_BATTLE_DROP_ACTION_H

#include "ov02/calc_hit.h"
#include "ov02/tu060.h"
#include "shared.h"

void battleDropActionArm(Combatant *unit);
s32 battleDropActionUpdate(Combatant *attacker);
void battleDropRequestArm(int handle);
s32 battleDropRequestConsume(void);
void battleUnitRollFirstDrop(BattleUnit *battleUnit, int percent);
s32 battleDropMessageDone(void);

#endif /* INCLUDE_OV02_BATTLE_DROP_ACTION_H */
