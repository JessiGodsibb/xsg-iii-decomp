/* header_harvest: hand-maintained (its types and prototypes are written by hand; the harvest would drop them). */
#ifndef INCLUDE_OV02_MONS_SLOT_H
#define INCLUDE_OV02_MONS_SLOT_H

#include "shared.h"
#include "ov02/tu018.h"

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
struct MonsActorRecord *monsterSpawn(void *initArgument);
int monsterRelease(struct MonsActorRecord *monster);
int monsActiveSlotsGet(struct MonsActorRecord ***activeSlotsOut);
void monsColorStore(DoublewordVector4 *color);
void monsSlotHideActor(struct MonsActorRecord *monster);
void monsSlotShowActor(struct MonsActorRecord *monster);

#endif /* INCLUDE_OV02_MONS_SLOT_H */
