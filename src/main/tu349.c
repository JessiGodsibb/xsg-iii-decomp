#include "common.h"
#include "shared.h"
#include "vu0_macro.h"

typedef unsigned char u8;

typedef int s32;

/* Per-index flag table: one flag byte per index, then two word arrays of eight entries. */
/* kept apart: unk_30 and unk_50 are words, where MapFlagRows.slots (below) holds pointers at the same offsets. */
typedef struct MapFlagTable {
    u8 indexBits[0x30];                     /* +0x00, bit 0 and bit 1 are set or cleared by the functions below */
    s32 unk_30[8];                      /* +0x30, cleared by mapFlagTableReset */
    s32 unk_50[8];                      /* +0x50, set to -1 by mapFlagTableReset */
} MapFlagTable;

extern unsigned char gMapFlagTableStorage[48];

#define gMapFlagTable (*(MapFlagTable *) gMapFlagTableStorage)

void mapFlagTableReset(void)
{
    s32 mapFlagIndex;
    mapFlagIndex = 0;
    do
    {
        gMapFlagTable.indexBits[mapFlagIndex] = 0;
        gMapFlagTable.unk_30[mapFlagIndex] = 0;
        gMapFlagTable.unk_50[mapFlagIndex] = -1;
        mapFlagIndex += 1;
    }
    while (mapFlagIndex < 8);
}

void mapFlagSetBit0(s32 mapFlagIndex, s32 bitIsSet) {
    if (bitIsSet == 0) {
        gMapFlagTable.indexBits[mapFlagIndex] &= 0xFE;
        return;
    }
    gMapFlagTable.indexBits[mapFlagIndex] |= 1;
}

void mapFlagSetBit1(s32 mapFlagIndex, s32 bitIsSet) {
    if (bitIsSet == 0) {
        gMapFlagTable.indexBits[mapFlagIndex] &= 0xFD;
        return;
    }
    gMapFlagTable.indexBits[mapFlagIndex] |= 2;
}

typedef struct OutVec3 {
    union {
        f32 f;
        u32 w;
    } x;
    union {
        f32 f;
        u32 w;
    } y;
    union {
        f32 f;
        u32 w;
    } z;
} OutVec3;

typedef struct MapSlot {
    u8 unmodeled_00[0x10];
    DoublewordAlignedVector4 corner;
    union {
        f32 f;
        u32 w;
    } x;
    union {
        f32 f;
        u32 w;
    } y;
    union {
        f32 f;
        u32 w;
    } z;
    u8 unmodeled_2C[0x28];
    f32 angle;
} MapSlot;

typedef struct MapFlagRows {
    u8 indexBits[0x10];
    OutVec3 *outs[8];
    MapSlot *slots[16];
    f32 rowA[8];
    f32 rowB[8];
    f32 rowC[8];
    f32 rowD[8];
    f32 rowE[8];
    f32 rowF[8];
    unsigned short countC[8];
    unsigned short countA[8];
    unsigned short countB[8];
} MapFlagRows;

#define gMapFlagRows (*(MapFlagRows *) gMapFlagTableStorage)

/* kept apart: the bind step stores a word address at +0x10, where MapFlagRows.outs is a pointer array; the field types decide the emitted order. */
typedef struct MapFlagBind {
    u8 unmodeled_00[0x10];
    s32 quadAddress[8];
} MapFlagBind;

#define gMapFlagBind (*(MapFlagBind *) gMapFlagTableStorage)

typedef struct MapInitRecord {
    s32 hasX;
    s32 x;
    s32 hasY;
    s32 y;
    s32 hasZ;
    s32 z;
    unsigned short count;
} MapInitRecord;

float D_008E5EB0[48];

/* Sets up the row state of one flag slot from init: the start x/y/z (from init or the slot) and the
 * per-step deltas toward the slot. A zero count copies the start into the slot and the outs at once. */
