/*
 * OV02 original TU 83: 0x00aace98..0x00aad1c8 (9 functions)
 */
#include "common.h"
#include "ov02/tu083.h"

typedef int s32;
typedef float f32;
typedef unsigned int u32;
typedef unsigned char u8;

void *memset(void *destination, s32 value, s32 size);

INCLUDE_ASM("asm/nonmatchings/ov02/tu083", monsRecordInit);

void actorSetMode(RoboBattleState *actor, s32 battleMode) {
    actor->battleMode = battleMode;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu083", actorSetPosition);

void actorSetPosY(RoboBattleState *actor, f32 posY) {
    actor->rotation.y = posY;
}

void actorSetPosXY(RoboBattleState *actor, f32 posX, f32 posY) {
    actor->rotation.x = posX;
    actor->rotation.y = posY;
}

RoboBattleState *roboBattleStateBlockGet();

s32 curActorModeIsOneOrTwo(void) {
    return (roboBattleStateBlockGet()->battleMode - 1) < 2U;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu083", func_00AACF58);

void func_00A93170();
void monsterRelease(MonsActorRecord *);

void monsRecordDestroy(RoboBattleState *state) {
    MonsActorRecord *releasedMonster;

    func_00A93170();
    releasedMonster = state->monster;
    if (releasedMonster != 0) {
        monsterRelease(releasedMonster);
    }
    memset(state, 0, sizeof(RoboBattleState));
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu083", monsRecordApplyTransform);
