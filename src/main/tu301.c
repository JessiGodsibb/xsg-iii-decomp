#include "common.h"
#include "main/xenoActor.h"
#include "main/tu105.h"
#include "main/tu306.h"
#include "main/tu307.h"

#include "vu0_macro.h"
const char enepcNameMove[8] = "move";

const char enepcNameLookat[8] = "lookat";

const char enepcNameDefaultMotion[16] = "defaultMotion";

const char enepcNameExMotion[16] = "ExMotion";

const char enepcNameMotion[8] = "motion";

const char enepcNameAction[8] = "action";

const char enepcNamePause[8] = "pause";

const char enepcNameTalkEnd[8] = "talkEnd";

const char enepcNameTalkStart[16] = "talkStart";

const char enepcNameTalkAlgoType[16] = "talkAlgoType";

const char enepcNameSetParams[16] = "setParams";

const char enepcNameSetAlgoType[16] = "setAlgoType";

const char enepcModuleName[16] = "enepc";

typedef int s32;

typedef float f32;

typedef short s16;

/* Owner record passed to the xenoActor channel helpers: the actor pointer at +4, a 16-bit slot at +0xC. */
struct XenoChannelOwner {
    u8 pad_00[4];
    XenoActor *actor;
    u8 pad_08[4];
    s16 channelSlot;
};

void XenoActorSetChannelValue(XenoActor *actor, f32 value);
void XenoActorEnableChannel(XenoActor *actor);
void XenoActorSetModeInSlot(XenoActor *actor, u32 index, s32 slot);

void xenoActorActivateChannel(struct XenoChannelOwner *owner) {
    XenoActorSetChannelValue(owner->actor, 8.0f);
    XenoActorEnableChannel(owner->actor);
    XenoActorSetModeInSlot(owner->actor, 0, 0);
}

typedef struct SlotPose {
    u8 pad_00[0x14];
    f32 height;
    u8 pad_18[0x8];
    DoublewordAlignedVector4 origin;
} SlotPose;

typedef struct SlotBinding {
    u8 pad_00[4];
    SlotPose *pose;
} SlotBinding;

typedef union FloatBits {
    f32 asFloat;
    s32 asInt;
} FloatBits;

typedef struct ActorPathRecord {
    u16 stateFlags;
    u8 pad_02[6];
    u16 moveFlags;
    s16 anchorMode;
    u16 stepCount;
    u16 stepIndex;
    Vector4 pathOffset;
    Vector4 pathTarget;
} ActorPathRecord;

typedef struct ActorPathHandle {
    union {
        u32 value;
        s32 signedValue;
    } flagBits;
    u8 pad_04[0x8];
    s16 slot;
} ActorPathHandle;

typedef struct ActorPathBlock {
    u8 pad_00[0x30];
    f32 pathResult;
} ActorPathBlock;

typedef struct ActorModeBlock {
    u8 pad_00[0xC];
    u16 kind;
    s16 mode;
} ActorModeBlock;

typedef struct ActorPathState {
    DoublewordAlignedVector4 position;
    Vector4 offset;
    u8 pad_20[0x20];
    f32 lengthScale;
    f32 deltaX;
    u8 pad_48[4];
    f32 deltaZ;
    f32 threshold;
    u8 pad_54[0x8];
    f32 pathLength;
    u8 pad_60[0x1C];
    ActorPathBlock *pathBlock;
    ActorModeBlock *actorModeBlock;
    u8 pad_84[0x14];
    u8 *scene;
    SlotPose *pose;
    XenoActor *actor;
    Vector4 *direction;
    ActorPathHandle *pathHandle;
    u8 pad_ac[4];
    s32 slotNumber;
    u8 pad_b4[4];
    ActorPathRecord *pathRecord;
    s16 slot;
} ActorPathState;

struct ActorPathState *actorStateGet(void);
SlotBinding *slotBindingFetch(s32 slotNumber);
void XenoActorSetFocusTarget(XenoActor *actor, struct ActorPathState *state);
f32 angleTurnTowardHeading(f32 x, f32 z, f32 angle, f32 extra);

typedef struct RgDispModelHeader {
    u8 pad_00[8];
    s32 flags;
} RgDispModelHeader;

f32 MMathCalcLength(Vector4 *vector);
f32 func_002AA490(Vector4 *position, Vector4 *direction, void *table);
void func_00279590(s16 slot, XenoActor *actor, Vector4 *target, u32 flags, f32 scale);
f32 pointSegmentRingLength(s16 slot);
void slotRecordSetScale(s16 slot, f32 scale);
RgDispModelHeader *RgDispModelFindByActor(XenoActor *actor);

static inline void actorSubXYZ(Vector4 *resultVector, Vector4 *minuendVector, Vector4 *subtrahendVector) {
    __asm__ __volatile__("lqc2 vf1, 0(%4)\n\tlqc2 vf2, 0(%5)\n\tvsub.xyz vf1, vf1, vf2\n\tsqc2 vf1, 0(%6)"
                         : "=m"(resultVector->x), "=m"(resultVector->y), "=m"(resultVector->z),
                           "=m"(resultVector->w)
                         : "r"(minuendVector), "r"(subtrahendVector), "r"(resultVector));
}

static inline void actorScaleXYZ(Vector4 *resultVector, Vector4 *sourceVector, f32 scaleFactor) {
    __asm__ __volatile__(
        "lqc2 vf1, 0(%5)\n\tmfc1 $8, %6\n\tqmtc2 $8, vf2\n\tvmulx.xyz vf1, vf1, vf2x\n\tsqc2 vf1, 0(%4)"
        : "=m"(resultVector->x), "=m"(resultVector->y), "=m"(resultVector->z), "=m"(resultVector->w)
        : "r"(resultVector), "r"(sourceVector), "f"(scaleFactor)
        : "$8");
}

/* Advances the actor's path record one frame: anchors the position (flag 1), steps toward the path target
   (flags 2, 4 and 8), selects the scene mode (flag 0x20) and turns the actor (flag 0x10). */