void mapFlagSetupRow(s32 mapFlagIndex, MapInitRecord *initRecord) {
    f32 stepScale;

    if (initRecord->hasX != 0) {
        D_008E5EB0[mapFlagIndex] = (f32) initRecord->x * 0.01f;
    } else {
        gMapFlagRows.rowA[mapFlagIndex] = gMapFlagRows.slots[mapFlagIndex]->x.f;
    }
    if (initRecord->hasY != 0) {
        gMapFlagRows.rowB[mapFlagIndex] = (f32) initRecord->y * 0.01f;
    } else {
        gMapFlagRows.rowB[mapFlagIndex] = gMapFlagRows.slots[mapFlagIndex]->y.f;
    }
    if (initRecord->hasZ != 0) {
        gMapFlagRows.rowC[mapFlagIndex] = (f32) initRecord->z * 0.01f;
    } else {
        gMapFlagRows.rowC[mapFlagIndex] = gMapFlagRows.slots[mapFlagIndex]->z.f;
    }
    gMapFlagRows.countA[mapFlagIndex] = initRecord->count;
    gMapFlagRows.countB[mapFlagIndex] = 0;
    if (gMapFlagRows.countA[mapFlagIndex] == 0) {
        gMapFlagRows.slots[mapFlagIndex]->x.f = gMapFlagRows.rowA[mapFlagIndex];
        gMapFlagRows.slots[mapFlagIndex]->y.f = gMapFlagRows.rowB[mapFlagIndex];
        gMapFlagRows.slots[mapFlagIndex]->z.f = gMapFlagRows.rowC[mapFlagIndex];
        gMapFlagRows.outs[mapFlagIndex]->x.f =
            gMapFlagRows.slots[mapFlagIndex]->x.f;
        gMapFlagRows.outs[mapFlagIndex]->y.f =
            gMapFlagRows.slots[mapFlagIndex]->y.f;
        gMapFlagRows.outs[mapFlagIndex]->z.f =
            gMapFlagRows.slots[mapFlagIndex]->z.f;
        gMapFlagRows.rowD[mapFlagIndex] = 0.0f;
        gMapFlagRows.rowE[mapFlagIndex] = 0.0f;
        gMapFlagRows.rowF[mapFlagIndex] = 0.0f;
        return;
    } else {
        stepScale = 1.0f / (f32) gMapFlagRows.countA[mapFlagIndex];
        gMapFlagRows.rowD[mapFlagIndex] =
            (gMapFlagRows.rowA[mapFlagIndex] - gMapFlagRows.slots[mapFlagIndex]->x.f) * stepScale;
        gMapFlagRows.rowE[mapFlagIndex] =
            (gMapFlagRows.rowB[mapFlagIndex] - gMapFlagRows.slots[mapFlagIndex]->y.f) * stepScale;
        gMapFlagRows.rowF[mapFlagIndex] =
            (gMapFlagRows.rowC[mapFlagIndex] - gMapFlagRows.slots[mapFlagIndex]->z.f) * stepScale;
        gMapFlagRows.indexBits[mapFlagIndex] |= 4;
    }
}

typedef struct MapFlagPair {
    s32 firstBit;
    s32 secondBit;
} MapFlagPair;

short D_008E5F70[24];

/* Sets the bits of slot mapFlagIndex from flagPair: firstBit selects a bit in D_008E5F70, secondBit sets
 * a bit of the rows' countC halfword. A zero firstBit clears the slot and returns. */
void mapFlagSetBits(s32 mapFlagIndex, MapFlagPair *flagPair) {
    MapFlagRows *rows;

    if (flagPair->firstBit != 0) {
        D_008E5F70[mapFlagIndex] = 1 << (flagPair->firstBit - 1);
        rows = &gMapFlagRows;
    } else {
        rows = &gMapFlagRows;
        rows->countC[mapFlagIndex] = 0;
        gMapFlagTable.indexBits[mapFlagIndex] &= 0xF7;
        return;
    }
    if (flagPair->secondBit != 0) {
        /* kept: a second pointer for the store of the second bit; one shared pointer changes the emitted order. */
        MapFlagRows *secondRows = &gMapFlagRows;

        secondRows->countC[mapFlagIndex] |= 1 << (flagPair->secondBit + 3);
    }
    gMapFlagTable.indexBits[mapFlagIndex] |= 8;
}

s32 mapFlagTestBit0(s32 mapFlagIndex) {
    return gMapFlagTable.indexBits[mapFlagIndex] & 1;
}

s32 mapFlagTestBit1(s32 mapFlagIndex) {
    return gMapFlagTable.indexBits[mapFlagIndex] & 2;
}

s32 mapFlagTestBit2(s32 mapFlagIndex) {
    return gMapFlagTable.indexBits[mapFlagIndex] & 4;
}

