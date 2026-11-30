#ifndef INCLUDE_OV04_TU007_H
#define INCLUDE_OV04_TU007_H

#include "shared.h"

/* Functions of ov04/tu007.c that other OV04 files call. */
void actorTableStartChannelSelector(s16 actorIndex, s16 actorSelector);
void transformSlotSetup(s16 slot, s16 kind, const Vector4 *position, f32 scale);
void transformParticleSpawn(s16 kind, Vector4 *position, f32 x, f32 y, f32 z, f32 scale);
void actorTableStartChannelValue(s16 actorIndex, s16 actorSelector, f32 channelValue);

void actorTableStartChannelValue(s16 actorIndex, s16 actorSelector, f32 channelValue);

void textTemplatesInit(void);

#endif