void actorPathAdvance(void) {
    struct ActorPathState *pathState;
    ActorPathRecord *pathRecord;
    Vector4 *pathOffsetVector;
    RgDispModelHeader *dispModel;
    s32 didStep;
    s32 arrived;
    s32 sceneMode;
    /* kept: pathValue carries both the ratio and the path result; the match shares one variable. */
    f32 pathValue;
    f32 slotProgress;

    didStep = 0;
    arrived = 0;
    pathState = actorStateGet();
    pathRecord = pathState->pathRecord;
    if (pathRecord->moveFlags & 1) {
        pathOffsetVector = &pathRecord->pathOffset;
        if (pathRecord->anchorMode == -1) {
            pathState->position.x = 0.0f;
            pathState->position.y = 0.0f;
            pathState->position.z = 0.0f;
        } else if (pathRecord->anchorMode == 1000) {
            pathState->position = pathState->pose->origin;
            pathState->position.y += pathState->pose->height;
        } else {
            pathState->position = slotBindingFetch(pathRecord->anchorMode)->pose->origin;
            pathState->position.y += slotBindingFetch(pathRecord->anchorMode)->pose->height;
        }
        pathState->position.w = 1.0f;
        pathState->position.x += pathOffsetVector->x;
        pathState->position.y += pathOffsetVector->y;
        pathState->position.z += pathOffsetVector->z;
        if (!(pathState->pathHandle->flagBits.value & 0x2000000)) {
            XenoActorSetFocusTarget(pathState->actor, pathState);
        }
    }
    pathState->pathLength = 0.0f;
    if (pathRecord->moveFlags & 2) {
        Vector4 *pathTarget = &pathRecord->pathTarget;

        if (pathRecord->stepIndex < pathRecord->stepCount) {
            if (pathRecord->stepIndex == pathRecord->stepCount - 1) {
                actorSubXYZ(&pathState->offset, pathTarget, &pathState->actor->position);
                arrived = 1;
            } else {
                pathValue = 1.0f / (f32) (pathRecord->stepCount - pathRecord->stepIndex);
                actorSubXYZ(&pathState->offset, pathTarget, &pathState->actor->position);
                actorScaleXYZ(&pathState->offset, &pathState->offset, pathValue);
                pathState->pathLength = MMathCalcLength(&pathState->offset);
            }
            pathValue = func_002AA490(&pathState->actor->position, &pathState->offset, pathState->actor->collision);
            if (pathValue != -1000.0f) {
                pathState->pathBlock->pathResult = pathValue;
            }
            didStep = 1;
            pathRecord->stepIndex++;
        }
    } else if (pathRecord->moveFlags & 4) {
        Vector4 *pathTarget = &pathRecord->pathTarget;

        if (pathRecord->stepIndex == 0) {
            func_00279590(pathState->pathHandle->slot, pathState->actor, pathTarget, 0x10000011, 0.001f);
            slotRecordSetScale(pathState->pathHandle->slot, 0.2f);
            pathRecord->stepIndex++;
        } else if (pathRecord->stepIndex <= pathRecord->stepCount) {
            slotProgress = pointSegmentRingLength(pathState->pathHandle->slot);
            pathValue = 1.0f / (f32) (pathRecord->stepCount - pathRecord->stepIndex + 1);
            if (pathRecord->stepIndex == pathRecord->stepCount) {
                actorSubXYZ(&pathState->offset, pathTarget, &pathState->actor->position);
            } else {
                f32 stepLength = slotProgress * pathValue;
                pathState->pathLength = stepLength;
                actorScaleXYZ(&pathState->offset, pathState->direction, stepLength);
            }
            pathValue = func_002AA490(&pathState->actor->position, &pathState->offset, pathState->actor->collision);
            if (pathValue != -1000.0f) {
                pathState->pathBlock->pathResult = pathValue;
            }
            if (pathRecord->stepIndex == pathRecord->stepCount) {
                func_00279590(pathState->pathHandle->slot, pathState->actor, 0, 0x1021, 0.0f);
                arrived = 1;
            }
            didStep = 1;
            pathRecord->stepIndex++;
        }
    } else if (pathRecord->moveFlags & 8) {
        Vector4 *pathTarget = &pathRecord->pathTarget;

        if (pathRecord->stepIndex < pathRecord->stepCount) {
            if (pathRecord->stepIndex == pathRecord->stepCount - 1) {
                actorSubXYZ(&pathState->offset, pathTarget, &pathState->actor->position);
                arrived = 1;
            } else {
                f32 stepScale = 1.0f / (f32) (pathRecord->stepCount - pathRecord->stepIndex);
                actorSubXYZ(&pathState->offset, pathTarget, &pathState->actor->position);
                actorScaleXYZ(&pathState->offset, &pathState->offset, stepScale);
                pathState->pathLength = MMathCalcLength(&pathState->offset);
            }
            Vu0SefAddVectorXYZ(&pathState->actor->position, &pathState->actor->position, &pathState->offset);
            ((FloatBits *) &pathState->offset.y)->asFloat = 0.0f;
            didStep = 1;
            pathRecord->stepIndex++;
        }
    } else {
        pathValue = func_002AA490(&pathState->actor->position, 0, pathState->actor->collision);
        if (pathValue != -1000.0f) {
            pathState->pathBlock->pathResult = pathValue;
        }
    }
    if (pathRecord->moveFlags & 0x20) {
        dispModel = RgDispModelFindByActor(pathState->actor);
        if (pathState->pathHandle->flagBits.value & 0x4000000) {
            pathState->threshold = 0.2f;
        } else {
            pathState->threshold = 0.06f;
        }
        if (pathState->pathLength <= 0.002f) {
            if (dispModel != 0) {
                dispModel->flags &= ~0x10000;
            }
            sceneMode = pathState->scene[24];
            XenoActorSetMotion(pathState->actor, 10.0f, sceneMode);
        } else if ((pathState->pathLength <= pathState->threshold || (pathRecord->moveFlags & 0x40)) &&
                   !(pathRecord->moveFlags & 0x80)) {
            if (dispModel != 0) {
                dispModel->flags |= 0x10000;
            }
            sceneMode = pathState->scene[25];
            XenoActorSetMotion(pathState->actor, 10.0f, sceneMode);
        } else {
            if (dispModel != 0) {
                dispModel->flags |= 0x10000;
            }
            XenoActorSetMotion(pathState->actor, 10.0f, pathState->scene[26]);
        }
        if (arrived) {
            pathRecord->moveFlags &= ~0x20;
        }
    }
    if (pathRecord->moveFlags & 0x10) {
        if (didStep) {
            pathState->actor->rotation.y =
                angleTurnTowardHeading(pathState->offset.x, pathState->offset.z, pathState->actor->rotation.y, 0.23f);
        }
    }
}

void func_00279FB8(s16 slot);

