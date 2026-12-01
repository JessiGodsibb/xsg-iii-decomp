#ifndef INCLUDE_OV02_MONS_SLOT_H
#define INCLUDE_OV02_MONS_SLOT_H

#include "shared.h"

int rnd(int max);

void monsReadyCountReset(void);
void battleSceneLoop(void);
s32 battleSoftResetPressed(void);
s32 monsSlotNullUpdate(void);
s32 monsReadyCountGet(void);
void monsSlotsReset(void);
void monsColorApply(void);
s32 monsValueGet(void);
int rnd(int upperBound);
int battleRollPercent(int percent);

#endif /* INCLUDE_OV02_MONS_SLOT_H */
