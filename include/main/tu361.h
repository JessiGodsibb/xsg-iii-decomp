/* header_harvest: hand-maintained (the scene state functions of main/tu361). */
#ifndef INCLUDE_MAIN_TU361_H
#define INCLUDE_MAIN_TU361_H

#include "shared.h"

struct XenoActor;

void sceneStateFlush(struct XenoActor *actor, s32 channelMask);
void sceneStateSetup(char *text, s32 drawFlagB, s32 drawFlagA);
void sceneStateClear(void);
void sceneTableSettle(struct XenoActor *actor);
void seVoiceEntriesReset(void);

#endif /* INCLUDE_MAIN_TU361_H */