void xenoActorClearResetFlags(struct XenoChannelOwner *owner) {
    s32 remainingResetFlags;
    XenoActor *actor;

    actor = owner->actor;
    remainingResetFlags = actor->resetFlags & ~3;
    actor->resetFlags = remainingResetFlags;
    XenoActorSetChannelValue(actor, 10.0f);
    func_00279FB8(owner->channelSlot);
}

void *RgDispModelFindByKey(s32 dispModelIndex);
void slotFollowTargetHeight(void *model, f32 height);
u8 *sceneFlagWordGet(void);

/* Same path step as actorPathAdvance without the origin-1000 anchor and the slot-driven branch; the scene mode
   bytes come from sceneFlagWordGet(). */
void actorPathAdvanceNoOrigin(void) {
    struct ActorPathState *pathState;
    ActorPathRecord *pathRecord;
    Vector4 *pathOffsetVector;
    RgDispModelHeader *dispModel;
    u8 *sceneBytes;
    s32 didStep;
    s32 arrived;
    s32 sceneMode;
    /* kept: pathValue carries both the ratio and the path result; the match shares one variable. */
    f32 pathValue;
    f32 ratio;
    f32 slotProgress;

    didStep = 0;
    arrived = 0;
    pathState = actorStateGet();
    pathRecord = pathState->pathRecord;
    if (pathRecord->moveFlags & 1) {
        pathOffsetVector = &pathRecord->pathOffset;
        if (pathRecord->anchorMode == -1 || pathRecord->anchorMode == 1000) {
            pathState->position.x = 0.0f;
            pathState->position.y = 0.0f;
            pathState->position.z = 0.0f;
        } else {
            pathState->position = slotBindingFetch(pathRecord->anchorMode)->pose->origin;
            pathState->position.y += slotBindingFetch(pathRecord->anchorMode)->pose->height;
        }
        pathState->position.w = 1.0f;
        pathState->position.x += pathOffsetVector->x;
        pathState->position.y += pathOffsetVector->y;
        pathState->position.z += pathOffsetVector->z;
        XenoActorSetFocusTarget(pathState->actor, pathState);
    }
    pathState->pathLength = 0.0f;
    if (pathRecord->moveFlags & 2) {
        Vector4 *pathTarget = &pathRecord->pathTarget;

        if (pathRecord->stepIndex < pathRecord->stepCount) {
            if (pathRecord->stepIndex == pathRecord->stepCount - 1) {
                actorSubXYZ(&pathState->offset, pathTarget, &pathState->actor->position);
                arrived = 1;
            } else {
                pathValue = 1.0f / (f32) (pathRecord->stepCount - pathRecord->stepIndex);
                actorSubXYZ(&pathState->offset, pathTarget, &pathState->actor->position);
                actorScaleXYZ(&pathState->offset, &pathState->offset, pathValue);
                pathState->pathLength = MMathCalcLength(&pathState->offset);
            }
            pathValue = func_002AA490(&pathState->actor->position, &pathState->offset, pathState->actor->collision);
            if (pathValue != -1000.0f) {
                slotFollowTargetHeight(RgDispModelFindByKey(0), pathValue);
            }
            didStep = 1;
            pathRecord->stepIndex++;
        }
    } else if (pathRecord->moveFlags & 4) {
        Vector4 *pathTarget = &pathRecord->pathTarget;

        if (pathRecord->stepIndex == 0) {
            func_00279590(pathState->slot, pathState->actor, pathTarget, 0x10000011, 0.001f);
            slotRecordSetScale(pathState->slot, 0.2f);
            pathRecord->stepIndex++;
        } else if (pathRecord->stepIndex <= pathRecord->stepCount) {
            slotProgress = pointSegmentRingLength(pathState->slot);
            ratio = 1.0f / (f32) (pathRecord->stepCount - pathRecord->stepIndex + 1);
            if (pathRecord->stepIndex == pathRecord->stepCount) {
                actorSubXYZ(&pathState->offset, pathTarget, &pathState->actor->position);
            } else {
                f32 stepLength = slotProgress * ratio;
                pathState->pathLength = stepLength;
                actorScaleXYZ(&pathState->offset, pathState->direction, stepLength);
            }
            func_002AA490(&pathState->actor->position, &pathState->offset, pathState->actor->collision);
            if (pathRecord->stepIndex == pathRecord->stepCount) {
                func_00279590(pathState->slot, pathState->actor, 0, 0x1021, 0.0f);
                arrived = 1;
            }
            didStep = 1;
            pathRecord->stepIndex++;
        }
    } else if (pathRecord->moveFlags & 8) {
        Vector4 *pathTarget = &pathRecord->pathTarget;

        if (pathRecord->stepIndex < pathRecord->stepCount) {
            if (pathRecord->stepIndex == pathRecord->stepCount - 1) {
                actorSubXYZ(&pathState->offset, pathTarget, &pathState->actor->position);
                arrived = 1;
            } else {
                f32 stepScale = 1.0f / (f32) (pathRecord->stepCount - pathRecord->stepIndex);
                actorSubXYZ(&pathState->offset, pathTarget, &pathState->actor->position);
                actorScaleXYZ(&pathState->offset, &pathState->offset, stepScale);
                pathState->pathLength = MMathCalcLength(&pathState->offset);
            }
            Vu0SefAddVectorXYZ(&pathState->actor->position, &pathState->actor->position, &pathState->offset);
            ((FloatBits *) &pathState->offset.y)->asFloat = 0.0f;
            didStep = 1;
            pathRecord->stepIndex++;
        }
    } else {
        func_002AA490(&pathState->actor->position, 0, pathState->actor->collision);
    }
    if (pathRecord->moveFlags & 0x20) {
        sceneBytes = sceneFlagWordGet();
        dispModel = RgDispModelFindByActor(pathState->actor);
        if (pathRecord->moveFlags & 0x100) {
            pathState->threshold = 0.2f;
        } else {
            pathState->threshold = 0.07f;
        }
        if (pathState->pathLength <= 0.002f) {
            if (dispModel != 0) {
                dispModel->flags &= ~0x10000;
            }
            sceneMode = sceneBytes[0];
            XenoActorSetMotion(pathState->actor, 10.0f, sceneMode);
        } else if ((pathState->pathLength <= pathState->threshold || (pathRecord->moveFlags & 0x40)) &&
                   !(pathRecord->moveFlags & 0x80)) {
            if (dispModel != 0) {
                dispModel->flags |= 0x10000;
            }
            sceneMode = sceneBytes[1];
            XenoActorSetMotion(pathState->actor, 10.0f, sceneMode);
        } else {
            if (dispModel != 0) {
                dispModel->flags |= 0x10000;
            }
            XenoActorSetMotion(pathState->actor, 10.0f, sceneBytes[2]);
        }
        if (arrived) {
            pathRecord->moveFlags &= ~0x20;
        }
    }
    if (pathRecord->moveFlags & 0x10) {
        if (didStep) {
            pathState->actor->rotation.y =
                angleTurnTowardHeading(pathState->offset.x, pathState->offset.z, pathState->actor->rotation.y, 0.23f);
        }
    }
}

