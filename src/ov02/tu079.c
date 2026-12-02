/*
 * OV02 original TU 79: 0x00aab628..0x00aabbc8 (5 functions)
 */
#include "common.h"
#include "shared.h"
#include "main/xgl_2.h"
#include "main/xgl_camera.h"
#include "ov02/robo_attackseq.h"
#include "ov02/tu009.h"

typedef int s32;
typedef struct Ov02ArmedTrigger {
    AlignedVector4 vectors[4];              /* +0x00: copies of gDefaultSpringOffset after arming is reset */
    float unk_40;                           /* +0x40: 0 after a reset */
    float unk_44;                           /* +0x44: 0 after a reset */
    s32 unk_48;                             /* +0x48: -1 after a reset */
    s32 unk_4C;                             /* +0x4C: -1 after a reset */
    s32 armed;
    s32 active;
    unsigned char unmodeled_58[0x60 - 0x58];  /* the reset clears 0x60 bytes */
} Ov02ArmedTrigger;

extern Ov02ArmedTrigger gOv02ArmedTrigger;
/* Cleared by ov02ArmedTriggerReset; when non-zero, func_00AAB798 calls ov02DebugCameraUpdate and activates the
 * trigger. */
extern s32 gOv02ArmedTriggerRequest;
void *memset(void *destination, s32 value, s32 size);
void battleEnterModeOne(void);
void ov02DebugCameraUpdate(void);

s32 func_00AAB628(void) {
    RoboAttackSeq *attackSeq;
    s32 result;

    attackSeq = roboAttackSeqGetState();
    result = -1;
    switch (attackSeq->unk_1C) {
    case 0:
    case 1:
        if (attackSeq->bonusState == 2) {
            if (attackSeq->bonusRoundsGranted == 1) {
                result = 2;
            } else if (attackSeq->bonusRoundsGranted == 2) {
                result = 3;
            }
        } else {
            result = 0;
        }
        break;
    case 2:
        if (attackSeq->tech != 0 && attackSeq->tech->kind == 0) {
            result = 0;
        } else {
            result = 1;
        }
        break;
    }
    return result;
}

/* Field of view of the camera while the trigger is reset: 50 degrees in radians. */
#define OV02_TRIGGER_CAMERA_FOV 0.8726647f

/* Clears the armed trigger and gOv02ArmedTriggerRequest, places camera 0 (state 4), enters battle mode one and sets the trigger's
 * four vectors, two floats and two ids to their start values. */
void ov02ArmedTriggerReset(void) {
    struct XglCamera *camera;

    gOv02ArmedTriggerRequest = 0;
    memset(&gOv02ArmedTrigger, 0, sizeof(gOv02ArmedTrigger));
    camera = xglStudioGetCamera2(0);
    camera->cameraState = 4;
    camera->travel.rotation.x = 0.0f;
    camera->travel.rotation.y = 0.0f;
    camera->travel.rotation.z = 0.0f;
    camera->travel.position.x = 0.0f;
    camera->travel.position.y = 2.0f;
    camera->travel.position.z = 6.0f;
    camera->travel.fov = OV02_TRIGGER_CAMERA_FOV;
    battleEnterModeOne();
    /* Last vector first: ascending order was compiled and differs by 8 words. */
    gOv02ArmedTrigger.vectors[3] = gDefaultSpringOffset;
    gOv02ArmedTrigger.vectors[2] = gDefaultSpringOffset;
    gOv02ArmedTrigger.vectors[1] = gDefaultSpringOffset;
    gOv02ArmedTrigger.vectors[0] = gDefaultSpringOffset;
    /* Chained: separate assignments were compiled and differ by 8 words. */
    gOv02ArmedTrigger.unk_40 = gOv02ArmedTrigger.unk_44 = 0.0f;
    gOv02ArmedTrigger.unk_48 = gOv02ArmedTrigger.unk_4C = -1;
}

void func_00AAB798(void)
{
    /* Held in a local so the address is formed ahead of the test: with direct member access the function is 13 words, not 16. */
    Ov02ArmedTrigger *trigger = &gOv02ArmedTrigger;

    if (gOv02ArmedTriggerRequest != 0) {
        ov02DebugCameraUpdate();
        trigger->active = 1;
    }
}

void battleUpdateStep();

void ov02FlagPoll(void) {
    s32 isArmed;

    if (gOv02ArmedTrigger.active != 0) {
        gOv02ArmedTrigger.active = 0;
    } else {
        isArmed = gOv02ArmedTrigger.armed != 0;
        /* The do/while(0) keeps the call out of tail position; plain if/else changes the frame. */
        do { if (isArmed) { battleUpdateStep(); } } while (0);
    }
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu079", func_00AAB820);
