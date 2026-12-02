/* header_harvest: hand-maintained (the functions of ov02/tu015). */
#ifndef INCLUDE_OV02_TU015_H
#define INCLUDE_OV02_TU015_H

#include "main/xenoActor.h"
#include "ov02/tu071.h"
#include "shared.h"

XenoActor **unitActorTableBuild(void);
BattleStats *unitGetValueById(s32 unitId);
void ov02EntryEquip(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void unitUseSlotOnTargets(s32 unitId, s32 targetId, s32 slotId);
void unitUseBattleSlot(s32 unused, s32 value, s32 slotNumber);

#endif /* INCLUDE_OV02_TU015_H */
