/*
 * OV02 original TU 79: 0x00aab628..0x00aabbc8 (5 functions)
 */
#include "common.h"
#include "shared.h"
#include "main/xgl_2.h"
#include "main/xgl_camera.h"
#include "ov02/robo_attackseq.h"
#include "ov02/battle_data_records.h"
#include "main/runtime.h"

typedef int s32;
typedef struct ArmedTrigger {
    AlignedVector4 vectors[4];              /* +0x00: copies of gDefaultSpringOffset after arming is reset */
    float unk_40;                           /* +0x40: 0 after a reset */
    float unk_44;                           /* +0x44: 0 after a reset */
    s32 unk_48;                             /* +0x48: -1 after a reset */
    s32 unk_4C;                             /* +0x4C: -1 after a reset */
    s32 armed;
    s32 active;
    unsigned char unk_58[0x60 - 0x58];      /* the reset clears 0x60 bytes */
} ArmedTrigger;

static ArmedTrigger gBattleArmedTrigger;
/* Cleared by armedTriggerReset; when non-zero, armedTriggerRequestPoll calls debugCameraUpdate and activates the
 * trigger. */
extern s32 gBattleArmedTriggerRequest;
void battleEnterModeOne(void);
void debugCameraUpdate(void);

s32 func_00AAB628(void) {
    RoboAttackSeq *attackSeq;
    s32 resultCode;

    attackSeq = roboAttackSeqGetState();
    resultCode = -1;
    switch (attackSeq->unk_1C) {
    case 0:
    case 1:
        if (attackSeq->bonusState == 2) {
            if (attackSeq->bonusRoundsGranted == 1) {
                resultCode = 2;
            } else if (attackSeq->bonusRoundsGranted == 2) {
                resultCode = 3;
            }
        } else {
            resultCode = 0;
        }
        break;
    case 2:
        if (attackSeq->tech != 0 && attackSeq->tech->kind == 0) {
            resultCode = 0;
        } else {
            resultCode = 1;
        }
        break;
    }
    return resultCode;
}

/* Field of view of the camera while the trigger is reset: 50 degrees in radians. */
#define ARMED_TRIGGER_CAMERA_FOV 0.8726647f

/* Clears the armed trigger and gBattleArmedTriggerRequest, places camera 0 (state 4), enters battle mode one and sets the trigger's
 * four vectors, two floats and two ids to their start values. */
void armedTriggerReset(void) {
    struct XglCamera *camera;

    gBattleArmedTriggerRequest = 0;
    memset(&gBattleArmedTrigger, 0, sizeof(gBattleArmedTrigger));
    camera = xglStudioGetCamera2(0);
    camera->cameraState = 4;
    camera->travel.rotation.x = 0.0f;
    camera->travel.rotation.y = 0.0f;
    camera->travel.rotation.z = 0.0f;
    camera->travel.position.x = 0.0f;
    camera->travel.position.y = 2.0f;
    camera->travel.position.z = 6.0f;
    camera->travel.fov = ARMED_TRIGGER_CAMERA_FOV;
    battleEnterModeOne();
    /* Last vector first: ascending order was compiled and differs by 8 words. */
    gBattleArmedTrigger.vectors[3] = gDefaultSpringOffset;
    gBattleArmedTrigger.vectors[2] = gDefaultSpringOffset;
    gBattleArmedTrigger.vectors[1] = gDefaultSpringOffset;
    gBattleArmedTrigger.vectors[0] = gDefaultSpringOffset;
    /* Chained: separate assignments were compiled and differ by 8 words. */
    gBattleArmedTrigger.unk_40 = gBattleArmedTrigger.unk_44 = 0.0f;
    gBattleArmedTrigger.unk_48 = gBattleArmedTrigger.unk_4C = -1;
}

void armedTriggerRequestPoll(void)
{
    /* Held in a local so the address is formed ahead of the test: with direct member access the function is 13 words, not 16. */
    ArmedTrigger *trigger = &gBattleArmedTrigger;

    if (gBattleArmedTriggerRequest != 0) {
        debugCameraUpdate();
        trigger->active = 1;
    }
}

void battleUpdateStep();

/* Armed trigger poll: an active trigger is cleared for this frame; otherwise a trigger that is armed runs one battle
 * update step. */
void battleFlagPoll(void) {
    s32 isArmed;

    if (gBattleArmedTrigger.active != 0) {
        gBattleArmedTrigger.active = 0;
    } else {
        isArmed = gBattleArmedTrigger.armed != 0;
        /* kept: the do/while(0) keeps the call out of tail position; plain if/else changes the frame. */
        do { if (isArmed) { battleUpdateStep(); } } while (0);
    }
}

INCLUDE_ASM("asm/nonmatchings/ov02/armed_trigger", func_00AAB820);

/* .bss: the uninitialized data of this file, in address order. */
static ArmedTrigger gBattleArmedTrigger;
