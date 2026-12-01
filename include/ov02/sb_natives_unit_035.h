/* header_harvest: hand-maintained (the functions of ov02/sb_natives_unit_035). */
#ifndef INCLUDE_OV02_SB_NATIVES_UNIT_035_H
#define INCLUDE_OV02_SB_NATIVES_UNIT_035_H

#include "main/xenoActor.h"
#include "shared.h"

void monsActorSetFog(DoublewordVector4 *pos, DoublewordVector4 *dir);
void unitTblBodySetFog(DoublewordVector4 *pos, DoublewordVector4 *dir);
void runtimeFogPtrGet(DoublewordVector4 **pos, DoublewordVector4 **dir);
XenoLight *lightBlockGet(void);

#endif /* INCLUDE_OV02_SB_NATIVES_UNIT_035_H */
