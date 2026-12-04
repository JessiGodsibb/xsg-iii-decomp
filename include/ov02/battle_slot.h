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

/* Flags of a callback slot and the slot count of a callback slot table. */
#define BATTLE_SLOT_CLAIM 0x1
#define BATTLE_SLOT_SKIP_UPDATE 0x2
#define BATTLE_SLOT_SKIP_DRAW 0x4
#define BATTLE_CALLBACK_SLOT_COUNT 2

#endif /* INCLUDE_OV02_BATTLE_SLOT_H */
