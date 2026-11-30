#include "common.h"
#include "shared.h"
#include "ov04/board.h"
#include "ov04/option_state.h"

#include "main/xgl_2.h"
#include "ov04/get_017.h"
#include "ov04/get_019.h"
#include "ov04/libc.h"
#include "ov04/tu002.h"
#include "ov04/tu004.h"
#include "ov04/tu007.h"
#include "ov04/tu008.h"
#include "ov04/tu014.h"
#include "ov04/tu010.h"
#include "ov04/tu015.h"
#include "ov04/tu018.h"
#include "ov04/tu020.h"
#include "ov04/pad.h"
#include "ov04/tu001.h"
#include "ov04/tu022.h"
#include "ov04/main_calls.h"

struct XglCamera;
struct XglCamera *xglStudioSelectGetActiveCamera(int studio_index);

void _CurMatrixSet(Matrix4 *matrix);

void _CurSetViewScaleTrans(Vector4 *scale, Vector4 *translation);

int _CurRotTransPersClipScreen(ScreenVector4 *screenOut, const Vector4 *point);



/* The magnitude of a coordinate change, compared in double precision as the original does. */
static inline double actorDeltaMagnitude(f32 value)
{
    double delta = value;
    double zero = 0.0;

    if (delta < zero) {
        delta = zero - delta;
    }
    return delta;
}

#define RADIANS_TO_DEGREES(angle) ((angle) / 3.1415927f * 180.0f)

/* Moves the board camera: the left stick moves the focus, the right stick turns and tilts the camera, and the
   direction buttons snap it to the next view (the once-through do/while (0) loops give the original block order). */
void boardCameraUpdate(void)
{
    s32 firstAxis;
    s32 secondAxis;
    f32 magnitude = 0.0f;
    f32 step = 0.0f;
    f32 heading = 0.0f;
    f32 baseHeading = gScreenModeControlStorage.cameraMoveHeading;
    f32 angleStep;
    f32 padX;
    f32 padY;
    f32 pitchStep;
    f32 yawStep;
    Vector4 orbitPoint;

    firstAxis = D_4B3470[0].leftX * 2;
    secondAxis = D_4B3470[0].leftY * 2;
    if (!(gScreenModeControlStorage.modeBits & 0x20)
        && gScreenModeControlStorage.cameraDistanceHome < 0.0f) {
        /* Quantize the stick heading to one of 256 directions. */
        angleStep = 0.024543693f;
        padX = I2F(firstAxis);
        padY = I2F(secondAxis);
        magnitude = __builtin_sqrtf(padX * padX + padY * padY);
        if (magnitude > 256.0f) {
            magnitude = 256.0f;
        }
        heading = Get_Decimal_Surplus_for_Radius(
            func_00303DF0((atan2f(padX, padY) + angleStep * 0.5f) / angleStep) * angleStep + baseHeading);
    }
    step = magnitude * 0.001f;
    gScreenModeControlStorage.cameraFocus.vector.x += xglSin(heading) * step;
    gScreenModeControlStorage.cameraFocus.vector.z += xglCos(heading) * step;
    if (gScreenModeControlStorage.screenMode == 13) {
        if (D_4B3470[0].held & PAD_L1) {
            gScreenModeControlStorage.cameraFocus.vector.y += 0.075f;
        }
        if (D_4B3470[0].held & PAD_L2) {
            gScreenModeControlStorage.cameraFocus.vector.y -= 0.075f;
        }
    }
    if (gScreenModeControlStorage.cameraFocus.vector.x < -0.5f) {
        gScreenModeControlStorage.cameraFocus.vector.x = -0.5f;
    }
    if (gScreenModeControlStorage.cameraFocus.vector.x > 19.5f) {
        gScreenModeControlStorage.cameraFocus.vector.x = 19.5f;
    }
    if (gScreenModeControlStorage.cameraFocus.vector.z < -0.5f) {
        gScreenModeControlStorage.cameraFocus.vector.z = -0.5f;
    }
    if (gScreenModeControlStorage.cameraFocus.vector.z > 19.5f) {
        gScreenModeControlStorage.cameraFocus.vector.z = 19.5f;
    }
    if (gScreenModeControlStorage.cameraFocus.vector.y < 0.0f) {
        gScreenModeControlStorage.cameraFocus.vector.y = 0.0f;
    }
    if (gScreenModeControlStorage.cameraFocus.vector.y > 16.0f) {
        gScreenModeControlStorage.cameraFocus.vector.y = 16.0f;
    }
    if (!(gScreenModeControlStorage.modeBits & 0x20) && (D_4B3470[0].pressed & 0x200)) {
        gScreenModeControlStorage.cameraFocus = gScreenModeControlStorage.cameraFocusTarget;
        gScreenModeControlStorage.cameraPitchHome = gScreenModeControlStorage.cameraPitchTarget;
        gScreenModeControlStorage.cameraYawHome = gScreenModeControlStorage.cameraYawTarget;
        gScreenModeControlStorage.cameraDistanceHome = gScreenModeControlStorage.cameraDistanceTarget;
    }
    /* The same two variables hold the left stick (x, y) above and the right stick (y, x) from here on. */
    firstAxis = (D_4B3470[0].rightY * 2) * (gOptionWords.reverseCameraY == 1 ? -1.0f : 1.0f);
    secondAxis = (D_4B3470[0].rightX * 2) * (gOptionWords.reverseCameraX == 1 ? -1.0f : 1.0f);
    if (!(gScreenModeControlStorage.cameraDistanceHome >= 0.0f) && (gScreenModeControlStorage.modeBits & 0x40)) {
        secondAxis = 32;
    }
    if (!(gScreenModeControlStorage.modeBits & 0x20)
        && gScreenModeControlStorage.cameraDistanceHome < 0.0f) {
        if (D_4B3470[0].pressed & PAD_R3) {
            ov04CallEntryRoutine(0x1BC);
        }
        if (D_4B3470[0].held & PAD_R3) {
            gScreenModeControlStorage.cameraDistance += I2F(firstAxis) * 0.001f;
            if (gScreenModeControlStorage.cameraDistance < 3.5f) {
                gScreenModeControlStorage.cameraDistance = 3.5f;
            }
            if (gScreenModeControlStorage.cameraDistance > 30.3f) {
                gScreenModeControlStorage.cameraDistance = 30.3f;
            }
        } else {
            pitchStep = I2F(firstAxis) * 0.0001f * (gOptionWords.cameraSpeed + 1.0f);
            yawStep = I2F(secondAxis) * 0.0001f * (gOptionWords.cameraSpeed + 1.0f);
            gScreenModeControlStorage.cameraPitch += pitchStep;
            gScreenModeControlStorage.cameraYaw = angleApproach(gScreenModeControlStorage.cameraYaw,
                gScreenModeControlStorage.cameraYaw + yawStep, 1.0f);
            if (gScreenModeControlStorage.cameraPitch < -1.4137167f) {
                gScreenModeControlStorage.cameraPitch = -1.4137167f;
            }
            if (gScreenModeControlStorage.cameraPitch > 0.09424778f) {
                gScreenModeControlStorage.cameraPitch = 0.09424778f;
            }
        }
    }
    if (gScreenModeControlStorage.screenMode == 9 && !(gOptionWords.flags & 0x1000)) {
        if (D_4B3470[0].pressed & PAD_RIGHT) {
            gScreenModeControlStorage.modeBits |= 0x8000000;
            gScreenModeControlStorage.cameraDistanceHome = gScreenModeControlStorage.cameraDistance;
            gScreenModeControlStorage.cameraPitchHome = gScreenModeControlStorage.cameraPitch;
            soundPlay(-1, 3, 3);
            do {
                if (60.0f <= RADIANS_TO_DEGREES(gScreenModeControlStorage.cameraYawHome)
                    && RADIANS_TO_DEGREES(gScreenModeControlStorage.cameraYawHome) < 150.0f) {
                    gScreenModeControlStorage.cameraYawHome = 2.7052603f;
                    break;
                }
                if (150.0f <= RADIANS_TO_DEGREES(gScreenModeControlStorage.cameraYawHome)
                    && RADIANS_TO_DEGREES(gScreenModeControlStorage.cameraYawHome) < 240.0f) {
                    gScreenModeControlStorage.cameraYawHome = 4.2760568f;
                    break;
                }
                if (240.0f <= RADIANS_TO_DEGREES(gScreenModeControlStorage.cameraYawHome)
                    && RADIANS_TO_DEGREES(gScreenModeControlStorage.cameraYawHome) < 330.0f) {
                    gScreenModeControlStorage.cameraYawHome = 5.8468533f;
                    break;
                }
                gScreenModeControlStorage.cameraYawHome = 1.134464f;
            } while (0);
        }
        if (D_4B3470[0].pressed & PAD_LEFT) {
            gScreenModeControlStorage.modeBits |= 0x8000000;
            gScreenModeControlStorage.cameraDistanceHome = gScreenModeControlStorage.cameraDistance;
            gScreenModeControlStorage.cameraPitchHome = gScreenModeControlStorage.cameraPitch;
            soundPlay(-1, 3, 3);
            do {
                if (70.0f <= RADIANS_TO_DEGREES(gScreenModeControlStorage.cameraYawHome)
                    && RADIANS_TO_DEGREES(gScreenModeControlStorage.cameraYawHome) < 160.0f) {
                    gScreenModeControlStorage.cameraYawHome = 1.134464f;
                    break;
                }
                if (160.0f <= RADIANS_TO_DEGREES(gScreenModeControlStorage.cameraYawHome)
                    && RADIANS_TO_DEGREES(gScreenModeControlStorage.cameraYawHome) < 250.0f) {
                    gScreenModeControlStorage.cameraYawHome = 2.7052603f;
                    break;
                }
                if (250.0f <= RADIANS_TO_DEGREES(gScreenModeControlStorage.cameraYawHome)
                    && RADIANS_TO_DEGREES(gScreenModeControlStorage.cameraYawHome) < 340.0f) {
                    gScreenModeControlStorage.cameraYawHome = 4.2760568f;
                    break;
                }
                gScreenModeControlStorage.cameraYawHome = 5.8468533f;
            } while (0);
        }
        if (D_4B3470[0].pressed & PAD_UP) {
            gScreenModeControlStorage.modeBits |= 0x8000000;
            gScreenModeControlStorage.cameraDistanceHome = gScreenModeControlStorage.cameraDistance;
            gScreenModeControlStorage.cameraYawHome = gScreenModeControlStorage.cameraYaw;
            soundPlay(-1, 3, 3);
            do {
                if (gScreenModeControlStorage.cameraPitchHome > -0.28274333f) {
                    gScreenModeControlStorage.cameraPitchHome = -0.6597344f;
                    break;
                }
                gScreenModeControlStorage.cameraPitchHome = -1.4137167f;
            } while (0);
        }
        if (D_4B3470[0].pressed & PAD_DOWN) {
            gScreenModeControlStorage.modeBits |= 0x8000000;
            gScreenModeControlStorage.cameraDistanceHome = gScreenModeControlStorage.cameraDistance;
            gScreenModeControlStorage.cameraYawHome = gScreenModeControlStorage.cameraYaw;
            soundPlay(-1, 3, 3);
            do {
                if (gScreenModeControlStorage.cameraPitchHome < -1.0367255f) {
                    gScreenModeControlStorage.cameraPitchHome = -0.6597344f;
                    break;
                }
                gScreenModeControlStorage.cameraPitchHome = 0.09424778f;
            } while (0);
        }
    }
    if (gScreenModeControlStorage.cameraDistanceHome >= 0.0f) {
        if (gScreenModeControlStorage.modeBits & 0x8000000) {
            gScreenModeControlStorage.cameraDistance = floatApproach(gScreenModeControlStorage.cameraDistance,
                gScreenModeControlStorage.cameraDistanceHome, 16.0f / (gOptionWords.cameraSpeed + 1));
            gScreenModeControlStorage.cameraPitch = floatApproach(gScreenModeControlStorage.cameraPitch,
                gScreenModeControlStorage.cameraPitchHome, 16.0f / (gOptionWords.cameraSpeed + 1));
            gScreenModeControlStorage.cameraYaw = angleApproach(gScreenModeControlStorage.cameraYaw,
                gScreenModeControlStorage.cameraYawHome, 16.0f / (gOptionWords.cameraSpeed + 1));
        } else {
            gScreenModeControlStorage.cameraDistance = floatApproach(gScreenModeControlStorage.cameraDistance,
                gScreenModeControlStorage.cameraDistanceHome, 16.0f);
            gScreenModeControlStorage.cameraPitch = floatApproach(gScreenModeControlStorage.cameraPitch,
                gScreenModeControlStorage.cameraPitchHome, 16.0f);
            gScreenModeControlStorage.cameraYaw = angleApproach(gScreenModeControlStorage.cameraYaw,
                gScreenModeControlStorage.cameraYawHome, 16.0f);
        }
        if (actorDeltaMagnitude(gScreenModeControlStorage.cameraDistance
                - gScreenModeControlStorage.cameraDistanceHome) < 0.15f
            && actorDeltaMagnitude(gScreenModeControlStorage.cameraPitch
                - gScreenModeControlStorage.cameraPitchHome) < 0.15f
            && actorDeltaMagnitude(gScreenModeControlStorage.cameraYaw
                - Get_Decimal_Surplus_for_Radius(gScreenModeControlStorage.cameraYawHome)) < 0.15f) {
            gScreenModeControlStorage.cameraDistanceHome = -1.0f;
        }
    }
    Get_Point_By_Rotation(gScreenModeControlStorage.cameraSmoothedFocus.ivector, &orbitPoint,
        gScreenModeControlStorage.cameraPitch, gScreenModeControlStorage.cameraYaw,
        gScreenModeControlStorage.cameraDistance);
    gScreenModeControlStorage.cameraPosition.x = floatApproach(gScreenModeControlStorage.cameraPosition.x,
        orbitPoint.x, 11.5f / (gOptionWords.cameraSpeed + 1));
    gScreenModeControlStorage.cameraPosition.y = floatApproach(gScreenModeControlStorage.cameraPosition.y,
        orbitPoint.y, 11.5f / (gOptionWords.cameraSpeed + 1));
    gScreenModeControlStorage.cameraPosition.z = floatApproach(gScreenModeControlStorage.cameraPosition.z,
        orbitPoint.z, 11.5f / (gOptionWords.cameraSpeed + 1));
    gScreenModeControlStorage.cameraSmoothedFocus.vector.x = floatApproach(
        gScreenModeControlStorage.cameraSmoothedFocus.vector.x, gScreenModeControlStorage.cameraFocus.vector.x,
        11.5f / (gOptionWords.cameraSpeed + 1));
    gScreenModeControlStorage.cameraSmoothedFocus.vector.y = floatApproach(
        gScreenModeControlStorage.cameraSmoothedFocus.vector.y, gScreenModeControlStorage.cameraFocus.vector.y,
        11.5f / (gOptionWords.cameraSpeed + 1));
    gScreenModeControlStorage.cameraSmoothedFocus.vector.z = floatApproach(
        gScreenModeControlStorage.cameraSmoothedFocus.vector.z, gScreenModeControlStorage.cameraFocus.vector.z,
        11.5f / (gOptionWords.cameraSpeed + 1));
    cameraSetLookAt(&gScreenModeControlStorage.cameraPosition);
    cameraComputeAngles(&gScreenModeControlStorage.cameraSmoothedFocus.vector);
    lightSetTargetDirection(0, gScreenModeControlStorage.cameraPosition.x
        - gScreenModeControlStorage.cameraSmoothedFocus.vector.x,
        gScreenModeControlStorage.cameraPosition.y - gScreenModeControlStorage.cameraSmoothedFocus.vector.y,
        -(gScreenModeControlStorage.cameraPosition.z - gScreenModeControlStorage.cameraSmoothedFocus.vector.z));
    gScreenModeControlStorage.cameraMoveHeading = Get_Angle(&gScreenModeControlStorage.cameraPosition,
        &gScreenModeControlStorage.cameraSmoothedFocus.vector) - 3.1415927f;
}

