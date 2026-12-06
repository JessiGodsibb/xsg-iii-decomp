/* header_harvest: hand-maintained (the battle text functions of main/tu238). */
#ifndef INCLUDE_MAIN_TU238_H
#define INCLUDE_MAIN_TU238_H

#include "shared.h"

void textSubmitSlotPairByLevel(s32 actorSlotA, s32 actorSlotB);
void textSubmitIndexEntry(s32 actorSlotA, s32 actorSlotB);
void textSubmitIndexOrRandomEntry(s32 actorSlotA, s32 actorSlotB);
void textSubmitScoredEntry(s32 actorSlotA, s32 actorSlotB);
void textSubmitBandEntry1500(s32 actorSlot);
void textSubmitBandEntry1830(s32 actorSlot);
void textSubmitBandEntryWithFallback1500(s32 actorSlot);
void textSubmitBandEntryWithFallback1830(s32 actorSlot);
void battleCameraSetupSpecialMove(void);

#endif /* INCLUDE_MAIN_TU238_H */
