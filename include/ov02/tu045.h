/* header_harvest: hand-maintained (the functions of ov02/tu045). */
#ifndef INCLUDE_OV02_TU045_H
#define INCLUDE_OV02_TU045_H

#include "ov02/tu003.h"
#include "shared.h"

void combatSessionSetupChain(CombatSession *state);
void battleStateEnterStep2(s32 *battleStateStep);
void battleStateEnterStep3(s32 *battleStateStep);

#endif /* INCLUDE_OV02_TU045_H */