/* A spawning actor: its marker spirals down to the spawn point over 240 frames, then the actor appears. */
s32 actorTableStepSpawn(s16 actorIndex)
{
    MovingActorSlot *actor = &gMovingActorSlots.slots[actorIndex];
    TransformSlot *transform = &gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST];
    f32 radius = (240 - actor->timer) * 1.5f / 240.0f;
    f32 rise = (240 - actor->timer) * 2.3f / 240.0f;
    f32 wave;
    f32 x;

    transform->position = actor->position;
    wave = sinf(actor->timer * 3.1415927f * 20.0f / 240.0f);
    x = transform->position.vector.x + wave * radius;
    transform->position.vector.y += rise + 0.3f;
    transform->position.vector.x = x;
    transform->position.vector.z += cosf(actor->timer * 3.1415927f * 20.0f / 240.0f) * radius;
    if (actor->timer <= 48) {
        transform->scale.vector.x = transform->scale.vector.y = transform->scale.vector.z
            = actor->timer * 0.2f / 48.0f;
    }
    if (actor->timer >= 192) {
        transform->scale.vector.x = transform->scale.vector.y = transform->scale.vector.z
            = (240 - actor->timer) * 0.2f / 48.0f;
    }
    if (actor->timer++ >= 240) {
        actorTableStartAppear(actorIndex);
    }
    return 1;
}

s32 actorTableStepSpawnHurried(s16 actorIndex)
{
    TransformSlot *transform;
    MovingActorSlot *actor;

    actor = gMovingActorSlots.slots + actorIndex;
    transform = gTransformPool->slots + actorIndex + MOVING_ACTOR_TRANSFORM_FIRST;
    transform->position.vector.x = floatApproach(transform->position.vector.x, actor->position.vector.x, 4.0f);
    transform->position.vector.y = floatApproach(transform->position.vector.y, actor->position.vector.y - 0.5f, 4.0f);
    transform->position.vector.z = floatApproach(transform->position.vector.z, actor->position.vector.z, 4.0f);
    if (actor->timer++ >= 10) {
        actorTableStartAppear(actorIndex);
    }
    return 1;
}


/* The crushed actor shrinks for 60 frames, then fades out. Returns 0 once it starts fading. */
s32 actorTableStepCrushed(s16 actorIndex)
{
    MovingActorSlot *actor = gMovingActorSlots.slots + actorIndex;
    f32 scale = 0.2f - actor->timer * 0.2f / 60.0f;

    /* (&slots[i])-> rather than slots[i]. or a local pointer: only this keeps the original address arithmetic. */
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->scale.vector.w = 1.0f;
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->scale.vector.z = scale;
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->scale.vector.y = scale;
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->scale.vector.x = scale;
    if (actor->timer++ >= 60) {
        actor->timer = 0;
        actor->motionState = ACTOR_STATE_FADING_OUT;
        return 0;
    }
    return 1;
}

s32 actorTableStepFade(s16 actorIndex) {
    MovingActorSlot *actor;
    f32 elapsedFrames;
    f32 alpha;
    s16 timer;
    s16 actorTableIndex;
    s32 stillFading;

    actorTableIndex = actorIndex;
    actor = gMovingActorSlots.slots + actorTableIndex;
    timer = actor->timer;
    elapsedFrames = timer;
    stillFading = timer < 0x3C;
    actor->timer = actor->timer + 1;
    alpha = 1.0f - (elapsedFrames / 30.0f);
    actor->fadeAlpha = alpha;
    if (stillFading == 0) {
        actorTableRemoveEntry(actorTableIndex);
        return 0;
    }
    return 1;
}

s16 actorTableCountActive(void);

s32 actorTableStepFellOff(s16 actorIndex)
{
    MovingActorSlot *actor = gMovingActorSlots.slots + actorIndex;

    actor->fadeAlpha = 1.0f - actor->timer / 15.0f;
    if (actor->position.vector.y <= 0.0f) {
        actor->targetPitch = 3.1415927f;
        actor->position.vector.y += actor->velocity.y;
        actor->velocity.y -= 0.02f;
        if (actor->velocity.y < -0.5f) {
            actor->velocity.y = -0.5f;
        }
    }
    if (actor->timer++ >= 15) {
        actorTableRemoveEntry(actorIndex);
        if (gScreenModeControlStorage.modeBits & 0x200) {
            if (actorTableCountActive() <= 0) {
                actorTableSpawn(-1, 1);
            }
        }
        return 0;
    }
    return 1;
}

/* A swapped actor rises and fades out; once the new files are read it is spawned again with them. */
s32 actorTableStepCharacterSwap(s16 actorIndex)
{
    MovingActorSlot *actor;
    s16 character;
    void *resource;

    actor = &gMovingActorSlots.slots[actorIndex];
    actor->position.vector.y += actor->velocity.y;
    actor->fadeAlpha = 1.0f - actor->timer / 15.0f;
    actor->velocity.y += 0.05f;
    if (actor->timer++ >= 15) {
        if (xglCdReadFileTable[0].state != 3 || xglCdReadFileTable[1].state != 3 ||
            xglCdReadFileTable[2].state != 3) {
            actor->timer--;
            return 1;
        }
        character = actor->id;
        actorTableRemoveEntry(actorIndex);
        resource = func_001B6918(0, 0, D_00AA9078[character].fileNumberA, -1);
        if (resource != 0) {
            func_001B6798(resource);
        }
        resource = func_001B6918(0, 0, D_00AA9078[character].fileNumberB, -1);
        if (resource != 0) {
            func_001B6798(resource);
        }
        actorFilesLoad(character, -1, -1, 1);
        switch (character) {
        case 0:
            soundBankLoad(10, -1, 1);
            gScreenModeControlStorage.modeBits &= ~0x1000;
            break;
        case 1:
            soundBankLoad(11, -1, 1);
            gScreenModeControlStorage.modeBits &= ~0x2000;
            break;
        case 2:
            soundBankLoad(12, -1, 1);
            gScreenModeControlStorage.modeBits &= ~0x4000;
            break;
        case 3:
            soundBankLoad(13, -1, 1);
            gScreenModeControlStorage.modeBits &= ~0x8000;
            break;
        }
        actorTableSpawn(character, 1);
        func_001B6AB0();
        return 0;
    }
    return 1;
}

