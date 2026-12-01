/* header_harvest: hand-maintained (the functions of ov02/tu048). */
#ifndef INCLUDE_OV02_TU048_H
#define INCLUDE_OV02_TU048_H

#include "ov02/tu060.h"
#include "shared.h"

void soundSlotTableClear(void);
void soundSlotSystemReset(void);
void soundSlotHandleClear(s32 soundSlot);
void soundSlotSystemInit(void);
s32 soundSlotLoadNext(void);
s32 soundSlotLoadUpdate(void);
void soundSlotStateSet(void *currentValue);
void soundSlotReleaseCurrent(void);
void soundSlotLoadEvent(void *bank);
void soundSlotStopEvent(void);
void soundSlotVoiceStart(s32 soundSlot, s32 idOffset);
void soundSlotVoiceStop(s32 soundSlot, s32 idOffset);
void unitSoundSlotStart(BattleUnit *battleUnit, s32 number);
void soundSlotStartIfFlag(void);
void soundSlotStartPrimary(s32 soundId);
s32 soundSlotPrimaryActive(void);
void unitSoundPlayRandom(s32 soundKind);
void soundToggleReset(void);
s32 soundSlotAlternateStart(void);

#endif /* INCLUDE_OV02_TU048_H */
