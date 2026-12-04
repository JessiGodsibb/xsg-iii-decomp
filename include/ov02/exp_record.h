/* header_harvest: hand-maintained (the functions of ov02/exp_record). */
#ifndef INCLUDE_OV02_EXP_RECORD_H
#define INCLUDE_OV02_EXP_RECORD_H

#include "main/battle_shared.h"
#include "ov02/robo.h"
#include "shared.h"
#include "ov02/tu060.h"
#include "ov02/battle_data_records.h"

void expRecordsInit(void);
ExpRecord *expRecordGet(s32 recordNumber);
s32 slotFlagSet(s32 recordNumber, s32 flagNumber);
s32 slotFlagIsSet(s32 recordNumber, s32 flagNumber);
s32 expRecordFlagIsSet(s32 recordNumber, s32 flagNumber);
s32 battleItemFlagIsSet(s32 recordNumber, s32 slotNumber);
s32 battleItemFlagSet(s32 recordNumber, s32 itemId);
s32 actionKeyAdd(s32 recordNumber, s32 ownerSlot);
s32 battleActionKeyIsHeld(s32 recordNumber, s32 ownerSlot);
void actionCountIncrement(s32 recordNumber, s32 key);
s32 levelFromExpPoints(s32 expPoints);
s32 slotLevelGet(s32 slotNumber);
s32 battleGetClampedLevel(s32 recordNumber, s32 key);
s32 expAdd(s32 key, s32 gain);
void growthApply(s32 key);
void recordPointsAdd(s32 recordNumber, s32 pointsDelta);
s32 battleSlotAmountGet(BattleUnit *attacker, BattleUnit *unit, s32 slotNumber, s32 kind);
s32 expRecordFlagSet(s32 recordNumber, s32 flagNumber);
void battleSlotApply(BattleUnit *attacker, BattleUnit *unit, s32 slotNumber);
s32 battleGetRecordClass(BattleUnit *unit, BattleUnit *target, s32 slotNumber);
LearnGroupEntry *groupEntryApply(s32 key, s32 groupNumber);

#endif /* INCLUDE_OV02_EXP_RECORD_H */
