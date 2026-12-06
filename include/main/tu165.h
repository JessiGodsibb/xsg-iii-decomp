/* header_harvest: hand-maintained (owner header of main/tu165; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU165_H
#define INCLUDE_MAIN_TU165_H

/* Functions of main/tu165 used by other TUs. */

#include "shared.h"

void recordFlushEmpty(void);
void recordClearEmpty(void);
s32 recordIsLoaded(void);
void xcLoadOptionalBlockPointers(void);

#endif /* INCLUDE_MAIN_TU165_H */
