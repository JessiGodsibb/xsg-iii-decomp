/* header_harvest: hand-maintained (the functions of ov02/tu052). */
#ifndef INCLUDE_OV02_TU052_H
#define INCLUDE_OV02_TU052_H

#include "ov02/tu003.h"
#include "ov02/tu071.h"
#include "shared.h"
#include "ov02/tu060.h"

s32 combatSessionCollectTargets(Combatant *record, BattleUnit *value);
s32 unitCanBeTargeted(Combatant *record, BattleUnit *unit);
s32 combatSessionPickTargets(Combatant *record, BattleUnit *value);

#endif /* INCLUDE_OV02_TU052_H */
