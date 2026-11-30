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
    s32 controlOffset;
    u8 *durationBaseB;
    u8 *stepBaseB;
    u8 *durationBaseA;

    for (i = 0; i < 4; i++) {
        actor = &base[i];
        actor->position.vector.x = actor->position.vector.y = actor->position.vector.z = 0.0f;
        actor->position.vector.w = 1.0f;
        actor->rotation.vector.x = actor->rotation.vector.y = actor->rotation.vector.z = 0.0f;
        actor->rotation.vector.w = 1.0f;
        actor->scale.vector.x = actor->scale.vector.y = actor->scale.vector.z = 0.0f;
        actor->scale.vector.w = 1.0f;
        actor->eventFlags = 10;
        *(TransformPosition *) &actor->positionFrom = actor->position;
        *(TransformPosition *) &actor->rotationFrom = actor->rotation;
        *(TransformPosition *) &actor->scaleFrom = actor->scale;
        actor->id = -1;
        actor->model = 0;
        *(TransformPosition *) &actor->positionFrom = *(TransformPosition *) &actor->positionTo = actor->position;
        *(TransformPosition *) &actor->rotationFrom = *(TransformPosition *) &actor->rotationTo = actor->rotation;
        *(TransformPosition *) &actor->scaleFrom = *(TransformPosition *) &actor->scaleTo = actor->scale;
        actor->previousPosition.vector.x = actor->previousPosition.vector.y
            = actor->previousPosition.vector.z = 0.0f;
        actor->previousPosition.vector.w = 1.0f;
        actor->fadeAlpha = actor->alphaFrom = actor->alphaTo = 1.0f;
        /* Narrow the shared counter for these halfword resets; the sound reset uses its full word. */
        for (j = 0; j < 4; j = (s16) (j + 1)) {
            actor->auxiliaryBlendVectors[j].vector.x = actor->auxiliaryBlendVectors[j].vector.y
                = actor->auxiliaryBlendVectors[j].vector.z = actor->auxiliaryBlendVectors[j].vector.w = 0.0f;
            actor->auxiliaryBlendVectors[j + 3].vector.x = actor->auxiliaryBlendVectors[j + 3].vector.y
                = actor->auxiliaryBlendVectors[j + 3].vector.z = actor->auxiliaryBlendVectors[j + 3].vector.w = 0.0f;
            actor->auxiliaryBlendVectors[j + 6].vector.x = actor->auxiliaryBlendVectors[j + 6].vector.y
                = actor->auxiliaryBlendVectors[j + 6].vector.z = actor->auxiliaryBlendVectors[j + 6].vector.w = 0.0f;
            actor->auxiliaryBlendVectors[j + 9].vector.x = actor->auxiliaryBlendVectors[j + 9].vector.y
                = actor->auxiliaryBlendVectors[j + 9].vector.z = actor->auxiliaryBlendVectors[j + 9].vector.w = 0.0f;
        }
        actor->auxiliaryVectorFrom.vector.x = actor->auxiliaryVectorFrom.vector.y
            = actor->auxiliaryVectorFrom.vector.z = actor->auxiliaryVectorFrom.vector.w = 0.0f;
        actor->auxiliaryBlendVectors[12].vector.x = actor->auxiliaryBlendVectors[12].vector.y
            = actor->auxiliaryBlendVectors[12].vector.z = actor->auxiliaryBlendVectors[12].vector.w = 0.0f;
        actor->auxiliaryVectorTo = actor->auxiliaryVectorFrom;
        actor->auxiliaryBlendTo = actor->auxiliaryBlendVectors[12];
        actor->auxiliaryBlendScalars.scalar.from = actor->auxiliaryBlendScalars.scalar.to = 0.0f;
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
        /* Keep the reset's shared 0x220 byte displacement: the three cursors reach controls
           [j + 3], [j + 6] and [j + 9]. All addresses stay within auxiliaryBlendControls.
           Direct array accesses let GCC combine the cursors and change the original scheduling. */
        for (j = 0; j < 4; j = (s16) (j + 1)) {
            controlOffset = j * sizeof(s16) + 0x220;
            actor->auxiliaryBlendControls[j] = -1;
            durationBaseA = (u8 *) actor + (0x222 - 0x220);
            stepBaseB = (u8 *) actor + (0x228 - 0x220);
            durationBaseB = (u8 *) actor + (0x22E - 0x220);
            *(s16 *) (durationBaseA + controlOffset) = 0;
            *(s16 *) (stepBaseB + controlOffset) = -1;
            *(s16 *) (durationBaseB + controlOffset) = 0;
        }
        actor->auxiliaryBlendControls[12] = -1;
        actor->auxiliaryBlendControls[13] = 0;
        actor->auxiliaryBlendControls[14] = -1;
        actor->auxiliaryBlendControls[15] = 0;
        actor->auxiliaryBlendControls[16] = -1;
        actor->auxiliaryBlendControls[17] = 0;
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
