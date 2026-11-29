#ifndef INCLUDE_OV04_BOARD_H
#define INCLUDE_OV04_BOARD_H

#include "ov04/screen_mode_control.h"

#define BOARD_CELL_GROUPS 19
#define BOARD_ROWS 8
#define BOARD_COLUMNS 19

/* The board being played or edited, at gEntryCellTable (0x17D0 bytes). Cell (group, row, column) is
   cells[row * 0x13 + group * 0x98 + column]. */
typedef struct BoardImage {
    s16 cells[BOARD_CELL_GROUPS * BOARD_ROWS * BOARD_COLUMNS];
    EntryCoord liftCoords[10];     /* 0x1690: the cell of each lift */
    struct {
        s16 travel[10];
        s16 direction[10];
    } lifts;                       /* 0x16CC */
    s16 counterA;                  /* 0x16F4 */
    s16 counterB;                  /* 0x16F6 */
    u8 unmodeled_16F8[0x28];
    char title[0xB0];              /* 0x1720: text drawn on the editor screen; not sure what it holds */
} BoardImage;

extern BoardImage *gEntryCellTable;

/* One 0xC0-byte transform of the pool at gTransformPool. */
typedef struct TransformSlot {
    s16 kind;                      /* 0x00: model kind, -1 hidden */
    u8 unmodeled_02[4];
    EntryCoord coord;              /* 0x06 */
    u8 unmodeled_0C[4];
    TransformPosition position;    /* 0x10 */
    TransformPosition destination; /* 0x20 */
    Vector4 rotation;              /* 0x30: radians, w = 1 */
    TransformPosition scale;       /* 0x40 */
    u8 unmodeled_50[0x70];
} TransformSlot;

/* The parts of the transform pool. */
#define TRANSFORM_POOL_FIRST_GENERAL 7   /* 7..156: the models of the cells */
#define LIFT_COUNT 10
#define LIFT_FIRST_SLOT 157              /* 157..166: the lifts */
#define MOVING_ACTOR_TRANSFORM_FIRST 241 /* the transforms of the moving actors follow the other pool users */

typedef struct TransformPool {
    TransformSlot slots[277];
} TransformPool;

extern TransformPool *gTransformPool;

/* The part of the XenoActor (main/xenoActor.h) the board writes. */
typedef struct ActorModel {
    u8 unmodeled_000[0x574];
    f32 stateValue;                /* 0x574: the value of the actor's state at +0x570 (shadowB2) */
} ActorModel;

/* MovingActorSlot.motionState values whose meaning the code proves; the others stay literal. */
#define ACTOR_STATE_IDLE 0
#define ACTOR_STATE_WALKING 1
#define ACTOR_STATE_FELL_OFF 8
#define ACTOR_STATE_CRUSHED 9
#define ACTOR_STATE_FADING_OUT 10

/* MovingActorSlot.eventFlags bits. */
#define ACTOR_EVENT_BELOW_SURFACE 0x100
#define ACTOR_EVENT_LANDING_SOUND 0x80

typedef struct MovingActorSlot {
    int id;                        /* 0x000: -1 when the entry is free */
    ActorModel *model;             /* 0x004 */
    int eventFlags;                /* 0x008: ACTOR_EVENT_* */
    u8 unmodeled_00C[4];
    TransformPosition position;    /* 0x010 */
    u8 unmodeled_020[0x10];
    Vector4 velocity;              /* 0x030 */
    f32 pitch;                     /* 0x040: radians */
    f32 heading;                   /* 0x044: radians */
    f32 roll;                      /* 0x048: radians */
    u8 unmodeled_04C[4];
    int unk_50;
    int unk_54;
    f32 unk_58;
    u8 unmodeled_05C[4];
    f32 fadeAlpha;                 /* 0x060: 1 -> 0 while fading out */
    u8 unmodeled_064[0x19C];
    f32 targetPitch;               /* 0x200 */
    f32 targetHeading;             /* 0x204 */
    f32 targetRoll;                /* 0x208 */
    u8 unmodeled_20C[0x34];
    s16 fallFrames;                /* 0x240: frames spent falling */
    s16 unk_242;
    u8 unmodeled_244[0xC];
    TransformPosition extent;      /* 0x250: half size */
    s16 motionState;               /* 0x260: ACTOR_STATE_* */
    s16 timer;                     /* 0x262 */
    u8 unmodeled_264[0xC];
    TransformPosition walkTarget;  /* 0x270: the point the actor walks to; lifts carry it along */
    s16 direction;                 /* 0x280: 0..3 walk direction or last lift push, -1 none */
    u8 unmodeled_282[2];
    int frameCount;                /* 0x284 */
    s16 liftIndex;                 /* 0x288: the lift the actor stands on, -1 none */
    u8 unmodeled_28A[2];
    int voiceHandle;               /* 0x28C */
    int soundHandles[2];           /* 0x290 */
    u8 unmodeled_298[8];
} MovingActorSlot;

/* The pointer to the four moving actors. Reading it through a struct gives it its own alias set: boardLiftsUpdate
   loads it again after each walkTarget copy, as the original does. */
typedef struct MovingActorTable {
    MovingActorSlot *slots;
} MovingActorTable;

extern MovingActorTable gMovingActorSlots;

#endif
