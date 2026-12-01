/* header_harvest: hand-maintained (the functions of ov02/tu011). */
#ifndef INCLUDE_OV02_TU011_H
#define INCLUDE_OV02_TU011_H

#include "ov02/tu071.h"
#include "shared.h"
#include "ov02/tu060.h"
#include "ov02/tu003.h"

s32 battleAttackCodeFromFlags(s32 attackFlags);
void unitSpawnSef(BattleUnit *battleUnit, s32 category, s32 event);
void unitSendAttackSefs(BattleUnit *battleUnit);
void unitRestartAttackSefs(BattleUnit *battleUnit);
void battleUnitRefreshActionCode(BattleUnit *battleUnit);
void unitUpdateStatSefs(BattleUnit *battleUnit);
void combatSessionSpawnSef(CombatSession *session);

#endif /* INCLUDE_OV02_TU011_H */
