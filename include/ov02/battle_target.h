/* header_harvest: hand-maintained (the functions of ov02/battle_target). */
#ifndef INCLUDE_OV02_BATTLE_TARGET_H
#define INCLUDE_OV02_BATTLE_TARGET_H

#include "ov02/calc_hit.h"
#include "ov02/robo.h"
#include "shared.h"
#include "ov02/tu060.h"

s32 combatSessionCollectTargets(Combatant *record, BattleUnit *value);
s32 unitCanBeTargeted(Combatant *record, BattleUnit *unit);
s32 combatSessionPickTargets(Combatant *record, BattleUnit *value);

#endif /* INCLUDE_OV02_BATTLE_TARGET_H */