extern f32 gWalkSpeedByLevel[];
extern f32 gWalkChannelByLevel[];
extern f32 gWalkChannelValueByLevel[];
f32 actorTableFloorHeight(s16 actorIndex, EntryCoord *floorCell);
void actorTableMoveEntry(s16 actorIndex, f32 deltaX, f32 deltaY, f32 deltaZ);

/* An actor walking on: settles it on the floor height, picks the next walk target and slope pitch, and moves it. */
void actorTableStepSlope(s16 actorIndex)
{
    EntryCoord cell;
    EntryCoord floorCell;
    MovingActorSlot *actor = gMovingActorSlots.slots + actorIndex;
    f32 floorHeight;
    f32 previousHeight;
    double heightDifference;
    f32 angle;
    f32 x;
    s16 cellValue = -1;

    actorTableQueryPosition(actorIndex, &cell, 0.0f, 0.0f, 0.0f);
    floorHeight = actorTableFloorHeight(actorIndex, &floorCell);
    previousHeight = actor->position.vector.y;
    heightDifference = previousHeight - floorHeight;
    if (heightDifference < 0.0) {
        heightDifference = 0.0 - heightDifference;
    }
    if (heightDifference >= 0.5 ||
        (floorCell.cellGroupIndex == -1 && floorCell.rowIndex == -1)) {
        actor->targetPitch = 0.0f;
        actor->motionState = ACTOR_STATE_WALKING;
        floorHeight = previousHeight;
    } else {
        cellValue = gEntryCellTable->cells[floorCell.rowIndex * BOARD_COLUMNS
            + floorCell.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS) + floorCell.columnIndex];
        if (cellValue >= 2 && cellValue <= 5) {
            actor->direction = cellValue - 2;
            actor->targetPitch = 0.47123894f;
        } else {
            actor->targetPitch = 0.0f;
            actor->motionState = ACTOR_STATE_WALKING;
        }
    }
    if (floorCell.cellGroupIndex == -1 && floorCell.rowIndex == -1 && floorCell.columnIndex == -1) {
        return;
    }
    if (floorCell.cellGroupIndex != -1 && floorCell.rowIndex != -1) {
        cell = floorCell;
        cell.cellGroupIndex += gDirectionCellStepX[actor->direction];
        cell.columnIndex += gDirectionCellStepZ[actor->direction];
        boardCellCenter(&cell, &actor->walkTarget);
    } else {
        actor->walkTarget = (&gTransformPool->slots[floorCell.columnIndex + LIFT_FIRST_SLOT])->position;
    }
    angle = Get_Angle(&actor->position.vector, &actor->walkTarget.vector);
    x = sinf(angle) * gWalkSpeedByLevel[gScreenModeControlStorage.speedLevel];
    actorTableMoveEntry(actorIndex, x, 0.0f,
                       cosf(angle) * gWalkSpeedByLevel[gScreenModeControlStorage.speedLevel]);
    actor->position.vector.y = floorHeight;
    /* The original stores these three through a union view of the vector (GCC then orders them against every
       other memory access); MovingActorSlot.velocity stays a Vector4 because boardLiftsUpdate stores it as one. */
    ((TransformPosition *) &actor->velocity)->vector.z = 0.0f;
    ((TransformPosition *) &actor->velocity)->vector.y = 0.0f;
    ((TransformPosition *) &actor->velocity)->vector.x = 0.0f;
    actor->targetHeading = angle;
    actorTableStartChannelValue(actorIndex, gWalkChannelByLevel[gScreenModeControlStorage.speedLevel],
                               gWalkChannelValueByLevel[gScreenModeControlStorage.speedLevel]);
}

/* A spawned actor appearing: it grows from the ground while its marker spirals up and grows, over 30 frames. */
void actorTableStepAppear(s16 actorIndex)
{
    f32 scale;
    MovingActorSlot *actor;
    TransformSlot *xTransform;
    TransformSlot *yzTransform; /* the same slot: the original computes its address again after sinf */

    actor = &gMovingActorSlots.slots[actorIndex];

    actor->scale.vector.y = actor->timer / 30.0f;
    actor->timer++;
    xTransform = transformSlotAt(actorIndex) + MOVING_ACTOR_TRANSFORM_FIRST;
    xTransform->position.vector.x = actor->position.vector.x
        + sinf(actor->timer * 3.1415927f / 30.0f) * ((30 - actor->timer) * 2.0f / 30.0f);
    yzTransform = transformSlotAt(actorIndex) + MOVING_ACTOR_TRANSFORM_FIRST;
    yzTransform->position.vector.y = actor->position.vector.y
        + actor->timer * 1.95f / 30.0f;
    yzTransform->position.vector.z = actor->position.vector.z
        + cosf(actor->timer * 3.1415927f / 30.0f) * ((30 - actor->timer) * 2.0f / 30.0f);
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->position.vector.w = 1.0f;
    scale = actor->timer * 0.2f / 30.0f;
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->scale.vector.w = 1.0f;
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->scale.vector.z = scale;
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->scale.vector.y = scale;
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->scale.vector.x = scale;
    if (actor->timer >= 30) {
        actor->motionState = ACTOR_STATE_IDLE;
        actor->timer = -1;
    }
    XenoActorResetSolverBodies((struct XenoActor *) actor->model);
}

/* An actor in the goal: spins and shrinks it for 60 frames, then removes it and, on the last one of a stage,
   shows the clear texts. */
void actorTableStepEnterGoal(s16 actorIndex)
{
    char stageText[17] = "STAGE 0-0 CLEAR!";
    char editStageText[17] = " STAGE 0 CLEAR! ";
    char worldText[17] = "WORLD 0 CLEAR!!!";
    char editWorldText[17] = "EDIT WORLD CLEAR";
    f32 scale;
    MovingActorSlot *actor = &gMovingActorSlots.slots[actorIndex];

    actor->rotation.vector.y = actor->targetHeading = actor->targetHeading + actor->timer * 0.03125f;
    actor->fadeAlpha = actor->scale.vector.y = 1.0f - actor->timer / 60.0f;
    actor->position.vector.x = floatApproach(actor->position.vector.x, actor->walkTarget.vector.x, 16.0f);
    actor->position.vector.z = floatApproach(actor->position.vector.z, actor->walkTarget.vector.z, 16.0f);
    actor->timer++;
    scale = 0.2f - actor->timer * 0.2f / 60.0f;
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->scale.vector.w = 1.0f;
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->scale.vector.z = scale;
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->scale.vector.y = scale;
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->scale.vector.x = scale;
    if (actor->timer >= 60) {
        hudAddProgress(1);
        actorTableRemoveEntry(actorIndex);
        if (gScreenModeControlStorage.screenMode == 9
            && gScreenModeControlStorage.displayLimit <= gScreenModeControlStorage.progressCount) {
            gScreenModeControlStorage.screenMode = 21;
            gScreenModeControlStorage.countdownTicks = 0;
            soundPlay(-1, 2, 2);
            placedRecordFadeOutRange(42, 73);
            if (gScreenModeControlStorage.stageNumber / 10 != 8) {
                stageText[6] = '1' + (gScreenModeControlStorage.stageNumber + 1) / 10;
                stageText[8] = '0' + (gScreenModeControlStorage.stageNumber + 1) % 10;
                worldText[6] = '0' + (gScreenModeControlStorage.stageNumber + 1) / 10;
                recordTextShow(gScreenModeControlStorage.stageNumber % 10 == 9 ? worldText : stageText,
                    42, 31, 320, 30, 1.0f, 0, -1);
            } else {
                editStageText[7] = '0' + (gScreenModeControlStorage.stageNumber + 1) % 10;
                recordTextShow(gScreenModeControlStorage.stageNumber % 10 == 9 ? editWorldText : editStageText,
                    42, 31, 320, 30, 1.0f, 0, -1);
            }
            placedRecordFadeOutRange(74, 83);
            recordTextShowEntry(905, 58, 408, 378, 16, 0.5f, 0, -1);
            recordTextShowEntry(906, 63, 408, 398, 16, 0.5f, 0, -1);
            recordTextShowEntry(907, 68, 400, 418, 16, 0.5f, 0, -1);
        }
    }
}

s32 actorTableStepCrushed(s16 actorIndex);
void actorTableStepAppear(s16 actorIndex);
void actorTableStepEnterGoal(s16 actorIndex);
f32 actorTableCeilingHeight(s16 actorIndex);
f32 liftTopAtPoint(Vector4 *point, s16 liftIndex);
s32 actorTableCanWalk(s16 actorIndex, s16 direction);

/* Cell step of each direction, its facing angle, and the walking speed and sound of each speed level. */

/* This accessor preserves the original load scheduling. */
static inline s16 *entryCellAt(s32 cellIndex)
{
    return &gEntryCellTable->cells[cellIndex];
}

/* The address of the halfword at a byte offset from a coordinate field or cell. */
static inline s16 *cellFieldAtByteOffset(s16 *coordField, s32 tableByteDistance)
{
    return &coordField[tableByteDistance / sizeof(s16)];
}

/* One frame of a moving actor: the special states run their own handler; otherwise it falls, lands, slows
 * down, picks the next cell in its direction (turning when the cell is closed) and walks there. */
