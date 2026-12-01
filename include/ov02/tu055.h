/* header_harvest: hand-maintained (the functions of ov02/tu055). */
#ifndef INCLUDE_OV02_TU055_H
#define INCLUDE_OV02_TU055_H

#include "ov02/tu003.h"
#include "ov02/tu060.h"

void battleTargetPickLastPassing(BattleUnit *attacker, BattleCommand *targetChoice);
void battleTargetPickLastPassingAlt(BattleUnit *attacker, BattleCommand *targetChoice);
void battleTargetPickLowest80(BattleUnit *attacker, BattleCommand *targetChoice);

#endif /* INCLUDE_OV02_TU055_H */
