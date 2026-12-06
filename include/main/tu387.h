/* header_harvest: hand-maintained (owner header of main/tu387; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU387_H
#define INCLUDE_MAIN_TU387_H

/* Functions of main/tu387 used by other TUs. */

#include "shared.h"

s32 seIsEnabled(void);
void seNoop(void);
void seSystemInit(void);
void seFrameUpdate(void);
void seSettingsHookUpdate(void);
void seSystemShutdown(void);
s32 seIsInitialized(void);

#endif /* INCLUDE_MAIN_TU387_H */
