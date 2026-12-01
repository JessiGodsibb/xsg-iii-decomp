/* header_harvest: hand-maintained (the functions of ov02/tu014). */
#ifndef INCLUDE_OV02_TU014_H
#define INCLUDE_OV02_TU014_H

#include "ov02/tu009.h"

#include "ov02/tu060.h"
#include "shared.h"

void entryWeaponEquip(s32 key, s32 value, s32 index);
void unitApplyStatDeltas(BattleUnit *unit, StatDelta *deltas);
int saveProgressIsLate(void);
void unitApplyEquipment(BattleUnit *unit);

#endif /* INCLUDE_OV02_TU014_H */