s32 actorTableStepMotion(s16 actorIndex)
{
    EntryCoord cell;
    EntryCoord floorCell;
    EntryCoord standCell;
    EntryCoord destinationCell;
    s32 blocked;
    MovingActorSlot *actor;
    TransformSlot *transform;
    f32 floorHeight;
    f32 ceilingHeight;
    double absVelocityX;
    double absVelocityZ;
    f32 angle;
    s32 grounded;
    s32 moving;
    s32 i;
    s16 cellValue;
    s32 cellIndex;
    s32 floorCellIndex;

    actor = gMovingActorSlots.slots + actorIndex;
    grounded = 0;
    moving = 0;
    blocked = 0;
    cellValue = -1;
    actor->liftIndex = cellValue;
    actor->frameCount++;
    switch (actor->motionState) {
    case ACTOR_STATE_SPAWNING:
        return actorTableStepSpawn(actorIndex);
    case ACTOR_STATE_SPAWN_HURRIED:
        return actorTableStepSpawnHurried(actorIndex);
    }
    actor->rotation.vector.x = floatApproach(actor->rotation.vector.x, actor->targetPitch, 8.0f);
    actor->rotation.vector.y = angleApproach(actor->rotation.vector.y, actor->targetHeading, 3.0f);
    actor->rotation.vector.z = floatApproach(actor->rotation.vector.z, actor->targetRoll, 8.0f);
    (gTransformPool->slots + MOVING_ACTOR_TRANSFORM_FIRST + actorIndex)->position = actor->position;
    (gTransformPool->slots + MOVING_ACTOR_TRANSFORM_FIRST + actorIndex)->position.vector.y += 1.95f;
    switch (actor->motionState) {
    case ACTOR_STATE_CRUSHED:
        return actorTableStepCrushed(actorIndex);
    case ACTOR_STATE_FADING_OUT:
        return actorTableStepFade(actorIndex);
    case ACTOR_STATE_FELL_OFF:
        return actorTableStepFellOff(actorIndex);
    case ACTOR_STATE_SWAPPING:
        return actorTableStepCharacterSwap(actorIndex);
    case ACTOR_STATE_SLOPE:
        actorTableStepSlope(actorIndex);
        return 1;
    case ACTOR_STATE_APPEARING:
        actorTableStepAppear(actorIndex);
        return 1;
    case ACTOR_STATE_ENTERING_GOAL:
        actorTableStepEnterGoal(actorIndex);
        return 1;
    }
    if (actor->position.vector.y <= 1.5f && !(actor->eventFlags & ACTOR_EVENT_BELOW_SURFACE)) {
        actorTableQueryPosition(actorIndex, &cell, 0.0f, 0.0f, 0.0f);
        backgroundGridImpulse(cell.cellGroupIndex + 1, cell.columnIndex + 1, 1.0f);
        soundPlay(actorIndex, 3, 5);
        actor->eventFlags |= ACTOR_EVENT_BELOW_SURFACE;
        actor->targetPitch = 3.1415927f;
    }
    if (actor->position.vector.y <= 0.0f && !(actor->eventFlags & ACTOR_EVENT_LANDING_SOUND)) {
        actorVoicePlay(actorIndex, 7);
        actor->eventFlags |= ACTOR_EVENT_LANDING_SOUND;
    }
    if (actor->position.vector.y <= -5.0f && actor->motionState != ACTOR_STATE_FELL_OFF) {
        actor->motionState = ACTOR_STATE_FELL_OFF;
        actor->timer = 0;
        return 1;
    }
    floorHeight = actorTableFloorHeight(actorIndex, &floorCell);
    ceilingHeight = actorTableCeilingHeight(actorIndex);
    if (floorHeight != -1000.0f && ceilingHeight != -1000.0f && ceilingHeight < floorHeight + actor->extent.vector.y) {
        actor->motionState = ACTOR_STATE_CRUSHED;
        actor->extent.ivector[0] = 0;
        actor->scale.ivector[1] = 0;
        actor->timer = 0;
        /* The original clears it as a word here (sw $zero, scheduled with the other int stores); tu004 stores 0.0f. */
        *(int *) &actor->model->stateValue = 0;
        actorVoicePlay(actorIndex, 10);
        return 1;
    }
    if (floorHeight < actor->position.vector.y) {
        actor->velocity.y -= 0.02f;
        if (actor->velocity.y < -0.5f) {
            actor->velocity.y = -0.5f;
        }
        if (actor->velocity.y < 0.0f) {
            actor->fallFrames++;
        }
        if (actor->fallFrames == 8) {
            soundPlay(actorIndex, 0, 6);
            actorTableStartChannelSelector(actorIndex, 10);
        }
    } else {
        if (actor->velocity.y < 0.0f) {
            actor->velocity.y = 0.0f;
        }
        actor->position.vector.y = floorHeight;
        grounded = 1;
        actor->fallFrames = 0;
    }
    actor->position.vector.y += actor->velocity.y;
    if (actor->position.vector.y < floorHeight && floorHeight <= actor->position.vector.y - actor->velocity.y) {
        grounded = 1;
        actor->position.vector.y = floorHeight;
        actor->motionState = ACTOR_STATE_IDLE;
        if (actor->fallFrames >= 8) {
            soundPlay(-1, 0, 1);
            for (i = 0; i < 3; i++) {
                transformParticleSpawn(actor->id + 39, &actor->position.vector, Get_Rnd(-250, 250) / 1000.0f, 0.25f,
                              Get_Rnd(-250, 250) / 1000.0f, 0.3f);
            }
        }
        actorTableStartChannelSelector(actorIndex, 0);
    }
    if (ceilingHeight != -1000.0f && ceilingHeight <= actor->position.vector.y + actor->extent.vector.y) {
        actor->velocity.y = 0.0f;
        actor->position.vector.y = ceilingHeight - actor->extent.vector.y;
    }
    if (!(actor->eventFlags & ACTOR_EVENT_BELOW_SURFACE)) {
        if (actor->velocity.y == 0.0f) {
            actor->targetPitch = 0.0f;
        }
        if (actor->velocity.y < 0.0f) {
            actor->targetPitch = -0.19634955f;
            actorTableStartChannelValue(actorIndex, 2, 0.25f);
        }
        if (0.0f < actor->velocity.y) {
            actor->targetPitch = -0.3926991f;
            actorTableStartChannelValue(actorIndex, 2, 0.25f);
        }
    }
    actorTableMoveEntry(actorIndex, actor->velocity.x, 0.0f, actor->velocity.z);
    if (grounded == 1) {
        actor->velocity.x *= 0.75f;
        actor->velocity.z *= 0.75f;
    } else {
        actor->velocity.x *= 0.95f;
        actor->velocity.z *= 0.95f;
    }
    absVelocityX = actor->velocity.x;
    if (absVelocityX < 0.0) {
        absVelocityX = -absVelocityX;
    }
    if (absVelocityX <= 0.01f) {
        actor->velocity.x = 0.0f;
    }
    absVelocityZ = actor->velocity.z;
    if (absVelocityZ < 0.0) {
        absVelocityZ = -absVelocityZ;
    }
    if (absVelocityZ <= 0.01f) {
        actor->velocity.z = 0.0f;
    }
    if (actor->velocity.x != 0.0f || actor->velocity.z != 0.0f) {
        moving = 1;
    }
    if (moving == 1) {
        actor->motionState = ACTOR_STATE_IDLE;
    }
    for (i = 0; i < 10; i++) {
        if (actor->position.vector.y == liftTopAtPoint(&actor->position.vector, i)) {
            actor->liftIndex = i;
            break;
        }
    }
    if (gScreenModeControlStorage.modeBits & 0x400) {
        gScreenModeControlStorage.demoButtons = 0;
        if (actor->liftIndex != -1) {
            s32 liftCoordOffset;

            /* Flat halfword reads of liftCoords[liftIndex] (byte 0x1690 + liftIndex * 6) preserve address
               arithmetic that typed lift indexing changes. */
            liftCoordOffset = 0x1690 + actor->liftIndex * 6;
            cellValue = *cellFieldAtByteOffset(&gEntryCellTable->cells[2], liftCoordOffset);
            liftCoordOffset = (*cellFieldAtByteOffset(&gEntryCellTable->cells[1], liftCoordOffset) * BOARD_COLUMNS
                               + *cellFieldAtByteOffset(gEntryCellTable->cells,
                                                        liftCoordOffset) * (BOARD_ROWS * BOARD_COLUMNS)
                                                            + cellValue) * 2;
            cellValue = *cellFieldAtByteOffset(gEntryCellTable->cells, liftCoordOffset) - 6;
            switch (cellValue) {
            case 0:
                gScreenModeControlStorage.demoButtons = PAD_CIRCLE;
                break;
            case 1:
                gScreenModeControlStorage.demoButtons = PAD_CROSS;
                break;
            case 2:
                gScreenModeControlStorage.demoButtons = PAD_TRIANGLE;
                break;
            case 3:
                gScreenModeControlStorage.demoButtons = PAD_SQUARE;
                break;
            }
        }
    }
    if (grounded == 1) {
        /* Keep the direction while its next cell is open, else turn right, left, then back. */
        for (;;) {
            if (actor->motionState == ACTOR_STATE_IDLE && moving == 0) {
                if (actorTableCanWalk(actorIndex, actor->direction) == 1) {
                    break;
                }
                if (actorTableCanWalk(actorIndex, (actor->direction + 1) % 4) == 1) {
                    actor->direction = (actor->direction + 1) % 4;
                    break;
                }
                if (actorTableCanWalk(actorIndex, (actor->direction + 3) % 4) == 1) {
                    actor->direction = (actor->direction + 3) % 4;
                    break;
                }
                if (actorTableCanWalk(actorIndex, (actor->direction + 2) % 4) == 1) {
                    actor->direction = (actor->direction + 2) % 4;
                    break;
                }
            }
            blocked = 1;
            break;
        }
        if (!blocked) {
            if (actor->direction == -1) {
                actorTableQueryPosition(actorIndex, &cell, 0.0f, -0.1f, 0.0f);
                boardCellCenter(&cell, &actor->walkTarget);
            } else {
                actorTableQueryPosition(actorIndex, &cell, 0.0f, -0.1f, 0.0f);
                cell.cellGroupIndex += gDirectionCellStepX[actor->direction];
                cell.columnIndex += gDirectionCellStepZ[actor->direction];
                boardCellCenter(&cell, &actor->walkTarget);
            }
            actor->motionState = ACTOR_STATE_WALKING;
        } else if (grounded == 1 && actor->stillFrames > 0) {
            boardCellCenter(&floorCell, &actor->walkTarget);
            actor->motionState = ACTOR_STATE_WALKING;
            actor->stillFrames = 0;
            actor->direction = -1;
        }
        actorTableQueryPosition(actorIndex, &cell, 0.0f, -0.1f, 0.0f);
    } else {
        actor->motionState = ACTOR_STATE_IDLE;
    }
    actorTableNoopTick(&actor->position, &actor->walkTarget, 4);
    if (actor->motionState == ACTOR_STATE_WALKING) {
        angle = Get_Angle(&actor->position.vector, &actor->walkTarget.vector);
        if (grounded == 1) {
            actorTableQueryPosition(actorIndex, &standCell, 0.0f, 0.0f, 0.0f);
            boardCellAtPosition(&actor->walkTarget, &destinationCell);
            if ((standCell.cellGroupIndex != destinationCell.cellGroupIndex
                 || standCell.columnIndex != destinationCell.columnIndex)
                && actor->direction != -1 && actorTableCanWalk(actorIndex, actor->direction) == 0) {
                actor->motionState = ACTOR_STATE_IDLE;
            }
            if (actor->motionState == ACTOR_STATE_WALKING) {
                actorTableMoveEntry(actorIndex, sinf(angle) * gWalkSpeedByLevel[gScreenModeControlStorage.speedLevel], 0.0f,
                                    cosf(angle) * gWalkSpeedByLevel[gScreenModeControlStorage.speedLevel]);
                if (actor->direction != -1) {
                    actor->targetHeading = angle;
                }
                if (Get_Distance(&actor->position.vector, &actor->walkTarget.vector)
                    <= gWalkSpeedByLevel[gScreenModeControlStorage.speedLevel]) {
                    actor->motionState = ACTOR_STATE_IDLE;
                    if (actor->direction == -1) {
                        if (gDirectionFacingYaw[0] - 0.7853982f <= angle && angle <= gDirectionFacingYaw[0] + 0.7853982f) {
                            actor->direction = 0;
                        } else {
                            actor->direction =
                                (gDirectionFacingYaw[1] - 0.7853982f <= angle && angle <= gDirectionFacingYaw[1] + 0.7853982f) ? 1
                                : (gDirectionFacingYaw[3] - 0.7853982f <= angle && angle <= gDirectionFacingYaw[3] + 0.7853982f) ? 3
                                : 2;
                        }
                    }
                }
            }
        }
    }
    if (grounded == 1 && !(gScreenModeControlStorage.modeBits & 0x100)) {
        actorTableQueryPosition(actorIndex, &cell, 0.0f, -0.1f, 0.0f);
        if ((u16) cell.cellGroupIndex < BOARD_CELL_GROUPS && (u16) cell.rowIndex < BOARD_ROWS
            && (u16) cell.columnIndex < BOARD_COLUMNS) {
            cellIndex = cell.rowIndex * BOARD_COLUMNS + cell.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS)
                + cell.columnIndex;
            cellValue = *entryCellAt(cellIndex);
            if (cellValue == 23 || cellValue == actor->id + 19) {
                /* The single-iteration loop preserves the original branch layout. */
                do {
                    actorTableEnterGoal(actorIndex, &cell);
                    return 1;
                } while (0);
            }
        }
    }
    if (grounded == 1 && floorCell.cellGroupIndex != -1 && floorCell.rowIndex != -1 && floorCell.columnIndex != -1) {
        floorCellIndex = floorCell.rowIndex * BOARD_COLUMNS + floorCell.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS)
            + floorCell.columnIndex;
        cellValue = *entryCellAt(floorCellIndex);
        if (cellValue >= 2 && cellValue <= 5) {
            actor->timer = 0;
            actor->motionState = ACTOR_STATE_SLOPE;
        }
    }
    if (grounded == 1) {
        actorTableStartChannelValue(actorIndex, gWalkChannelByLevel[gScreenModeControlStorage.speedLevel],
                                    gWalkChannelValueByLevel[gScreenModeControlStorage.speedLevel]);
    }
    return 1;
}