s16 *slotInstanceFetch(s32 index, s32 kind, s32 slot);

s32 xenoActorWriteSlotWord(s32 entryNumber, s32 unmaskedValue) {
    s32 storedHalfword;

    storedHalfword = unmaskedValue & 0xFFFF;
    *slotInstanceFetch(entryNumber, 0, 8) = storedHalfword;
    return 1;
}

typedef struct SlotBindingKey {
    u16 flags;       /* +0x00 */
    u16 bindingKind; /* +0x02, 1000 selects the actor's own binding */
    u16 phase;       /* +0x04 */
    s16 countdown;   /* +0x06 */
} SlotBindingKey;

typedef struct SlotMotionState {
    unsigned char unmodeled_00[0xC];
    u16 mode;     /* +0x0C, 32 selects the copy path */
    u16 modeWord; /* +0x0E */
    unsigned char unmodeled_10[0x50 - 0x10];
    union {
        f32 f;
        s32 i;
    } savedValue; /* +0x50 */
} SlotMotionState;

typedef struct SlotSceneIndices {
    unsigned char unmodeled_00[0x18];
    u8 indexA; /* +0x18 */
    unsigned char unmodeled_19[0x1B - 0x19];
    u8 indexB; /* +0x1B */
    unsigned char unmodeled_1C[0x1D - 0x1C];
    u8 indexC; /* +0x1D */
} SlotSceneIndices;

typedef struct ActorFocusTarget {
    unsigned char unmodeled_00[0x54];
    union {
        f32 f;
        s32 i;
    } posY; /* +0x54 */
} ActorFocusTarget;

typedef struct ActorBindingRecord ActorBindingRecord;

typedef struct ActorStateRecord {
    f32 posX; /* +0x00 */
    union {
        f32 f;
        s32 i;
    } posY;   /* +0x04 */
    f32 posZ; /* +0x08 */
    unsigned char unmodeled_0C[0x58 - 0x0C];
    f32 blendValue; /* +0x58 */
    unsigned char unmodeled_5C[0x80 - 0x5C];
    SlotMotionState *view; /* +0x80 */
    unsigned char unmodeled_84[0x98 - 0x84];
    SlotSceneIndices *dispatchA;  /* +0x98 */
    ActorBindingRecord *ownBinding; /* +0x9C */
    ActorFocusTarget *focusTarget;  /* +0xA0 */
    unsigned char unmodeled_A4[0xA8 - 0xA4];
    s32 *flagWordPtr; /* +0xA8 */
    unsigned char unmodeled_AC[0xB8 - 0xAC];
    SlotBindingKey *bindingKey; /* +0xB8 */
} ActorStateRecord;

typedef struct SlotBindingCell {
    unsigned char unmodeled_00[0x4];
    ActorBindingRecord *binding; /* +0x04 */
} SlotBindingCell;

struct ActorBindingRecord {
    unsigned char unmodeled_00[0x14];
    f32 offsetY; /* +0x14 */
    unsigned char unmodeled_18[0x20 - 0x18];
    DoublewordAlignedVector4 pivot; /* +0x20 */
};

/* Per-frame update of one slot binding: the one-shot phase (flag 4), the countdown that re-arms a scene mode
   (flag 0x10), the mode pick (flag 1 or 0), the blend (flag 2) and the pivot copy (flag 8). */
void actorSlotBindingUpdate(s32 actorHandle) {
    ActorStateRecord *actorState;
    SlotBindingKey *bindingKey;
    ActorBindingRecord *binding;
    ActorFocusTarget *focusTarget;
    s16 countdown;

    actorState = (ActorStateRecord *) actorStateGet();
    bindingKey = actorState->bindingKey;
    if (bindingKey->bindingKind == 1000) {
        binding = actorState->ownBinding;
    } else {
        binding =
            ((SlotBindingCell *) slotBindingFetch(bindingKey->bindingKind))->binding;
    }
    if ((bindingKey->flags & 4) != 0 && bindingKey->phase == 0) {
        if (actorState->view->mode == 32) {
            actorState->view->savedValue.f = actorState->focusTarget->posY.f;
            actorState->view->modeWord = 7;
        }
        bindingKey->phase = 1;
    }
    if ((bindingKey->flags & 0x10) != 0) {
        countdown = bindingKey->countdown;
        if (countdown >= 0) {
            if (countdown == 0) {
                bindingKey->countdown = slotPlaybackRangeEnd((struct SlotPlayback *) actorState->focusTarget, actorState->dispatchA->indexC) - 1;
                XenoActorSetMotion(
                    actorState->focusTarget, slotPlaybackFocusValue((struct SlotPlayback *) actorState->focusTarget, actorState->dispatchA->indexC),
                    actorState->dispatchA->indexC);
            } else {
                bindingKey->countdown--;
                if (bindingKey->countdown <= 0) {
                    bindingKey->countdown = -1;
                }
            }
            return;
        }
    }
    if ((bindingKey->flags & 1) != 0) {
        XenoActorSetMotion(actorState->focusTarget, 10.0f, actorState->dispatchA->indexB);
    } else {
        XenoActorSetMotion(actorState->focusTarget, 10.0f, actorState->dispatchA->indexA);
    }
    if ((bindingKey->flags & 2) != 0) {
        actorState->blendValue = 0.1f;
        focusTarget = actorState->focusTarget;
        Vu0SubVectorXYZ12(actorState, &binding->pivot, (u8 *) focusTarget + 32);
        actorState->focusTarget->posY.f =
            angleTurnTowardHeading(actorState->posX, actorState->posZ, focusTarget->posY.f, actorState->blendValue);
    }
    if ((bindingKey->flags & 8) != 0) {
        *(DoublewordAlignedVector4 *) actorState = binding->pivot;
        actorState->posY.f += binding->offsetY;
        if ((*actorState->flagWordPtr & 0x2000000) == 0) {
            XenoActorSetFocusTarget(actorState->focusTarget, actorState);
        }
    }
}

