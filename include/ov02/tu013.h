/* header_harvest: hand-maintained (the functions of ov02/tu013). */
#ifndef INCLUDE_OV02_TU013_H
#define INCLUDE_OV02_TU013_H

#include "shared.h"

u16 ov02GetU16Entry(s32 tableRow);
s32 ov02BattleSlotCountGet(s32 dropId);
void ov02AdjustRollDown(s32 dropCategory, s32 dropId);
void ov02AdjustRollUp(s32 dropCategory, s32 dropId);

#endif /* INCLUDE_OV02_TU013_H */
