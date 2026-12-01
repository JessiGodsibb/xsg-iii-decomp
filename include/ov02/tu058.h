/* header_harvest: hand-maintained (the functions of ov02/tu058). */
#ifndef INCLUDE_OV02_TU058_H
#define INCLUDE_OV02_TU058_H

#include "shared.h"

void battleCountersDump(s32 arg0);
void battleCountersDumpMode(s32 key, s32 slot);
void splitSecondsToHms(s32 total_seconds, s32 *hours, s32 *minutes, s32 *seconds);
s32 eucToShiftJis(s32 text);

#endif /* INCLUDE_OV02_TU058_H */
