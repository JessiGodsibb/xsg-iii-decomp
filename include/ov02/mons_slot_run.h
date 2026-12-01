/* header_harvest: hand-maintained (the functions of ov02/mons_slot_run). */
#ifndef INCLUDE_OV02_MONS_SLOT_RUN_H
#define INCLUDE_OV02_MONS_SLOT_RUN_H

#include "ov02/tu025.h"

#include "shared.h"

void battleTaskRelease(void *task);
void monsSlotClearAll(void);
void monsSlotRunDraw(void);
void monsSlotRunUpdate(void);
CallbackSlot *monsSlotClaim(void);

#endif /* INCLUDE_OV02_MONS_SLOT_RUN_H */