void actorTableMoveEntry(s16 actorIndex, f32 deltaX, f32 deltaY, f32 deltaZ) {
    MovingActorSlot *actor;
    s16 actorTableIndex;

    actorTableIndex = actorIndex;
    actor = gMovingActorSlots.slots + actorTableIndex;
    actor->position.vector.x += deltaX;
    if (actorTableFindCollision(actorTableIndex) != -1) {
        actor->position.vector.x -= deltaX;
        actor->velocity.x *= 0.75f;
    }
    actor->position.vector.y += deltaY;
    if (actorTableFindCollision(actorTableIndex) != -1) {
        actor->position.vector.y -= deltaY;
        actor->velocity.y *= 0.75f;
    }
    actor->position.vector.z += deltaZ;
    if (actorTableFindCollision(actorTableIndex) != -1) {
        actor->position.vector.z -= deltaZ;
        actor->velocity.z *= 0.75f;
    }
}

void actorTableStartCharacterSwap(s16 actorIndex)
{
    MovingActorSlot *actor = &gMovingActorSlots.slots[actorIndex];
    s16 entry;

    /* Stored through the union view, as in actorTableStepSlope. */
    ((TransformPosition *) &actor->velocity)->vector.y = 0.0f;
    actor->motionState = ACTOR_STATE_SWAPPING;
    actor->timer = 0;
    /* Pairs of words (8 bytes per character), although the records are 12 bytes (CharacterFiles); not sure why. */
    entry = gOptionWords.characterIndex[actor->id] * 2;
    actor->characterWords[0] = D_00AA4540[entry];
    actor->characterWords[1] = D_00AA4540[entry + 1];
    actorTableStartChannelValue(actorIndex, 2, 2.0f);
    actorTableStartChannelSelector(actorIndex, 8);
}

void actorTableRemoveRange(s16 first, s16 last)
{
    s32 i;
    s32 j;
    f32 x;
    f32 z;

    if (first == -1) first = 0;
    if (last == -1) last = 3;
    for (i = first; i <= last; i++) {
        if (gMovingActorSlots.slots[i].id != -1) {
            if (gMovingActorSlots.slots[i].motionState != 3 && gMovingActorSlots.slots[i].motionState != 4) {
                for (j = 0; j < 6; j++) {
                    x = Get_Rnd(-250, 250) / 1000.0f;
                    z = Get_Rnd(-250, 250) / 1000.0f;
                    transformParticleSpawn(gMovingActorSlots.slots[i].id + 39, &gMovingActorSlots.slots[i].position.vector,
                                 x, 0.25f, z, 0.3f);
                }
            }
            actorTableRemoveEntry(i);
        }
    }
}

/* Spawns an actor in a free entry at the next spawn point (of character, or any with -1). Returns 0 when none is
   left to spawn. */
int actorTableSpawn(s16 character, signed char playSound)
{
    s32 i;
    s16 spawnCharacter;
    ActorModel *model;
    ScreenModeControl *control;
    EntryCoord *start;

    if (gScreenModeControlStorage.displayCount <= 0) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        if (gMovingActorSlots.slots[i].id != -1) {
            continue;
        }
        for (;;) {
            gScreenModeControlStorage.spawnCursor = (gScreenModeControlStorage.spawnCursor + 1) % 4;
            if (gScreenModeControlStorage.spawnPoints[gScreenModeControlStorage.spawnCursor].cellGroupIndex == -1
                || gScreenModeControlStorage.spawnPoints[gScreenModeControlStorage.spawnCursor].rowIndex == -1
                || gScreenModeControlStorage.spawnPoints[gScreenModeControlStorage.spawnCursor].columnIndex == -1) {
                continue;
            }
            if (character != -1
                && gScreenModeControlStorage.spawnCharacters[gScreenModeControlStorage.spawnCursor] != character) {
                continue;
            }
            break;
        }
        spawnCharacter = gScreenModeControlStorage.spawnCharacters[gScreenModeControlStorage.spawnCursor];
        /* 4 spawns a random character. Written as a conditional expression for the original code: an if statement
           lets GCC reuse the spawnCharacters address register for control below. */
        spawnCharacter = (spawnCharacter == 4) ? Get_Rnd(0, 3) : spawnCharacter;
        actorTableCreateEntry(i, spawnCharacter);
        control = &gScreenModeControlStorage;
        gMovingActorSlots.slots[i].motionState = ACTOR_STATE_SPAWNING;
        gMovingActorSlots.slots[i].timer = 0;
        /* The pointer set in two statements keeps control + 0x2226 in its own register, as the original does. */
        start = control->spawnPoints;
        start += control->spawnCursor;
        boardCellCenter(start, &gMovingActorSlots.slots[i].position);
        /* The model is read before the union store of y, which conflicts with every later access. */
        model = gMovingActorSlots.slots[i].model;
        gMovingActorSlots.slots[i].eventFlags &= ~2;
        gMovingActorSlots.slots[i].position.vector.y += 0.5f;
        model->drawFlags |= 4;
        if (!(control->modeBits & 0x100)) {
            control->spawnedCount++;
            hudChangeDisplayCount(-1);
        }
        if (playSound == 1) {
            soundPlay(-1, 0, 9);
        }
        return 1;
    }
    return 1;
}
/* Makes a spawned actor appear, facing a random direction it can walk in. */
void actorTableStartAppear(s16 actorIndex)
{
    MovingActorSlot *actor;
    char directions[4] = {-1, -1, -1, -1};
    s16 directionCount = 0;
    s32 i;
    f32 x;
    f32 z;

    actor = gMovingActorSlots.slots + actorIndex;
    switch (actor->id) {
    case 0:
        if (!(gScreenModeControlStorage.modeBits & 0x1000)) {
            actorVoicePlay(actorIndex, 1);
        }
        gScreenModeControlStorage.modeBits |= 0x1000;
        break;
    case 1:
        if (!(gScreenModeControlStorage.modeBits & 0x2000)) {
            actorVoicePlay(actorIndex, 1);
        }
        gScreenModeControlStorage.modeBits |= 0x2000;
        break;
    case 2:
        if (!(gScreenModeControlStorage.modeBits & 0x4000)) {
            actorVoicePlay(actorIndex, 1);
        }
        gScreenModeControlStorage.modeBits |= 0x4000;
        break;
    case 3:
        if (!(gScreenModeControlStorage.modeBits & 0x8000)) {
            actorVoicePlay(actorIndex, 1);
        }
        gScreenModeControlStorage.modeBits |= 0x8000;
        break;
    }
    actor->motionState = ACTOR_STATE_APPEARING;
    actor->timer = 0;
    actor->eventFlags |= 2;
    actor->scale.ivector[1] = 0;
    if (actorTableCanWalk(actorIndex, 0) == 1) directions[directionCount++] = 0;
    if (actorTableCanWalk(actorIndex, 1) == 1) directions[directionCount++] = 1;
    if (actorTableCanWalk(actorIndex, 2) == 1) directions[directionCount++] = 2;
    if (actorTableCanWalk(actorIndex, 3) == 1) directions[directionCount++] = 3;
    if (directionCount != 0) {
        actor->direction = directions[Get_Rnd(0, directionCount - 1)];
    } else {
        actor->direction = 0;
    }
    actor->rotation.vector.y = actor->targetHeading = gDirectionFacingYaw[actor->direction];
    soundPlay(actorIndex, 0, 2);
    actorTableStartChannelValue(actorIndex, 0, 1.0f);
    actorTableStartChannelSelector(actorIndex, 0);
    for (i = 0; i < 3; i++) {
        x = Get_Rnd(-100, 100) / 1000.0f;
        z = Get_Rnd(-100, 100) / 1000.0f;
        transformParticleSpawn(actor->id + 39, &actor->position.vector, x, 0.4f, z, 0.5f);
    }
}

s16 actorTableFindLongestTimer(void);