typedef struct SlotChaseRule {
    u8 pad_00[0x10];
    f32 radiusSquared;
    u8 pad_14[0x13];
    u8 modes[5];
    u8 slots[5];
    u8 count;
} SlotChaseRule;

float MMathCalcDistSquared(const Vector4 *fromPoint, const Vector4 *toPoint);
f32 xglSin(f32 angle);
f32 xglCos(f32 angle);
s32 xzDotWithinLimit(Vector4 *firstDirection, Vector4 *secondDirection, f32 threshold);
void slotDisarm(s32 slotNumber);

/* Chase rule: the first rule slot whose pose is within radiusSquared of the actor is followed and the actor
   aims at it; when none matches, the slot is disarmed. */
void actorChaseRuleApply(void) {
    struct ActorPathState *pathState;
    SlotChaseRule *chaseRule;
    SlotPose *pose;
    s32 i;
    s32 sceneMode;
    s32 slotId;
    s32 ruleCount;

    pathState = actorStateGet();
    chaseRule = (SlotChaseRule *) slotInstanceFetch(pathState->slotNumber, 0, 6);
    ruleCount = chaseRule->count;
    for (i = 0; i < ruleCount; i++) {
        slotId = chaseRule->slots[i];
        if (slotId == 0) {
            pose = pathState->pose;
        } else {
            pose = slotBindingFetch(slotId)->pose;
        }
        if (MMathCalcDistSquared(&pose->origin, &pathState->actor->position) < chaseRule->radiusSquared) {
            sceneMode = chaseRule->modes[i];
            if (sceneMode == 255) {
                sceneMode = pathState->scene[24];
                XenoActorSetMotion(pathState->actor, 10.0f, sceneMode);
            } else if (sceneMode >= 50) {
                XenoActorSetMotion(pathState->actor, 10.0f, sceneMode);
            } else {
                s32 sceneIndex = sceneMode + 24;

                XenoActorSetMotion(pathState->actor, 10.0f, pathState->scene[sceneIndex]);
            }
            pathState->position = pose->origin;
            pathState->position.y += pose->height;
            if (!(pathState->pathHandle->flagBits.value & 0x2000000)) {
                XenoActorSetFocusTarget(pathState->actor, pathState);
            }
            pathState->deltaX = pose->origin.x - pathState->actor->position.x;
            pathState->deltaZ = pose->origin.z - pathState->actor->position.z;
            pathState->lengthScale = pathState->deltaX * pathState->deltaX + pathState->deltaZ * pathState->deltaZ;
            pathState->lengthScale = 1.0f / __builtin_sqrtf(pathState->lengthScale);
            pathState->position.x = pathState->deltaX * pathState->lengthScale;
            pathState->position.z = pathState->deltaZ * pathState->lengthScale;
            pathState->offset.x = xglSin(pathState->actor->rotation.y);
            pathState->offset.z = xglCos(pathState->actor->rotation.y);
            if (!xzDotWithinLimit(&pathState->offset, &pathState->position, xglCos(1.0471976f) + 1.0f)) {
                actorSubXYZ(&pathState->position, &pose->origin, &pathState->actor->position);
                pathState->actor->rotation.y =
                    angleTurnTowardHeading(pathState->position.x, pathState->position.z, pathState->actor->rotation.y, 0.1f);
            }
            return;
        }
    }
    if (pathState->pathRecord->stateFlags & 4) {
        if (pathState->actorModeBlock->kind == 32) {
            pathState->actorModeBlock->mode = 7;
        }
    }
    slotDisarm(pathState->slotNumber);
    /* kept: the trailing i = ruleCount decides the emitted order; removing it is NOTSTRICT. */
    i = ruleCount;
}

void xenoActorSetResetFlags(struct XenoChannelOwner *owner) {
    s32 combinedResetFlags;
    XenoActor *actor;

    actor = owner->actor;
    combinedResetFlags = actor->resetFlags | 3;
    actor->resetFlags = combinedResetFlags;
    XenoActorSetChannelValue(actor, 0.0f);
}

typedef struct ActorSlotState {
    unsigned char unmodeled_00[0x90];
    void *slotRecord; /* +0x90 */
    unsigned char unmodeled_94[0xB0 - 0x94];
    s32 slotNumber; /* +0xB0 */
} ActorSlotState;

typedef struct SlotRecordVector {
    unsigned char unmodeled_00[0x10];
    f32 vector[3]; /* +0x10 */
} SlotRecordVector;

/* Clears the three-float vector of the slot record that slotInstanceFetch(slot, 0, 1) returns. */
void slotRecordClearVector(void) {
    ActorSlotState *actorSlotState;
    SlotRecordVector *slotVector;
    f32 zeroVector;

    actorSlotState = (ActorSlotState *) actorStateGet();
    actorSlotState->slotRecord = slotInstanceFetch(actorSlotState->slotNumber, 0, 1);
    slotVector = actorSlotState->slotRecord;
    zeroVector = 0.0f;
    slotVector->vector[2] = zeroVector;
    slotVector->vector[1] = zeroVector;
    slotVector->vector[0] = zeroVector;
}

/* Child record: the state word at 0x4EC has its two low bits cleared. */
typedef struct EnepcChild {
    unsigned char unk_0000[0x4EC];
    s32 stateFlags;
} EnepcChild;

/* Object whose word at +0x04 is the child record pointer. */
typedef struct EnepcObject {
    unsigned char unk_00[0x4];
    struct EnepcChild *child;
} EnepcObject;

void sbNativeChildClearStateBits(EnepcObject *enepcObject) {
    EnepcChild *child;

    child = enepcObject->child;
    child->stateFlags &= ~3;
}

s32 VM_PLUGIN_CNT_GET(s32 index);
s32 vmArgGet(s32 vm, s32 argIndex);
s32 rgDispModelGetActorId(s32 argument);
s32 slotFindActorBinding(s32 actorId);
void sbSlotJumpRequest(s32 index, s32 mode);

typedef struct SceneModelRecord {
    s32 modelFlags; /* +0x00 */
    unsigned char unmodeled_04[0x08 - 0x04];
    u16 sceneFlags; /* +0x08 */
    unsigned char unmodeled_0A[0x10 - 0x0A];
    s32 modelKind; /* +0x10 */
} SceneModelRecord;

s32 slotStreamEmitInitial(s32 slotNumber, s32 first, s32 second, s32 mode);
void slotSetValueSelector(s32 value, s32 which);
void func_0027AB00(s32 stream);

/* Script native setAlgoType(modelKey, firstValue, secondValue): starts the slot stream of the model's instance;
   a failed lookup or emit sends jump request 2. */
