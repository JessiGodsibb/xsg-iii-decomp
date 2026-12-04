/* header_harvest: hand-maintained (the functions of ov02/battle_drops). */
#ifndef INCLUDE_OV02_BATTLE_DROPS_H
#define INCLUDE_OV02_BATTLE_DROPS_H

#include "shared.h"
#include "ov02/tu060.h"

/* What the battle has dropped so far. */
typedef struct SceneState {
    s32 exp;                            /* +0x00 */
    s32 skillPoints;                    /* +0x04 */
    s32 unk_08;
    s32 items[10];                      /* +0x0C */
    s32 counts[10];                     /* +0x34 */
    s32 itemCount;                      /* +0x5C */
    s32 unk_60;
    s32 unk_64;
    s32 unk_68;
} SceneState;

void sceneStateReset(void);
void unitRollDrops(BattleUnit *unit);
SceneState *sceneStateGet(void);

#endif /* INCLUDE_OV02_BATTLE_DROPS_H */
