/* header_harvest: hand-maintained (the functions of ov02/tu010). */
#ifndef INCLUDE_OV02_TU010_H
#define INCLUDE_OV02_TU010_H

#include "shared.h"

u8 *batUnitNameGet(s32 entryNumber);
u8 *ov02ActionEntryTextGet(s32 entryNumber, s32 field);
u8 *ov02TargetEntryTextGet(s32 entryNumber, s32 field);
u8 *ov02TemplateEntryTextGet(s32 entryNumber, s32 field);
u8 *ov02ProfileEntryTextGet(s32 entryNumber, s32 field);
u8 *ov02DefEntryTextGet(s32 entryNumber, s32 field);
u8 *ov02SequenceEntryTextGet(s32 entryNumber, s32 field);
u8 *ov02EffectEntryTextGet(s32 entryNumber, s32 field);
u8 *ov02MotionEntryTextGet(s32 entryNumber, s32 field);
u8 *ov02CommandNameByKind(s32 kind, s32 entryNumber);
u8 *ov02EquipmentNameByKind(s32 kind, s32 entryNumber);

#endif /* INCLUDE_OV02_TU010_H */
