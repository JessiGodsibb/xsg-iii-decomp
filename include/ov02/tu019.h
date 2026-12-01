/* header_harvest: hand-maintained (the functions of ov02/tu019). */
#ifndef INCLUDE_OV02_TU019_H
#define INCLUDE_OV02_TU019_H

#include "ov02/tu071.h"
#include "shared.h"
#include "ov02/tu060.h"

/* Where a command menu of a unit was left: the line and the entry number on it. */
typedef struct TargetingSlot {
    s32 line;                           /* +0x00 */
    s32 entryNumber;                    /* +0x04 */
} TargetingSlot;

void targetingSlotTablesReset(void);
void slotEntryClearIfFlag(BattleUnit *targetingUnit);
void slotEntryClearUnlessFlag(BattleUnit *targetingUnit);
void targetingSlotSet(BattleUnit *unit, s32 mode, s32 first, s32 second);
TargetingSlot *targetingSlotGet(BattleUnit *unit, s32 mode);

#endif /* INCLUDE_OV02_TU019_H */