s32 mapFlagTestBit3(s32 mapFlagIndex) {
    return gMapFlagTable.indexBits[mapFlagIndex] & 8;
}

void *D_008E5E70[16];

typedef union MapFloat {
    float f;
    s32 i;
} MapFloat;

/* Copies the x, y and z of the flag entry in slot mapFlagIndex into outWords[0..2] as words; zero when the slot is empty. */
void mapFlagEntryWords(s32 mapFlagIndex, MapFloat *outWords) {
    /* kept: a typed local for the slot (no cast) changes the emitted order; the slots are void *. */
    void **entrySlot = &D_008E5E70[mapFlagIndex];

    if (*entrySlot == 0) {
        outWords[0].i = 0;
        outWords[1].i = 0;
        outWords[2].i = 0;
        return;
    }
    outWords[0].f = ((MapSlot *) *entrySlot)->x.f;
    outWords[1].f = ((MapSlot *) *entrySlot)->y.f;
    outWords[2].f = ((MapSlot *) *entrySlot)->z.f;
}


/* Copies the three float rows of slot mapFlagIndex (rows D, E and F) into outWords[0..2]; zero when the slot is empty. */
void mapFlagRowWords(s32 mapFlagIndex, MapFloat *outWords) {
    if (gMapFlagRows.slots[mapFlagIndex] == 0) {
        outWords[0].i = 0;
        outWords[1].i = 0;
        outWords[2].i = 0;
        return;
    }
    outWords[0].f = gMapFlagRows.rowD[mapFlagIndex];
    outWords[1].f = gMapFlagRows.rowE[mapFlagIndex];
    outWords[2].f = gMapFlagRows.rowF[mapFlagIndex];
}

/* One step of flag slot mapFlagIndex (only when bit 2 is set): when the step count reaches countA it
 * snaps the slot to rows A-C and clears the deltas, otherwise it adds the deltas; then it copies the
 * slot position to its out vector and counts the step. */
static inline void mapFlagUpdateSlot(s32 mapFlagIndex) {
    if (mapFlagTestBit2(mapFlagIndex) == 0) {
        return;
    }
    if (gMapFlagRows.countB[mapFlagIndex] >= gMapFlagRows.countA[mapFlagIndex]) {
        gMapFlagTable.indexBits[mapFlagIndex] &= 0xFB;
        gMapFlagRows.slots[mapFlagIndex]->x.f = gMapFlagRows.rowA[mapFlagIndex];
        gMapFlagRows.slots[mapFlagIndex]->y.f = gMapFlagRows.rowB[mapFlagIndex];
        gMapFlagRows.slots[mapFlagIndex]->z.f = gMapFlagRows.rowC[mapFlagIndex];
        gMapFlagRows.rowD[mapFlagIndex] = 0.0f;
        gMapFlagRows.rowE[mapFlagIndex] = 0.0f;
        gMapFlagRows.rowF[mapFlagIndex] = 0.0f;
        if (mapFlagTestBit3(mapFlagIndex) != 0) {
            if ((gMapFlagRows.countC[mapFlagIndex] & 0xF0) != 0) {
                u8 nibble;

                nibble = gMapFlagRows.countC[mapFlagIndex] >> 4;
                gMapFlagRows.countC[mapFlagIndex] = nibble & 0xF;
            }
        }
    } else {
        gMapFlagRows.slots[mapFlagIndex]->x.f += gMapFlagRows.rowD[mapFlagIndex];
        gMapFlagRows.slots[mapFlagIndex]->y.f += gMapFlagRows.rowE[mapFlagIndex];
        gMapFlagRows.slots[mapFlagIndex]->z.f += gMapFlagRows.rowF[mapFlagIndex];
    }
    gMapFlagRows.countB[mapFlagIndex] += 1;
    gMapFlagRows.outs[mapFlagIndex]->x.f = gMapFlagRows.slots[mapFlagIndex]->x.f;
    gMapFlagRows.outs[mapFlagIndex]->y.f = gMapFlagRows.slots[mapFlagIndex]->y.f;
    gMapFlagRows.outs[mapFlagIndex]->z.f = gMapFlagRows.slots[mapFlagIndex]->z.f;
}

/* Steps every flag slot once, indices 0 to 7. */
void mapFlagStepAll(void) {
    s32 mapFlagIndex;

    for (mapFlagIndex = 0; mapFlagIndex < 8; mapFlagIndex += 1) {
        mapFlagUpdateSlot(mapFlagIndex);
    }
}

