/* header_harvest: hand-maintained (the functions of ov02/battle_text). */
#ifndef INCLUDE_OV02_BATTLE_TEXT_H
#define INCLUDE_OV02_BATTLE_TEXT_H

#include "shared.h"

char *batUnitNameGet(s32 entryNumber);
char *battleActionEntryTextGet(s32 entryNumber, s32 field);
char *battleTargetEntryTextGet(s32 entryNumber, s32 field);
char *battleTemplateEntryTextGet(s32 entryNumber, s32 field);
char *battleProfileEntryTextGet(s32 entryNumber, s32 field);
char *battleDefEntryTextGet(s32 entryNumber, s32 field);
char *battleSequenceEntryTextGet(s32 entryNumber, s32 field);
char *battleEffectEntryTextGet(s32 entryNumber, s32 field);
char *battleMotionEntryTextGet(s32 entryNumber, s32 field);
char *battleCommandNameByKind(s32 kind, s32 entryNumber);
char *battleRecordNameByKind(s32 kind, s32 entryNumber);
char *battleChunkedEntryTextGet(s32 entryNumber, s32 field);
char *battleItemEntryTextGet(s32 entryNumber, s32 field);

char *battleSlotEntryTextGet(s32 entryNumber, s32 field);
char *battleSlotTextGet(s32 entryNumber, s32 field);
char *battlePoolEntryTextGet(s32 entryNumber, s32 field);
char *battlePairEntryTextGet(s32 set, s32 entryNumber, s32 field);
char *battleSmallEntryTextGet(s32 entryNumber, s32 field);
char *stringTableGet(s32 stringId);

#endif /* INCLUDE_OV02_BATTLE_TEXT_H */
