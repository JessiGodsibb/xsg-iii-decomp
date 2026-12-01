/* header_harvest: hand-maintained (the functions of ov02/tu011). */
#ifndef INCLUDE_OV02_TU011_H
#define INCLUDE_OV02_TU011_H

#include "ov02/tu071.h"
#include "shared.h"

s32 battleAttackCodeFromFlags(s32 attackFlags);
void unitSpawnSef(BattleUnitSide *battleUnit, s32 category, s32 event);
void unitSendAttackSefs(BattleUnitSide *battleUnit);
void unitRestartAttackSefs(BattleUnitSide *battleUnit);

#endif /* INCLUDE_OV02_TU011_H */
