#ifndef INCLUDE_MAIN_TU011_H
#define INCLUDE_MAIN_TU011_H

#include "shared.h"

void Vibration_Stop(void);

void padSetLatchedValue(s32 latchedValue);
void Vibration_Set_Strong(u8 startValue, u8 endValue, s32 framesTotal);

#endif /* INCLUDE_MAIN_TU011_H */
