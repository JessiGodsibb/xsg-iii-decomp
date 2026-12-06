#ifndef INCLUDE_MAIN_TU297_H
#define INCLUDE_MAIN_TU297_H

typedef unsigned char u8;

typedef int s32;

typedef float f32;

/* 0x40-byte entry in the table at gStreamChannelTable. */
typedef struct ChannelEntry {
    u8 unk_00[0x2C];
    s32 active;             /* +0x2C */
    u8 unk_30[0x10];
} ChannelEntry;

typedef struct TrackOwnerFull {
    u8 unk_00[0x20];
    f32 positionX; /* +0x20 */
    u8 unk_24[0x6A0 - 0x24];
    s32 ownerValue; /* +0x6A0 */
    u8 unk_6A4[0x6CC - 0x6A4];
    f32 boundRadius; /* +0x6CC */
} TrackOwnerFull;

/*
 * Buffer variant of pointSegmentSystemInit: 32 point segments, 128 channel entries, and
 * the stream block for 128 channels. Returns the end of the channel table.
 */
ChannelEntry *pointSegmentSystemInitBuffer(u8 *auxBuffer);

/*
 * Allocates the first free point segment (segmentBits == 0), links it to
 * linkedSegment and sets its anchors from anchorIndex. Returns the slot, or -1.
 */
s32 pointSegmentAllocate(s32 linkedSegment, s32 anchorIndex);

/*
 * Fills point segment index from owner. The high nibble of kind selects how the
 * link is read from linkArg: 0x10 a point copied to the origin, 0x20 an optional owner, 0x30 a
 * point pair, 0x40 a linked segment index, 0x50 a stream channel entry.
 */
void pointSegmentInit(s32 index, TrackOwnerFull *owner, void *linkArg, u32 kind, f32 radius);

void slotRecordSetFlag800(s32 pointSegmentIndex, s32 isEnabled);

#endif /* INCLUDE_MAIN_TU297_H */
