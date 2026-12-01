/* header_harvest: hand-maintained (the functions of ov02/tu017). */
#ifndef INCLUDE_OV02_TU017_H
#define INCLUDE_OV02_TU017_H

#include "main/battle_shared.h"
#include "ov02/tu071.h"
#include "shared.h"

void ov02ExpRecordsInit(void);
Ov02ExpRecord *ov02GetExpRecord(s32 recordNumber);
s32 ov02SlotFlagSet(s32 recordNumber, s32 flagNumber);
s32 ov02SlotFlagIsSet(s32 recordNumber, s32 flagNumber);
s32 ov02ExpRecordFlagIsSet(s32 recordNumber, s32 flagNumber);
s32 ov02ItemFlagIsSet(s32 recordNumber, s32 slotNumber);
s32 ov02ActionKeyAdd(s32 recordNumber, s32 ownerSlot);
s32 ov02ActionKeyIsHeld(s32 recordNumber, s32 ownerSlot);
void ov02ActionCountIncrement(s32 recordNumber, s32 key);
s32 ov02LevelFromPoints(s32 expPoints);
s32 ov02SlotLevelGet(s32 slotNumber);
s32 ov02ExpAdd(s32 key, s32 gain);
void ov02GrowthApply(s32 key);
void ov02AddRecordPoints(s32 recordNumber, s32 pointsDelta);
s32 battleSlotAmountGet(BattleUnitSide *attacker, BattleUnitSide *unit, s32 slotNumber, s32 kind);

Ov02ExpRecord *ov02GetExpRecord(s32 recordNumber);
s32 ov02ExpRecordFlagSet(s32 recordNumber, s32 flagNumber);
s32 ov02ExpRecordFlagIsSet(s32 recordNumber, s32 flagNumber);

#endif /* INCLUDE_OV02_TU017_H */
