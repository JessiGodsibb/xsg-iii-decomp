/* header_harvest: hand-maintained (the functions of ov02/tu049). */
#ifndef INCLUDE_OV02_TU049_H
#define INCLUDE_OV02_TU049_H

#include "ov02/tu003.h"
#include "ov02/tu060.h"
#include "shared.h"

void battleDropActionArm(Combatant *unit);
s32 battleDropActionUpdate(Combatant *attacker);
void battleDropRequestArm(int handle);
s32 battleDropRequestConsume(void);
void battleUnitRollFirstDrop(BattleUnit *battleUnit, int percent);
s32 battleDropMessageDone(void);

#endif /* INCLUDE_OV02_TU049_H */
