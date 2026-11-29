#ifndef INCLUDE_OV04_TU004_H
#define INCLUDE_OV04_TU004_H

#include "ov04/screen_mode_control.h"

/* Functions of ov04/tu004.c that other OV04 files call. */
void boardCellCenter(EntryCoord *coord, TransformPosition *position);
void boardLoadStart(s16 stage, s16 mode);
void effectRestartFromTable(void);
int func_00A8D1B0(s16 destination, s16 stage);
int func_00A8D5A8(s16 actorIndex);
s32 boardLacksKindC(void);
void boardLiftsUpdate(void);
void func_00A87A98(void);
void func_00A886B0(s16);
void func_00A8CBB0(s16 source, s16 stage);

#endif
