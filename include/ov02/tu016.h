/* header_harvest: hand-maintained (the functions of ov02/tu016). */
#ifndef INCLUDE_OV02_TU016_H
#define INCLUDE_OV02_TU016_H

#include "shared.h"

/* What the battle has dropped so far. */
typedef struct SceneState {
    s32 unk_00;
    s32 unk_04;
    s32 unk_08;
    s32 items[10];                      /* +0x0C */
    s32 counts[10];                     /* +0x34 */
    s32 itemCount;                      /* +0x5C */
    s32 unk_60;
    s32 unk_64;
    s32 unk_68;
} SceneState;

void sceneStateReset(void);

#endif /* INCLUDE_OV02_TU016_H */
