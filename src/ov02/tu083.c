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
#include "ov02/tu090.h"
#include "main/xeno_actor_motion.h"
#include "main/runtime.h"

typedef int s32;
typedef float f32;
typedef unsigned int u32;
typedef unsigned char u8;

void monsRecordSpawnModel(RoboBattleState *state);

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

/* Not declared in main/xc_decode.h: the definition's envelope parameter type (XcBlockEnvelope) is private to xc_decode.c,
 * and each caller reads the payload through its own view (XcPayloadLinks here; PayloadBlock, XcPayloadSections and others
 * elsewhere), so the pointee types differ between TUs. */
int xcLocatePayload(XcPayloadLinks **payload, u8 *source);
void func_001975C8(XenoLight *light);
void cfeDirectionFromAngles(float *direction, const float *angles);
extern const char gRoboMapSuccessAssert[]; /* "bSuccess" */
extern const char gRoboMapSourceFile[]; /* "robo_map.euc.c" */

/* Spawns the record's monster, attaches the sections of its model payload to the actor and sets up the four light
 * directions of the record's light set (angles in radians). */
void monsRecordSpawnModel(RoboBattleState *state) {
    XenoLight *light = &state->light;
    XenoActor *actor;
    XcPayloadLinks *payload;
    XcPayloadLinks *links;
    void *fourthSection;

    state->monster = monsterSpawn((void *) state->modelName);
    actor = state->monster->actor;
    func_001975C8(light);
    /* The dispModel handle is the record's address in this engine, reused as a pointer here. */
    if (xcLocatePayload(&payload, (u8 *)RgDispModelFindByName(state->modelName)) == 0) {
        assertFailed(gRoboMapSuccessAssert, gRoboMapSourceFile, 127);
    }
    /* The local copy: reading `payload` directly was compiled and is 112 words instead of 114. */
    links = payload;
    actor->rsrc[XAct_Rsrc_MDL] = links->firstPresent != 0 ? (u8 *)links + links->firstOffset : 0;
    actor->rsrc[XAct_Rsrc_TEX] = links->secondPresent != 0 ? (u8 *)links + links->secondOffset : 0;
    fourthSection = links->fourthPresent != 0 ? (u8 *)links + links->fourthOffset : 0;
    if (fourthSection != 0) {
        seSetStateIndex(fourthSection);
    }
    actor->shadowKind = 0;
    actor->unmodeled_0a0 = 0.4f;
    XenoActorRebuildBuffers(actor);

    light->directions[0][1] = 1.57079637f;
    light->directions[0][0] = -1.30899692f;
    light->directions[0][3] = 1.0f;
    cfeDirectionFromAngles(light->directions[0], light->directions[0]);

    light->directions[1][0] = -0.785398185f;
    light->directions[1][1] = 4.71238899f;
    light->directions[1][3] = 1.0f;
    cfeDirectionFromAngles(light->directions[1], light->directions[1]);

    light->directions[2][0] = -0.785398185f;
    light->directions[2][1] = 0.0f;
    light->directions[2][3] = 1.0f;
    cfeDirectionFromAngles(light->directions[2], light->directions[2]);

    light->fourthDirection[0] = -1.30899692f;
    light->fourthDirection[1] = 0.34906587f;
    light->fourthDirection[3] = 1.0f;
    cfeDirectionFromAngles(light->fourthDirection, light->fourthDirection);

    monsSlotShowActor(state->monster);
}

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
