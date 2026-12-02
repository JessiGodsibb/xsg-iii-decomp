/* header_harvest: hand-maintained (the functions of ov02/tu013). */
#ifndef INCLUDE_OV02_TU013_H
#define INCLUDE_OV02_TU013_H

#include "shared.h"

u16 ov02GetU16Entry(s32 tableRow);
s32 ov02ItemCountGet(s32 itemId);
void ov02InventoryTakeOne(s32 category, s32 itemId);
void ov02InventoryAddOne(s32 category, s32 itemId);

#endif /* INCLUDE_OV02_TU013_H */
