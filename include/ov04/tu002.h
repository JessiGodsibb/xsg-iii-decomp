#ifndef INCLUDE_OV04_TU002_H
#define INCLUDE_OV04_TU002_H

#include "ov04/screen_mode_control.h"
#include "main/xgl_2.h"

/* Functions of ov04/tu002.c that other OV04 files call. */
void actorTableQueryPosition(s16 actorIndex, EntryCoord *cell, f32 deltaX, f32 deltaY, f32 deltaZ);
void actorTableRemoveRange(s16 first, s16 last);
int actorTableSpawn(s16 character, signed char playSound);
void actorTablePushOut(s16 actorIndex);
void actorTableExpireLongest(void);
s16 actorTableCountActive(void);
void uwamonoProjectToScreen(const Vector4 *query, ScreenVector4 *position);

void actorTableStartAppear(s16 actorIndex);

void actorTableEnterGoal(s16 actorIndex, EntryCoord *cell);

s32 actorTableStepSpawn(s16 actorIndex);
f32 liftBottomAtPoint(Vector4 *point, s16 liftIndex);
s32 actorTableStepMotion(s16 actorIndex);
void actorTableStartCharacterSwap(s16 actorIndex);
void actorTablePushOutAll(void);
void boardCellAtPosition(TransformPosition *position, EntryCoord *cell);
void actorTableNoopFrame128(TransformPosition *points, TransformPosition *end, s32 count);
void actorTableNoopEnd(TransformPosition *point, s32 kind, f32 scale);
void actorTableNoopTick(TransformPosition *startPosition, TransformPosition *endPosition, s32 tickInterval);

f32 actorTableStandHeight(s16 actorIndex, s16 standIndex);
void actorTableNoopReset(void);
s32 stageCheckGameOver(void);
void boardCameraUpdate(void);

#endif
