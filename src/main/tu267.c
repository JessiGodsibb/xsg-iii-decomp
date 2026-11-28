#include "common.h"

typedef int s32;

typedef float f32;

typedef signed char s8;

typedef struct { unsigned char placementBytes[8]; } TextTagOffset;

/* One text tag entry, 0x20 bytes, in the table at gTextTagTable (20 entries). */
struct TextTag {
    s32 key;                        /* +0x00: the caller key, 0 when the entry is free */
    s8 tagKind;                        /* +0x04 */
    unsigned char unk_05[0x3];
    s32 frames;                     /* +0x08 */
    unsigned char unk_0C[0x4];
    TextTagOffset placementOffset;           /* +0x10: copied from the caller's 8-byte placementOffset */
    unsigned char unk_18[0x8];
};

/* A rotation as two float angles: angleX at +0x00, angleY at +0x04. */
typedef struct TextTagAngles {
    f32 angleX;
    f32 angleY;
} TextTagAngles;

void textTagRotateOffset(f32 *rotatedOffset, TextTagAngles *angles, f32 distance);

void textTagPlaceOffset(void *outPosition, void *basePosition, TextTagAngles *angles, f32 distance) {
    f32 rotated[4];

    textTagRotateOffset(&rotated[0], angles, distance);
    __asm__ __volatile__("lqc2 vf20, 0(%0)" : : "r"(basePosition) : "memory");
    __asm__ __volatile__("lqc2 vf21, 0(%0)" : : "r"(rotated) : "memory");
    __asm__ __volatile__("vadd.xyzw vf20, vf20, vf21" : : : "memory");
    __asm__ __volatile__("sqc2 vf20, 0(%0)" : : "r"(outPosition) : "memory");
}

s32 xglMatrixStackMulVector();
s32 xglMatrixStackRotX(f32);
s32 xglMatrixStackRotY(f32);
s32 xglMatrixStackUnit();

/* A homogeneous point: x and y are zero, z is the input, w is 1. */
struct HomogeneousPoint {
    /* 0x00 */ s32 x;
    /* 0x04 */ s32 y;
    /* 0x08 */ f32 z;
    /* 0x0C */ f32 w;
};

void textTagRotateOffset(f32 *rotatedOffset, TextTagAngles *angles, f32 distance) {
    struct HomogeneousPoint point;

    point.z = distance;
    point.w = 1.0f;
    point.x = 0;
    point.y = 0;
    xglMatrixStackUnit();
    xglMatrixStackRotY(angles->angleY);
    xglMatrixStackRotX(angles->angleX);
    xglMatrixStackMulVector(rotatedOffset, &point.x);
}

extern struct TextTag gTextTagTable[20];
void *memset(void *destination, int value, unsigned int size);

void textTagInit(void) {
    memset(gTextTagTable, 0, 0x280U);
}

typedef struct TextTagOwner {
    unsigned char unmodeled_00[0x10];
    f32 placementScaleX; /* +0x10 */
    f32 placementScaleY; /* +0x14 */
    unsigned char unmodeled_18[0x38];
    unsigned int frameStart; /* +0x50 */
    unsigned int frameEnd;   /* +0x54 */
} TextTagOwner;

typedef struct TextTagPlacement {
    f32 x;
    f32 y;
} TextTagPlacement;

typedef union GifRecord {
    struct {
        unsigned long gifData;
        unsigned long gifRegister;
    } gifRegisterWrite;
} GifRecord;

void rgSingletonIDTagPacket(GifRecord *records, s32 *count, f32 *offset, s32 tagKind);

/* Appends GIF packets for the text tags of owner that lie inside its frame range.
 * The first match writes a TEST_1 and an ALPHA_1 header; each match then goes through rgSingletonIDTagPacket. */
void textTagAppendGifPackets(GifRecord *gifPackets, s32 *gifPacketCount, TextTagOwner *owner) {
    f32 scaledOffset[2];
    struct TextTag *textTag;
    s32 tagIndex;
    s32 needsHeader;

    needsHeader = 1;
    textTag = gTextTagTable;
    for (tagIndex = 0; tagIndex < 20; tagIndex++, textTag++) {
        if (textTag->key != (s32) owner) {
            continue;
        }
        if (textTag->frames < owner->frameStart) {
            continue;
        }
        if (owner->frameEnd < textTag->frames) {
            continue;
        }
        scaledOffset[0] = ((TextTagPlacement *) &textTag->placementOffset)->x * owner->placementScaleX;
        scaledOffset[1] = ((TextTagPlacement *) &textTag->placementOffset)->y * owner->placementScaleY;
        if (needsHeader) {
            gifPackets[*gifPacketCount].gifRegisterWrite.gifRegister = 0x47; /* GS_TEST_1 */
            gifPackets[*gifPacketCount].gifRegisterWrite.gifData = 0x33001;
            *gifPacketCount = *gifPacketCount + 1;
            gifPackets[*gifPacketCount].gifRegisterWrite.gifRegister = 0x42; /* GS_ALPHA_1 */
            gifPackets[*gifPacketCount].gifRegisterWrite.gifData = 0x44;
            *gifPacketCount = *gifPacketCount + 1;
            needsHeader = 0;
        }
        rgSingletonIDTagPacket(gifPackets, gifPacketCount, scaledOffset, textTag->tagKind);
    }
}

void *textTagFindFree();

void textTagAdd(s32 frames, s32 tagKind, s32 key, TextTagOffset *placementOffset) {
    struct TextTag *freeTextTag;

    freeTextTag = textTagFindFree();
    if (freeTextTag != 0) {
        freeTextTag->tagKind = tagKind;
        freeTextTag->key = key;
        freeTextTag->frames = frames;
        freeTextTag->placementOffset = *placementOffset;
    }
}

/* Clears every table entry whose key equals key. */
void textTagClearKey(int key)
{
    int tagIndex;

    for (tagIndex = 0; tagIndex < 20; tagIndex++) {
        if (gTextTagTable[tagIndex].key == key) {
            memset(&gTextTagTable[tagIndex], 0, sizeof(struct TextTag));
        }
    }
}

s32 textTagCountFree(void) {
    s32 key;
    s32 usedCount;
    s32 tagIndex;
    struct TextTag *textTag;

    usedCount = 0;
    textTag = gTextTagTable;
    for (tagIndex = 0; tagIndex < 20; tagIndex++) {
        key = textTag->key;
        textTag += 1;
        if (key != 0) {
            usedCount = usedCount + 1;
        }
    }
    return 0x14 - usedCount;
}

/* First free text tag (key 0), or 0 when the table is full. X2 homolog textTagFindFree (text_tag.c). */
void *textTagFindFree(void) {
    s32 tagIndex;
    struct TextTag *textTag;

    textTag = gTextTagTable;
    for (tagIndex = 0; tagIndex < 20; tagIndex++) {
        if (textTag->key == 0) {
            return textTag;
        }
        textTag++;
    }
    return 0;
}

/* .bss: the text tag table, read by the asm functions too, so it stays a global. */
struct TextTag gTextTagTable[20];