void actorTableExpireLongest(void) {
    s32 longestIndex;

    longestIndex = actorTableFindLongestTimer();
    if (longestIndex != -1) {
        if (gMovingActorSlots.slots[longestIndex].timer >= 0xF) {
            gMovingActorSlots.slots[longestIndex].timer = 0;
            gMovingActorSlots.slots[longestIndex].motionState = ACTOR_STATE_SPAWN_HURRIED;
            soundPlay(-1, 3, 3);
        }
    }
}

/* Sends an actor into the goal at cell: counts the combo and plays its voice and sound. */
void actorTableEnterGoal(s16 actorIndex, EntryCoord *cell)
{
    MovingActorSlot *actor = &gMovingActorSlots.slots[actorIndex];
    char text[256] = "0";

    func_0030E3D0(text, (char *) (D_00ABCEA0 + D_00ABCE90[0x1BE]));
    actor->motionState = ACTOR_STATE_ENTERING_GOAL;
    actor->timer = 0;
    actor->walkTarget.vector.x = cell->cellGroupIndex + 0.5f;
    actor->walkTarget.vector.y = actor->position.vector.y;
    actor->walkTarget.vector.z = cell->columnIndex + 0.5f;
    actorTableStartChannelValue(actorIndex, 0, 1.0f);
    actorTableStartChannelSelector(actorIndex, 7);
    gScreenModeControlStorage.comboCount++;
    if (gScreenModeControlStorage.screenMode != 9 && gScreenModeControlStorage.screenMode != 21) {
        gScreenModeControlStorage.comboCount = 0;
    }
    gScreenModeControlStorage.comboTimer = 30;
    if (gScreenModeControlStorage.screenMode == 9) {
        hudChangeDisplayCount(gScreenModeControlStorage.comboCount - 1);
    }
    if (gScreenModeControlStorage.comboCount >= 2) {
        text[0] = gScreenModeControlStorage.comboCount + '0';
        func_00AA3998((unsigned char *) text);
    }
    hudShowComboCount(gScreenModeControlStorage.comboCount, &actor->position.vector,
        gScreenModeControlStorage.screenMode == 9);
    if (gScreenModeControlStorage.comboCount == 1) {
        actorVoicePlay(actorIndex, 2);
        soundPlay(actorIndex, 0, 7);
    } else if (gScreenModeControlStorage.comboCount == 2) {
        actorVoicePlay(actorIndex, 3);
        soundPlay(actorIndex, 0, 10);
    } else if (gScreenModeControlStorage.comboCount == 3) {
        actorVoicePlay(actorIndex, 4);
        soundPlay(actorIndex, 0, 11);
    } else if (gScreenModeControlStorage.comboCount >= 4) {
        actorVoicePlay(actorIndex, 5);
        soundPlay(actorIndex, 0, 12);
    }
}

s16 actorTableCountActive(void)
{
    MovingActorSlot *actor = gMovingActorSlots.slots;
    s16 count = 0;
    s32 i;

    for (i = 0; i < 4; i++, actor++) {
        if (actor->id != -1) {
            count++;
        }
    }
    return count;
}

/* Not sure: the text buffer of the end-of-game message. */
extern char D_00AA4640[];

/* Opens the game over screen (17) when no actor is left to spawn or on the board; 1 when the game is over. */
s32 stageCheckGameOver(void)
{
    char digit[2] = "0";
    s32 gameOver = 0;
    s16 remaining;
    int divisor;
    char *message;

    /* The do/while (0) is not in the logic: it only gives the code layout of the original. */
    do {
        if (gScreenModeControlStorage.displayCount <= 0) {
            gameOver = actorTableCountActive() < 1;
        }
        if (gameOver == 0) {
            return 0;
        }
        if (gScreenModeControlStorage.screenMode != 17) {
            divisor = 10;
            soundPlay(-1, 2, 3);
            recordTextShowEntry(0x37F, 42, 128, 320, 32, 1.0f, 0, -1);
            recordTextShowEntry(0x389, 58, 408, 378, 16, 0.5f, 0, -1);
            recordTextShowEntry(0x38A, 63, 408, 398, 16, 0.5f, 0, -1);
            recordTextShowEntry(0x38B, 68, 400, 418, 16, 0.5f, 0, -1);
            for (;;) {
                if (gScreenModeControlStorage.progressCount == 0) {
                    if (gScreenModeControlStorage.displayLimit < 2) {
                        ov04CallEntryRoutine(0x23A);
                    } else {
                        ov04CallEntryRoutine(0x23B);
                    }
                    break;
                }
                message = D_00AA4640;
                message[0] = 0;
                func_0030E3D0(message, (char *) (D_00ABCEA0 + D_00ABCE90[0x23C]));
                func_0030E3D0(message, " ");
                remaining = gScreenModeControlStorage.displayLimit - gScreenModeControlStorage.progressCount;
                if (remaining < 0) {
                    goto done;
                }
                if (remaining < 10) {
                    digit[0] = remaining + '0';
                    func_0030E3D0(message, digit);
                } else {
                    digit[0] = remaining / divisor + '0';
                    func_0030E3D0(message, digit);
                    digit[0] = remaining % divisor + '0';
                    func_0030E3D0(message, digit);
                }
                func_0030E3D0(D_00AA4640, (char *) (D_00ABCEA0 + D_00ABCE90[0x23D]));
                func_00AA3998((unsigned char *) D_00AA4640);
                break;
            }
        }
done:
        gScreenModeControlStorage.screenMode = 17;
        gScreenModeControlStorage.countdownTicks = 0;
        soundDefaultSlotReset();
    } while (0);
    return gameOver;
}

s16 actorTableFindLongestTimer(void)
{
    MovingActorSlot *actor;
    s16 longestTimer;
    s16 longestIndex;
    s32 actorIndex;

    longestTimer = -1;
    actor = gMovingActorSlots.slots;
    longestIndex = -1;
    for (actorIndex = 0; actorIndex < 4; actorIndex++) {
        if (actor->id != -1 && actor->motionState == ACTOR_STATE_SPAWNING) {
            if (longestTimer < actor->timer) {
                longestTimer = actor->timer;
                longestIndex = actorIndex;
            }
        }
        actor += 1;
    }
    return longestIndex;
}

void actorTablePushOutAll(void)
{
    s32 i;
    MovingActorSlot *actor;

    for (i = 0; i < 4; i++) {
        actor = gMovingActorSlots.slots + i;
        if (actor->id != -1) {
            actorTablePushOut(i);
        }
    }
}

/* Pushes an actor that has moved into a lift or cell (actorTableFindCollision) back out along the axis it moved
   most on; restores the old position if it is still inside something. */
void actorTablePushOut(s16 actorIndex)
{
    TransformPosition originalPosition;
    TransformPosition adjustedPosition;
    MovingActorSlot *actor;
    TransformSlot *obstacle;
    s32 obstacleIndex;
    f32 dx;
    f32 dy;
    f32 dz;

    obstacleIndex = actorTableFindCollision(actorIndex);
    actor = gMovingActorSlots.slots + actorIndex;
    obstacle = gTransformPool->slots + obstacleIndex;
    if (obstacleIndex == -1) {
        return;
    }
    dx = actor->position.vector.x - actor->previousPosition.vector.x;
    dy = actor->position.vector.y - actor->previousPosition.vector.y;
    dz = actor->position.vector.z - actor->previousPosition.vector.z;
    originalPosition = actor->position;
    adjustedPosition = originalPosition;
    if (actorDeltaMagnitude(dx) < actorDeltaMagnitude(dy)
        && actorDeltaMagnitude(dz) < actorDeltaMagnitude(dy)) {
        /* The shared integer zero preserves reuse of the comparison float register for the reset. */
        s32 zero = 0;
        if (!(dy > zero)) {
            adjustedPosition.vector.y = obstacle->position.vector.y + 0.5f + 0.01f;
        } else {
            adjustedPosition.vector.y = obstacle->position.vector.y - 0.5f - actor->extent.vector.y - 0.01f;
        }
        actor->velocity.y = zero;
    } else if (actorDeltaMagnitude(dx) < actorDeltaMagnitude(dz)) {
        if (!(dz > 0.0f)) {
            adjustedPosition.vector.z = obstacle->position.vector.z + 0.5f + actor->extent.vector.z + 0.01f;
        } else {
            adjustedPosition.vector.z = obstacle->position.vector.z - 0.5f - actor->extent.vector.z - 0.01f;
        }
    } else {
        if (dx > 0.0f) {
            adjustedPosition.vector.x = obstacle->position.vector.x - 0.5f - actor->extent.vector.x - 0.01f;
        } else {
            adjustedPosition.vector.x = obstacle->position.vector.x + 0.5f + actor->extent.vector.x + 0.01f;
        }
    }
    actor->position = adjustedPosition;
    if (actorTableFindCollision(actorIndex) != -1) {
        actor->position = originalPosition;
    }
}

/* A vector whose components are read by index. */
typedef struct IndexedVector4 {
    f32 components[4];
} IndexedVector4;

/* The height of the highest floor under the actor's box (cells, slopes, lifts), -1000 for none. floorCell gets its
   cell, or (-1, -1, lift). */
