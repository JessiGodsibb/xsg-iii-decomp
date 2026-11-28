#include "common.h"
#include "shared.h"
#include "ov04/board.h"

#include "main/xgl_2.h"
#include "ov04/get_017.h"
#include "ov04/get_019.h"
#include "ov04/libc.h"
#include "ov04/tu002.h"
#include "ov04/tu004.h"
#include "ov04/tu007.h"
#include "ov04/tu008.h"
#include "ov04/tu014.h"
#include "ov04/tu018.h"

struct XglCamera;
struct XglCamera *xglStudioSelectGetActiveCamera(int studio_index);

void _CurMatrixSet(Matrix4 *matrix);

void _CurSetViewScaleTrans(Vector4 *scale, Vector4 *translation);

int _CurRotTransPersClipScreen(ScreenVector4 *screenOut, const Vector4 *point);

s32 func_00A807B0(s16 actorIndex);

/* The transforms of the moving actors follow the other pool users. */
#define MOVING_ACTOR_TRANSFORM_FIRST 241

/* Pad button bits (see ov04/tu004). */
#define PAD_TRIANGLE 0x0010
#define PAD_CIRCLE 0x0020
#define PAD_CROSS 0x0040
#define PAD_SQUARE 0x0080


INCLUDE_ASM("asm/nonmatchings/ov04/tu002", func_00A80930);

INCLUDE_ASM("asm/nonmatchings/ov04/tu002", func_00A816C8);

void actorTableReachGoal(s16 actorIndex);

s32 actorTableStepGoal(s16 actorIndex)
{
    TransformSlot *transform;
    MovingActorSlot *actor;

    actor = gMovingActorSlots.slots + actorIndex;
    transform = gTransformPool->slots + actorIndex + MOVING_ACTOR_TRANSFORM_FIRST;
    transform->position.vector.x = floatApproach(transform->position.vector.x, actor->position.vector.x, 4.0f);
    transform->position.vector.y = floatApproach(transform->position.vector.y, actor->position.vector.y - 0.5f, 4.0f);
    transform->position.vector.z = floatApproach(transform->position.vector.z, actor->position.vector.z, 4.0f);
    if (actor->timer++ >= 10) {
        actorTableReachGoal(actorIndex);
    }
    return 1;
}


INCLUDE_ASM("asm/nonmatchings/ov04/tu002", func_00A81A40);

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
        func_00A807B0(actorTableIndex);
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
        func_00A807B0(actorIndex);
        if (gScreenModeControlStorage.modeBits & 0x200) {
            if (actorTableCountActive() <= 0) {
                func_00A83C20(-1, 1);
            }
        }
        return 0;
    }
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu002", func_00A81CD8);

INCLUDE_ASM("asm/nonmatchings/ov04/tu002", func_00A81F68);

INCLUDE_ASM("asm/nonmatchings/ov04/tu002", func_00A822E8);

INCLUDE_ASM("asm/nonmatchings/ov04/tu002", func_00A82548);

void actorTableMoveEntry(s16 actorIndex, f32 deltaX, f32 deltaY, f32 deltaZ);
s32 func_00A816C8(s16 actorIndex);
s32 func_00A81A40(s16 actorIndex);
s32 func_00A81CD8(s16 actorIndex);
s32 func_00A81F68(s16 actorIndex);
s32 func_00A822E8(s16 actorIndex);
s32 func_00A82548(s16 actorIndex);
f32 angleApproach(f32 current, f32 target, f32 speed);
f32 func_00A84C90(s16 actorIndex, EntryCoord *floorCell);
f32 func_00A85600(s16 actorIndex);
void actorTableStartChannelValue(s16 actorIndex, s16 actorSelector, f32 channelValue);
f32 func_00A861C8(Vector4 *position, s16 standIndex);
s32 func_00A858F0(s16 actorIndex, s16 direction);
void func_00A85890(f32 *position, EntryCoord *cell);
void actorTableNoopTick(TransformPosition *startPosition, TransformPosition *endPosition, s32 tickInterval);
void func_00A84238(s16 actorIndex, EntryCoord *cell);


