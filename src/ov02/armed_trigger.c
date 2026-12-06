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
    s32 firstActorTblIndex;                             /* +0x48: -1 after a reset */
    s32 secondActorTblIndex;                             /* +0x4C: -1 after a reset */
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

s32 roboAttackSeqOutcomeCode(void) {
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
    /* kept: last vector first decides the emitted order. */
    gBattleArmedTrigger.vectors[3] = gDefaultSpringOffset;
    gBattleArmedTrigger.vectors[2] = gDefaultSpringOffset;
    gBattleArmedTrigger.vectors[1] = gDefaultSpringOffset;
    gBattleArmedTrigger.vectors[0] = gDefaultSpringOffset;
    /* kept: the chained assignment decides the emitted order. */
    gBattleArmedTrigger.unk_40 = gBattleArmedTrigger.unk_44 = 0.0f;
    gBattleArmedTrigger.firstActorTblIndex = gBattleArmedTrigger.secondActorTblIndex = -1;
}

void armedTriggerRequestPoll(void)
{
    /* kept: the local pointer forms the address before the test (direct member access changes the emitted order). */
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

s32 roboUnitTblIndexFind(BattleActor *actor);
s32 textSubmitEntryWithScale(void);
s32 textSetupSlotBlock(s32 a, s32 b);
s32 textSubmitEntry2028(s32 a);
s32 textSubmitEntry2198(s32 a);
s32 battleChatterPlay(s32 a, s32 b);
s32 textSubmitRandomClearA(s32 a, s32 b);
s32 textSubmitBattleModeLine(void);
s32 textSubmitFixedClearA(s32 a, s32 b);
s32 textSubmitFixedSetB(s32 a, s32 b);
s32 textSubmitRandomClearB(s32 a, s32 b);
s32 textSubmitRandomSetC(s32 a, s32 b);
s32 textSubmitSelectedActors(void);
s32 stateSetModeAndMark(s32 a);
s32 textSubmitValueEntry(s32 a);
s32 textPlayDefaultTable(void);
s32 textPlayTableSizeA(s32 a);
s32 textPlayTableSizeB(s32 a);
s32 textPlayTableSizeC(s32 a);
s32 textPlayTableSizeD(s32 a);
s32 textPlayTableSizeE(s32 a);
s32 textPlayTableSizeF(s32 a);

/* Stores the armed mode and the table indices of the two battle actors in gBattleArmedTrigger, then submits the
 * text action that the mode selects. */
void armedTriggerSetMode(s32 armMode, BattleActor *firstActor, BattleActor *secondActor) {
    ArmedTrigger *trigger = &gBattleArmedTrigger;

    trigger->firstActorTblIndex = roboUnitTblIndexFind(firstActor);
    trigger->secondActorTblIndex = roboUnitTblIndexFind(secondActor);
    trigger->armed = armMode;
    switch (armMode) {
    case 1:
        textSetupSlotBlock(trigger->firstActorTblIndex, trigger->secondActorTblIndex);
        return;
    case 2:
        battleChatterPlay(trigger->firstActorTblIndex, trigger->secondActorTblIndex);
        return;
    case 3:
        battleChatterPlay(trigger->firstActorTblIndex, trigger->secondActorTblIndex);
        return;
    case 4:
        textSubmitRandomClearA(trigger->firstActorTblIndex, trigger->secondActorTblIndex);
        return;
    case 5:
        textSubmitRandomSetC(trigger->firstActorTblIndex, trigger->secondActorTblIndex);
        return;
    case 6:
        textSubmitRandomClearB(trigger->firstActorTblIndex, trigger->secondActorTblIndex);
        return;
    case 7:
        textSubmitBattleModeLine();
        return;
    case 8:
        textSubmitSelectedActors();
        return;
    case 9:
        textSubmitBattleModeLine();
        return;
    case 10:
        battleChatterPlay(trigger->firstActorTblIndex, trigger->secondActorTblIndex);
        textSubmitBattleModeLine();
        return;
    case 11:
        stateSetModeAndMark(trigger->firstActorTblIndex);
        return;
    case 12:
        textSubmitFixedClearA(trigger->firstActorTblIndex, trigger->secondActorTblIndex);
        return;
    case 13:
        textSubmitFixedSetB(trigger->firstActorTblIndex, trigger->secondActorTblIndex);
        return;
    case 14:
        textSubmitEntry2028(trigger->firstActorTblIndex);
        return;
    case 15:
        textSubmitEntry2028(trigger->firstActorTblIndex);
        return;
    case 16:
        textSubmitEntry2028(trigger->firstActorTblIndex);
        return;
    case 17:
        textSubmitValueEntry(trigger->firstActorTblIndex);
        return;
    case 18:
        textPlayDefaultTable();
        return;
    case 19:
        textPlayTableSizeA(trigger->firstActorTblIndex);
        return;
    case 20:
        textPlayTableSizeB(trigger->secondActorTblIndex);
        return;
    case 21:
        textPlayTableSizeC(trigger->secondActorTblIndex);
        return;
    case 22:
        textSubmitEntry2198(trigger->firstActorTblIndex);
        return;
    case 23:
        textSubmitEntry2028(trigger->firstActorTblIndex);
        return;
    case 24:
        textSubmitEntryWithScale();
        return;
    case 25:
        textPlayTableSizeD(trigger->firstActorTblIndex);
        return;
    case 26:
        textPlayTableSizeE(trigger->firstActorTblIndex);
        return;
    case 27:
        textPlayTableSizeF(trigger->firstActorTblIndex);
        break;
    }
}