f32 actorTableFloorHeight(s16 actorIndex, EntryCoord *floorCell)
{
    EntryCoord cell;
    IndexedVector4 center;
    TransformPosition corner;
    TransformPosition start;
    TransformPosition end;
    s16 slopes[4];
    EntryCoord slopeCells[4];
    IndexedVector4 slopeCenters[4];
    f32 startX[4] = {-1.0f, -1.0f, 1.0f, 1.0f};
    f32 startZ[4] = {1.0f, -1.0f, -1.0f, 1.0f};
    f32 endX[4] = {1.0f, -1.0f, -1.0f, 1.0f};
    f32 endZ[4] = {1.0f, 1.0f, -1.0f, -1.0f};
    TransformPosition lineStart;
    TransformPosition lineEnd;
    Vector4 footprint[4];
    s16 i;
    s16 lift;
    f32 standHeight;
    s32 scanRow;
    s16 row;
    s16 kind;
    f32 highest = 0.0f;
    f32 height;
    f32 fractionX;
    f32 fractionZ;
    s32 crosses;

    if (floorCell != 0) {
        floorCell->columnIndex = floorCell->rowIndex = floorCell->cellGroupIndex = -1;
    }
    for (i = 0; i < 4; i++) {
        slopes[i] = -1;
        corner = gMovingActorSlots.slots[actorIndex].position;
        switch (i) {
        case 0:
            corner.vector.x = gMovingActorSlots.slots[actorIndex].position.vector.x - gMovingActorSlots.slots[actorIndex].extent.vector.x;
            corner.vector.z = gMovingActorSlots.slots[actorIndex].position.vector.z - gMovingActorSlots.slots[actorIndex].extent.vector.z;
            break;
        case 1:
            corner.vector.x = gMovingActorSlots.slots[actorIndex].position.vector.x + gMovingActorSlots.slots[actorIndex].extent.vector.x;
            corner.vector.z = gMovingActorSlots.slots[actorIndex].position.vector.z - gMovingActorSlots.slots[actorIndex].extent.vector.z;
            break;
        case 2:
            corner.vector.x = gMovingActorSlots.slots[actorIndex].position.vector.x - gMovingActorSlots.slots[actorIndex].extent.vector.x;
            corner.vector.z = gMovingActorSlots.slots[actorIndex].position.vector.z + gMovingActorSlots.slots[actorIndex].extent.vector.z;
            break;
        case 3:
            corner.vector.x = gMovingActorSlots.slots[actorIndex].position.vector.x + gMovingActorSlots.slots[actorIndex].extent.vector.x;
            corner.vector.z = gMovingActorSlots.slots[actorIndex].position.vector.z + gMovingActorSlots.slots[actorIndex].extent.vector.z;
            break;
        }
        boardCellAtPosition(&corner, &cell);
        height = -1000.0f;
        scanRow = cell.rowIndex < BOARD_ROWS ? cell.rowIndex : BOARD_ROWS - 1;
        if ((u16) cell.cellGroupIndex < BOARD_COLUMNS && (u16) cell.columnIndex < BOARD_COLUMNS) {
            for (row = scanRow; row >= 0; row--) {
                kind = gEntryCellTable->cells[BOARD_CELL_INDEX(cell.cellGroupIndex, row, cell.columnIndex)];
                if (kind == 0 || kind == 24 || (kind >= 6 && kind <= 13)) {
                    continue;
                }
                if (kind >= 2 && kind <= 5) {
                    cell.rowIndex = row;
                    boardCellCenter(&cell, (TransformPosition *) &center);
                    fractionX = corner.vector.x - (s32) corner.vector.x;
                    fractionZ = corner.vector.z - (s32) corner.vector.z;
                    slopeCells[i] = cell;
                    slopeCenters[i] = center;
                    switch (kind) {
                    case 2:
                        height = gScreenModeControlStorage.boardOrigin.vector.y + fractionZ + cell.rowIndex;
                        slopes[i] = 0;
                        break;
                    case 3:
                        height = gScreenModeControlStorage.boardOrigin.vector.y + 1.0f - fractionX + cell.rowIndex;
                        slopes[i] = 1;
                        break;
                    case 4:
                        height = gScreenModeControlStorage.boardOrigin.vector.y + 1.0f - fractionZ + cell.rowIndex;
                        slopes[i] = 2;
                        break;
                    case 5:
                        height = gScreenModeControlStorage.boardOrigin.vector.y + fractionX + cell.rowIndex;
                        slopes[i] = 3;
                        break;
                    }
                } else {
                    height = gScreenModeControlStorage.boardOrigin.vector.y + row + 1.0f;
                }
                break;
            }
            if (highest < height) {
                highest = height;
                if (floorCell != 0) {
                    floorCell->cellGroupIndex = cell.cellGroupIndex;
                    floorCell->rowIndex = row;
                    floorCell->columnIndex = cell.columnIndex;
                }
            }
        }
    }
    for (i = 0; i < 4; i++) {
        footprint[i] = gMovingActorSlots.slots[actorIndex].position.vector;
    }
    footprint[0].x -= gMovingActorSlots.slots[actorIndex].extent.vector.x;
    footprint[0].z -= gMovingActorSlots.slots[actorIndex].extent.vector.z;
    footprint[1].x += gMovingActorSlots.slots[actorIndex].extent.vector.x;
    footprint[1].z -= gMovingActorSlots.slots[actorIndex].extent.vector.z;
    footprint[2].x -= gMovingActorSlots.slots[actorIndex].extent.vector.x;
    footprint[2].z += gMovingActorSlots.slots[actorIndex].extent.vector.z;
    footprint[3].x += gMovingActorSlots.slots[actorIndex].extent.vector.x;
    footprint[3].z += gMovingActorSlots.slots[actorIndex].extent.vector.z;
    for (i = 0; i < 4; i++) {
        if (slopes[i] == -1) {
            continue;
        }
        lineStart.vector.x = slopeCenters[i].components[0] + startX[slopes[i]] * 0.5f;
        lineStart.vector.z = slopeCenters[i].components[2] + startZ[slopes[i]] * 0.5f;
        lineEnd.vector.x = slopeCenters[i].components[0] + endX[slopes[i]] * 0.5f;
        lineEnd.vector.z = slopeCenters[i].components[2] + endZ[slopes[i]] * 0.5f;
        /* The slope's edge line crosses the footprint when it crosses any of its four sides. */
        do {
            if (Check_CrossingOver(&lineStart.vector, &lineEnd.vector, &footprint[0], &footprint[1])) {
                crosses = 1;
            } else if (Check_CrossingOver(&lineStart.vector, &lineEnd.vector, &footprint[2], &footprint[3])) {
                crosses = 1;
                break;
            } else if (Check_CrossingOver(&lineStart.vector, &lineEnd.vector, &footprint[0], &footprint[2])) {
                crosses = 1;
            } else {
                crosses = Check_CrossingOver(&lineStart.vector, &lineEnd.vector, &footprint[1], &footprint[3]) != 0;
            }
        } while (0);
        if (crosses == 1) {
            height = gScreenModeControlStorage.boardOrigin.vector.y + slopeCells[i].rowIndex + 1.0f;
            if (highest < height) {
                highest = height;
                if (floorCell != 0) {
                    *floorCell = slopeCells[i];
                }
            }
            break;
        }
    }
    for (lift = 0; lift < LIFT_COUNT; lift++) {
        if (gEntryCellTable->liftTravel[lift] == -1) {
            continue;
        }
        standHeight = actorTableStandHeight(actorIndex, lift);
        if (highest < standHeight) {
            highest = standHeight;
            if (floorCell != 0) {
                floorCell->cellGroupIndex = -1;
                floorCell->rowIndex = -1;
                floorCell->columnIndex = lift;
            }
        }
    }
    if (floorCell != 0 && highest > 0.0f && floorCell->cellGroupIndex != -1 && floorCell->rowIndex != -1) {
        start = corner;
        start.vector.y = gMovingActorSlots.slots[actorIndex].position.vector.y;
        end = start;
        end.vector.x = floorCell->cellGroupIndex + 0.5f;
        end.vector.z = floorCell->columnIndex + 0.5f;
        end.vector.y = highest;
        actorTableNoopTick(&start, &end, 3);
    }
    if (highest != 0.0f) {
        return highest;
    }
    return -1000.0f;
}

/* The address of cell cellIndex formed as the byte offset plus the board address (addu offset, board);
   entryCellAt gives the other operand order. */
static inline s16 *entryCellAtOffset(s32 cellIndex)
{
    return (s16 *) (cellIndex * sizeof(s16) + (u32) gEntryCellTable);
}

/* The height of the lowest cell or lift bottom over the actor, -1000 for none. */
f32 actorTableCeilingHeight(s16 actorIndex)
{
    EntryCoord cell;
    s16 row;
    s16 i;
    s16 *entry;
    s16 value;
    f32 height = -1000.0f;
    f32 lowest = 1000.0f;

    actorTableQueryPosition(actorIndex, &cell, 0.0f, gMovingActorSlots.slots[actorIndex].extent.vector.y, 0.0f);
    if ((u16) cell.cellGroupIndex >= BOARD_CELL_GROUPS) {
        return height;
    }
    if (cell.rowIndex >= BOARD_ROWS) {
        return height;
    }
    if ((u16) cell.columnIndex >= BOARD_COLUMNS) {
        return height;
    }
    row = cell.rowIndex;
    entry = entryCellAtOffset(row * BOARD_COLUMNS + cell.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS) + cell.columnIndex);
    for (; row < BOARD_ROWS; row++, entry += BOARD_COLUMNS) {
        value = *entry;
        if (value != 0 && value != 24 && (value < 6 || value > 13)) {
            return gScreenModeControlStorage.boardOrigin.vector.y + row - 0.5f;
        }
    }
    for (i = 0; i < LIFT_COUNT; i++) {
        if (gEntryCellTable->liftTravel[i] != -1) {
            height = liftBottomAtPoint(&gMovingActorSlots.slots[actorIndex].position.vector, i);
            if (height < lowest) {
                lowest = height;
            }
        }
    }
    if (lowest != 1000.0f) {
        return lowest;
    }
    return -1000.0f;
}

void actorTableQueryPosition(s16 actorIndex, EntryCoord *cell, f32 deltaX, f32 deltaY, f32 deltaZ) {
    TransformPosition queryPosition;
    MovingActorSlot *actor;
    s16 actorTableIndex;

    actorTableIndex = actorIndex;
    actor = gMovingActorSlots.slots + actorTableIndex;
    queryPosition.vector.x = actor->position.vector.x + deltaX;
    queryPosition.vector.y = actor->position.vector.y + deltaY;
    queryPosition.vector.z = actor->position.vector.z + deltaZ;
    boardCellAtPosition(&queryPosition, cell);
}

/* The cell of a world position: its offset from the board origin, truncated. */
void boardCellAtPosition(TransformPosition *position, EntryCoord *cell)
{
    cell->cellGroupIndex = position->vector.x - gScreenModeControlStorage.boardOrigin.vector.x;
    cell->rowIndex = position->vector.y - gScreenModeControlStorage.boardOrigin.vector.y;
    cell->columnIndex = position->vector.z - gScreenModeControlStorage.boardOrigin.vector.z;
}

