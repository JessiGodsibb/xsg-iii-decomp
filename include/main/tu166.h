/* header_harvest: hand-maintained (owner header of main/tu166; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU166_H
#define INCLUDE_MAIN_TU166_H

/* Types and functions of main/tu166 used by other TUs. */

#include "shared.h"
#include "main/tu160.h"

/* One row of the cell colour table: the colours of four cells, then the colour of the whole row. */
typedef struct CellColourRow {
    u32 cellColours[4];  /* +0x00 */
    u32 rowColour;       /* +0x10 */
} CellColourRow;

extern CellColourRow gCellColourRows[];

/* The icon cell drawn before each caption of iconCaptionDraw, indexed by captionId. */
extern signed char gCaptionIconCells[8];

/* A camera vector as floats, as the two doublewords it is copied by, or as integers. */
typedef union CameraVector {
    Vector4 vector;
    unsigned long words[2];
    s32 integers[4];
} CameraVector;

/* 0x60-byte camera of the skill board: the pose copied from studio camera 1 and the board cell it looks at. */
typedef struct CameraActor {
    CameraVector position;          /* +0x00 */
    CameraVector previousPosition;  /* +0x10 */
    CameraVector rotation;          /* +0x20 */
    CameraVector previousRotation;  /* +0x30 */
    s32 character;                  /* +0x40 */
    s32 page;                       /* +0x44 */
    s32 row;                        /* +0x48 */
    s32 nodeListHidden;             /* +0x4C: nonzero while the node list is switched off over the board */
    s32 cursorLit;                  /* +0x50: nonzero draws the cell under the cursor in the selected colour */
    SteppedValue steppedValues[2];  /* +0x54, +0x58 */
} CameraActor;

/* Sets the first stepped value of actor and its target to 0. */
void actorSteppedValueClear(CameraActor *actor);
/* Attaches actor to the board cell (page, row) of character and copies the pose of studio camera 1 into it. */
void cameraActorAttach(CameraActor *actor, s32 character, s32 page, s32 row);

#endif /* INCLUDE_MAIN_TU166_H */
