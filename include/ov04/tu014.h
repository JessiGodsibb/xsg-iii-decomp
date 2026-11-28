#ifndef INCLUDE_OV04_TU014_H
#define INCLUDE_OV04_TU014_H

#include "shared.h"

/* Functions of ov04/tu014.c that other OV04 files call. */
void actorVoicePlay(s16 actorIndex, s16 sound);
int soundPlay(s16 actorIndex, s16 bank, int track);
int func_00A9D770(s16 actorIndex, s16 bank, int track);
void func_00A9D408(s16 stage);
void soundCueByKind(s16 cueGroup, s16 voiceOffset);

#endif