/* The same body as mapFlagUpdateSlot, as a separate non-inline function. */
void mapFlagStepSlot(s32 mapFlagIndex) {
    if (mapFlagTestBit2(mapFlagIndex) == 0) {
        return;
    }
    if (gMapFlagRows.countB[mapFlagIndex] >= gMapFlagRows.countA[mapFlagIndex]) {
        gMapFlagTable.indexBits[mapFlagIndex] &= 0xFB;
        gMapFlagRows.slots[mapFlagIndex]->x.f = gMapFlagRows.rowA[mapFlagIndex];
        gMapFlagRows.slots[mapFlagIndex]->y.f = gMapFlagRows.rowB[mapFlagIndex];
        gMapFlagRows.slots[mapFlagIndex]->z.f = gMapFlagRows.rowC[mapFlagIndex];
        gMapFlagRows.rowD[mapFlagIndex] = 0.0f;
        gMapFlagRows.rowE[mapFlagIndex] = 0.0f;
        gMapFlagRows.rowF[mapFlagIndex] = 0.0f;
        if (mapFlagTestBit3(mapFlagIndex) != 0) {
            if ((gMapFlagRows.countC[mapFlagIndex] & 0xF0) != 0) {
                u8 nibble;

                nibble = gMapFlagRows.countC[mapFlagIndex] >> 4;
                gMapFlagRows.countC[mapFlagIndex] = nibble & 0xF;
            }
        }
    } else {
        gMapFlagRows.slots[mapFlagIndex]->x.f += gMapFlagRows.rowD[mapFlagIndex];
        gMapFlagRows.slots[mapFlagIndex]->y.f += gMapFlagRows.rowE[mapFlagIndex];
        gMapFlagRows.slots[mapFlagIndex]->z.f += gMapFlagRows.rowF[mapFlagIndex];
    }
    gMapFlagRows.countB[mapFlagIndex] += 1;
    gMapFlagRows.outs[mapFlagIndex]->x.f = gMapFlagRows.slots[mapFlagIndex]->x.f;
    gMapFlagRows.outs[mapFlagIndex]->y.f = gMapFlagRows.slots[mapFlagIndex]->y.f;
    gMapFlagRows.outs[mapFlagIndex]->z.f = gMapFlagRows.slots[mapFlagIndex]->z.f;
}

typedef struct MapFlagQuad {
    s32 word[4];
} MapFlagQuad;

typedef struct MapFlagSource {
    u8 unmodeled_00[0x30];
    MapFlagQuad quad;
} MapFlagSource;

typedef struct MapFlagOwner {
    u8 unmodeled_00[36];
    MapSlot *entry;
    u8 unmodeled_28[344 - 40];
    MapFlagSource *source;
} MapFlagOwner;

typedef struct MapFlagEntryQuad {
    u8 unmodeled_00[0x20];
    MapFlagQuad quad;
} MapFlagEntryQuad;

void mapSetKeepOffMoved(s32 mapFlagIndex, void *source);

/* Binds slot mapFlagIndex to the owner's entry: copies the source quad into the entry, stores the links,
 * then derives the three float rows from the entry position. */
void mapFlagBindSlot(s32 flagValue, s32 mapFlagIndex, MapFlagOwner *owner) {
    MapFlagSource *ownerSource = owner->source;
    MapSlot *slotEntry;
    s32 slotIndex = mapFlagIndex - 1;
    /* kept: the 16-byte source quad is copied to +0x20 of the entry as one block, not through its x, y, z fields. */
    ((MapFlagEntryQuad *) owner->entry)->quad = ownerSource->quad;
    gMapFlagRows.slots[slotIndex] = owner->entry;
    gMapFlagTable.unk_50[slotIndex] = flagValue;
    gMapFlagBind.quadAddress[slotIndex] = (s32) &ownerSource->quad;
    mapSetKeepOffMoved(mapFlagIndex, &ownerSource->quad);
    slotEntry = gMapFlagRows.slots[slotIndex];
    gMapFlagRows.rowD[slotIndex] = 0.0f;
    gMapFlagRows.rowE[slotIndex] = 0.0f;
    gMapFlagRows.rowF[slotIndex] = 0.0f;
    gMapFlagRows.rowA[slotIndex] = slotEntry->x.f;
    gMapFlagRows.rowB[slotIndex] = slotEntry->y.f;
    gMapFlagRows.rowC[slotIndex] = slotEntry->z.f;
}

