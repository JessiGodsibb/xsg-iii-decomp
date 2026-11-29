/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU100_H
#define INCLUDE_MAIN_TU100_H

#include "shared.h"

/* Voice cue command of the sound effect player (see main/tu100.c). */
void soundCueSeCommand(s32 cueGroup, s32 cueMode, s32 soundId, Vector4 *pos);

/* Sets two driver parameters and copies the group tags of the bank named bankName. */
void soundBankTagsSet(int driverParamFirst, int driverParamSecond, signed char *bankName);

#endif
