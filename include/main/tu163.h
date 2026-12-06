/* header_harvest: hand-maintained (owner header of main/tu163; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU163_H
#define INCLUDE_MAIN_TU163_H

/* Types and functions of main/tu163 used by other TUs. */

#include "shared.h"

/* One row of the five spring values of a shard field: the X and Z rotation of the backdrop, its y and x offset and
   a distance that starts at 30.0. The integer members are the ones shardFieldInit clears with an integer zero. */
typedef struct DecodeLane {
    s32 rotationX;
    f32 targetAngle;
    s32 offsetY;
    s32 offsetX;
    f32 distance;
} DecodeLane;

/* The 0x340-byte shard field block as shardFieldInit fills it: the start timer and state of the four shards, the
   three rows of spring values (position, previous position, target), the scroll and the random text. */
typedef struct DecodeBlock {
    u8 unmodeled_0[0x30];
    s16 slotStart0;
    u8 slotFlag0;
    u8 unmodeled_33[0x70 - 0x33];
    s16 slotStart1;
    u8 slotFlag1;
    u8 unmodeled_73[0xB0 - 0x73];
    s16 slotStart2;
    u8 slotFlag2;
    u8 unmodeled_B3[0xF0 - 0xB3];
    s16 slotStart3;
    u8 slotFlag3;
    u8 unmodeled_F3[0x100 - 0xF3];
    DecodeLane lanes[3];
    s32 scroll;
    s8 text[512];
} DecodeBlock;

/* One shard of the field: where it is, its pivot offset and rotation, and its timer and state. */
typedef struct FieldShard {
    Vector4 position;
    Vector4 offset;
    Vector4 rotation;
    s16 timer;
    u8 state;
    unsigned char unmodeled_33[0x0D];
} FieldShard;

/* The start of the same block as shardFieldUpdate steps it: the four shards, the spring values by row, the scroll
   and the label. */
typedef struct ShardField {
    FieldShard shards[4];
    f32 springPos[5];
    f32 springPrev[5];
    f32 springTarget[5];
    f32 scroll;
    unsigned char label[0x10];
} ShardField;

/* Resets a decode block: the camera window, random NUL-terminated text, four slot starts with cleared flags, and
   the spring targets copied down to the other two rows. */
void shardFieldInit(DecodeBlock *block);
/* Clears loop flag 0x400 and the payload sections. The callers pass the decode block they are done with; it is
   not read. */
void xcBlockFlagsReset(DecodeBlock *block);
/* One frame of the shard field: steps the springs, scrolls, draws the backdrop models and the label, then runs
   the shard state machine. */
void shardFieldUpdate(ShardField *shardField);

#endif /* INCLUDE_MAIN_TU163_H */