/* 1 when the actor can walk to the next cell in direction: it has a floor and two free cells above it. */
s32 actorTableCanWalk(s16 actorIndex, s16 direction)
{
    TransformPosition point;
    EntryCoord cell;
    EntryCoord raised;
    EntryCoord floorCell;
    /* Halfword constants preserve the original register lifetimes. */
    s16 clearanceKind;
    s16 flatKind;
    s16 kind;
    s32 i;
    double difference;
    TransformSlot *lift;

    actorTableFloorHeight(actorIndex, &floorCell);
    actorTableQueryPosition(actorIndex, &cell, 0.0f, -0.1f, 0.0f);
    kind = gEntryCellTable->cells[
        BOARD_CELL_INDEX(cell.cellGroupIndex, cell.rowIndex, cell.columnIndex)
    ];
    if (kind >= 2 && kind <= 5) {
        if (kind == 2 && direction == 0) {
            return 1;
        }
        if (kind == 3 && direction == 1) {
            return 1;
        }
        if (kind == 4 && direction == 2) {
            return 1;
        }
        if (kind == 5 && direction == 3) {
            return 1;
        }
    }
    kind = gEntryCellTable->cells[
        BOARD_CELL_INDEX(floorCell.cellGroupIndex, floorCell.rowIndex, floorCell.columnIndex)
    ];
    if (kind >= 2 && kind <= 5) {
        if (kind == 2 && direction == 0) {
            return 1;
        }
        if (kind == 3 && direction == 1) {
            return 1;
        }
        if (kind == 4 && direction == 2) {
            return 1;
        }
        if (kind == 5 && direction == 3) {
            return 1;
        }
    }
    if (direction != -1) {
        /* Unsigned halfword arithmetic keeps the original direction loads. */
        cell.cellGroupIndex += (u16) gDirectionCellStepX[direction];
        cell.columnIndex += (u16) gDirectionCellStepZ[direction];
    }
    /* Keep the signed test separate from the unsigned cell-range loads. */
    if (cell.rowIndex + 1 < BOARD_ROWS) {
        s32 rowOffset;
        s32 groupOffset;
        rowOffset = cell.rowIndex * BOARD_COLUMNS;
        groupOffset = cell.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS);
        kind = gEntryCellTable->cells[rowOffset + groupOffset + cell.columnIndex + BOARD_COLUMNS];
        if (kind != 0
            && ((u16) gEntryCellTable->cells[
                    rowOffset + groupOffset + cell.columnIndex + BOARD_COLUMNS
                ] < 6
                || (u16) gEntryCellTable->cells[
                    rowOffset + groupOffset + cell.columnIndex + BOARD_COLUMNS
                ] > 13)
            && kind != (clearanceKind = 24)) {
            return 0;
        }
    }
    if (cell.rowIndex + 2 < BOARD_ROWS) {
        s32 rowOffset;
        s32 groupOffset;
        rowOffset = cell.rowIndex * BOARD_COLUMNS;
        groupOffset = cell.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS);
        kind = gEntryCellTable->cells[rowOffset + groupOffset + cell.columnIndex + 2 * BOARD_COLUMNS];
        if (kind != 0
            && ((u16) gEntryCellTable->cells[
                    rowOffset + groupOffset + cell.columnIndex + 2 * BOARD_COLUMNS
                ] < 6
                || (u16) gEntryCellTable->cells[
                    rowOffset + groupOffset + cell.columnIndex + 2 * BOARD_COLUMNS
                ] > 13)
            && kind != (clearanceKind = 24)) {
            return 0;
        }
    }
    raised = cell;
    raised.rowIndex += 1;
    boardCellCenter(&raised, &point);
    for (i = 0; i < LIFT_COUNT; i++) {
        if (gEntryCellTable->liftTravel[i] != -1) {
            lift = &gTransformPool->slots[i + LIFT_FIRST_SLOT];
            if (lift->position.vector.x + 0.5f < point.vector.x
                || point.vector.x < lift->position.vector.x - 0.5f
                || lift->position.vector.z + 0.5f < point.vector.z
                || point.vector.z < lift->position.vector.z - 0.5f
                || lift->position.vector.y + 0.5f < point.vector.y
                || point.vector.y < lift->position.vector.y - 0.5f) {
                continue;
            }
            return 0;
        }
    }
    raised = cell;
    raised.rowIndex += 2;
    boardCellCenter(&raised, &point);
    for (i = 0; i < LIFT_COUNT; i++) {
        if (gEntryCellTable->liftTravel[i] != -1) {
            lift = &gTransformPool->slots[i + LIFT_FIRST_SLOT];
            if (lift->position.vector.x + 0.5f < point.vector.x
                || point.vector.x < lift->position.vector.x - 0.5f
                || lift->position.vector.z + 0.5f < point.vector.z
                || point.vector.z < lift->position.vector.z - 0.5f
                || lift->position.vector.y + 0.5f < point.vector.y
                || point.vector.y < lift->position.vector.y - 0.5f) {
                continue;
            }
            return 0;
        }
    }
    flatKind = 1;
    kind = gEntryCellTable->cells[
        BOARD_CELL_INDEX(cell.cellGroupIndex, cell.rowIndex, cell.columnIndex)
    ];
    if (kind == flatKind) {
        return 1;
    }
    if (kind >= 14 && kind <= 23) {
        return 1;
    }
    if (kind == 2 && direction == 0) {
        return 1;
    }
    if (kind == 3 && direction == 1) {
        return 1;
    }
    if (kind == 4 && direction == 2) {
        return 1;
    }
    if (kind == 5 && direction == 3) {
        return 1;
    }
    point = gMovingActorSlots.slots[actorIndex].position;
    point.vector.x += gDirectionCellStepX[direction];
    point.vector.z += gDirectionCellStepZ[direction];
    for (i = 0; i < LIFT_COUNT; i++) {
        if (gEntryCellTable->liftTravel[i] != -1) {
            difference = gMovingActorSlots.slots[actorIndex].position.vector.y - liftTopAtPoint(&point.vector, i);
            if (difference < 0.0) {
                difference = 0.0 - difference;
            }
            if (difference <= (double) 0.1f) {  /* the original constant is 0.1f widened to double */
                return 1;
            }
        }
    }
    return 0;
}

f32 actorTableStandHeight(s16 actorIndex, s16 standIndex)
{
    Vector4 corners[4];
    f32 height = -1000.0f;
    f32 candidate;
    s32 i;

    for (i = 0; i < 4; i++) {
        corners[i] = gMovingActorSlots.slots[actorIndex].position.vector;
    }
    corners[0].x -= gMovingActorSlots.slots[actorIndex].extent.vector.x;
    corners[0].z -= gMovingActorSlots.slots[actorIndex].extent.vector.z;
    corners[1].x += gMovingActorSlots.slots[actorIndex].extent.vector.x;
    corners[1].z -= gMovingActorSlots.slots[actorIndex].extent.vector.z;
    corners[2].x -= gMovingActorSlots.slots[actorIndex].extent.vector.x;
    corners[2].z += gMovingActorSlots.slots[actorIndex].extent.vector.z;
    corners[3].x += gMovingActorSlots.slots[actorIndex].extent.vector.x;
    corners[3].z += gMovingActorSlots.slots[actorIndex].extent.vector.z;
    for (i = 0; i < 4; i++) {
        candidate = liftTopAtPoint(&corners[i], standIndex);
        if (height < candidate) {
            height = candidate;
        }
    }
    return height;
}

/* The top of lift `liftIndex` (transforms from LIFT_FIRST_SLOT) when point is over its cell and no more than 0.1 below
   its top, else -1000. The lift is read through (&slots[i])-> each time: a local pointer changes the address
   arithmetic. */
f32 liftTopAtPoint(Vector4 *point, s16 liftIndex)
{
    f32 top;

    if ((&gTransformPool->slots[(s16) (liftIndex + LIFT_FIRST_SLOT)])->position.vector.x + 0.5f < point->x
        || point->x < (&gTransformPool->slots[(s16) (liftIndex + LIFT_FIRST_SLOT)])->position.vector.x - 0.5f
        || (&gTransformPool->slots[(s16) (liftIndex + LIFT_FIRST_SLOT)])->position.vector.z + 0.5f < point->z
        || point->z < (&gTransformPool->slots[(s16) (liftIndex + LIFT_FIRST_SLOT)])->position.vector.z - 0.5f) {
        return -1000.0f;
    }
    top = (&gTransformPool->slots[(s16) (liftIndex + LIFT_FIRST_SLOT)])->position.vector.y + 0.5f;
    if (point->y < top - 0.1f) {
        return -1000.0f;
    }
    if (top - 0.1f <= point->y) {
        return top;
    }
    return -1000.0f;
}

/* The bottom of lift liftIndex when point is over its cell and below its top, else -1000. */
f32 liftBottomAtPoint(Vector4 *point, s16 liftIndex)
{
    f32 centerY;
    f32 top;

    if ((&gTransformPool->slots[(s16) (liftIndex + LIFT_FIRST_SLOT)])->position.vector.x + 0.5f < point->x
        || point->x < (&gTransformPool->slots[(s16) (liftIndex + LIFT_FIRST_SLOT)])->position.vector.x - 0.5f
        || (&gTransformPool->slots[(s16) (liftIndex + LIFT_FIRST_SLOT)])->position.vector.z + 0.5f < point->z
        || point->z < (&gTransformPool->slots[(s16) (liftIndex + LIFT_FIRST_SLOT)])->position.vector.z - 0.5f) {
        return -1000.0f;
    }
    centerY = (&gTransformPool->slots[(s16) (liftIndex + LIFT_FIRST_SLOT)])->position.vector.y;
    top = centerY + 0.5f;
    if (top + 0.1f < point->y) {
        return -1000.0f;
    }
    if (point->y <= top - 0.1f) {
        return centerY - 0.5f;
    }
    return -1000.0f;
}


void actorTableNoopReset(void) {

}

/* Empty in the retail build; the original keeps a 16-byte frame for locals it no longer uses
 * (not sure what they held), so this one does too. */
void actorTableNoopFrame16(void)
{
    unsigned char unused[16];
}

/* Empty in the retail build; the original keeps a 64-byte frame for locals it no longer uses
 * (not sure what they held), so this one does too. */
void actorTableNoopFrame64(void)
{
    unsigned char unused[64];
}

void actorTableNoopTick(TransformPosition *startPosition, TransformPosition *endPosition, s32 tickInterval) {

}

/* Empty in the retail build; actorTableFindCollision still passes it a probe point, 5 and 0.2f (not sure what they
   were for). */
void actorTableNoopEnd(TransformPosition *point, s32 kind, f32 scale) {

}

/* Empty in the retail build; the original keeps a 128-byte frame for locals it no longer uses
 * (not sure what they held), so this one does too. */
void actorTableNoopFrame128(TransformPosition *points, TransformPosition *end, s32 count)
{
    unsigned char unused[128];
}

/* Empty in the retail build; the original keeps a 96-byte frame for locals it no longer uses
 * (not sure what they held), so this one does too. */
void actorTableNoopFrame96(void)
{
    unsigned char unused[96];
}

/*
 * Sets up the active camera's vectors, then rescales the two screen coordinates in
 * position (x16) to centred values; _CurRotTransPersClipScreen can replace both with 0x1000.
 */
/* position: two screen coordinates, scaled by 16 before they are halved. */
void uwamonoProjectToScreen(const Vector4 *query, ScreenVector4 *position) {
    XglCamera *camera;

    camera = xglStudioSelectGetActiveCamera(0);
    _CurMatrixSet(&camera->volume[0].viewMatrix);
    _CurSetViewScaleTrans(&camera->screen.screenScale, &camera->screen.screenOffset);
    if (_CurRotTransPersClipScreen(position, query) != 0) {
        position->x = 0x1000;
        position->y = 0x1000;
        return;
    }
    position->x = ((position->x >> 4) - 0x700) >> 1;
    position->y = ((position->y >> 4) - 0x720) >> 1;
}
