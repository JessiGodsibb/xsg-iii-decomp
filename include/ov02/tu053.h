/* header_harvest: hand-maintained (the functions of ov02/tu053). */
#ifndef INCLUDE_OV02_TU053_H
#define INCLUDE_OV02_TU053_H

#include "ov02/tu060.h"
#include "ov02/tu071.h"
#include "shared.h"

void sbLastResultClear(void);
s32 sbLastResultGet(void);
void unitThinkStart(BattleUnit *unit);
void unitThinkBoost(BattleUnit *unit);
s32 unitParaFieldGet(s32 unitIndex, s32 fieldId);
void unitParaFieldSet(s32 index, s32 field, s32 value);
s32 boostGaugeGetSlot(s32 gaugeIndex, s32 gaugeFieldId);
void boostGaugeSetField(s32 gaugeIndex, s32 gaugeFieldId, s32 gaugeByteValue);
void unitThinkEnemy(BattleUnitSide *unit);

#endif /* INCLUDE_OV02_TU053_H */
