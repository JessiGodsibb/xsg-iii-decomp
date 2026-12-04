/* header_harvest: hand-maintained (the functions of ov02/command_usable). */
#ifndef INCLUDE_OV02_COMMAND_USABLE_H
#define INCLUDE_OV02_COMMAND_USABLE_H

#include "ov02/tu060.h"
#include "shared.h"

s32 unitSlotUsable(BattleUnit *battleUnit, s32 itemNumber);
s32 unitStatUsable(BattleUnit *battleUnit, s32 statNumber);
s32 unitRecordSlotUsable(BattleUnit *battleUnit, s32 slotNumber);
s32 unitStockSlotUsable(BattleUnit *battleUnit, s32 actionNumber);

#endif /* INCLUDE_OV02_COMMAND_USABLE_H */
