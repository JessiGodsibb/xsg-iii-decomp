/* header_harvest: hand-maintained (owner header of main/tu392; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU392_H
#define INCLUDE_MAIN_TU392_H

/* Functions of main/tu392 used by other TUs. */

#include "shared.h"

void func_002D3D38(void);
void releaseStateBuffers(void);
s32 soundFlagAIsSet(void);
void frameStateUpdate(void);
void soundDriverInit(void);

#endif /* INCLUDE_MAIN_TU392_H */