s32 enepcSetAlgoType(s32 vm) {
    s32 modelKey;
    s32 streamFirst;
    s32 streamSecond;
    s32 actorId;
    s32 instanceSlot;
    s32 streamMode;
    SceneModelRecord *sceneModel;

    if (VM_PLUGIN_CNT_GET(vm) != 3) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    modelKey = vmArgGet(vm, 1);
    streamFirst = vmArgGet(vm, 2);
    streamSecond = vmArgGet(vm, 3);
    actorId = rgDispModelGetActorId(modelKey);
    if (actorId != 0) {
        instanceSlot = slotFindActorBinding(actorId);
        if (instanceSlot != -1) {
            sceneModel = (SceneModelRecord *) RgDispModelFindByKey(modelKey);
            streamMode = (sceneModel->modelKind == 4);
            streamMode = (sceneModel->modelFlags & 0x100) ? (streamMode | 2) : streamMode;
            if (slotStreamEmitInitial(instanceSlot, streamFirst, streamSecond, streamMode) == 0) {
                sbSlotJumpRequest(vm, 2);
                return 0;
            }
            slotSetValueSelector(instanceSlot, 0);
            func_0027AB00(instanceSlot);
        } else {
            sbSlotJumpRequest(vm, 2);
            return 0;
        }
    }
    return 1;
}

s32 vmArgTagGet(s32 vm, s32 index);

/* Script native setParams(modelKey, setupSize, ...): applies the setup record with the argument values and tags
   that follow; an argument-count mismatch sends jump request 2. */
s32 enepcSetParams(s32 vm) {
    s32 modelKey;
    s32 setupSize;
    s32 actorId;
    s32 instanceSlot;
    u32 expectedArgCount;
    s32 setupArgValues[8];
    s32 setupArgTags[8];
    u32 vmArgNumber;
    u32 setupArgByteOffset;

    if (VM_PLUGIN_CNT_GET(vm) >= 2) {
        modelKey = vmArgGet(vm, 1);
        setupSize = vmArgGet(vm, 2);
        actorId = rgDispModelGetActorId(modelKey);
        if (actorId != 0) {
            instanceSlot = slotFindActorBinding(actorId);
            if (instanceSlot != -1) {
                expectedArgCount = slotSetupRecordSize(instanceSlot, setupSize);
                if (VM_PLUGIN_CNT_GET(vm) == expectedArgCount) {
                    vmArgNumber = 3;
                    if (expectedArgCount >= vmArgNumber) {
                        setupArgByteOffset = 0;
                        for (; vmArgNumber <= expectedArgCount; vmArgNumber++) {
                            *(s32 *) ((u8 *) setupArgValues + setupArgByteOffset) = vmArgGet(vm, vmArgNumber);
                            *(s32 *) ((u8 *) setupArgTags + setupArgByteOffset) = vmArgTagGet(vm, vmArgNumber);
                            setupArgByteOffset += 4;
                        }
                    }
                    if (slotPresetApplySetup(instanceSlot, setupSize, setupArgValues, setupArgTags) != 0) {
                        return 1;
                    }
                }
            }
        } else {
            return 1;
        }
    }
    sbSlotJumpRequest(vm, 2);
    return 0;
}


/* Script native talkAlgoType(modelKey, value): writes the 16-bit value into the instance's slot word 8. */
s32 enepcTalkAlgoType(s32 vm) {
    s32 modelKey;
    u16 halfwordValue;
    s32 actorId;
    s32 instanceSlot;

    if (VM_PLUGIN_CNT_GET(vm) != 2) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    modelKey = vmArgGet(vm, 1);
    halfwordValue = vmArgGet(vm, 2);
    actorId = rgDispModelGetActorId(modelKey);
    if (actorId != 0) {
        instanceSlot = slotFindActorBinding(actorId);
        if (instanceSlot != -1) {
            xenoActorWriteSlotWord(instanceSlot, halfwordValue);
        } else {
            sbSlotJumpRequest(vm, 2);
            return 0;
        }
    }
    return 1;
}

void func_0027AE00(s32 turnTarget);
void rgDispModelSetTurnToward(s32 turnFlag, s32 argument);

/* Script native talkStart(modelKey): turns the instance's slot toward the model. */
s32 enepcTalkStart(s32 vm) {
    s32 jumpCode;
    s32 modelKey;
    s32 actorId;
    s32 instanceSlot;

    if (VM_PLUGIN_CNT_GET(vm) != 1) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    modelKey = vmArgGet(vm, 1);
    actorId = rgDispModelGetActorId(modelKey);
    if (actorId != 0) {
        instanceSlot = slotFindActorBinding(actorId);
        jumpCode = 2;
        if (instanceSlot != -1) {
            func_0027AE00(instanceSlot);
            rgDispModelSetTurnToward(1, modelKey);
        } else {
            sbSlotJumpRequest(vm, jumpCode);
            return 0;
        }
    }
    return 1;
}

void slotDisarmClearFlag(s32 slotNumber);

/* Script native talkEnd(modelKey): clears the instance's slot turn flag and sets the turn toward the model. */
s32 enepcTalkEnd(s32 vm) {
    s32 modelKey;
    s32 actorId;
    s32 instanceSlot;

    if (VM_PLUGIN_CNT_GET(vm) != 1) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    modelKey = vmArgGet(vm, 1);
    actorId = rgDispModelGetActorId(modelKey);
    if (actorId != 0) {
        instanceSlot = slotFindActorBinding(actorId);
        if (instanceSlot != -1) {
            slotDisarmClearFlag(instanceSlot);
            rgDispModelSetTurnToward(0, modelKey);
        } else {
            sbSlotJumpRequest(vm, 2);
            return 0;
        }
    }
    return 1;
}

typedef struct RgDispModelRecord {
    s32 modelFlags;                        /* +0x00 */
    unsigned char unmodeled_04[0x8 - 0x4]; /* +0x04 */
    unsigned short stateHalf;              /* +0x08 */
} RgDispModelRecord;

void func_0027B068(s32 actorSlot);
void func_0027B250(void);
RgDispModelRecord *sceneCountGet(void);

