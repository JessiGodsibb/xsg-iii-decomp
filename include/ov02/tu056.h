/* header_harvest: hand-maintained (the functions of ov02/tu056). */
#ifndef INCLUDE_OV02_TU056_H
#define INCLUDE_OV02_TU056_H

#include "ov02/tu060.h"
#include "shared.h"

void unitRollBoostByEntry(BattleUnit *unit);
void ov02EmptyHook(BattleUnit *unit);
void unitRollBoost(BattleUnit *owner, s32 percent);

#endif /* INCLUDE_OV02_TU056_H */
