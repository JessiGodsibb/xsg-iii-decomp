/* header_harvest: hand-maintained (the functions of ov02/tu043). */
#ifndef INCLUDE_OV02_TU043_H
#define INCLUDE_OV02_TU043_H

#include "shared.h"

void sbScriptImageInit(void);
void scriptImageBlocksAlloc(void);
s32 handleMakeType01(s32 battleHandleIndex);
void actionDispatchDefault(s32 kind, s32 value);
void unitModelLoad(s32 kind, s32 value);
void unitModelPreload(s32 actionKind, s32 actionValue);
s32 RgBxxGetTexNum(s32 unusedKind);
s32 RgBxxGetAltTexBase(s32 unusedId);
void actionModelLoad(s32 kind, s32 value);
s32 handleMakeType06(s32 battleHandleIndex);
void ov02DataSectionsLoad(void);

#endif /* INCLUDE_OV02_TU043_H */