/* Cell step of each direction, its facing angle, and the walking speed and sound of each speed level. */
extern s16 gDirectionCellStepX[4];
extern s16 gDirectionCellStepZ[4];
extern f32 gDirectionFacingYaw[4];
extern f32 gWalkSpeedByLevel[];
extern f32 gWalkChannelByLevel[];
extern f32 gWalkChannelValueByLevel[];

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
    case 3:
        return func_00A816C8(actorIndex);
    case 4:
        return actorTableStepGoal(actorIndex);
    }
    actor->pitch = floatApproach(actor->pitch, actor->targetPitch, 8.0f);
    actor->heading = angleApproach(actor->heading, actor->targetHeading, 3.0f);
    actor->roll = floatApproach(actor->roll, actor->targetRoll, 8.0f);
    (gTransformPool->slots + MOVING_ACTOR_TRANSFORM_FIRST + actorIndex)->position = actor->position;
    (gTransformPool->slots + MOVING_ACTOR_TRANSFORM_FIRST + actorIndex)->position.vector.y += 1.95f;
    switch (actor->motionState) {
    case ACTOR_STATE_CRUSHED:
        return func_00A81A40(actorIndex);
    case ACTOR_STATE_FADING_OUT:
        return actorTableStepFade(actorIndex);
    case ACTOR_STATE_FELL_OFF:
        return actorTableStepFellOff(actorIndex);
    case 7:
        return func_00A81CD8(actorIndex);
    case 2:
        func_00A81F68(actorIndex);
        return 1;
    case 5:
        func_00A822E8(actorIndex);
        return 1;
    case 6:
        func_00A82548(actorIndex);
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
    floorHeight = func_00A84C90(actorIndex, &floorCell);
    ceilingHeight = func_00A85600(actorIndex);
    if (floorHeight != -1000.0f && ceilingHeight != -1000.0f && ceilingHeight < floorHeight + actor->extent.vector.y) {
        actor->motionState = ACTOR_STATE_CRUSHED;
        actor->extent.ivector[0] = 0;
        actor->unk_54 = 0;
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
                func_00A97D90(actor->id + 39, &actor->position.vector, Get_Rnd(-250, 250) / 1000.0f, 0.25f,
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
        if (actor->position.vector.y == func_00A861C8(&actor->position.vector, i)) {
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
            liftCoordOffset = (*cellFieldAtByteOffset(&gEntryCellTable->cells[1], liftCoordOffset) * 0x13
                               + *cellFieldAtByteOffset(gEntryCellTable->cells, liftCoordOffset) * 0x98 + cellValue) * 2;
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
                if (func_00A858F0(actorIndex, actor->direction) == 1) {
                    break;
                }
                if (func_00A858F0(actorIndex, (actor->direction + 1) % 4) == 1) {
                    actor->direction = (actor->direction + 1) % 4;
                    break;
                }
                if (func_00A858F0(actorIndex, (actor->direction + 3) % 4) == 1) {
                    actor->direction = (actor->direction + 3) % 4;
                    break;
                }
                if (func_00A858F0(actorIndex, (actor->direction + 2) % 4) == 1) {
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
        } else if (grounded == 1 && actor->unk_242 > 0) {
            boardCellCenter(&floorCell, &actor->walkTarget);
            actor->motionState = ACTOR_STATE_WALKING;
            actor->unk_242 = 0;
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
            func_00A85890(&actor->walkTarget.vector.x, &destinationCell);
            if ((standCell.cellGroupIndex != destinationCell.cellGroupIndex
                 || standCell.columnIndex != destinationCell.columnIndex)
                && actor->direction != -1 && func_00A858F0(actorIndex, actor->direction) == 0) {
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
        if ((u16) cell.cellGroupIndex < 0x13 && (u16) cell.rowIndex < 8 && (u16) cell.columnIndex < 0x13) {
            cellIndex = cell.rowIndex * 19 + cell.cellGroupIndex * 152 + cell.columnIndex;
            cellValue = *entryCellAt(cellIndex);
            if (cellValue == 23 || cellValue == actor->id + 19) {
                /* The single-iteration loop preserves the original branch layout. */
                do {
                    func_00A84238(actorIndex, &cell);
                    return 1;
                } while (0);
            }
        }
    }
    if (grounded == 1 && floorCell.cellGroupIndex != -1 && floorCell.rowIndex != -1 && floorCell.columnIndex != -1) {
        floorCellIndex = floorCell.rowIndex * 19 + floorCell.cellGroupIndex * 152 + floorCell.columnIndex;
        cellValue = *entryCellAt(floorCellIndex);
        if (cellValue >= 2 && cellValue <= 5) {
            actor->timer = 0;
            actor->motionState = 2;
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
    if (func_00A8D5A8(actorTableIndex) != -1) {
        actor->position.vector.x -= deltaX;
        actor->velocity.x *= 0.75f;
    }
    actor->position.vector.y += deltaY;
    if (func_00A8D5A8(actorTableIndex) != -1) {
        actor->position.vector.y -= deltaY;
        actor->velocity.y *= 0.75f;
    }
    actor->position.vector.z += deltaZ;
    if (func_00A8D5A8(actorTableIndex) != -1) {
        actor->position.vector.z -= deltaZ;
        actor->velocity.z *= 0.75f;
    }
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu002", func_00A839C8);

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
                    z = Get_Rnd(-250, 250);
                    z /= 1000.0f;
                    func_00A97D90(gMovingActorSlots.slots[i].id + 39, &gMovingActorSlots.slots[i].position.vector,
                                 x, 0.25f, z, 0.3f);
                }
            }
            func_00A807B0(i);
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu002", func_00A83C20);

void actorTableReachGoal(s16 actorIndex)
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
    actor->motionState = 5;
    actor->timer = 0;
    actor->eventFlags |= 2;
    actor->unk_54 = 0;
    if (func_00A858F0(actorIndex, 0) == 1) directions[directionCount++] = 0;
    if (func_00A858F0(actorIndex, 1) == 1) directions[directionCount++] = 1;
    if (func_00A858F0(actorIndex, 2) == 1) directions[directionCount++] = 2;
    if (func_00A858F0(actorIndex, 3) == 1) directions[directionCount++] = 3;
    if (directionCount != 0) {
        actor->direction = directions[Get_Rnd(0, directionCount - 1)];
    } else {
        actor->direction = 0;
    }
    actor->heading = actor->targetHeading = gDirectionFacingYaw[actor->direction];
    soundPlay(actorIndex, 0, 2);
    actorTableStartChannelValue(actorIndex, 0, 1.0f);
    actorTableStartChannelSelector(actorIndex, 0);
    for (i = 0; i < 3; i++) {
        x = Get_Rnd(-100, 100) / 1000.0f;
        z = Get_Rnd(-100, 100) / 1000.0f;
        func_00A97D90(actor->id + 39, &actor->position.vector, x, 0.4f, z, 0.5f);
    }
}

s16 actorTableFindLongestTimer(void);

void actorTableExpireLongest(void) {
    s32 longestIndex;

    longestIndex = actorTableFindLongestTimer();
    if (longestIndex != -1) {
        if (gMovingActorSlots.slots[longestIndex].timer >= 0xF) {
            gMovingActorSlots.slots[longestIndex].timer = 0;
            gMovingActorSlots.slots[longestIndex].motionState = 4;
            soundPlay(-1, 3, 3);
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu002", func_00A84238);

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

INCLUDE_ASM("asm/nonmatchings/ov04/tu002", func_00A844E8);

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
        if (actor->id != -1 && actor->motionState == 3) {
            if (longestTimer < actor->timer) {
                longestTimer = actor->timer;
                longestIndex = actorIndex;
            }
        }
        actor += 1;
    }
    return longestIndex;
}


void func_00A847F8(void)
{
    s32 i;
    MovingActorSlot *actor;

    for (i = 0; i < 4; i++) {
        actor = gMovingActorSlots.slots + i;
        if (actor->id != -1) {
            func_00A84870(i);
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu002", func_00A84870);

INCLUDE_ASM("asm/nonmatchings/ov04/tu002", func_00A84C90);

INCLUDE_ASM("asm/nonmatchings/ov04/tu002", func_00A85600);

typedef struct EntryPosition {
    f32 x;
    f32 y;
    f32 z;
} EntryPosition;

void actorTableQueryPosition(s16 actorIndex, EntryCoord *cell, f32 deltaX, f32 deltaY, f32 deltaZ) {
    EntryPosition queryPosition;
    MovingActorSlot *actor;
    s16 actorTableIndex;

    actorTableIndex = actorIndex;
    actor = gMovingActorSlots.slots + actorTableIndex;
    queryPosition.x = actor->position.vector.x + deltaX;
    queryPosition.y = actor->position.vector.y + deltaY;
    queryPosition.z = actor->position.vector.z + deltaZ;
    func_00A85890(&queryPosition.x, cell);
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu002", func_00A85890);

INCLUDE_ASM("asm/nonmatchings/ov04/tu002", func_00A858F0);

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
        candidate = func_00A861C8(&corners[i], standIndex);
        if (height < candidate) {
            height = candidate;
        }
    }
    return height;
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu002", func_00A861C8);

INCLUDE_ASM("asm/nonmatchings/ov04/tu002", func_00A862C0);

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

void actorTableNoopEnd(void) {

}

/* Empty in the retail build; the original keeps a 128-byte frame for locals it no longer uses
 * (not sure what they held), so this one does too. */
void actorTableNoopFrame128(void)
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
