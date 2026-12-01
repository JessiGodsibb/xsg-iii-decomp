/* header_harvest: hand-maintained (the functions of ov02/tu050). */
#ifndef INCLUDE_OV02_TU050_H
#define INCLUDE_OV02_TU050_H

#include "ov02/tu060.h"
#include "shared.h"
#include "ov02/tu003.h"

s32 statCodeFromIndex(s32 statNumber);
s32 statFlagBitIndex(u32 mask);
void calcStatSetBit(BattleUnit *battleUnit, s32 row, s32 statMask, s32 bitIndex);
void calcStatClearBit(BattleUnit *battleUnit, s32 row, s32 unused_arg2, s32 bitIndex);
void battleUnitsApplyStatDelta(void);

void calcTurnEnd(BattleUnit *battleUnit, CombatTarget *target);

#endif /* INCLUDE_OV02_TU050_H */
