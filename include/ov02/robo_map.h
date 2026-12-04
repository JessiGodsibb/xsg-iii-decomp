/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_OV02_ROBO_MAP_H
#define INCLUDE_OV02_ROBO_MAP_H

/* The robo battle record of ov02/robo_map, also written by ov02/monster_facing. */

#include "main/xenoActor.h"
#include "ov02/tu018.h"

typedef struct RoboBattleState {
    MonsActorRecord *monster;           /* +0x00: the spawned monster record */
    const char *modelName;              /* +0x04 */
    unsigned char unk_08[0x8];
    Vector4 position;                   /* +0x10: copied to the monster actor's position */
    Vector4 rotation;                   /* +0x20: x and y are copied to the actor's rotation */
    XenoLight light;                    /* +0x30 */
    int battleMode;                     /* +0x1B0 */
    /* +0x1B4: non-zero while facingOffset is applied. The union is a codegen device: with a plain int, monsRecordApplyTransform
       (ov02/robo_map) differs by 14 words (21 words instead of 22: the read moves ahead of the store to rotation.y). */
    union {
        int value;
        unsigned char bytes[4];
    } applyFacingOffset;
    float facingOffset;                 /* +0x1B8: subtracted from rotation.y for the actor */
    unsigned char unk_1BC[0x4];
} RoboBattleState;

/* True while the battle mode of roboBattleStateBlockGet() is 1 or 2. The parameter is not read. */
int curActorModeIsOneOrTwo(RoboBattleState *state);

#endif /* INCLUDE_OV02_ROBO_MAP_H */
