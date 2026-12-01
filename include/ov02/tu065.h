/* header_harvest: hand-maintained (the functions of ov02/tu065). */
#ifndef INCLUDE_OV02_TU065_H
#define INCLUDE_OV02_TU065_H

#include "shared.h"

void soundSlotsShutdown(void);
s32 soundSlotsAllFree(void);
void soundGroupOnClearFlag(void);
void soundGroupOffSetFlag(void);
void soundSlotsInit(void);

#endif /* INCLUDE_OV02_TU065_H */
