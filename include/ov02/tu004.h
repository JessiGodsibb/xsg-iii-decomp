/* header_harvest: hand-maintained (the functions of ov02/tu004). */
#ifndef INCLUDE_OV02_TU004_H
#define INCLUDE_OV02_TU004_H

#include "ov02/tu060.h"
#include "shared.h"

s32 unitSlotUsable(BattleUnit *battleUnit, s32 itemNumber);
s32 unitStatUsable(BattleUnit *battleUnit, s32 statNumber);
s32 unitRecordSlotUsable(BattleUnit *battleUnit, s32 slotNumber);
s32 unitStockSlotUsable(BattleUnit *battleUnit, s32 actionNumber);

#endif /* INCLUDE_OV02_TU004_H */
