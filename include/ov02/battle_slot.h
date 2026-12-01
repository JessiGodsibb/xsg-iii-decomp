/* header_harvest: hand-maintained (the functions of ov02/battle_slot). */
#ifndef INCLUDE_OV02_BATTLE_SLOT_H
#define INCLUDE_OV02_BATTLE_SLOT_H

#include "shared.h"

void battleCallbackSlotRelease(void *slot);
void *battleCallbackSlotClaim(void);
void battleCallbackSlotsClear(void);
void battleCallbackSlotsRunUpdate(void);
int battleSlotClaim(int *claimFlags);
void battleSlotClear(void *slot);

#endif /* INCLUDE_OV02_BATTLE_SLOT_H */
