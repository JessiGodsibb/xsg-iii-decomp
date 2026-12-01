/*
 * OV02 original TU 83: 0x00aace98..0x00aad1c8 (9 functions)
 */
#include "common.h"
#include "quadword.h"
#include "main/xgl_camera.h"
#include "main/xc_decode.h"
#include "main/assert_fail.h"
#include "ov02/tu083.h"
#include "ov02/robo_battle.h"
#include "ov02/tu048.h"
#include "ov02/mons_slot.h"
#include "ov02/tu089.h"
#include "main/xeno_actor_motion.h"

typedef int s32;
typedef float f32;
typedef unsigned int u32;
typedef unsigned char u8;

void monsRecordSpawnModel(RoboBattleState *state);

void *memset(void *destination, s32 value, s32 size);

void monsRecordInit(RoboBattleState *state, const char *modelName) {
    memset(state, 0, sizeof(RoboBattleState));
    state->modelName = modelName;
    QuadwordCopy(&state->position, &gDefaultSpringOffset);
    QuadwordCopy(&state->rotation, &gDefaultSpringOffset);
    monsRecordSpawnModel(state);
}

void actorSetMode(RoboBattleState *actor, s32 battleMode) {
    actor->battleMode = battleMode;
}

/* Copies a 16-byte value into the actor's block at +0x10. */
void actorSetPosition(RoboBattleState *actor, const Vector4 *src) {
    QuadwordCopy(&actor->position, src);
}

void actorSetRotationY(RoboBattleState *actor, f32 rotationY) {
    actor->rotation.y = rotationY;
}

void actorSetRotationXY(RoboBattleState *actor, f32 rotationX, f32 rotationY) {
    actor->rotation.x = rotationX;
    actor->rotation.y = rotationY;
}

/* Reads the current state block itself, not the one passed in (every call site passes one). Tried: the plain
 * `return (u32)(state->battleMode - 1) < 2;` is 4 words, the original is 10 (it calls roboBattleStateBlockGet). */
s32 curActorModeIsOneOrTwo(RoboBattleState *unused) {
    return (roboBattleStateBlockGet()->battleMode - 1) < 2U;
}

int xcLocatePayload(XcPayloadLinks **payload, u8 *source);
void func_001975C8(XenoLight *light);
void seSetStateIndex(s32 index);
void cfeDirectionFromAngles(float *direction, const float *angles);
extern const char gRoboMapSuccessAssert[]; /* "bSuccess" */
extern const char gRoboMapSourceFile[]; /* "robo_map.euc.c" */

INCLUDE_ASM("asm/nonmatchings/ov02/tu083", monsRecordSpawnModel);


void monsRecordDestroy(RoboBattleState *state) {
    MonsActorRecord *releasedMonster;

    soundSlotStopEvent();
    releasedMonster = state->monster;
    if (releasedMonster != 0) {
        monsterRelease(releasedMonster);
    }
    memset(state, 0, sizeof(RoboBattleState));
}

/* Copies x, y and z, leaving the destination w. With the three assignments written out in monsRecordApplyTransform it differs by
 * 14 words (21 words instead of 22). */
static inline void vectorSetXYZ(DoublewordAlignedVector4 *destination, const Vector4 *source) {
    destination->x = source->x;
    destination->y = source->y;
    destination->z = source->z;
}

void monsRecordApplyTransform(RoboBattleState *state) {
    XenoActor *actor;

    if (state->monster != 0) {
        actor = state->monster->actor;
        vectorSetXYZ(&actor->position, &state->position);
        actor->rotation.x = state->rotation.x;
        actor->rotation.y = state->rotation.y;
        if (state->applyFacingOffset.value != 0) {
            actor->rotation.y -= state->facingOffset;
        }
    }
}
