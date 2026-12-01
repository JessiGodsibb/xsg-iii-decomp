/* header_harvest: hand-maintained (the functions of ov02/tu010). */
#ifndef INCLUDE_OV02_TU010_H
#define INCLUDE_OV02_TU010_H

#include "shared.h"

char *batUnitNameGet(s32 entryNumber);
char *ov02ActionEntryTextGet(s32 entryNumber, s32 field);
char *ov02TargetEntryTextGet(s32 entryNumber, s32 field);
char *ov02TemplateEntryTextGet(s32 entryNumber, s32 field);
char *ov02ProfileEntryTextGet(s32 entryNumber, s32 field);
char *ov02DefEntryTextGet(s32 entryNumber, s32 field);
char *ov02SequenceEntryTextGet(s32 entryNumber, s32 field);
char *ov02EffectEntryTextGet(s32 entryNumber, s32 field);
char *ov02MotionEntryTextGet(s32 entryNumber, s32 field);
char *ov02CommandNameByKind(s32 kind, s32 entryNumber);
char *ov02RecordNameByKind(s32 kind, s32 entryNumber);
char *ov02ChunkedEntryTextGet(s32 entryNumber, s32 field);
char *ov02ItemEntryTextGet(s32 entryNumber, s32 field);

char *ov02SlotEntryTextGet(s32 entryNumber, s32 field);
char *ov02BattleSlotTextGet(s32 entryNumber, s32 field);
char *ov02PoolEntryTextGet(s32 entryNumber, s32 field);
char *ov02PairEntryTextGet(s32 set, s32 entryNumber, s32 field);
char *ov02SmallEntryTextGet(s32 entryNumber, s32 field);
char *stringTableGet(s32 stringId);

#endif /* INCLUDE_OV02_TU010_H */