/* Script native pause(thread, modelKey): pauses the model's instance, or the scene model when the key is 0. */
s32 enepcPause(SbThread *thread) {
    s32 modelKey;
    s32 actorId;
    s32 instanceSlot;
    RgDispModelRecord *dispModel;
    if (VM_PLUGIN_CNT_GET(thread) == 1) {
        modelKey = vmArgGet(thread, 1);
        if (modelKey != 0) {
            actorId = rgDispModelGetActorId(modelKey);
            if (actorId != 0) {
                instanceSlot = slotFindActorBinding(actorId);
                if (instanceSlot != -1) {
                    func_0027B068(instanceSlot);
                    return 1;
                }
            } else {
                return 1;
            }
        } else {
            goto scene;
        }
    }
    sbSlotJumpRequest(thread, 2);
    return 0;
scene:
    func_0027B250();
    dispModel = (RgDispModelRecord *) RgDispModelFindByKey(0);
    dispModel->modelFlags |= 0x80000;
    if (dispModel->modelFlags & 0x100) {
        ((RgDispModelRecord *) sceneCountGet())->stateHalf |= 0x100;
    }
    return 1;
}

void func_0027B0E0(s32 instanceSlot);
s32 sceneWordGet(void);
void tiMRStateSetPosition(void *motionState, float position);
void func_0027B2B0(void);

/* Script native action(vm, modelKey): clears the 0x10000 flag of the model record, or of the default record
   when the key is 0. */
s32 enepcAction(s32 vm) {
    s32 modelKey;
    s32 actorId;
    s32 instanceSlot;
    s32 *dispModelWords;

    if (VM_PLUGIN_CNT_GET(vm) == 1) {
        modelKey = vmArgGet(vm, 1);
        if (modelKey == 0) {
            goto no_model;
        }
        dispModelWords = RgDispModelFindByKey(modelKey);
        actorId = rgDispModelGetActorId(modelKey);
        if (actorId != 0) {
            instanceSlot = slotFindActorBinding(actorId);
            if (instanceSlot != -1) {
                func_0027B0E0(instanceSlot);
                if (dispModelWords != 0) {
                    dispModelWords[2] &= 0xfffeffff;
                }
                return 1;
            }
        } else {
            return 1;
        }
    }
    sbSlotJumpRequest(vm, 2);
    return 0;
no_model: {
    s32 *defaultModelWords;
    s32 sceneWord;

    defaultModelWords = RgDispModelFindByKey(0);
    sceneWord = sceneWordGet();
    if (defaultModelWords != 0) {
        defaultModelWords[2] &= 0xfffeffff;
        defaultModelWords[0] &= 0xfff7ffff;
    }
    if (sceneWord != 0) {
        *(s32 *) (sceneWord + 1260) &= 0xfffffffd;
        tiMRStateSetPosition((void *) (sceneWord + 1392), 0.0f);
        *(float *) (sceneWord + 1396) = 1.0f;
    }
    func_0027B2B0();
    return 1;
}
}

void slotPlaybackApplyRecord(s32 record, s32 instance, s32 *spec);

/* Script native motion(vm, ...): six arguments; applies the playback record to the instance or the scene and
   clears 0x20 of the 16-bit state word at +8. */
s32 enepcMotion(s32 vm) {
    s32 spec[5];
    s32 modelKey;
    s32 *dispModelWords;
    s32 instanceSlot;
    s32 *slotBinding;
    s16 *playbackState;

    if (VM_PLUGIN_CNT_GET(vm) == 6) {
        modelKey = vmArgGet(vm, 1);
        dispModelWords = RgDispModelFindByKey(modelKey);
        if (dispModelWords[9] != 0 || modelKey == 0) {
            instanceSlot = slotFindActorBinding(dispModelWords[9]);
            if (instanceSlot == -1 && modelKey != 0) {
                return 1;
            }
            spec[0] = vmArgGet(vm, 2);
            if (vmArgTagGet(vm, 3) != 0) {
                spec[1] = vmArgGet(vm, 3);
            } else {
                spec[1] = 100;
            }
            if (vmArgTagGet(vm, 4) != 0) {
                spec[2] = vmArgGet(vm, 4) + 1;
            } else {
                spec[2] = 0;
            }
            if (vmArgTagGet(vm, 5) != 0) {
                spec[3] = vmArgGet(vm, 5) + 1;
            } else {
                spec[3] = 0;
            }
            spec[4] = vmArgGet(vm, 6);
            if (modelKey == 0) {
                slotPlaybackApplyRecord(sceneWordGet(), sceneFlagWordGet(), spec);
                playbackState = (s16 *) sceneCountGet();
            } else {
                slotBinding = (s32 *) slotBindingFetch(instanceSlot);
                slotPlaybackApplyRecord(slotBinding[1], (s32) slotInstanceFetch(instanceSlot, 0, 2) + 24, spec);
                playbackState = slotInstanceFetch(instanceSlot, 0, 8);
            }
            *(u16 *) ((u8 *) playbackState + 8) &= 0xffdf;
            goto request_done;
        }
    }
    sbSlotJumpRequest(vm, 2);
    return 0;
request_done:
    return 1;
}

void slotDrawStateFromSpec(s32 drawState, s32 *spec);

/* Script native lookat(vm, ...): five arguments; sends the draw-state spec to the instance or the scene. */
s32 enepcLookAt(s32 vm) {
    s32 spec[5];
    s32 modelKey;
    s32 actorId;
    s32 instanceSlot;
    s32 drawTarget;

    if (VM_PLUGIN_CNT_GET(vm) == 5) {
        modelKey = vmArgGet(vm, 1);
        actorId = rgDispModelGetActorId(modelKey);
        if (actorId == 0) {
            goto request_granted;
        }
        instanceSlot = slotFindActorBinding(actorId);
        if (instanceSlot != -1 || modelKey == 0) {
            spec[0] = 0;
            if (vmArgTagGet(vm, 2) != 0) {
                spec[1] = vmArgGet(vm, 2);
            } else {
                spec[1] = -1;
            }
            spec[2] = vmArgGet(vm, 3);
            spec[3] = vmArgGet(vm, 4);
            spec[4] = vmArgGet(vm, 5);
            if (modelKey == 0) {
                drawTarget = sceneCountGet();
            } else {
                drawTarget = (s32) slotInstanceFetch(instanceSlot, 0, 8);
            }
            slotDrawStateFromSpec(drawTarget, spec);
            return 1;
        }
    }
    sbSlotJumpRequest(vm, 2);
    return 0;
request_granted:
    return 1;
}

union FloatWordView {
    float f;
    s32 w;
};


/* Script native move(vm, ...): eight arguments; the first three floats default to the scene or instance vector
   at +0, +4 and +8, scaled by 100. */