/* Returns the first index whose unk_50 word equals flagValue, or -1. */
s32 mapFlagFindValue(s32 searchValue) {
    s32 matchIndex;
    for (matchIndex = 0; matchIndex < 8; matchIndex++) {
        if (gMapFlagTable.unk_50[matchIndex] == searchValue) {
            return matchIndex;
        }
    }
    return -1;
}

/* Squared distance from point to the segment segmentStart-segmentEnd on the x/z plane; the nearest point
 * goes to nearestPoint (w = 0 on the segment, 1 past segmentEnd, 2 past segmentStart). */
float mapSegmentDistanceSq(Vector4 *segmentStart, Vector4 *segmentEnd, Vector4 *point, Vector4 *nearestPoint) {
    float segmentZ = segmentEnd->z - segmentStart->z;
    float segmentX = segmentEnd->x - segmentStart->x;
    float negSegmentZ = -segmentZ;
    float offsetZ = (segmentStart->z - point->z) - segmentX;
    float offsetX = (segmentStart->x - point->x) - negSegmentZ;
    float denominator = segmentX * segmentX - segmentZ * negSegmentZ;
    float numerator = negSegmentZ * offsetZ - segmentX * offsetX;
    float segmentT = numerator / denominator;
    /* kept: one temporary per branch; a shared temporary changes the emitted order. */
    float onSegmentSq;
    float beyondEndSq;
    float beyondStartSq;

    if (0.0f <= segmentT && segmentT <= 1.0f) {
        nearestPoint->x = point->x - (segmentStart->x + segmentX * segmentT);
        onSegmentSq = nearestPoint->x * nearestPoint->x;
        nearestPoint->z = point->z - (segmentStart->z + segmentZ * segmentT);
        nearestPoint->w = 0.0f;
        return onSegmentSq + nearestPoint->z * nearestPoint->z;
    }
    if (0.0f < segmentT) {
        nearestPoint->x = point->x - segmentEnd->x;
        beyondEndSq = nearestPoint->x * nearestPoint->x;
        nearestPoint->z = point->z - segmentEnd->z;
        nearestPoint->w = 1.0f;
        return beyondEndSq + nearestPoint->z * nearestPoint->z;
    }
    nearestPoint->x = point->x - segmentStart->x;
    beyondStartSq = nearestPoint->x * nearestPoint->x;
    nearestPoint->z = point->z - segmentStart->z;
    nearestPoint->w = 2.0f;
    return beyondStartSq + nearestPoint->z * nearestPoint->z;
}

/* Normalises the x/z of direction in place and moves out along it by targetDistance minus the length
 * (distanceSq is the squared length) plus 0.0001. */
void mapPointStepOut(Vector4 *direction, Vector4 *position, f32 distanceSq, f32 targetDistance) {
    /* kept: the pre-set of distance keeps the mov.s before the sqrt. */
    float distance = distanceSq;
    float inverse;

    distance = __builtin_sqrtf(distance);
    inverse = 1.0f / distance;
    direction->x = direction->x * inverse;
    direction->z = direction->z * inverse;
    distance = targetDistance - distance + 0.0001f;
    position->x += direction->x * distance;
    position->z += direction->z * distance;
}

typedef struct MapPose {
    u8 unmodeled_00[0x10];
    f32 radius;
    u8 unmodeled_14[0xC];
    Vector4 center;
} MapPose;

void xglMatrixStackUnit(void);
void xglMatrixStackTrans(const Vector4 *vector);
void xglMatrixStackRotY(f32 angle);
void xglMatrixStackMulVector(Vector4 *result, Vector4 *vector);
void mapPointStepOut(Vector4 *direction, Vector4 *position, f32 distanceSq, f32 targetDistance);

/* Sets the four components of vector. */
static __inline__ void SetMapVec4(Vector4 *vector, f32 x, f32 y, f32 z, f32 w) {
    vector->x = x;
    vector->y = y;
    vector->z = z;
    vector->w = w;
}

