#ifndef INCLUDE_OV04_TU002_H
#define INCLUDE_OV04_TU002_H

#include "ov04/screen_mode_control.h"
#include "main/xgl_2.h"

/* Functions of ov04/tu002.c that other OV04 files call. */
void actorTableQueryPosition(s16 actorIndex, EntryCoord *cell, f32 deltaX, f32 deltaY, f32 deltaZ);
void actorTableRemoveRange(s16 first, s16 last);
int func_00A83C20(s16 actorIndex, signed char playSound);
void func_00A84870(s16 actorIndex);
void actorTableExpireLongest(void);
void uwamonoProjectToScreen(const Vector4 *query, ScreenVector4 *position);

#endif