s32 enepcMove(s32 vm) {
    s32 spec[8];
    s32 modelKey;
    s32 actorId;
    s32 instanceSlot;
    s32 vectorAddress;
    s32 drawTarget;

    if (VM_PLUGIN_CNT_GET(vm) == 8) {
        modelKey = vmArgGet(vm, 1);
        actorId = rgDispModelGetActorId(modelKey);
        if (actorId == 0) {
            goto request_done;
        }
        instanceSlot = slotFindActorBinding(actorId);
        if (instanceSlot != -1 || modelKey == 0) {
            if (modelKey == 0) {
                vectorAddress = sceneWordGet() + 32;
            } else {
                vectorAddress = actorId + 32;
            }
            spec[0] = 1;
            if (vmArgTagGet(vm, 2) != 0) {
                spec[1] = vmArgGet(vm, 2);
            } else {
                spec[1] = (s32) (((union FloatWordView *) (vectorAddress + 0))->f * 100.0f);
            }
            if (vmArgTagGet(vm, 3) != 0) {
                spec[2] = vmArgGet(vm, 3);
            } else {
                spec[2] = (s32) (((union FloatWordView *) (vectorAddress + 4))->f * 100.0f);
            }
            if (vmArgTagGet(vm, 4) != 0) {
                spec[3] = vmArgGet(vm, 4);
            } else {
                spec[3] = (s32) (((union FloatWordView *) (vectorAddress + 8))->f * 100.0f);
            }
            spec[4] = vmArgGet(vm, 5);
            spec[5] = vmArgGet(vm, 6);
            spec[6] = vmArgGet(vm, 7);
            spec[7] = vmArgGet(vm, 8);
            if (modelKey == 0) {
                drawTarget = sceneCountGet();
            } else {
                drawTarget = (s32) slotInstanceFetch(instanceSlot, 0, 8);
            }
            slotDrawStateFromSpec(drawTarget, spec);
            goto request_done;
        }
    }
    sbSlotJumpRequest(vm, 2);
    return 0;
request_done:
    return 1;
}

typedef struct ActorPayloadWords {
    s32 baseOffset;    /* +0x00 */
    s32 sectionOffset; /* +0x04 */
} ActorPayloadWords;

s32 func_001B6918(s32 unit, s32 channel, s32 command, s32 timeout);
s32 xcLocatePayload(ActorPayloadWords **out, s32 handle);

/* Script native ExMotion(thread, modelKey, payloadKey): stores the payload pointer of the section into the
   instance or scene word at +1304. */
s32 enepcExMotion(SbThread *thread) {
    ActorPayloadWords *payloadRoot;
    ActorPayloadWords *sectionView;
    s32 modelKey;
    s32 payloadKey;
    s32 actorId;
    s32 instanceSlot;
    s32 payloadId;
    s32 storedValue;

    if (VM_PLUGIN_CNT_GET(thread) != 2) {
        goto tail;
    }
    modelKey = vmArgGet(thread, 1);
    payloadKey = vmArgGet(thread, 2);
    actorId = rgDispModelGetActorId(modelKey);
    if (actorId != 0) {
        instanceSlot = slotFindActorBinding(actorId);
        if (instanceSlot == -1 && modelKey != 0) {
            goto tail;
        }
        payloadId = func_001B6918(0, 0, payloadKey, -1);
        if (payloadId == 0) {
            goto ret;
        }
        xcLocatePayload(&payloadRoot, payloadId);
        sectionView = payloadRoot;
        if (modelKey == 0) {
            actorId = sceneWordGet();
        }
        storedValue = sectionView->sectionOffset != 0 ? (s32) payloadRoot + sectionView->baseOffset : 0;
        *(s32 *) (actorId + 1304) = storedValue;
        goto ret;
    } else {
        return 1;
    }
tail:
    sbSlotJumpRequest(thread, 2);
    return 0;
ret:
    return 1;
}

struct VmSlotWordPair {
    s32 recordSlotNo;
    s32 updatedValue;
};

void slotPlaybackApplyIndexedByte(s32 playback, u8 *slotBytes, struct VmSlotWordPair *indexedByte);

/* Script native defaultMotion(vm, modelKey, recordSlot, value): applies the indexed slot byte update to the
   scene or the instance. */
s32 enepcDefaultMotion(s32 vm) {
    struct VmSlotWordPair playbackArgs;
    s16 *instanceWords;
    s32 modelKey;
    s32 actorId;
    s32 instanceSlot;
    s32 sceneWord;
    s32 sceneFlags;
    if (VM_PLUGIN_CNT_GET(vm) == 3) {
        modelKey = vmArgGet(vm, 1);
        actorId = rgDispModelGetActorId(modelKey);
        if (actorId != 0) {
            instanceSlot = slotFindActorBinding(actorId);
            if (instanceSlot != -1 || modelKey == 0) {
                playbackArgs.recordSlotNo = vmArgGet(vm, 2);
                playbackArgs.updatedValue = vmArgGet(vm, 3);
                if (modelKey == 0) {
                    sceneWord = sceneWordGet();
                    sceneFlags = sceneFlagWordGet();
                    slotPlaybackApplyIndexedByte(sceneWord, (u8 *) sceneFlags, &playbackArgs);
                } else {
                    instanceWords = slotInstanceFetch(instanceSlot, 0, 2);
                    slotPlaybackApplyIndexedByte(actorId, (u8 *) instanceWords + 0x18, &playbackArgs);
                }
                return 1;
            }
        } else {
            return 1;
        }
    }
    sbSlotJumpRequest(vm, 2);
    return 0;
}

extern struct SbNativeMethod enepcNativeTable[];
int sbNativeOwnerAdd(const char *name, void *methods);

void enepcRegisterNatives(void) {
    sbNativeOwnerAdd(enepcModuleName, enepcNativeTable);
}

struct SbNativeMethod enepcNativeTable[13] = {
    { enepcNameSetAlgoType, enepcSetAlgoType },
    { enepcNameSetParams, enepcSetParams },
    { enepcNameTalkAlgoType, enepcTalkAlgoType },
    { enepcNameTalkStart, enepcTalkStart },
    { enepcNameTalkEnd, enepcTalkEnd },
    { enepcNamePause, enepcPause },
    { enepcNameAction, enepcAction },
    { enepcNameMotion, enepcMotion },
    { enepcNameExMotion, enepcExMotion },
    { enepcNameDefaultMotion, enepcDefaultMotion },
    { enepcNameLookat, enepcLookAt },
    { enepcNameMove, enepcMove },
    { 0, 0 },
};