/* out = first + second on x, y, z, w, one VU0 add (vf1 + vf2) stored through out. */
static __inline__ void AddToOut(Vector4 *out, Vector4 *first, Vector4 *second) {
    __asm__ __volatile__("lqc2 vf1, 0(%5)\n"
                         "lqc2 vf2, 0(%6)\n"
                         "vadd.xyz vf1, vf1, vf2\n"
                         "sqc2 vf1, 0(%4)\n"
                         : "=m"(out->x), "=m"(out->y), "=m"(out->z), "=m"(out->w)
                         : "r"(out), "r"(first), "r"(second)
                         : "memory");
}

/* Pushes the pose's box corners out of the edges of flag slot mapFlagIndex: for each edge whose mask bit is
 * clear (every edge when the slot's bit 2 is set), a nearer-than-radius edge point moves the displacement;
 * outVec = displacement + addend. */
void func_002A5D40(s32 mapFlagIndex, Vector4 *outVec, Vector4 *addend, MapPose *pose) {
    MapSlot *flagSlot;
    s16 edgeMask;
    s32 checkAllEdges;
    f32 radiusSq;
    f32 edgeDistSq;
    DoublewordAlignedVector4 nearestOffset;
    Vector4 cornerA;
    Vector4 cornerB;
    Vector4 cornerC;
    Vector4 cornerD;
    Vector4 displacement;
    f32 zeroValue = 0.0f;

    flagSlot = gMapFlagRows.slots[mapFlagIndex];
    edgeMask = (s16) gMapFlagRows.countC[mapFlagIndex];
    radiusSq = pose->radius * pose->radius;
    checkAllEdges = mapFlagTestBit2(mapFlagIndex);
    displacement.z = zeroValue;
    displacement.x = zeroValue;
    xglMatrixStackUnit();
    xglMatrixStackTrans((Vector4 *) &flagSlot->x);
    xglMatrixStackRotY(flagSlot->angle);
    nearestOffset = flagSlot->corner;
    nearestOffset.x *= 0.5f;
    nearestOffset.z *= 0.5f;
    cornerA.x = nearestOffset.x;
    cornerA.y = zeroValue;
    cornerA.z = nearestOffset.z;
    cornerA.w = 1.0f;
    xglMatrixStackMulVector(&cornerA, &cornerA);
    SetMapVec4(&cornerB, -nearestOffset.x, zeroValue, nearestOffset.z, 1.0f);
    xglMatrixStackMulVector(&cornerB, &cornerB);
    SetMapVec4(&cornerC, nearestOffset.x, zeroValue, -nearestOffset.z, 1.0f);
    xglMatrixStackMulVector(&cornerC, &cornerC);
    SetMapVec4(&cornerD, -nearestOffset.x, zeroValue, -nearestOffset.z, 1.0f);
    xglMatrixStackMulVector(&cornerD, &cornerD);
    if ((edgeMask & 1) == 0 || checkAllEdges != 0) {
        edgeDistSq = mapSegmentDistanceSq(&cornerA, &cornerB, &pose->center, &nearestOffset);
        if (edgeDistSq < radiusSq) {
            mapPointStepOut(&nearestOffset, &displacement, edgeDistSq, pose->radius);
        }
    }
    if ((edgeMask & 2) == 0 || checkAllEdges != 0) {
        edgeDistSq = mapSegmentDistanceSq(&cornerB, &cornerD, &pose->center, &nearestOffset);
        if (edgeDistSq < radiusSq) {
            mapPointStepOut(&nearestOffset, &displacement, edgeDistSq, pose->radius);
        }
    }
    if ((edgeMask & 4) == 0 || checkAllEdges != 0) {
        edgeDistSq = mapSegmentDistanceSq(&cornerC, &cornerD, &pose->center, &nearestOffset);
        if (edgeDistSq < radiusSq) {
            mapPointStepOut(&nearestOffset, &displacement, edgeDistSq, pose->radius);
        }
    }
    if ((edgeMask & 8) == 0 || checkAllEdges != 0) {
        edgeDistSq = mapSegmentDistanceSq(&cornerA, &cornerC, &pose->center, &nearestOffset);
        if (edgeDistSq < radiusSq) {
            mapPointStepOut(&nearestOffset, &displacement, edgeDistSq, pose->radius);
        }
    }
    AddToOut(outVec, &displacement, addend);
}

/* .bss, autobss: the uninitialized data of this file, in address order. */
unsigned char gMapFlagTableStorage[48];
