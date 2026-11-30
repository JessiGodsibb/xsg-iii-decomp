/*
 * OV04 original TU 0: 0x00a80000..0x00a802a0 (1 functions)
 */
#include "common.h"
#include "ov04/board.h"

void actorTableReset(void)
{
    MovingActorSlot *base = gMovingActorSlots.slots;
    MovingActorSlot *actor;
    s16 i;
    s32 j;
    s32 invalidSound;

    for (i = 0; i < 4; i++) {
        actor = &base[i];
        actor->position.vector.x = actor->position.vector.y = actor->position.vector.z = 0.0f;
        actor->position.vector.w = 1.0f;
        actor->rotation.vector.x = actor->rotation.vector.y = actor->rotation.vector.z = 0.0f;
        actor->rotation.vector.w = 1.0f;
        actor->scale.vector.x = actor->scale.vector.y = actor->scale.vector.z = 0.0f;
        actor->scale.vector.w = 1.0f;
        actor->eventFlags = 10;
        actor->positionFrom = actor->position;
        actor->rotationFrom = actor->rotation;
        actor->scaleFrom = actor->scale;
        actor->id = -1;
        actor->model = 0;
        actor->positionFrom = actor->positionTo = actor->position;
        actor->rotationFrom = actor->rotationTo = actor->rotation;
        actor->scaleFrom = actor->scaleTo = actor->scale;
        actor->previousPosition.vector.x = actor->previousPosition.vector.y
            = actor->previousPosition.vector.z = 0.0f;
        actor->previousPosition.vector.w = 1.0f;
        actor->fadeAlpha = actor->alphaFrom = actor->alphaTo = 1.0f;
        /* Both loops run one past the three-entry arrays, as the original does. */
        for (j = 0; j < 4; j = (s16) (j + 1)) {
            actor->auxiliaryFromA[j].vector.x = actor->auxiliaryFromA[j].vector.y
                = actor->auxiliaryFromA[j].vector.z = actor->auxiliaryFromA[j].vector.w = 0.0f;
            actor->auxiliaryToA[j].vector.x = actor->auxiliaryToA[j].vector.y
                = actor->auxiliaryToA[j].vector.z = actor->auxiliaryToA[j].vector.w = 0.0f;
            actor->auxiliaryFromB[j].vector.x = actor->auxiliaryFromB[j].vector.y
                = actor->auxiliaryFromB[j].vector.z = actor->auxiliaryFromB[j].vector.w = 0.0f;
            actor->auxiliaryToB[j].vector.x = actor->auxiliaryToB[j].vector.y
                = actor->auxiliaryToB[j].vector.z = actor->auxiliaryToB[j].vector.w = 0.0f;
        }
        actor->auxiliaryVectorFrom.vector.x = actor->auxiliaryVectorFrom.vector.y
            = actor->auxiliaryVectorFrom.vector.z = actor->auxiliaryVectorFrom.vector.w = 0.0f;
        actor->auxiliaryFromC.vector.x = actor->auxiliaryFromC.vector.y
            = actor->auxiliaryFromC.vector.z = actor->auxiliaryFromC.vector.w = 0.0f;
        actor->auxiliaryVectorTo = actor->auxiliaryVectorFrom;
        actor->auxiliaryToC = actor->auxiliaryFromC;
        actor->auxiliaryScalarFrom = actor->auxiliaryScalarTo = 0.0f;
        actor->screenPosition.x = actor->screenPosition.y = 0;
        actor->targetPitch = 0.0f;
        actor->targetHeading = 0.0f;
        actor->positionStep = -1;
        actor->positionDuration = 0;
        actor->rotationStep = -1;
        actor->rotationDuration = 0;
        actor->scaleStep = -1;
        actor->scaleDuration = 0;
        actor->alphaStep = -1;
        actor->alphaDuration = 0;
        for (j = 0; j < 4; j = (s16) (j + 1)) {
            actor->auxiliaryStepA[j] = -1;
            actor->auxiliaryDurationA[j] = 0;
            actor->auxiliaryStepB[j] = -1;
            actor->auxiliaryDurationB[j] = 0;
        }
        actor->auxiliaryStepC = -1;
        actor->auxiliaryDurationC = 0;
        actor->auxiliaryStepD = -1;
        actor->auxiliaryDurationD = 0;
        actor->auxiliaryStepE = -1;
        actor->auxiliaryDurationE = 0;
        actor->stillFrames = 0;
        actor->extent.vector.x = actor->extent.vector.y = actor->extent.vector.z = actor->extent.vector.w = 0.0f;
        actor->auxiliaryBlendState = 0;
        actor->motionState = ACTOR_STATE_IDLE;
        actor->timer = 0;
        actor->walkTarget.vector.x = actor->walkTarget.vector.y = actor->walkTarget.vector.z = 0.0f;
        actor->direction = -1;
        actor->frameCount = 0;
        actor->liftIndex = -1;
        actor->voiceHandle = -1;
        invalidSound = -1;
        for (j = 1; j > -1; j--) {
            actor->soundHandles[j] = invalidSound;
        }
    }
}
