#include "common.h"
#include "shared.h"
#include "vu0_macro.h"
#include "main/undulate.h"
/* One value of the scratchpad block at 0x70000000 (the effect work area). */
#define SPAD(type, offset) (*(type *) (0x70000000 + (offset)))

typedef float f32;

typedef short s16;

typedef int s32;

typedef unsigned char u8;

typedef long long s64;

static f32 gPointScratchX;
static f32 gPointScratchY;

/* One 0x10-byte track key: the position sits at +0x04. */
typedef struct TrackKey {
    s32 unk_00;
    f32 position;
    u8 unk_08[0x8];
} TrackKey;

/* Object that a track actor points to at +0x30 (the owner). */
typedef struct TrackOwner {
    u8 unk_00[0x14];
    f32 radius;             /* +0x14 */
    u8 unk_18[0x24 - 0x18];
    f32 center;             /* +0x24 */
    u8 unk_28[0x6A0 - 0x28];
    s32 ownerValue;         /* +0x6A0 */
    u8 unk_6A4[0x6CC - 0x6A4];
    f32 boundRadius;        /* +0x6CC */
} TrackOwner;

/* Track actor. */
typedef struct TrackActor {
    u8 unk_00[0xC];
    f32 radiusCopy;         /* +0x0C */
    u8 unk_10[0x1C - 0x10];
    f32 radiusSquared;      /* +0x1C */
    s32 syncedValue;        /* +0x20 */
    s32 id;                 /* +0x24 */
    u8 unk_28[0x2C - 0x28];
    s32 actorFlags;         /* +0x2C */
    TrackOwner *owner;      /* +0x30 */
    u8 unk_34[0x4C - 0x34];
    TrackKey *track;        /* +0x4C: TrackKey array */
    u8 unk_50[0x6A - 0x50];
    s16 cursorA;            /* +0x6A */
    s16 keyCount;           /* +0x6C */
    s16 cursorB;            /* +0x6E */
    s16 startKey;           /* +0x70 */
    s16 endKey;             /* +0x72 */
    s16 waitTicks;          /* +0x74 */
    u8 unk_76[0x78 - 0x76];
    s32 stateFlags;         /* +0x78 */
    u8 unk_7C[0x80 - 0x7C];
    s32 trackFlags;         /* +0x80 */
    s16 currentKey;         /* +0x84 */
    s16 trackIndex;         /* +0x86 */
} TrackActor;

/* Record of 0xB0 bytes in the table at gPointSegmentTable. */
typedef struct PointSegment {
    Vector4 pendingVector; /* +0x00: copied in when the pending bit 0x400 is set */
    u8 unk_10[0x20 - 0x10];
    Vector4 anchor; /* +0x20 */
    u8 unk_30[0x38 - 0x30];
    s32 valueA;         /* +0x38 */
    s32 valueB;         /* +0x3C */
    s32 fromPoint;      /* +0x40 */
    s32 toPoint;        /* +0x44 */
    s32 pendingToPoint; /* +0x48 */
    s32 linkedSegment;  /* +0x4C */
    s32 anchorA;        /* +0x50 */
    s32 anchorB;        /* +0x54 */
    s32 anchorC;        /* +0x58 */
    u8 unk_5C[0x68 - 0x5C];
    s16 limit;       /* +0x68 */
    s16 cursorA;     /* +0x6A */
    s16 indexOffset; /* +0x6C */
    s16 cursorB;     /* +0x6E */
    s16 startKey;    /* +0x70 */
    s16 endKey;      /* +0x72 */
    s16 waitTicks;   /* +0x74 */
    s16 cursorF;     /* +0x76 */
    s32 cursorWord;  /* +0x78 */
    f32 scale;       /* +0x7C */
    s32 segmentBits; /* +0x80: read as a 64-bit word by the length and scale paths */
    s16 cursorG;     /* +0x84 */
    s16 trackIndex;  /* +0x86 */
    u8 unk_88[0x90 - 0x88];
    u8 subRecord[0x14]; /* +0x90 */
    s32 subRecordWord;  /* +0xA4 */
    u8 unk_A8[0x08];
} PointSegment;

/* 0x40-byte entry in the table at gStreamChannelTable. */
typedef struct ChannelEntry {
    u8 unk_00[0x2C];
    s32 active;             /* +0x2C */
    u8 unk_30[0x10];
} ChannelEntry;

void pointScratchSet(f32 x, f32 y) {
    gPointScratchX = x;
    gPointScratchY = y;
}

extern void xglVectorScaleAddXYZ(Vector4 *destination, const Vector4 *source, float scale, const Vector4 *addend);

/*
 * Returns 1 when the probe segment (probeStart-probeEnd) crosses the edge
 * (edgeStart-edgeEnd) in the XZ plane, the edge crossing lies inside the
 * scratch window [gPointScratchX, gPointScratchY] and the crossing is on the probe.
 */
s32 probeCrossesEdgeXZ(Vector4 *probeStart, Vector4 *probeEnd, Vector4 *edgeStart, Vector4 *edgeEnd) {
    Vector4 probeDir;
    Vector4 edgeDir;
    Vector4 crossing;
    f32 denominator;
    f32 edgeFraction;
    f32 probeFraction;
    double absProbeX;
    double absProbeZ;

    probeDir.x = probeEnd->x - probeStart->x;
    probeDir.z = probeEnd->z - probeStart->z;
    edgeDir.x = edgeEnd->x - edgeStart->x;
    edgeDir.z = edgeEnd->z - edgeStart->z;
    denominator = edgeDir.x * probeDir.z - edgeDir.z * probeDir.x;
    if (denominator == 0.0f) {
        return 0;
    }
    edgeFraction = (probeDir.x * (edgeStart->z - probeStart->z) - probeDir.z * (edgeStart->x - probeStart->x)) / denominator;
    if (!(gPointScratchX <= edgeFraction) || !(edgeFraction <= gPointScratchY)) {
        return 0;
    }

    xglVectorScaleAddXYZ(&crossing, &edgeDir, edgeFraction, edgeStart);

    absProbeX = probeDir.x;
    if (absProbeX < 0.0) {
        absProbeX = 0.0 - absProbeX;
    }
    absProbeZ = probeDir.z;
    if (absProbeZ < 0.0) {
        absProbeZ = 0.0 - absProbeZ;
    }
    if (absProbeX > absProbeZ) {
        probeFraction = (crossing.x - probeStart->x) / probeDir.x;
    } else {
        probeFraction = (crossing.z - probeStart->z) / probeDir.z;
    }
    if (0.0f <= probeFraction && probeFraction <= 1.0f) {
        return 1;
    }
    return 0;
}

/*
 * Squared XZ distance from point to the segment start-end. The closest point
 * offset (point minus closest point) is written to offset.
 */
f32 segmentPointDistanceSquaredXZ(Vector4 *segmentStart, Vector4 *segmentEnd, Vector4 *point, Vector4 *closestOffset) {
    Vector4 segment;
    Vector4 perpendicular;
    f32 segmentT;
    f32 deltaX;
    f32 deltaZ;
    f32 squaredDeltaX;

    segment.x = segmentEnd->x - segmentStart->x;
    segment.z = segmentEnd->z - segmentStart->z;
    perpendicular.x = -segment.z;
    perpendicular.z = segment.x;
    segmentT = (perpendicular.x * ((segmentStart->z - point->z) - segment.x * 0.5f) -
         segment.x * ((segmentStart->x - point->x) - perpendicular.x * 0.5f)) /
        (segment.x * segment.x - segment.z * perpendicular.x);
    if (0.0f <= segmentT && segmentT <= 1.0f) {
        closestOffset->x = point->x - (segmentStart->x + segment.x * segmentT);
        closestOffset->z = point->z - (segmentStart->z + segment.z * segmentT);
        return closestOffset->x * closestOffset->x + closestOffset->z * closestOffset->z;
    }
    if (segmentT > 0.0f) {
        deltaX = point->x - segmentEnd->x;
        closestOffset->x = deltaX;
        squaredDeltaX = deltaX * deltaX;
        deltaZ = point->z - segmentEnd->z;
    } else {
        deltaX = point->x - segmentStart->x;
        closestOffset->x = deltaX;
        squaredDeltaX = deltaX * deltaX;
        deltaZ = point->z - segmentStart->z;
    }
    closestOffset->z = deltaZ;
    return squaredDeltaX + deltaZ * deltaZ;
}

typedef struct EdgeRecord {
    u8 unk_00[2];
    s16 tags[3]; /* +2: -1 when the edge is unused */
    u16 pointA;  /* +8 */
    u16 pointB;  /* +10 */
    u16 pointC;  /* +12 */
    u8 unk_0E[2];
} EdgeRecord;

/* kept apart: +0x38 recordA, +0x40 fromPoint and the +0x6C..+0x72 index fields name other types or offsets than TrackActor */
typedef struct SegmentDesc {
    u8 unk_00[0x38];
    EdgeRecord *recordA; /* +0x38 */
    EdgeRecord *recordB; /* +0x3C */
    Vector4 *fromPoint;  /* +0x40 */
    Vector4 *toPoint;    /* +0x44 */
    u8 unk_48[4];
    Vector4 *points; /* +0x4C */
    s16 *indices;    /* +0x50 */
    u8 unk_54[0x60 - 0x54];
    f32 scale; /* +0x60 */
    u8 unk_64[0x6C - 0x64];
    s16 maxNodes; /* +0x6C */
    u8 unk_6E[2];
    s16 index;  /* +0x70 */
    s16 index2; /* +0x72 */
} SegmentDesc;

void xglVectorScaleXYZ(Vector4 *destination, const Vector4 *source, f32 scale);
s32 gSysHandle[9];

typedef struct ScratchWork {
    s16 *listA;          /* +0x00 */
    s16 *listB;          /* +0x04 */
    s16 *parentsInit;    /* +0x08 */
    s16 *countsInit;     /* +0x0C */
    u8 *visitedInit;     /* +0x10 */
    Vector4 *pathInit;   /* +0x14 */
    s32 visitedSize;     /* +0x18 */
    s16 mask;            /* +0x1C */
    s16 generation;      /* +0x1E */
    s16 *counts;         /* +0x20 */
    EdgeRecord *records; /* +0x24 */
    Vector4 *points;     /* +0x28 */
    Vector4 *probeStart; /* +0x2C */
    Vector4 *probeEnd;   /* +0x30 */
    u8 *visited;         /* +0x34 */
    s16 *lists[2];       /* +0x38 */
    s16 *parents;        /* +0x40 */
} ScratchWork;

typedef struct ScratchBody {
    u8 unk_00[48];
    s16 *lists[2];
} ScratchBody;

typedef union {
    Vector4 v;
    s32 words[4];
} Vector4Words;

Vector4 *MMathNormalizeVector2(Vector4 *outVector, const Vector4 *inputVector);
s32 probeSegmentBlocked();
void *memset(void *, int, unsigned int);

/*
 * Breadth-first walk over the segment's edge records in the scratchpad work
 * area. flags selects the start and end points (and whether the probe is
 * nudged sideways for a second pass). Each boundary edge is tested against the
 * probe with probeCrossesEdgeXZ; returns 1 on the first crossing, 0 when the walk ends.
 */
/* kept: the track actor record is the same block read as its SegmentDesc view; every caller passes (SegmentDesc *) actor. */
s32 probeSegmentBlocked(SegmentDesc *segmentDesc, u32 probeFlags) {
    Vector4Words direction;
    Vector4Words probeEnd;
    Vector4Words probeStart;
    s32 *sysWords;
    EdgeRecord *records;
    s32 pass;
    s16 targetNode;
    s16 startNode;
    s32 passCount;
    s32 pointIndex;
    s32 endIndex;
    s32 listRead;
    s32 listWrite;
    s32 found;
    s32 j;
    s16 *readCursor;
    EdgeRecord *record;
    s16 *counts;
    ScratchBody *listView;
    ScratchWork *scratch;

    scratch = &SPAD(ScratchWork, 0x0);
    sysWords = (s32 *) gSysHandle[0];
    records = (EdgeRecord *) (sysWords + 4);
    scratch->records = records;
    scratch->points = (Vector4 *) sysWords[1];
    scratch->lists[0] = scratch->listA;
    scratch->lists[1] = scratch->listB;
    scratch->counts = scratch->countsInit;
    scratch->visited = scratch->visitedInit;

    if (probeFlags & 0x1000000) {
        scratch->probeStart = segmentDesc->points + segmentDesc->index;
        startNode = segmentDesc->recordA - records;
        targetNode = segmentDesc->indices[segmentDesc->index];
        scratch->probeEnd = segmentDesc->fromPoint;
    } else if (probeFlags & 0x2000000) {
        scratch->probeStart = segmentDesc->points + segmentDesc->index2;
        startNode = segmentDesc->recordB - records;
        targetNode = segmentDesc->indices[segmentDesc->index2];
        scratch->probeEnd = segmentDesc->toPoint;
    } else if (probeFlags & 0x4000000) {
        pointIndex = probeFlags & 0x7BFFFFFF;
        scratch->probeStart = segmentDesc->points + pointIndex;
        startNode = segmentDesc->recordA - records;
        targetNode = segmentDesc->indices[pointIndex];
        scratch->probeEnd = segmentDesc->fromPoint;
    } else if (probeFlags & 0x8000000) {
        pointIndex = probeFlags & 0x77FFFFFF;
        scratch->probeStart = segmentDesc->points + pointIndex;
        startNode = segmentDesc->recordB - records;
        targetNode = segmentDesc->indices[pointIndex];
        scratch->probeEnd = segmentDesc->toPoint;
    } else if (probeFlags & 0x10000000) {
        endIndex = probeFlags & 0x6FFFFFFF;
        scratch->probeStart = segmentDesc->points + segmentDesc->index;
        startNode = segmentDesc->indices[endIndex];
        endIndex <<= 4;
        scratch->probeEnd = (Vector4 *) ((u8 *) segmentDesc->points + endIndex);
        targetNode = segmentDesc->indices[segmentDesc->index];
    } else if (probeFlags & 0x20000000) {
        scratch->probeStart = segmentDesc->toPoint;
        startNode = segmentDesc->recordB - records;
        targetNode = segmentDesc->recordA - records;
        scratch->probeEnd = segmentDesc->fromPoint;
    } else {
        scratch->probeStart = segmentDesc->fromPoint;
        startNode = segmentDesc->recordA - records;
        targetNode = segmentDesc->recordB - records;
        scratch->probeEnd = segmentDesc->toPoint;
    }

    passCount = 1;
    if ((s32) probeFlags >= 0) {
        passCount = 2;
        direction.v.x = -(scratch->probeEnd->z - scratch->probeStart->z);
        direction.v.z = scratch->probeEnd->x - scratch->probeStart->x;
        direction.v.y = 0.0f;
        MMathNormalizeVector2(&direction.v, &direction.v);
        xglVectorScaleXYZ(&direction.v, &direction.v, segmentDesc->scale);
    }

    for (pass = 0; pass < passCount; pass++) {
        if (scratch->generation < 8) {
            scratch->mask = 1 << scratch->generation;
            scratch->generation++;
        } else {
            scratch->mask = 1;
            scratch->generation = 1;
            memset(scratch->visitedInit, 0, scratch->visitedSize);
        }

        if ((s32) probeFlags < 0) {
            Vector4 *endPoint = scratch->probeEnd;
            Vector4 *startPoint = scratch->probeStart;

            probeEnd.v = *endPoint;
            probeStart.v = *startPoint;
        } else if (pass != 0) {
            probeEnd.v.x = scratch->probeEnd->x + direction.v.x;
            probeEnd.v.y = scratch->probeEnd->y;
            probeEnd.v.z = scratch->probeEnd->z + direction.v.z;
            probeStart.v.x = scratch->probeStart->x + direction.v.x;
            probeStart.v.y = scratch->probeStart->y;
            probeStart.v.z = scratch->probeStart->z + direction.v.z;
        } else {
            probeEnd.v.x = scratch->probeEnd->x - direction.v.x;
            probeEnd.v.y = scratch->probeEnd->y;
            probeEnd.v.z = scratch->probeEnd->z - direction.v.z;
            probeStart.v.x = scratch->probeStart->x - direction.v.x;
            probeStart.v.y = scratch->probeStart->y;
            probeStart.v.z = scratch->probeStart->z - direction.v.z;
        }

        listView = (ScratchBody *) scratch;
        counts = SPAD(s16 *, 32);
        counts[0] = 1;
        listRead = 0;
        listWrite = 1;
        SPAD(s16 *, 56)[0] = (s16) startNode;
        listView = (ScratchBody *) ((u8 *) listView + 8);
        for (;;) {
            s16 *writeList;
            s16 *readCount = &counts[listRead];
            s16 *writeCount = &counts[listWrite];

            *writeCount = 0;
            found = 0;
            readCursor = listView->lists[listRead];
            writeList = listView->lists[listWrite];
            for (j = 0; j < *readCount; j++) {
                /* kept: the scratchpad is read through SPAD() derefs here; ScratchWork
                 * member access puts these loads in other alias sets and breaks the match. */
                record = &SPAD(EdgeRecord *, 36)[*readCursor];
                if (record->tags[0] == -1) {
                    if (probeCrossesEdgeXZ(&probeStart.v, &probeEnd.v, &SPAD(Vector4 *, 40)[record->pointA],
                                      &SPAD(Vector4 *, 40)[record->pointB])) {
                        return 1;
                    }
                } else if (!(SPAD(u8 *, 52)[record->tags[0]] & SPAD(s16, 28))) {
                    writeList[(*writeCount)++] = record->tags[0];
                    SPAD(u8 *, 52)[record->tags[0]] = (u8) SPAD(s16, 28);
                }
                if (record->tags[1] == -1) {
                    if (probeCrossesEdgeXZ(&probeStart.v, &probeEnd.v, &SPAD(Vector4 *, 40)[record->pointB],
                                      &SPAD(Vector4 *, 40)[record->pointC])) {
                        return 1;
                    }
                } else if (!(SPAD(u8 *, 52)[record->tags[1]] & SPAD(s16, 28))) {
                    writeList[(*writeCount)++] = record->tags[1];
                    SPAD(u8 *, 52)[record->tags[1]] = (u8) SPAD(s16, 28);
                }
                if (record->tags[2] == -1) {
                    if (probeCrossesEdgeXZ(&probeStart.v, &probeEnd.v, &SPAD(Vector4 *, 40)[record->pointC],
                                      &SPAD(Vector4 *, 40)[record->pointA])) {
                        return 1;
                    }
                } else if (!(SPAD(u8 *, 52)[record->tags[2]] & SPAD(s16, 28))) {
                    writeList[(*writeCount)++] = record->tags[2];
                    SPAD(u8 *, 52)[record->tags[2]] = (u8) SPAD(s16, 28);
                }
                if (*readCursor == targetNode) {
                    found = 1;
                }
                readCursor++;
            }
            if (found || *writeCount == 0) {
                break;
            }
            listWrite = listRead;
            listRead++;
            listRead &= 1;
            counts = SPAD(s16 *, 32);
        }
    }
    return 0;
}

typedef struct ProbeTriangle {
    s16 unk_00;
    s16 neighbor[3]; /* +0x02: -1 when the edge borders nothing */
    u16 vertex[3];   /* +0x08 */
    u8 unk_0E[2];
} ProbeTriangle;

typedef struct SysBlock {
    u8 unk_00[4];
    Vector4 *vertices; /* +0x04 */
    u8 unk_08[0x10 - 0x08];
    ProbeTriangle triangles[1]; /* +0x10 */
} SysBlock;

typedef union ProbePoint {
    void *pointer;
    s32 word;
} ProbePoint;

typedef struct ProbeWork {
    s16 *seedList0; /* +0x00 */
    s16 *seedList1; /* +0x04 */
    u8 unk_08[4];
    s16 *seedCounts; /* +0x0C */
    u8 *seedVisited; /* +0x10 */
    u8 unk_14[4];
    s32 visitedSize;          /* +0x18 */
    s16 mask;                 /* +0x1C */
    s16 generation;           /* +0x1E */
    s16 *counts;              /* +0x20 */
    ProbeTriangle *triangles; /* +0x24 */
    TrackKey *vertices;       /* +0x28 */
    ProbePoint probe;         /* +0x2C */
    Vector4 *origin;          /* +0x30 */
    u8 *visited;              /* +0x34 */
    s16 *frontier[2];         /* +0x38 */
} ProbeWork;

/* kept apart: +0x70 is cursorIndex here and startKey in TrackActor (both s16) */
typedef struct TrackActorFloodProbe {
    u8 unk_00[0xC];
    f32 radiusCopy; /* +0x0C */
    u8 unk_10[0x1C - 0x10];
    f32 radiusSquared; /* +0x1C */
    s32 syncedValue;   /* +0x20 */
    s32 id;            /* +0x24 */
    u8 unk_28[0x2C - 0x28];
    s32 actorFlags;    /* +0x2C */
    TrackOwner *owner; /* +0x30 */
    u8 unk_34[0x38 - 0x34];
    ProbeTriangle *triangle; /* +0x38 */
    u8 unk_3C[0x4C - 0x3C];
    TrackKey *track; /* +0x4C: TrackKey array */
    u8 unk_50[0x54 - 0x50];
    Vector4 *position; /* +0x54 */
    s16 *goalIndex;    /* +0x58 */
    f32 reachSquared;  /* +0x5C */
    u8 unk_60[0x6A - 0x60];
    s16 cursorA; /* +0x6A */
    u8 unk_6C[0x6E - 0x6C];
    s16 cursorB;     /* +0x6E */
    s16 cursorIndex; /* +0x70 */
    u8 unk_72[0x86 - 0x72];
    s16 trackIndex; /* +0x86 */
} TrackActorFloodProbe;

/*
 * Flood fill over the probe triangles, starting at actor->triangle and looking
 * for goalIndex. Returns 1.0f when a boundary edge lies within actor->reachSquared
 * of the probe (segmentPointDistanceSquaredXZ), 0.0f when the fill ends first.
 */
f32 func_00276398(TrackActorFloodProbe *actor) {
    s32 currentSlot;
    s32 nextSlot;
    s32 found;
    s32 processed;
    s32 goalTriangle;
    s16 oldGeneration;
    s16 *currentFrontier;
    s16 *nextFrontier;
    s16 *currentFrontierCount;
    s16 *nextFrontierCount;
    ProbeTriangle *triangle;
    Vector4 closestPoint;
    SysBlock *sysBlock;
    ProbeWork *scratch;

    scratch = &SPAD(ProbeWork, 0x0);
    sysBlock = (SysBlock *) gSysHandle[0];
    oldGeneration = scratch->generation;
    /* kept: the scratch vertex block is the TrackKey view the probe walk reads */
    scratch->vertices = (TrackKey *) sysBlock->vertices;
    scratch->probe.pointer = actor->track + actor->cursorIndex;
    scratch->triangles = sysBlock->triangles;
    scratch->frontier[0] = scratch->seedList0;
    scratch->frontier[1] = scratch->seedList1;
    scratch->counts = scratch->seedCounts;
    scratch->origin = actor->position;
    scratch->visited = scratch->seedVisited;
    if (oldGeneration < 8) {
        scratch->generation = scratch->generation + 1;
        scratch->mask = 1 << oldGeneration;
    } else {
        scratch->mask = 1;
        scratch->generation = 1;
        memset(scratch->seedVisited, 0, scratch->visitedSize);
    }
    goalTriangle = *actor->goalIndex;
    scratch->counts[0] = 1;
    scratch->frontier[0][0] = (u32) ((u8 *) actor->triangle - (u8 *) scratch->triangles) >> 4;
    currentSlot = 0;
    nextSlot = 1;
    for (;; currentSlot &= 1) {
        currentFrontierCount = &scratch->counts[currentSlot];
        nextFrontierCount = &scratch->counts[nextSlot];
        *nextFrontierCount = 0;
        processed = 0;
        found = 0;
        currentFrontier = scratch->frontier[currentSlot];
        nextFrontier = scratch->frontier[nextSlot];
        if (*currentFrontierCount > 0) {
            do {
                triangle = &scratch->triangles[*currentFrontier];
                if (triangle->neighbor[0] == -1) {
                    if (segmentPointDistanceSquaredXZ(scratch->probe.pointer, scratch->origin, (Vector4 *) &scratch->vertices[triangle->vertex[0]],
                                      &closestPoint) < actor->reachSquared) {
                        return 1.0f;
                    }
                    if (segmentPointDistanceSquaredXZ(scratch->probe.pointer, scratch->origin, (Vector4 *) &scratch->vertices[triangle->vertex[1]],
                                      &closestPoint) < actor->reachSquared) {
                        return 1.0f;
                    }
                    if (segmentPointDistanceSquaredXZ((Vector4 *) &scratch->vertices[triangle->vertex[0]],
                                      (Vector4 *) &scratch->vertices[triangle->vertex[1]], scratch->origin,
                                      &closestPoint) < actor->reachSquared) {
                        return 1.0f;
                    }
                } else if (!(scratch->visited[triangle->neighbor[0]] & scratch->mask)) {
                    nextFrontier[(*nextFrontierCount)++] = triangle->neighbor[0];
                    scratch->visited[triangle->neighbor[0]] = (u8) scratch->mask;
                }
                if (triangle->neighbor[1] == -1) {
                    if (segmentPointDistanceSquaredXZ(scratch->probe.pointer, scratch->origin, (Vector4 *) &scratch->vertices[triangle->vertex[1]],
                                      &closestPoint) < actor->reachSquared) {
                        return 1.0f;
                    }
                    if (segmentPointDistanceSquaredXZ(scratch->probe.pointer, scratch->origin, (Vector4 *) &scratch->vertices[triangle->vertex[2]],
                                      &closestPoint) < actor->reachSquared) {
                        return 1.0f;
                    }
                    if (segmentPointDistanceSquaredXZ((Vector4 *) &scratch->vertices[triangle->vertex[2]],
                                      (Vector4 *) &scratch->vertices[triangle->vertex[2]], scratch->origin,
                                      &closestPoint) < actor->reachSquared) {
                        return 1.0f;
                    }
                } else if (!(scratch->visited[triangle->neighbor[1]] & scratch->mask)) {
                    nextFrontier[(*nextFrontierCount)++] = triangle->neighbor[1];
                    scratch->visited[triangle->neighbor[1]] = (u8) scratch->mask;
                }
                if (triangle->neighbor[2] == -1) {
                    if (segmentPointDistanceSquaredXZ(scratch->probe.pointer, scratch->origin, (Vector4 *) &scratch->vertices[triangle->vertex[0]],
                                      &closestPoint) < actor->reachSquared) {
                        return 1.0f;
                    }
                    if (segmentPointDistanceSquaredXZ(scratch->probe.pointer, scratch->origin, (Vector4 *) &scratch->vertices[triangle->vertex[2]],
                                      &closestPoint) < actor->reachSquared) {
                        return 1.0f;
                    }
                    if (segmentPointDistanceSquaredXZ((Vector4 *) &scratch->vertices[triangle->vertex[0]],
                                      (Vector4 *) &scratch->vertices[triangle->vertex[2]], scratch->origin,
                                      &closestPoint) < actor->reachSquared) {
                        return 1.0f;
                    }
                } else if (!(scratch->visited[triangle->neighbor[2]] & scratch->mask)) {
                    nextFrontier[(*nextFrontierCount)++] = triangle->neighbor[2];
                    scratch->visited[triangle->neighbor[2]] = (u8) scratch->mask;
                }
                processed++;
                if (*currentFrontier++ == goalTriangle) {
                    found = 1;
                }
            } while (processed < *currentFrontierCount);
        }
        if (found != 0) {
            break;
        }
        if (*nextFrontierCount == 0) {
            break;
        }
        nextSlot = currentSlot;
        currentSlot = currentSlot + 1;
    }
    return 0.0f;
}

void pointScratchSet(f32 x, f32 y);

/*
 * Forward track cursor step: moves currentKey through the startKey..endKey range,
 * and when the key position is inside the owner bound and probeSegmentBlocked finds
 * the path clear (flag 0x4000000) returns 1 after recording the hit.
 */
s32 func_00276940(TrackActor *actor) {
    TrackOwner *owner;
    f32 keyPosition;
    f32 boundCenter;
    f32 boundRadius;
    s32 hit;
    s32 rangeCount;

    pointScratchSet(0.0f, 1.0f);
    hit = 0;
    if (actor->startKey <= actor->endKey) {
        rangeCount = actor->endKey - actor->startKey + 1;
    } else {
        rangeCount = actor->keyCount - actor->startKey + actor->endKey + 1;
    }
    if (rangeCount >= 2) {
        owner = actor->owner;
        boundCenter = owner->center;
        boundRadius = owner->radius;
        keyPosition = actor->track[actor->currentKey].position;
        if (keyPosition <= boundCenter + boundRadius && boundCenter - boundRadius <= keyPosition) {
            if (probeSegmentBlocked((SegmentDesc *) actor, actor->currentKey | 0x4000000) == 0) {
                hit = 1;
                actor->cursorB = rangeCount;
                actor->startKey = actor->currentKey;
                actor->trackIndex = actor->currentKey;
            }
        }
        if (actor->currentKey == actor->endKey) {
            actor->currentKey = actor->startKey;
        } else {
            actor->currentKey = actor->currentKey + 1;
            if (actor->currentKey >= actor->keyCount) {
                actor->currentKey = 0;
            }
        }
    } else if (actor->cursorB != 0) {
        owner = actor->owner;
        boundCenter = owner->center;
        boundRadius = owner->radius;
        keyPosition = actor->track[actor->currentKey].position;
        if (keyPosition <= boundCenter + boundRadius && boundCenter - boundRadius <= keyPosition) {
            if (probeSegmentBlocked((SegmentDesc *) actor, 0x40000000) == 0) {
                actor->cursorB = 0;
                hit = 1;
            } else {
                actor->cursorB = 1;
            }
        }
        actor->currentKey = actor->startKey;
    }
    return hit;
}

/*
 * Backward track cursor step, the mirror of func_00276940: moves trackIndex down
 * through the range, flag 0x08000000 for the test, 1 when the path is clear.
 */
s32 func_00276B00(TrackActor *actor) {
    TrackOwner *owner;
    f32 keyPosition;
    f32 boundCenter;
    f32 boundRadius;
    s32 hit;
    s32 rangeCount;

    pointScratchSet(0.0f, 1.0f);
    hit = 0;
    if (actor->startKey <= actor->endKey) {
        rangeCount = actor->endKey - actor->startKey + 1;
    } else {
        rangeCount = actor->keyCount - actor->startKey + actor->endKey + 1;
    }
    if (rangeCount >= 2) {
        owner = actor->owner;
        boundCenter = owner->center;
        boundRadius = owner->radius;
        keyPosition = actor->track[actor->trackIndex].position;
        if (keyPosition <= boundCenter + boundRadius && boundCenter - boundRadius <= keyPosition) {
            if (probeSegmentBlocked((SegmentDesc *) actor, actor->trackIndex | 0x08000000) == 0) {
                hit = 1;
                actor->cursorB = rangeCount;
                actor->endKey = actor->trackIndex;
                actor->currentKey = actor->trackIndex;
            }
        }
        if (actor->trackIndex == actor->startKey) {
            actor->trackIndex = actor->endKey;
        } else {
            actor->trackIndex = actor->trackIndex - 1;
            if (actor->trackIndex < 0) {
                actor->trackIndex = actor->keyCount - 1;
            }
        }
    } else if (actor->cursorB != 0) {
        owner = actor->owner;
        boundCenter = owner->center;
        boundRadius = owner->radius;
        keyPosition = actor->track[actor->trackIndex].position;
        if (keyPosition <= boundCenter + boundRadius && boundCenter - boundRadius <= keyPosition) {
            if (probeSegmentBlocked((SegmentDesc *) actor, 0x20000000) == 0) {
                actor->cursorB = 0;
                hit = 1;
            } else {
                actor->cursorB = 1;
            }
        }
        actor->trackIndex = actor->endKey;
    }
    return hit;
}

void trackActorResetCursors(TrackActor *actor)
{
  f32 position;
  f32 center;
  f32 radius;
  TrackOwner *owner;
  pointScratchSet(0.0f, 1.0f);
  owner = actor->owner;
  center = owner->center;
  radius = owner->radius;
  position = actor->track[actor->trackIndex].position;
  if (((position <= (center + radius)) && ((center - radius) <= position)) && (probeSegmentBlocked((SegmentDesc *) actor, 0x40000000) == 0))
  {
    actor->cursorB = 0;
    actor->cursorA = 0;
  }
}

/*
 * Track tick. Every 31 ticks it flips the forward/backward phase in trackFlags
 * (0x200000 / 0x400000), steps the cursor for that phase and resets the cursors
 * when cursorB is set. Before that it only counts waitTicks.
 */
void trackActorTick(TrackActor *actor) {
    if (actor->waitTicks >= 31) {
        if (actor->trackFlags & 0x200000) {
            if (func_00276940(actor) != 0) {
                actor->cursorA = 0;
            }
            actor->trackFlags = (actor->trackFlags & ~0x200000) | 0x400000;
        } else if (actor->trackFlags & 0x400000) {
            if (func_00276B00(actor) != 0) {
                actor->cursorA = 0;
            }
            actor->trackFlags = (actor->trackFlags & ~0x400000) | 0x200000;
        } else {
            actor->trackFlags = actor->trackFlags | 0x200000;
        }
        if (actor->cursorB != 0) {
            trackActorResetCursors(actor);
        }
    } else {
        actor->waitTicks = actor->waitTicks + 1;
    }
}

typedef struct PathSysHeader {
    u16 nodeCount;
    u8 unmodeled_02[2];
    Vector4 *points;
    u8 unmodeled_08[8];
    EdgeRecord records[1];
} PathSysHeader;

typedef union PathEdge {
    s16 value;
    u16 bits;
} PathEdge;

typedef struct PathScratch {
    s16 *listA;        /* +0x00 */
    s16 *listB;        /* +0x04 */
    s16 *parentsInit;  /* +0x08 */
    s16 *countsInit;   /* +0x0C */
    u8 *visitedInit;   /* +0x10 */
    Vector4 *pathInit; /* +0x14 */
    u8 unmodeled_18[8];
    s16 *counts;         /* +0x20 */
    EdgeRecord *records; /* +0x24 */
    Vector4 *points;     /* +0x28 */
    Vector4 *path;       /* +0x2C */
    u8 unmodeled_30[4];
    u8 *visited;   /* +0x34 */
    s16 *lists[2]; /* +0x38 */
    s16 *parents;  /* +0x40 */
} PathScratch;

/* destination = midpoint of source and addend: (source - addend) * 0.5 + addend. */
static inline void setMidpoint(Vector4 *destination, Vector4 *source, Vector4 *addend) {
    Vu0SubVectorXYZ12(destination, source, addend);
    xglVectorScaleAddXYZ(destination, destination, 0.5f, addend);
}

/*
 * Breadth-first search of the segment's edge graph from recordA to recordB in the
 * scratchpad, then the edge-midpoint path and XZ string pulling (probeCrossesEdgeXZ).
 * Writes the waypoints and node indices to outPoints and outNodes and returns their
 * count, or -1 when there is no path or the scratch overflows.
 */
s32 segmentFindPath(SegmentDesc *segment, Vector4 **outPoints, s16 **outNodes) {
    s32 *sysBase;
    EdgeRecord *edgeRecords;
    s16 nodeTarget;
    s16 nodeStart;
    s16 *nodeList0;
    s16 *nodeList1;
    s32 listOrder[2];
    s32 listRead;
    s32 listWrite;
    s16 searchDepth;
    s16 edgeIndex;
    s16 j;
    s16 k;
    /* walkCount: next-frontier size during the search, then the last path index while pulling (kept: one variable, the emitted order needs it) */
    s16 walkCount;
    s32 waypointCount;
    s16 headIndex;
    s32 maxDepth;
    s32 targetFound;
    s32 frontierEmpty;
    s16 *levelCounts;
    s16 *nodeParents;
    s16 *frontierCursor;
    EdgeRecord *edgeRecord;
    s16 neighbourNode;
    ScratchBody *scratchBody;
    PathScratch *pathScratch;

    pathScratch = &SPAD(PathScratch, 0x0);
    sysBase = (s32 *) gSysHandle[0];
    edgeRecords = (EdgeRecord *) (sysBase + 4);
    pathScratch->records = edgeRecords;
    nodeStart = segment->recordA - edgeRecords;
    nodeTarget = segment->recordB - edgeRecords;
    pathScratch->points = (Vector4 *) sysBase[1];
    pathScratch->lists[0] = pathScratch->listA;
    pathScratch->lists[1] = pathScratch->listB;
    pathScratch->parents = pathScratch->parentsInit;
    pathScratch->counts = pathScratch->countsInit;
    pathScratch->visited = pathScratch->visitedInit;
    pathScratch->path = pathScratch->pathInit;

    for (j = 0; j < ((PathSysHeader *) gSysHandle[0])->nodeCount; j++) {
        pathScratch->parents[j] = 1000;
    }

    levelCounts = pathScratch->counts;
    nodeList0 = pathScratch->lists[0];
    nodeParents = pathScratch->parents;
    listOrder[0] = 0;
    listOrder[1] = 1;
    levelCounts[0] = 1;
    nodeList0[0] = nodeStart;
    nodeParents[nodeStart] = 0;
    searchDepth = 1;
    maxDepth = ((u32) 0x70004000 - (u32) pathScratch->path) >> 4;
    maxDepth -= 2;
    if (nodeStart != nodeTarget) {
        for (;;) {
            targetFound = 0;
            frontierEmpty = 1;
            scratchBody = (ScratchBody *) ((u8 *) pathScratch + 8);
            listRead = listOrder[0];
            listWrite = listOrder[1];
            frontierCursor = scratchBody->lists[listRead];
            walkCount = 0;
            nodeList1 = scratchBody->lists[listWrite];
            for (j = 0; j < pathScratch->counts[listRead]; j++) {
                edgeRecord = &pathScratch->records[*frontierCursor];
                for (k = 0; k < 3; k++) {
                    neighbourNode = edgeRecord->tags[k];
                    if (neighbourNode != -1) {
                        if (searchDepth < nodeParents[neighbourNode]) {
                            nodeParents[neighbourNode] = searchDepth;
                            nodeList1[walkCount++] = edgeRecord->tags[k];
                            frontierEmpty = 0;
                            if (nodeTarget == edgeRecord->tags[k]) {
                                targetFound = 1;
                            }
                        }
                    }
                }
                frontierCursor++;
            }
            if (frontierEmpty || targetFound) {
                break;
            }
            if (maxDepth < searchDepth) {
                return -1;
            }
            searchDepth++;
            pathScratch->counts[listOrder[1]] = walkCount;
            listOrder[1] = listOrder[0];
            listOrder[0]++;
            listOrder[0] &= 1;
        }
        if (maxDepth < searchDepth || !targetFound) {
            return -1;
        }
        pathScratch->path[0] = *segment->fromPoint;
        levelCounts[0] = searchDepth + 1;
        nodeList0[0] = nodeStart;
        nodeList0[searchDepth] = nodeTarget;
        (pathScratch->path + searchDepth)[1] = *segment->toPoint;
        nodeList1 = pathScratch->lists[1];
        ((Vector4Words *) pathScratch->path)->v.w = 1.0f;
        (pathScratch->path + searchDepth)[1].w = 1.0f;
        while (searchDepth > 0) {
            edgeRecord = &pathScratch->records[nodeList0[searchDepth]];
            for (k = 0; k < 3; k++) {
                if (edgeRecord->tags[k] != -1 && nodeParents[edgeRecord->tags[k]] < searchDepth) {
                    PathEdge *edgeSlotPtr = (PathEdge *) nodeList1;
                    nodeList0[searchDepth - 1] = edgeRecord->tags[k];
                    edgeSlotPtr[searchDepth].value = k;
                    if (k == 0) {
                        setMidpoint(&pathScratch->path[searchDepth], &pathScratch->points[edgeRecord->pointA],
                                    &pathScratch->points[edgeRecord->pointB]);
                    } else if (k == 1) {
                        setMidpoint(&pathScratch->path[searchDepth], &pathScratch->points[edgeRecord->pointB],
                                    &pathScratch->points[edgeRecord->pointC]);
                    } else if (k == 2) {
                        setMidpoint(&pathScratch->path[searchDepth], &pathScratch->points[edgeRecord->pointC],
                                    &pathScratch->points[edgeRecord->pointA]);
                    }
                    pathScratch->path[searchDepth].w = 0.5f;
                    break;
                }
            }
            searchDepth--;
        }
        pathScratch->counts[0]++;
        pointScratchSet(0.2f, 0.8f);
        if (pathScratch->counts[0] >= 3) {
            walkCount = pathScratch->counts[0] - 1;
            pathScratch->counts[1] = pathScratch->counts[0] - 1;
            if (walkCount > 0) {
                do {
                    for (searchDepth = walkCount - 2; searchDepth >= 0; searchDepth--) {
                        targetFound = 0;
                        for (j = walkCount - 1; j >= searchDepth; j--) {
                            edgeRecord = &pathScratch->records[nodeList0[j]];
                            edgeIndex = nodeList1[j];
                            if (edgeIndex == 0) {
                                if (!probeCrossesEdgeXZ(&pathScratch->path[walkCount], &pathScratch->path[searchDepth],
                                                        &pathScratch->points[edgeRecord->pointA],
                                                        &pathScratch->points[edgeRecord->pointB])) {
                                    targetFound = 1;
                                    break;
                                }
                            } else if (edgeIndex == 1) {
                                if (!probeCrossesEdgeXZ(&pathScratch->path[walkCount], &pathScratch->path[searchDepth],
                                                        &pathScratch->points[edgeRecord->pointB],
                                                        &pathScratch->points[edgeRecord->pointC])) {
                                    targetFound = 1;
                                    break;
                                }
                            } else if (edgeIndex == 2) {
                                if (!probeCrossesEdgeXZ(&pathScratch->path[walkCount], &pathScratch->path[searchDepth],
                                                        &pathScratch->points[edgeRecord->pointC],
                                                        &pathScratch->points[edgeRecord->pointA])) {
                                    targetFound = 1;
                                    break;
                                }
                            }
                        }
                        if (targetFound) {
                            break;
                        }
                    }
                    if (targetFound) {
                        s16 idx;
                        pathScratch->counts[1]--;
                        idx = pathScratch->counts[1];
                        pathScratch->path[idx] = pathScratch->path[searchDepth + 1];
                        nodeParents[idx] = nodeList0[searchDepth + 1];
                    }
                    walkCount = searchDepth + 1;
                    targetFound = 0;
                } while (walkCount > 0);
            }
            pathScratch->counts[1]--;
            headIndex = pathScratch->counts[1];
            nodeParents[headIndex] = nodeStart;
            pathScratch->path[headIndex] = pathScratch->path[0];
            nodeParents[pathScratch->counts[0] - 1] = nodeTarget;
        } else {
            pathScratch->counts[1] = 0;
            nodeParents[0] = nodeStart;
            nodeParents[1] = nodeTarget;
        }
    } else {
        pathScratch->path[0] = *segment->fromPoint;
        pathScratch->path[1] = *segment->toPoint;
        nodeList0[0] = nodeTarget;
        nodeList0[1] = nodeTarget;
        ((Vector4Words *) pathScratch->path)->v.w = 1.0f;
        ((Vector4Words *) pathScratch->path)[1].v.w = 1.0f;
        pathScratch->parents[0] = nodeTarget;
        pathScratch->parents[1] = nodeTarget;
        pathScratch->counts[0] = 2;
        pathScratch->counts[1] = 0;
    }
    *outPoints = &pathScratch->path[pathScratch->counts[1]];
    *outNodes = &pathScratch->parents[pathScratch->counts[1]];
    waypointCount = pathScratch->counts[0] - pathScratch->counts[1];
    return (waypointCount > segment->maxNodes - 2) ? -1 : waypointCount;
}

/* kept apart: +0x80 is stateFlags here and trackFlags in TrackActor (both s32) */
typedef struct TrackActorPhase {
    u8 unk_00[0xC];
    f32 radiusCopy; /* +0x0C */
    u8 unk_10[0x1C - 0x10];
    f32 radiusSquared; /* +0x1C */
    s32 syncedValue;   /* +0x20 */
    s32 id;            /* +0x24 */
    u8 unk_28[0x2C - 0x28];
    s32 actorFlags;    /* +0x2C */
    TrackOwner *owner; /* +0x30 */
    u8 unk_34[0x4C - 0x34];
    TrackKey *track; /* +0x4C: TrackKey array */
    u8 unk_50[0x6A - 0x50];
    s16 cursorA; /* +0x6A */
    u8 unk_6C[0x6E - 0x6C];
    s16 cursorB; /* +0x6E */
    u8 unk_70[0x80 - 0x70];
    s32 stateFlags; /* +0x80 */
    u8 unk_84[0x86 - 0x84];
    s16 trackIndex; /* +0x86 */
} TrackActorPhase;

/*
 * One phase step of stateFlags: in phase 0x20000000 it probes with probeSegmentBlocked
 * and sets 0x20000 when the path is blocked, then moves to phase 0x40000000; in
 * phase 0x40000000 it probes the other way and moves to 0x20000000 (the probe
 * flag depends on cursorB). With neither phase set it enters phase 0x20000000.
 */
void func_00277718(TrackActorPhase *actor) {
    pointScratchSet(0.0f, 1.0f);
    if (actor->stateFlags & 0x20000000) {
        s32 mask = 0x01000000;
        if (actor->cursorB == 0) {
            mask = 0x40000000;
        }
        if (probeSegmentBlocked((SegmentDesc *) actor, 0x80000000 | mask) != 0) {
            actor->stateFlags |= 0x20000;
        }
        actor->stateFlags = (actor->stateFlags & ~0x20000000) | 0x40000000;
    } else if (actor->stateFlags & 0x40000000) {
        s32 mask = 0x02000000;
        if (actor->cursorB == 0) {
            mask = 0x20000000;
        }
        if (probeSegmentBlocked((SegmentDesc *) actor, 0x80000000 | mask) != 0) {
            actor->stateFlags |= 0x20000;
        }
        actor->stateFlags = (actor->stateFlags & ~0x40000000) | 0x20000000;
    } else {
        actor->stateFlags |= 0x20000000;
    }
}

typedef struct TrackKeyView {
    f32 x;
    f32 position;
    f32 z;
    f32 w;
} TrackKeyView;

/* kept apart: +0x4C track is TrackKeyView * here and TrackKey * in TrackActor */
typedef struct TrackActorReseed {
    u8 unk_00[0xC];
    f32 radiusCopy; /* +0x0C */
    u8 unk_10[0x1C - 0x10];
    f32 radiusSquared; /* +0x1C */
    s32 syncedValue;   /* +0x20 */
    s32 id;            /* +0x24 */
    u8 unk_28[0x2C - 0x28];
    s32 actorFlags;    /* +0x2C */
    TrackOwner *owner; /* +0x30 */
    u8 unk_34[0x40 - 0x34];
    Vector4 *position; /* +0x40 */
    u8 unk_44[0x4C - 0x44];
    TrackKeyView *track; /* +0x4C: TrackKeyView array */
    u16 *keyIndices;        /* +0x50 */
    Vector4 *target; /* +0x54 */
    u8 unk_58[0x5C - 0x58];
    f32 rangeSquared; /* +0x5C */
    u8 unk_60[0x6A - 0x60];
    s16 cursorA;    /* +0x6A */
    s16 trackCount; /* +0x6C */
    s16 cursorB;    /* +0x6E */
    u16 cursor;     /* +0x70 */
    s16 lastCursor; /* +0x72 */
    s16 cursorC;    /* +0x74 */
    u8 unk_76[0x78 - 0x76];
    u32 flags; /* +0x78 */
    u8 unk_7C[0x80 - 0x7C];
    u32 stateFlags;   /* +0x80 */
    s16 cursorMirror; /* +0x84 */
    s16 trackIndex;   /* +0x86 */
    u8 unk_88[0xA4 - 0x88];
    u32 extraFlags; /* +0xA4 */
} TrackActorReseed;

/* * Breadth-first pathfinder over the segment's edge graph in the scratchpad work * area, followed by edge-midpoint path construction and XZ string-pulling with * probeCrossesEdgeXZ. Writes the resulting point and node pointers to outPoints * and outNodes and returns the waypoint count (or -1 on failure / overflow). */ s32 segmentFindPath(SegmentDesc *segment, Vector4 **outPoints, s16 **outNodes);

/*
 * Re-seeds the actor track when stateFlags 0x20000 is set: copies the keys that
 * segmentFindPath returns, resets the cursors and ticks trackActorTick six times.
 * When the lookup fails (-1) it clears the cursors and sets extraFlags 0x800.
 * Always returns 1.
 */
s32 trackActorReseed(TrackActorReseed *actor) {
    struct {
        TrackKeyView *keys;
        u16 *indices;
    } keyLookup;
    s32 keyCount;
    s32 i;
    u32 newExtraFlags;

    keyCount = 0;
    if (actor->stateFlags & 0x20000) {
        actor->cursor = 0;
        actor->lastCursor = 0;
        actor->cursorB = 0;
        keyCount = segmentFindPath(actor, &keyLookup.keys, &keyLookup.indices);
        if (keyCount != -1) {
            for (i = 0; i < keyCount; i++) {
                actor->track[i] = keyLookup.keys[i];
                actor->keyIndices[i] = keyLookup.indices[i];
            }
            /* kept: removing this self-cast changes the object code (checked) */
            actor->flags = (u16) actor->flags;
            actor->stateFlags &= ~0x20000;
            actor->cursor = 0;
            actor->lastCursor = keyCount - 1;
            actor->cursorB = keyCount;
            actor->cursorA = 0;
            actor->cursorC = 0;
            actor->trackIndex = keyCount - 1;
            actor->cursorMirror = 0;
            trackActorResetCursors((TrackActor *) actor);
            for (i = 0; i < 6; i++) {
                trackActorTick((TrackActor *) actor);
            }
            actor->stateFlags &= ~4;
        }
    }
    if (keyCount == -1) {
        newExtraFlags = actor->extraFlags | 0x800;
        actor->stateFlags &= ~0xE0000;
        actor->stateFlags |= 4;
        actor->extraFlags = newExtraFlags;
        actor->cursor = 0;
        actor->lastCursor = 0;
        actor->cursorB = 0;
        actor->cursorA = 0;
        actor->cursorC = 0;
        actor->cursorMirror = 0;
        actor->trackIndex = 0;
        actor->flags = 0;
    }
    return 1;
}

typedef struct TrackOwnerView {
    u8 unk_00[0x14];
    f32 radius; /* +0x14 */
    u8 unk_18[0x24 - 0x18];
    f32 center; /* +0x24 */
    u8 unk_28[0x54 - 0x28];
    f32 angle; /* +0x54 */
    u8 unk_58[0x6A0 - 0x58];
    s32 ownerValue; /* +0x6A0 */
    u8 unk_6A4[0x6CC - 0x6A4];
    f32 boundRadius; /* +0x6CC */
} TrackOwnerView;

/* kept apart: +0x28 pathKey, the union at +0x10 and +0x30 owner use other types than TrackActor */
typedef struct TrackActorLinked TrackActorLinked;

struct TrackActorLinked {
    DoublewordAlignedVector4 origin; /* +0x00: w is the owner radius */
    union {
        Vector4 vector;
        f32 values[4];
    } point;                  /* +0x10: y receives the lookup result, w the squared radius */
    s32 syncedValue;          /* +0x20 */
    s32 id;                   /* +0x24 */
    TrackKeyView *pathKey; /* +0x28 */
    s32 actorFlags;           /* +0x2C */
    TrackOwnerView *owner; /* +0x30 */
    union {
        TrackOwnerView *owner;
        TrackActorLinked *actor;
    } link;                   /* +0x34 */
    s32 valueA;               /* +0x38 */
    s32 valueB;               /* +0x3C */
    Vector4 *position; /* +0x40 */
    Vector4 *anchor;   /* +0x44 */
    Vector4 *source;   /* +0x48 */
    TrackKeyView *track;   /* +0x4C: TrackKeyView array */
    u16 *keyIndices;          /* +0x50 */
    Vector4 *target;   /* +0x54 */
    u8 unk_58[0x5C - 0x58];
    f32 rangeSquared; /* +0x5C */
    f32 radius;       /* +0x60 */
    u8 unk_64[0x6A - 0x64];
    s16 cursorA;    /* +0x6A */
    s16 trackCount; /* +0x6C */
    s16 cursorB;    /* +0x6E */
    u16 cursor;     /* +0x70 */
    s16 lastCursor; /* +0x72 */
    s16 cursorC;    /* +0x74 */
    u8 unk_76[0x78 - 0x76];
    u32 flags; /* +0x78 */
    u8 unk_7C[0x80 - 0x7C];
    u32 stateFlags;   /* +0x80 */
    s16 cursorMirror; /* +0x84 */
    s16 trackIndex;   /* +0x86 */
    u8 unk_88[0xA4 - 0x88];
    u32 extraFlags; /* +0xA4 */
};

static s32 D_005C11C0[7];
void UnduCheck();
void xglMatrixStackUnit(void);
void xglMatrixStackRotY(f32 angle);
void xglMatrixStackMulVector(Vector4 *result, Vector4 *vector);

/*
 * Refreshes the value fields of a TrackActorLinked from its owner or linked actor.
 * The bound (owner->boundRadius) is copied first; then the stateFlags mode
 * (flags & 0xF0: 0x10..0x50) selects valueA and valueB, using UnduCheck
 * lookups when 0x400 is set. extraFlags is cleared at the end.
 */
typedef f32 (*LookupFn)();

void func_002779A8(TrackActorLinked *actor) {
    DoublewordAlignedVector4 localOrigin;
    TrackActorLinked *linked;
    TrackOwnerView *owner;
    s32 *lookupResult;
    s32 linkedFlags;
    Vector4 *sourcePosition;
    Vector4 *lookupFrom;
    TrackActorLinked *lookupTo;
    u32 flags;

    owner = actor->owner;
    if (owner != 0) {
        actor->rangeSquared = owner->boundRadius * owner->boundRadius;
        actor->radius = owner->boundRadius;
    }
    flags = actor->stateFlags;
    if ((flags & 0xF0) == 0x10) {
        actor->valueA = owner->ownerValue;
    } else if ((flags & 0xF0) == 0x20) {
        actor->valueA = owner->ownerValue;
        if (flags & 0x400) {
            if (flags & 0x800) {
                xglMatrixStackUnit();
                xglMatrixStackRotY(actor->link.owner->angle);
                xglMatrixStackMulVector(&localOrigin, &actor->origin);
            } else {
                localOrigin = actor->origin;
            }
            actor->point.vector = *actor->source;
            ((LookupFn) UnduCheck)(&actor->point.vector, &localOrigin, D_005C11C0);
            actor->valueB = D_005C11C0[0];
        } else if (actor->link.owner != 0) {
            actor->valueB = actor->link.owner->ownerValue;
        } else {
            actor->valueB = 0;
        }
    } else if ((flags & 0xF0) == 0x40) {
        linked = actor->link.actor;
        actor->valueA = owner->ownerValue;
        if (flags & 0x400) {
            if (flags & 0x800) {
                xglMatrixStackUnit();
                xglMatrixStackRotY(linked->owner->angle);
                xglMatrixStackMulVector(&localOrigin, &actor->origin);
            } else {
                localOrigin = actor->origin;
            }
            sourcePosition = linked->position;
            actor->point.vector = *sourcePosition;
            actor->source = sourcePosition;
            actor->point.values[1] = ((LookupFn) UnduCheck)(&actor->point.vector, &localOrigin, D_005C11C0);
            actor->valueB = D_005C11C0[0];
        } else {
            actor->anchor = linked->position;
            actor->valueB = linked->owner->ownerValue;
        }
    } else if ((flags & 0xF0) == 0x30) {
        lookupResult = D_005C11C0;
        actor->valueA = owner->ownerValue;
        UnduCheck(actor->position, 0, lookupResult);
        actor->valueA = lookupResult[0];
        if (actor->stateFlags & 0x400) {
            actor->point.vector = *actor->source;
            lookupFrom = &actor->point.vector;
            lookupTo = actor;
        } else {
            lookupFrom = actor->anchor;
            lookupTo = 0;
        }
        ((LookupFn) UnduCheck)(lookupFrom, lookupTo, lookupResult);
        actor->valueB = lookupResult[0];
    } else if ((flags & 0xF0) == 0x50) {
        linked = actor->link.actor;
        linkedFlags = linked->actorFlags;
        actor->valueA = owner->ownerValue;
        if (linkedFlags != 0) {
            if (flags & 0x400) {
                if (flags & 0x800) {
                    xglMatrixStackUnit();
                    xglMatrixStackRotY(linked->pathKey->position);
                    xglMatrixStackMulVector(&localOrigin, &actor->origin);
                } else {
                    localOrigin = actor->origin;
                }
                actor->point.vector = *actor->source;
                ((LookupFn) UnduCheck)(&actor->point.vector, &localOrigin, D_005C11C0);
                actor->valueB = D_005C11C0[0];
            } else {
                actor->valueB = linked->syncedValue;
            }
        } else {
            actor->valueB = 0;
        }
    }
    actor->extraFlags = 0;
}

void trackActorSyncOwnerState(TrackActor *actor) {
    f32 radius;
    f32 radiusSquared;
    f32 radiusCopy;
    s32 actorFlags;
    s32 ownerValue;
    s32 lookedUpSyncValue;
    TrackOwner *owner;

    actorFlags = actor->actorFlags;
    if (actorFlags & 0x200) {
        owner = actor->owner;
        if (owner != 0) {
            radius = owner->boundRadius;
            ownerValue = owner->ownerValue;
            radiusSquared = radius * radius;
            actor->syncedValue = ownerValue;
            actor->radiusSquared = radiusSquared;
            radiusCopy = owner->boundRadius;
            actor->radiusCopy = radiusCopy;
        }
    } else if (actorFlags & 0x100) {
        UnduCheck(actor->id, 0, D_005C11C0);
        lookedUpSyncValue = D_005C11C0[0];
        actor->syncedValue = lookedUpSyncValue;
    }
}

typedef struct StreamSched {
    s32 lookup[7];          /* +0x00 */
    unsigned short *cursor; /* +0x1C */
    s32 slotAddr;           /* +0x20 */
    u8 unmodeled_24[0x30 - 0x24];
    s32 ringIndex; /* +0x30: 0..31 */
    u8 unmodeled_34[0x38 - 0x34];
    s32 scratchA; /* +0x38: copied to the scratchpad at +0x50 */
    s32 scratchB; /* +0x3C: copied to the scratchpad at +0x54 */
} StreamSched;

typedef union ScratchHalf {
    short value;
    unsigned short bits;
} ScratchHalf;

/*
 * Stream scheduler tick (state in D_005C11C0, a StreamSched): advances ringIndex
 * modulo 32, and when a cursor is pending writes the scratchpad DMA request at
 * 0x70000000 for it. Returns 1 when a request was written, 0 otherwise.
 */
s32 streamSchedulerTick(void) {
    s32 nextIndex;
    unsigned short cursorValue;
    s32 cursorOffset;
    s32 slotAddr;
    s32 slotTableBase;
    s32 srcDAddr;
    s32 srcEAddr;
    nextIndex = (*(StreamSched *) &D_005C11C0).ringIndex + 1;
    (*(StreamSched *) &D_005C11C0).ringIndex = nextIndex;
    if (nextIndex >= 32) {
        (*(StreamSched *) &D_005C11C0).ringIndex = nextIndex - 32;
    }
    if ((*(StreamSched *) &D_005C11C0).cursor != 0) {
        slotTableBase = 0x70000508;
        cursorValue = *(*(StreamSched *) &D_005C11C0).cursor;
        cursorOffset = cursorValue * 2;
        srcDAddr = slotTableBase + cursorOffset;
        srcEAddr = 0x7000050C + cursorOffset;
        slotAddr = (0x7000051B + cursorOffset) & -16;
        SPAD(s32, 0x00) = 0x70000058;
        SPAD(s32, 0x04) = 0x700002B0;
        SPAD(s32, 0x0C) = srcDAddr;
        SPAD(s32, 0x10) = srcEAddr;
        SPAD(s32, 0x18) = (cursorValue + 15) & -16;
        SPAD(ScratchHalf, 0x1E).bits = 0xFF;
        SPAD(s32, 0x50) = (*(StreamSched *) &D_005C11C0).scratchA;
        SPAD(s32, 0x54) = (*(StreamSched *) &D_005C11C0).scratchB;
        SPAD(s32, 0x08) = slotTableBase;
        SPAD(s32, 0x14) = slotAddr;
        (*(StreamSched *) &D_005C11C0).slotAddr = slotAddr;
        return 1;
    }
    return 0;
}

/* kept apart: +0x4C track is TrackKeyView *, +0x70 cursor is u16 and +0x78 flags is u32 */
typedef struct TrackActorCursorStep {
    u8 unk_00[0xC];
    f32 radiusCopy; /* +0x0C */
    u8 unk_10[0x1C - 0x10];
    f32 radiusSquared; /* +0x1C */
    s32 syncedValue;   /* +0x20 */
    s32 id;            /* +0x24 */
    u8 unk_28[0x2C - 0x28];
    s32 actorFlags;    /* +0x2C */
    TrackOwner *owner; /* +0x30 */
    u8 unk_34[0x40 - 0x34];
    Vector4 *position; /* +0x40 */
    u8 unk_44[0x4C - 0x44];
    TrackKeyView *track; /* +0x4C: TrackKeyView array */
    u8 unk_50[0x54 - 0x50];
    Vector4 *target; /* +0x54 */
    u8 unk_58[0x5C - 0x58];
    f32 rangeSquared; /* +0x5C */
    u8 unk_60[0x6A - 0x60];
    s16 cursorA;    /* +0x6A */
    s16 trackCount; /* +0x6C */
    s16 cursorB;    /* +0x6E */
    u16 cursor;     /* +0x70 */
    s16 lastCursor; /* +0x72 */
    u8 unk_74[0x78 - 0x74];
    u32 flags; /* +0x78 */
    u8 unk_7C[0x84 - 0x7C];
    s16 cursorMirror; /* +0x84 */
    s16 trackIndex;   /* +0x86 */
} TrackActorCursorStep;

/*
 * Advances the cursor of a TrackActorCursorStep along its track. With flags 0x20000
 * set it clears the flag once the target is within rangeSquared. Otherwise, with
 * cursorB set, it measures the current track key against the position (VU0 sub)
 * and steps cursor, wrapping at trackCount. The cursor step ends at lastCursor.
 */
void func_00277E48(TrackActorCursorStep *actor) {
    Vector4 delta;
    f32 distanceSquared;
    u32 flags;

    flags = actor->flags;
    if (flags & 0x20000) {
        Vu0SubVectorXYZ12(&delta, actor->target, actor->position);
        delta.x *= 0.5f;
        delta.z *= 0.5f;
        distanceSquared = delta.x * delta.x + delta.z * delta.z;
        if (distanceSquared < actor->rangeSquared) {
            actor->flags = flags & 0xFFFF;
        }
    } else if (actor->cursorB != 0) {
        s16 cursor = actor->cursor;
        u16 savedCursor = actor->cursor;
        __asm__ __volatile__("lqc2 vf1, %1\n"
                             "lqc2 vf2, 0(%2)\n"
                             "vsub.xyz vf1, vf1, vf2\n"
                             "sqc2 vf1, 0(%0)\n"
                             :
                             : "r"(&delta), "m"(actor->track[cursor]), "r"(actor->position)
                             : "memory");
        distanceSquared = delta.x * delta.x + delta.z * delta.z;
        if (distanceSquared < actor->rangeSquared) {
            if (actor->lastCursor != cursor) {
                s32 nextCursor = savedCursor + 1;

                actor->cursor = nextCursor;
                if (!((s16) nextCursor < actor->trackCount)) {
                    actor->cursor = 0;
                }
                actor->trackIndex = actor->cursorMirror = actor->cursor;
            } else {
                actor->cursorB = 0;
            }
            actor->flags = flags & 0xFFFF;
        }
    }
}

/*
 * One probe for stateFlags 0x80000: runs func_00276398 once. The result sets
 * 0x20000 (and clears 0x10000) when it returns 0.0f, otherwise 0x40000.
 */
void func_00277F70(TrackActor *actor) {
    s32 stateFlags;

    pointScratchSet(0.0f, 1.0f);
    stateFlags = actor->stateFlags;
    if (stateFlags & 0x80000) {
        actor->stateFlags = stateFlags & ~0x80000;
        /* kept: the Fifth view of the actor record is the View the flood fill reads */
        if (func_00276398((TrackActorFloodProbe *) actor) == 0.0f) {
            actor->stateFlags = (actor->stateFlags & ~0x10000) | 0x20000;
        } else {
            actor->stateFlags |= 0x40000;
        }
    }
}

typedef struct MotionPoint {
    union {
        f32 x;
        u8 xBytes[4];
    };
    union {
        f32 y;
        u8 yBytes[4];
    };
    union {
        f32 z;
        u8 zBytes[4];
    };
    union {
        f32 w;
        u8 wBytes[4];
    };
} MotionPoint;

typedef struct TrackMotion {
    MotionPoint origin; /* +0x00 */
    MotionPoint anchor; /* +0x10 */
    u8 unmodeled_20[0xC];
    union {
        f32 mode; /* +0x2C */
        s32 modeWord;
    };
    f32 dirX; /* +0x30 */
    u8 unmodeled_34[4];
    f32 dirZ; /* +0x38 */
    union {
        f32 sign; /* +0x3C */
        s32 signWord;
    };
    MotionPoint current; /* +0x40: w is the step timer */
} TrackMotion;

typedef struct TrackProbeActor {
    u8 unmodeled_00[0x30];
    TrackOwnerView *owner; /* +0x30 */
    u8 unmodeled_34[0xC];
    MotionPoint *position; /* +0x40 */
    u8 unmodeled_44[0x10];
    TrackMotion *motion; /* +0x54 */
    s16 *keyOut;         /* +0x58 */
    u8 unmodeled_5C[0x1C];
    union {
        s32 flags;
        u32 flagBits;
    }; /* +0x78 */
} TrackProbeActor;

typedef struct CollisionRequest {
    s32 value;
    u8 unmodeled_04[6];
    s16 mode;
    u8 unmodeled_0C[0x10];
    s32 base;
} CollisionRequest;

/*
 * One step of a track probe actor: moves its motion point along the signed direction,
 * probes the ground under it with UnduCheck (groundY, -1000 when nothing is hit) and
 * updates keyOut and the flags, then flips the sign and advances the mode and step counter.
 */
void trackProbeActorStep(TrackProbeActor *actor) {
    DoublewordAlignedVector4 moveStep;
    f32 groundY;
    s32 keyBase;
    s32 flagWord;

    keyBase = ((CollisionRequest *) D_005C11C0)->base + 0x10;
    if (actor->motion->mode == 3.0f) {
        actor->motion->current.x -=
            actor->motion->dirX * actor->motion->sign * (16.0f - actor->motion->current.w);
        actor->motion->current.z -=
            actor->motion->dirZ * actor->motion->sign * (16.0f - actor->motion->current.w);
    } else if (actor->motion->mode == 1.0f) {
        actor->motion->current.x +=
            actor->motion->dirX * actor->motion->sign * (2.0f * (7.0f - actor->motion->current.w));
        actor->motion->current.z +=
            actor->motion->dirZ * actor->motion->sign * (2.0f * (7.0f - actor->motion->current.w));
    } else {
        actor->motion->current.x += actor->motion->dirX * actor->motion->sign * actor->motion->current.w;
        actor->motion->current.z += actor->motion->dirZ * actor->motion->sign * actor->motion->current.w;
    }
    moveStep = (DoublewordAlignedVector4){actor->motion->current.x - actor->position->x, 0.0f,
                                       actor->motion->current.z - actor->position->z, 1.0f};
    {
        DoublewordAlignedVector4 probe;
        probe = (DoublewordAlignedVector4){actor->position->x, actor->position->y, actor->position->z, 1.0f};
        ((CollisionRequest *) D_005C11C0)->mode = 0x4001;
        ((CollisionRequest *) D_005C11C0)->value = actor->owner->ownerValue;
        groundY = ((LookupFn) UnduCheck)(&probe, &moveStep, D_005C11C0);
        ((CollisionRequest *) D_005C11C0)->mode = 0x4003;
    }
    if (groundY != -1000.0f) {
        actor->motion->current.y = groundY;
        actor->motion->origin = actor->motion->current;
        flagWord = actor->flags;
        *actor->keyOut = (u32) (((CollisionRequest *) D_005C11C0)->value - keyBase) >> 4;
        actor->flags = (flagWord | 0x10000) & ~0x40000;
    } else {
        actor->flags |= 0x40000;
    }
    if (actor->motion->mode == 2.0f) {
        if ((s32) actor->motion->current.w & 1) {
            if (!(actor->flags & 0x40000000) && groundY != -1000.0f) {
                actor->flags |= 0x40000000;
            }
        } else if (actor->flags >= 0 && groundY != -1000.0f) {
            actor->flags |= 0x80000000;
        }
    }
    actor->motion->sign = -actor->motion->sign;
    actor->motion->current.w += 1.0f;
    if (actor->motion->current.w > 10.0f) {
        if (actor->motion->mode == 1.0f) {
            actor->motion->current = actor->motion->anchor;
            actor->motion->mode = 2.0f;
            actor->motion->current.w = 1.0f;
        } else if (actor->motion->mode == 2.0f) {
            actor->motion->current.x = actor->position->x + actor->motion->dirX * -5.0f;
            actor->motion->current.y = actor->position->y;
            actor->motion->current.z = actor->position->z + actor->motion->dirZ * -5.0f;
            actor->motion->mode = 3.0f;
            actor->motion->current.w = 6.0f;
            actor->flags = (actor->flags & ~0xFFF) | ((actor->flags & 0xFFF) + 1);
        } else if (actor->motion->mode == 3.0f) {
            actor->motion->current.w = 1.0f;
            actor->flags |= 0x200000;
        }
    }
}

/* Block a contact segment writes into: contact point, direction, offset and normal vectors. */
typedef union ScratchView {
    Vector4 vector;
    s32 words[4];
} ScratchView;

typedef struct ContactOutput {
    u8 unk_00[0x10];
    Vector4 contact;         /* +0x10 */
    ScratchView direction; /* +0x20 */
    ScratchView offset;    /* +0x30 */
    ScratchView normal;    /* +0x40 */
} ContactOutput;

/* kept apart: the contact pass reads +0x30 as the owner and +0x54/+0x58 as the output and writeback blocks */
typedef struct PointContactSegment {
    u8 unk_00[0x20];
    f32 headingX; /* +0x20 */
    u8 unk_24[0x4];
    f32 headingZ; /* +0x28 */
    u8 unk_2C[0x4];
    TrackOwner *owner; /* +0x30 */
    u8 unk_34[0x4];
    Vector4 *pointRef; /* +0x38 */
    u8 unk_3C[0x4];
    Vector4 *fromPoint; /* +0x40 */
    Vector4 *toPoint;   /* +0x44 */
    u8 unk_48[0x4];
    Vector4 *linkedPoints; /* +0x4C */
    u8 unk_50[0x4];
    ContactOutput *output; /* +0x54 */
    s16 *writeback;        /* +0x58 */
    u8 unk_5C[0x4];
    f32 radius; /* +0x60 */
    u8 unk_64[0x6E - 0x64];
    s16 cursorB;    /* +0x6E */
    s16 trackPoint; /* +0x70 */
    u8 unk_72[0x76 - 0x72];
    s16 sideSign; /* +0x76 */
    u32 flags;    /* +0x78 */
    u8 unk_7C[0x4];
    s32 segmentBits; /* +0x80 */
    u8 unk_84[0xB0 - 0x84];
} PointContactSegment;

typedef struct PointContactChannel {
    u8 unk_00[0x0C];
    f32 radius; /* +0x0C */
    u8 unk_10[0x20 - 0x10];
    s32 pointCount;  /* +0x20 */
    Vector4 *points; /* +0x24 */
    u8 unk_28[0x2C - 0x28];
    s32 active; /* +0x2C */
    u8 unk_30[0x10];
} PointContactChannel;

static PointSegment *gPointSegmentTable;
static ChannelEntry *gStreamChannelTable;

#define contactSegmentAt(index) ((PointContactSegment *) ((index) * sizeof(PointContactSegment) + (s32) gPointSegmentTable))
#define contactSegmentIn(table, index) ((PointContactSegment *) ((index) * sizeof(PointContactSegment) + (s32) (table)))
#define contactChannelAt(index) ((PointContactChannel *) ((index) * sizeof(PointContactChannel) + (s32) gStreamChannelTable))

typedef struct PointSegmentTableView {
    PointSegment *records;
} PointSegmentTableView;

#define pointSegmentTableView() (((PointSegmentTableView *) &gPointSegmentTable)->records)

/* libgcc double-to-float truncation (dptofp), called by address in the original */

extern f32 dptofp(double);

/*
 * Finds the nearest contact segment or channel of a PointContactSegment node within
 * its radius, writes the node output (normal, direction, offset, contact point) and the
 * writeback slot, then applies the flag transitions and calls trackProbeActorStep for a contact.
 */
void pointContactProbe(PointContactSegment *node) {
    s32 contactFound = 0;
    s32 bestSegment = -1;
    s32 bestChannel = -1;
    s32 index;
    f32 bestScore;
    f32 bestDot;
    f32 pointDistSq = 0.0f;
    u32 flags;
    PointSegment *table;
    ContactOutput *output;
    PointContactSegment *segment;
    PointContactChannel *channel;
    Vector4 scratch;
    f32 deltaZ;
    f32 heightDist;
    f32 headingDot;
    f32 radiusSq;
    double absYDelta;
    Vector4 *other;
    Vector4 *from;
    u32 phaseBits;

    pointScratchSet(0.0f, 1.0f);
    bestScore = 10000.0f;
    if (!(node->segmentBits & 0x1000)) {
        return;
    }
    flags = node->flags;
    if (flags & 0x100000) {
        return;
    }
    if (flags & 0x40000) {
        contactFound = 1;
    } else {
        bestDot = 0.0f;
        for (index = 0; index < 32; index++) {
            f32 deltaX;
            f32 planarDistSq;

            table = gPointSegmentTable;
            segment = contactSegmentIn(table, index);
            if (!(segment->segmentBits & 0x1000)) {
                continue;
            }
            if (node == segment) {
                continue;
            }
            if (node->toPoint == segment->fromPoint) {
                continue;
            }
            other = segment->fromPoint;
            from = node->fromPoint;
            deltaX = other->x - from->x;
            absYDelta = other->y - from->y;
            if (absYDelta < 0.0) {
                absYDelta = 0.0 - absYDelta;
            }
            heightDist = dptofp(absYDelta);
            deltaZ = other->z - from->z;
            planarDistSq = deltaX * deltaX + deltaZ * deltaZ;
            if (node->owner->radius + segment->owner->radius < heightDist) {
                continue;
            }
            if (!(planarDistSq < 64.0f)) {
                continue;
            }
            headingDot = node->headingX * segment->headingX + node->headingZ * segment->headingZ;
            if (bestDot < headingDot) {
                continue;
            }
            radiusSq = (node->radius + segment->radius) * (node->radius + segment->radius);
            flags = node->flags;
            if (flags & 0x20000) {
                pointDistSq = segmentPointDistanceSquaredXZ((Vector4 *) node->output, from, other, &scratch);
                if (pointDistSq < radiusSq) {
                    node->flags = (u16) node->flags;
                    flags = node->flags;
                    table = pointSegmentTableView();
                } else {
                    flags = node->flags;
                    table = gPointSegmentTable;
                }
                from = node->fromPoint;
            }
            if (flags & 0x10000) {
                pointDistSq = segmentPointDistanceSquaredXZ((Vector4 *) node->output, from,
                                                      contactSegmentIn(table, index)->fromPoint, &scratch);
            } else if (node->cursorB != 0) {
                pointDistSq = segmentPointDistanceSquaredXZ(&node->linkedPoints[node->trackPoint], from,
                                                      contactSegmentIn(table, index)->fromPoint, &scratch);
            } else {
                pointDistSq = segmentPointDistanceSquaredXZ(node->toPoint, from,
                                                      contactSegmentIn(table, index)->fromPoint, &scratch);
            }
            if (!(pointDistSq < radiusSq)) {
                continue;
            }
            flags = node->flags;
            if (!(flags & 0x30000) && planarDistSq < bestScore) {
                bestSegment = index;
                bestScore = planarDistSq;
                node->output->normal.vector.x = deltaX;
                node->output->normal.vector.z = deltaZ;
                node->output->normal.words[1] = 0;
                if (pointDistSq == bestDot) {
                    node->output->direction.vector.x = -deltaZ;
                    node->output->direction.vector.z = deltaX;
                } else {
                    node->output->direction.vector.x = scratch.x;
                    node->output->direction.vector.z = scratch.z;
                }
            }
            contactFound = 1;
        }
        for (index = 0; (u32) index < (u32) D_005C11C0[15]; index++) {
            f32 deltaX;
            f32 planarDistSq;
            Vector4 *other;

            channel = contactChannelAt(index);
            if (!(channel->active & 0x1000)) {
                continue;
            }
            if (node->toPoint == channel->points) {
                continue;
            }
            other = channel->points;
            from = node->fromPoint;
            deltaX = other->x - from->x;
            deltaZ = other->z - from->z;
            planarDistSq = deltaX * deltaX + deltaZ * deltaZ;
            if (!(planarDistSq < 64.0f)) {
                continue;
            }
            radiusSq = (node->radius + channel->radius) * (node->radius + channel->radius);
            flags = node->flags;
            if (flags & 0x20000) {
                pointDistSq = segmentPointDistanceSquaredXZ((Vector4 *) node->output, from, other, &scratch);
                if (pointDistSq < radiusSq) {
                    node->flags = (u16) node->flags;
                    flags = node->flags;
                    from = node->fromPoint;
                } else {
                    flags = node->flags;
                    from = node->fromPoint;
                }
            }
            if (flags & 0x10000) {
                pointDistSq = segmentPointDistanceSquaredXZ((Vector4 *) node->output, from,
                                                      contactChannelAt(index)->points, &scratch);
            } else if (node->cursorB != 0) {
                pointDistSq = segmentPointDistanceSquaredXZ(&node->linkedPoints[node->trackPoint], from,
                                                      contactChannelAt(index)->points, &scratch);
            } else {
                pointDistSq = segmentPointDistanceSquaredXZ(node->toPoint, from, contactChannelAt(index)->points,
                                                      &scratch);
            }
            if (!(pointDistSq < radiusSq)) {
                continue;
            }
            flags = node->flags;
            if (!(flags & 0x30000) && planarDistSq < bestScore) {
                bestChannel = index;
                bestScore = planarDistSq;
                node->output->normal.vector.x = deltaX;
                node->output->normal.vector.z = deltaZ;
                output = node->output;
                output->normal.words[1] = 0;
                if (pointDistSq == output->normal.vector.y) {
                    node->output->direction.vector.x = -deltaZ;
                    node->output->direction.vector.z = deltaX;
                } else {
                    node->output->direction.vector.x = scratch.x;
                    node->output->direction.vector.z = scratch.z;
                }
            }
            contactFound = 1;
        }
        if (bestChannel != -1) {
            PointContactChannel *best = contactChannelAt(bestChannel);

            node->output->contact = *best->points;
            if (best->pointCount == 0) {
                s32 firstPoint = D_005C11C0[7] + 16;

                node->writeback[1] = (u32) -firstPoint >> 4;
            } else {
                node->writeback[1] = 30000;
            }
            node->output->direction.words[1] = 0;
            MMathNormalizeVector2(&scratch, &node->output->direction.vector);
            node->output->direction.vector.x = scratch.x;
            node->output->direction.vector.z = scratch.z;
            node->output->direction.vector.w = 1.0f;
            xglVectorScaleXYZ(&scratch, &scratch, node->radius * 1.2f);
            node->output->offset.vector.x = scratch.x;
            node->output->offset.vector.z = ((ScratchView *) &scratch)->vector.z;
            node->output->offset.vector.w = node->sideSign;
            node->sideSign = -node->sideSign;
            MMathNormalizeVector2(&node->output->normal.vector, &node->output->normal.vector);
            node->output->normal.vector.x = contactChannelAt(bestChannel)->points->x;
            node->output->normal.vector.y = contactChannelAt(bestChannel)->points->y;
            node->output->normal.vector.z = contactChannelAt(bestChannel)->points->z;
            node->output->normal.vector.w = 6.0f;
        } else if (bestSegment != -1) {
            PointContactSegment *best = contactSegmentAt(bestSegment);
            s32 firstPoint;

            node->output->contact = *best->fromPoint;
            firstPoint = D_005C11C0[7] + 16;
            node->writeback[1] = ((u32) best->pointRef - firstPoint) >> 4;
            node->output->direction.words[1] = 0;
            MMathNormalizeVector2(&scratch, &node->output->direction.vector);
            node->output->direction.vector.x = scratch.x;
            node->output->direction.vector.z = scratch.z;
            node->output->direction.vector.w = 1.0f;
            xglVectorScaleXYZ(&scratch, &scratch, node->radius * 1.2f);
            node->output->offset.vector.x = scratch.x;
            node->output->offset.vector.z = ((ScratchView *) &scratch)->vector.z;
            node->output->offset.vector.w = node->sideSign;
            node->sideSign = -node->sideSign;
            MMathNormalizeVector2(&node->output->normal.vector, &node->output->normal.vector);
            node->output->normal.vector.x = contactSegmentAt(bestSegment)->fromPoint->x;
            node->output->normal.vector.y = contactSegmentAt(bestSegment)->fromPoint->y;
            node->output->normal.vector.z = contactSegmentAt(bestSegment)->fromPoint->z;
            node->output->normal.vector.w = 6.0f;
        }
        flags = node->flags;
    }
    if (contactFound) {
        if (!(flags & 0x20000)) {
            trackProbeActorStep((TrackProbeActor *) node);
            flags = node->flags;
        }
    } else if (flags & 0x10000) {
        node->flags = flags | 0x80000;
        flags = node->flags;
    } else if (flags & 0x20000) {
        node->flags = flags & 0xF000;
        flags = node->flags;
    }
    phaseBits = flags & 0xFFF;
    if (flags & 0xFFFF0000) {
        if (phaseBits >= 2) {
            node->flags = (flags | 0x100000) & 0xFFFFF000;
            flags = node->flags;
        }
    } else {
        node->flags = flags & 0xF000;
        flags = node->flags;
    }
    if (flags & 0x200000) {
        node->flags = flags & 0xFFFF;
    }
}

typedef struct TrackPose {
    DoublewordAlignedVector4 position;
} TrackPose;

/* kept apart: +0x6A cursorA is u16 here and +0x70 trackPoint is s16 where TrackActor has startKey */
typedef struct TrackActorAim {
    u8 unk_00[0xC];
    f32 radiusCopy; /* +0x0C */
    u8 unk_10[0x1C - 0x10];
    f32 radiusSquared; /* +0x1C */
    s32 syncedValue;   /* +0x20 */
    s32 id;            /* +0x24 */
    u8 unk_28[0x2C - 0x28];
    s32 actorFlags;    /* +0x2C */
    TrackOwner *owner; /* +0x30 */
    u8 unk_34[0x40 - 0x34];
    Vector4 *fromVector; /* +0x40 */
    Vector4 *toVector;   /* +0x44 */
    u8 unk_48[0x4C - 0x48];
    TrackKey *track; /* +0x4C: TrackKey array */
    u8 unk_50[0x54 - 0x50];
    Vector4 *targetVector; /* +0x54 */
    u8 unk_58[0x64 - 0x58];
    f32 threshold; /* +0x64 */
    u8 unk_68[0x6A - 0x68];
    u16 cursorA; /* +0x6A */
    u8 unk_6C[0x6E - 0x6C];
    s16 cursorB;    /* +0x6E */
    s16 trackPoint; /* +0x70 */
    u8 unk_72[0x78 - 0x72];
    s32 stateFlags;  /* +0x78 */
    f32 scale;       /* +0x7C */
    s32 motionFlags; /* +0x80 */
    u8 unk_84[0x86 - 0x84];
    s16 trackIndex; /* +0x86 */
    u8 unk_88[0x90 - 0x88];
    DoublewordAlignedVector4 scratch; /* +0x90 */
    Vector4 *selectedVector;          /* +0xA0 */
    s32 cursorFlags;                  /* +0xA4 */
} TrackActorAim;

static inline void vu0SubVectorXYZ12(Vector4 *difference, const Vector4 *minuend,
                                     const Vector4 *subtrahend) {
    __asm__ __volatile__("lqc2 vf1, 0(%4)\n\tlqc2 vf2, 0(%5)\n\tvsub.xyz vf1, vf1, vf2\n\tsqc2 vf1, 0(%6)"
                         : "=m"(difference->x), "=m"(difference->y), "=m"(difference->z),
                           "=m"(difference->w)
                         : "r"(minuend), "r"(subtrahend), "r"(difference));
}

/*
 * Per-tick aim update of a TrackActorAim: computes the unit direction in
 * scratch from the from/target/track vectors (VU0 sub, then normalize), zeroes
 * the stored position when stateFlags bit 4 is set, and copies scratch to the
 * position record unless motion (motionFlags 0x4000) asks for a blended step.
 */
void func_00278DE8(TrackActorAim *actor) {
    f32 dotProduct;
    f32 scratchLengthSquared;
    f32 zeroDot;
    f32 scale;
    f32 zeroAtStop;
    f32 zeroScratch;
    Vector4 *toVector;
    s32 motionFlagSet;
    s32 stateFlagsCopy;

    actor->cursorA = actor->cursorA + 1;
    if ((s16) actor->cursorA >= 1000) {
        actor->cursorA = 1000;
        actor->cursorFlags |= 0x1000;
    }
    if (actor->stateFlags & 4) {
        zeroAtStop = 0.0f;
        ((TrackPose *) &actor->syncedValue)->position.z = zeroAtStop;
        ((TrackPose *) &actor->syncedValue)->position.y = zeroAtStop;
        ((TrackPose *) &actor->syncedValue)->position.x = zeroAtStop;
        ((DoublewordVector4 *) &actor->scratch)->words[1] =
            ((DoublewordVector4 *) &actor->syncedValue)->words[1];
        ((DoublewordVector4 *) &actor->scratch)->words[0] =
            ((DoublewordVector4 *) &actor->syncedValue)->words[0];
        return;
    }
    if (actor->stateFlags & 0x20000) {
        vu0SubVectorXYZ12(&actor->scratch, actor->targetVector, actor->fromVector);
        MMathNormalizeVector2(&actor->scratch, &actor->scratch);
        actor->selectedVector = actor->targetVector;
        actor->motionFlags &= 0xFFFBFFFF;
    } else if (actor->cursorB == 0) {
        toVector = actor->toVector;
        vu0SubVectorXYZ12(&actor->scratch, toVector, actor->fromVector);
        actor->selectedVector = toVector;
        scratchLengthSquared = actor->scratch.x * actor->scratch.x + actor->scratch.z * actor->scratch.z;
        ((union {
             u16 value;
             s32 alias;
         } *) &actor->cursorA)
            ->value = 0;
        if (actor->motionFlags & 0x40000) {
            dotProduct = actor->scratch.x * ((TrackPose *) &actor->syncedValue)->position.x +
                  actor->scratch.z * ((TrackPose *) &actor->syncedValue)->position.z;
            zeroDot = 0.0f;
            if (dotProduct < zeroDot) {
                ((TrackPose *) &actor->syncedValue)->position.z = zeroDot;
                actor->cursorFlags |= 0x2000;
                ((TrackPose *) &actor->syncedValue)->position.y = zeroDot;
                ((TrackPose *) &actor->syncedValue)->position.x = zeroDot;
            }
        } else {
            actor->motionFlags |= 0x40000;
        }
        if (scratchLengthSquared < actor->threshold) {
            zeroScratch = 0.0f;
            actor->scratch.w = zeroScratch;
            actor->scratch.z = zeroScratch;
            actor->scratch.y = zeroScratch;
            actor->scratch.x = zeroScratch;
            ((DoublewordVector4 *) &actor->syncedValue)->words[0] =
                ((DoublewordVector4 *) &actor->scratch)->words[0];
            ((DoublewordVector4 *) &actor->syncedValue)->words[1] =
                ((DoublewordVector4 *) &actor->scratch)->words[1];
            actor->cursorFlags |= 0x200;
            return;
        }
        MMathNormalizeVector2(&actor->scratch, &actor->scratch);
    } else {
        vu0SubVectorXYZ12(&actor->scratch, &((DoublewordAlignedVector4 *) actor->track)[actor->trackPoint],
                          actor->fromVector);
        MMathNormalizeVector2(&actor->scratch, &actor->scratch);
        actor->selectedVector = &((DoublewordAlignedVector4 *) actor->track)[actor->trackPoint];
        actor->motionFlags &= 0xFFFBFFFF;
    }
    stateFlagsCopy = actor->stateFlags;
    /* kept: the empty do/while(0) orders the two loads below (checked) */
    do {
    } while (0);
    motionFlagSet = actor->motionFlags & 0x4000;
    /* kept: both arms below are the same blend (the match needs the two copies) */
    if (stateFlagsCopy < 0) {
        if (motionFlagSet != 0) {
            scale = actor->scale;
            vu0SubVectorXYZ12(&actor->scratch, &actor->scratch,
                              &((TrackPose *) &actor->syncedValue)->position);
            xglVectorScaleAddXYZ(&((TrackPose *) &actor->syncedValue)->position, &actor->scratch, scale,
                                 &((TrackPose *) &actor->syncedValue)->position);
            MMathNormalizeVector2(&((TrackPose *) &actor->syncedValue)->position,
                                  &((TrackPose *) &actor->syncedValue)->position);
            ((DoublewordVector4 *) &actor->scratch)->words[0] =
                ((DoublewordVector4 *) &actor->syncedValue)->words[0];
            ((DoublewordVector4 *) &actor->scratch)->words[1] =
                ((DoublewordVector4 *) &actor->syncedValue)->words[1];
            return;
        }
        ((DoublewordVector4 *) &actor->syncedValue)->words[0] =
            ((DoublewordVector4 *) &actor->scratch)->words[0];
        ((DoublewordVector4 *) &actor->syncedValue)->words[1] =
            ((DoublewordVector4 *) &actor->scratch)->words[1];
    } else {
        if (motionFlagSet != 0) {
            scale = actor->scale;
            vu0SubVectorXYZ12(&actor->scratch, &actor->scratch,
                              &((TrackPose *) &actor->syncedValue)->position);
            xglVectorScaleAddXYZ(&((TrackPose *) &actor->syncedValue)->position, &actor->scratch, scale,
                                 &((TrackPose *) &actor->syncedValue)->position);
            MMathNormalizeVector2(&((TrackPose *) &actor->syncedValue)->position,
                                  &((TrackPose *) &actor->syncedValue)->position);
            ((DoublewordVector4 *) &actor->scratch)->words[0] =
                ((DoublewordVector4 *) &actor->syncedValue)->words[0];
            ((DoublewordVector4 *) &actor->scratch)->words[1] =
                ((DoublewordVector4 *) &actor->syncedValue)->words[1];
            return;
        }
        ((DoublewordVector4 *) &actor->syncedValue)->words[0] =
            ((DoublewordVector4 *) &actor->scratch)->words[0];
        ((DoublewordVector4 *) &actor->syncedValue)->words[1] =
            ((DoublewordVector4 *) &actor->scratch)->words[1];
    }
}

static PointSegment * gPointSegmentTable;
static ChannelEntry * gStreamChannelTable;
u8 *auxBufferGet();

/*
 * Clears the point segment table (32 records) and the channel table (32 entries)
 * in the aux buffer, then initialises the stream block D_005C11C0 for 32 channels.
 */
void pointSegmentSystemInit(void) {
    s32 i;
    ChannelEntry *channels;

    gPointSegmentTable = (PointSegment *) auxBufferGet();
    channels = (ChannelEntry *) ((u8 *) gPointSegmentTable + 0x1600);
    gStreamChannelTable = channels;
    for (i = 31; i >= 0; i--) {
        gPointSegmentTable[i].segmentBits = 0;
    }
    channels = gStreamChannelTable;
    for (i = 31; i >= 0; i--) {
        channels[i].active = 0;
    }
    i = 0x20;
    D_005C11C0[12] = -1;
    D_005C11C0[14] = i;
    D_005C11C0[15] = i;
    /* kept: D_005C11C0 is the static s32[7] block; the callee reads it as the MapCollisionObject it was set up as */
    func_002A70E8((MapCollisionObject *) D_005C11C0);
    *(s16 *) ((u8 *) D_005C11C0 + 0xA) = 0x4000;
}

/*
 * Buffer variant of pointSegmentSystemInit: 32 point segments, 128 channel entries, and
 * the stream block for 128 channels. Returns the end of the channel table.
 */
ChannelEntry *pointSegmentSystemInitBuffer(u8 *auxBuffer) {
    s32 i;
    ChannelEntry *channels;

    gPointSegmentTable = (PointSegment *) auxBuffer;
    channels = (ChannelEntry *) (auxBuffer + 0x1600);
    gStreamChannelTable = channels;
    for (i = 31; i >= 0; i--) {
        gPointSegmentTable[i].segmentBits = 0;
    }
    channels = gStreamChannelTable;
    for (i = 127; i >= 0; i--) {
        channels[i].active = 0;
    }
    i = 0x80;
    D_005C11C0[12] = -1;
    D_005C11C0[14] = 0x20;
    D_005C11C0[15] = i;
    /* kept: D_005C11C0 is the static s32[7] block; the callee reads it as the MapCollisionObject it was set up as */
    func_002A70E8((MapCollisionObject *) D_005C11C0);
    *(s16 *) ((u8 *) D_005C11C0 + 0xA) = 0x4000;
    return gStreamChannelTable + 128;
}

/*
 * Allocates the first free point segment (segmentBits == 0), links it to
 * linkedSegment and sets its anchors from anchorIndex. Returns the slot, or -1.
 */
s32 pointSegmentAllocate(s32 linkedSegment, s32 anchorIndex) {
    s32 i;
    PointSegment *segment;

    for (i = 0; i < 32; i++) {
        segment = &((PointSegment *) gPointSegmentTable)[i];
        if (segment->segmentBits == 0) {
            if (linkedSegment == 0) {
                segment->linkedSegment = 0;
                segment->anchorA = 0;
                segment->anchorB = 0;
                segment->anchorC = 0;
            } else {
                segment->linkedSegment = linkedSegment;
                segment->anchorB = linkedSegment + anchorIndex * 16 - 160;
                segment->anchorA = linkedSegment + anchorIndex * 16;
                segment->anchorC = linkedSegment + (anchorIndex << 4) + (anchorIndex << 1) - 20;
            }
            segment->indexOffset = (unsigned int) anchorIndex - 20;
            segment->scale = 0.5f;
            segment->segmentBits = 0x20006;
            segment->limit = i + 1;
            segment->startKey = 0;
            segment->endKey = 0;
            segment->cursorB = 0;
            segment->waitTicks = 0;
            segment->cursorG = 0;
            segment->trackIndex = 0;
            segment->cursorWord = 0;
            segment->cursorA = 0;
            segment->anchor.x = segment->anchor.y = segment->anchor.w = 0.0f;
            segment->anchor.z = 1.0f;
            return i;
        }
    }
    return -1;
}

/*
 * Resets one point segment to the default cursor state (cursorF 1, segmentBits
 * 0x20002, anchor zeroed, scale 0.5).
 */
void pointSegmentReset(s32 pointSegmentIndex) {
    f32 zeroAnchor = 0.0f;
    s32 offset = pointSegmentIndex * sizeof(PointSegment);
    PointSegment *segment =
        (PointSegment *) (offset + (s32) ((PointSegment *) gPointSegmentTable));
    segment->cursorF = 1;
    segment->segmentBits = 0x20002;
    segment->startKey = 0;
    segment->endKey = 0;
    segment->cursorB = 0;
    segment->cursorWord = 0;
    segment->cursorA = 0;
    segment->waitTicks = 0;
    segment->cursorG = 0;
    segment->trackIndex = 0;
    segment->anchor.z = zeroAnchor;
    segment->anchor.w = zeroAnchor;
    segment->anchor.y = zeroAnchor;
    segment->anchor.x = zeroAnchor;
    segment->subRecordWord = 0;
    segment->scale = 0.5f;
}

void pointSegmentClearFlags(s32 pointSegmentIndex) {
    gPointSegmentTable[pointSegmentIndex].segmentBits = 0;
}

void pointContactProbe(PointContactSegment *node);

/*
 * One tick of the point segment table: syncs the owner state of the stream channels,
 * then advances each live segment (reseed, tick, flags) and runs the contact probe
 * pointContactProbe, the aim and the cursor step on the live list.
 */
void pointSegmentsTick(void) {
    s16 liveList[32];
    s16 liveCount;
    s32 i;

    if (streamSchedulerTick() == 0) {
        return;
    }
    for (i = 0; i < (u32) D_005C11C0[15]; i++) {
        trackActorSyncOwnerState((TrackActor *) &gStreamChannelTable[i]);
    }
    for (i = 0, liveCount = 0; i < 32; i++) {
        PointSegment *segment = &gPointSegmentTable[i];

        if (!(segment->segmentBits & 2)) {
            continue;
        }
        if (!(segment->segmentBits & 1)) {
            continue;
        }
        func_002779A8((TrackActorLinked *) segment);
        if (segment->valueA == 0 || segment->valueB == 0) {
            continue;
        }
        if (segment->segmentBits & 0x20000) {
            if (D_005C11C0[12] >= i) {
                trackActorReseed((TrackActorReseed *) segment);
                D_005C11C0[12] += 32;
            } else {
                segment->subRecordWord |= 0x4000;
                continue;
            }
        } else {
            if (segment->segmentBits & 0x10000000) {
                func_00277718((TrackActorPhase *) segment);
            }
            if (segment->segmentBits & 0x100000) {
                trackActorTick((TrackActor *) segment);
            }
        }
        func_00277F70((TrackActor *) segment);
        if (segment->cursorWord & 0x100000) {
            segment->cursorWord = segment->cursorWord & 0xFFFF;
            segment->segmentBits |= 0x20000;
        }
        liveCount++;
        liveList[liveCount - 1] = i;
    }
    for (i = 0; i < liveCount; i++) {
        PointSegment *segment = &gPointSegmentTable[liveList[i]];

        pointContactProbe(segment);
        func_00278DE8((TrackActorAim *) segment);
        func_00277E48((TrackActorCursorStep *) segment);
    }
}

typedef struct TrackOwnerFull {
    u8 unk_00[0x20];
    f32 positionX; /* +0x20 */
    u8 unk_24[0x6A0 - 0x24];
    s32 ownerValue; /* +0x6A0 */
    u8 unk_6A4[0x6CC - 0x6A4];
    f32 boundRadius; /* +0x6CC */
} TrackOwnerFull;

typedef struct PointSegmentFull {
    Vector4 origin; /* +0x00 */
    u8 unk_10[0x20 - 0x10];
    f32 resetValues[4];      /* +0x20 */
    TrackOwnerFull *owner;   /* +0x30 */
    Vector4 *link;           /* +0x34 */
    s32 valueA;              /* +0x38 */
    s32 valueB;              /* +0x3C */
    Vector4 *fromPoint;      /* +0x40 */
    Vector4 *toPoint;        /* +0x44 */
    Vector4 *pendingToPoint; /* +0x48 */
    s32 linkedSegment;       /* +0x4C */
    u8 unk_50[0x5C - 0x50];
    f32 rangeSquared;  /* +0x5C */
    f32 radius;        /* +0x60 */
    f32 radiusSquared; /* +0x64 */
    s16 limit;         /* +0x68 */
    s16 cursorA;       /* +0x6A */
    u8 unk_6C[0x6E - 0x6C];
    s16 cursorB;      /* +0x6E */
    s16 cursor;       /* +0x70 */
    s16 lastCursor;   /* +0x72 */
    s16 cursorC;      /* +0x74 */
    s16 initialized;  /* +0x76 */
    s32 flags;        /* +0x78 */
    f32 scale;        /* +0x7C */
    s32 segmentBits;  /* +0x80 */
    s16 cursorMirror; /* +0x84 */
    s16 trackIndex;   /* +0x86 */
    u8 unk_88[0x90 - 0x88];
    struct {
        f32 x; /* +0x90 */
        f32 y; /* +0x94 */
        f32 z; /* +0x98 */
        u8 unk_0C[0x14 - 0x0C];
        s32 flags; /* +0xA4 */
        u8 unk_18[0x20 - 0x18];
    } subRecord; /* +0x90 */
} PointSegmentFull;

typedef struct ChannelEntryFull {
    u8 unk_00[0x20];
    s32 linkedValue;      /* +0x20 */
    Vector4 *linkedPoint; /* +0x24 */
    u8 unk_28[0x2C - 0x28];
    s32 active; /* +0x2C */
    u8 unk_30[0x10];
} ChannelEntryFull;

typedef struct PointSegmentPoolView {
    PointSegmentFull *records;
} PointSegmentPoolView;

/* The PointSegment table viewed as its full records (see PointSegmentFull). */
static inline PointSegmentFull *pointSegmentRecords(void) {
    return ((PointSegmentPoolView *) &gPointSegmentTable)->records;
}

typedef union PointSegmentSource {
    s32 index;
    struct {
        Vector4 *point;
        s32 value;
    } link;
} PointSegmentSource;

/*
 * Fills point segment index from owner. The high nibble of kind selects how the
 * link is read from linkArg: 0x10 a point copied to the origin, 0x20 an optional owner, 0x30 a
 * point pair, 0x40 a linked segment index, 0x50 a stream channel entry.
 */
void pointSegmentInit(s32 index, TrackOwnerFull *owner, void *linkArg, u32 kind, f32 radius) {
    PointSegmentFull *linked;
    TrackOwnerFull *otherOwner;
    f32 zero;
    PointSegmentFull *table;
    ChannelEntryFull *channel;

    if ((kind & 0xF0) == 0x10) {
        pointSegmentRecords()[index].rangeSquared = owner->boundRadius * owner->boundRadius;
        pointSegmentRecords()[index].fromPoint = (Vector4 *) &owner->positionX;
        pointSegmentRecords()[index].owner = owner;
        pointSegmentRecords()[index].radius = owner->boundRadius;
        UnduCheck(linkArg, 0, D_005C11C0);
        table = pointSegmentRecords();
        table[index].valueB = D_005C11C0[0];
        table[index].origin = *(Vector4 *) linkArg;
        table[index].radiusSquared = radius * radius;
        table[index].toPoint = (Vector4 *) &table[index];
        table[index].valueA = owner->ownerValue;
    } else if ((kind & 0xF0) == 0x20) {
        pointSegmentRecords()[index].rangeSquared = owner->boundRadius * owner->boundRadius;
        pointSegmentRecords()[index].fromPoint = (Vector4 *) &owner->positionX;
        pointSegmentRecords()[index].valueA = owner->ownerValue;
        pointSegmentRecords()[index].radius = owner->boundRadius;
        pointSegmentRecords()[index].owner = owner;
        otherOwner = linkArg;
        if (otherOwner != 0) {
            pointSegmentRecords()[index].link = (Vector4 *) otherOwner;
            pointSegmentRecords()[index].toPoint = (Vector4 *) &otherOwner->positionX;
            pointSegmentRecords()[index].valueB = otherOwner->ownerValue;
        } else {
            pointSegmentRecords()[index].link = 0;
        }
        pointSegmentRecords()[index].radiusSquared = radius * radius;
    } else if ((kind & 0xF0) == 0x40) {
        table = pointSegmentRecords();
        linked = &table[*(s32 *) linkArg];
        pointSegmentRecords()[index].fromPoint = (Vector4 *) &owner->positionX;
        pointSegmentRecords()[index].rangeSquared = owner->boundRadius * owner->boundRadius;
        pointSegmentRecords()[index].valueA = owner->ownerValue;
        pointSegmentRecords()[index].radius = owner->boundRadius;
        pointSegmentRecords()[index].toPoint = linked->fromPoint;
        pointSegmentRecords()[index].valueB = linked->valueA;
        pointSegmentRecords()[index].owner = owner;
        *(s32 *) &pointSegmentRecords()[index].link = (s32) linked;
        pointSegmentRecords()[index].radiusSquared = radius * radius;
    } else if ((kind & 0xF0) == 0x30) {
        pointSegmentRecords()[index].fromPoint = (Vector4 *) &owner->positionX;
        pointSegmentRecords()[index].owner = owner;
        pointSegmentRecords()[index].toPoint = ((PointSegmentSource *) linkArg)->link.point;
        pointSegmentRecords()[index].valueB = (s32) ((Vector4 **) linkArg)[1];
        pointSegmentRecords()[index].rangeSquared = owner->boundRadius * owner->boundRadius;
        pointSegmentRecords()[index].radius = owner->boundRadius;
        pointSegmentRecords()[index].valueA = owner->ownerValue;
        pointSegmentRecords()[index].radiusSquared = radius * radius;
    } else if ((kind & 0xF0) == 0x50) {
        channel = &((ChannelEntryFull *) gStreamChannelTable)[(s32) * (Vector4 **) linkArg];
        pointSegmentRecords()[index].fromPoint = (Vector4 *) &owner->positionX;
        pointSegmentRecords()[index].rangeSquared = owner->boundRadius * owner->boundRadius;
        pointSegmentRecords()[index].valueB = channel->linkedValue;
        pointSegmentRecords()[index].radius = owner->boundRadius;
        pointSegmentRecords()[index].toPoint = channel->linkedPoint;
        pointSegmentRecords()[index].valueA = owner->ownerValue;
        pointSegmentRecords()[index].owner = owner;
        *(s32 *) &pointSegmentRecords()[index].link = (s32) channel;
        pointSegmentRecords()[index].radiusSquared = radius * radius;
    }
    pointSegmentRecords()[index].initialized = 1;
    pointSegmentRecords()[index].segmentBits = kind | 0x20002;
    pointSegmentRecords()[index].subRecord.flags = 0x4000;
    zero = 0.0f;
    pointSegmentRecords()[index].cursor = 0;
    pointSegmentRecords()[index].lastCursor = 0;
    pointSegmentRecords()[index].cursorB = 0;
    pointSegmentRecords()[index].flags = 0;
    pointSegmentRecords()[index].cursorA = 0;
    pointSegmentRecords()[index].cursorC = 0;
    pointSegmentRecords()[index].cursorMirror = 0;
    pointSegmentRecords()[index].trackIndex = 0;
    pointSegmentRecords()[index].resetValues[2] = zero;
    pointSegmentRecords()[index].resetValues[3] = zero;
    pointSegmentRecords()[index].resetValues[1] = zero;
    pointSegmentRecords()[index].resetValues[0] = zero;
    pointSegmentRecords()[index].subRecord.z = zero;
    pointSegmentRecords()[index].subRecord.y = zero;
    pointSegmentRecords()[index].subRecord.x = zero;
    pointSegmentRecords()[index].scale = 0.5f;
}

typedef struct PointSegmentLocal {
    u8 unk_00[0x40];
    s32 fromPoint;      /* +0x40 */
    s32 toPoint;        /* +0x44 */
    s32 pendingToPoint; /* +0x48 */
    s32 linkedSegment;  /* +0x4C */
    u8 unk_50[0x68 - 0x50];
    s16 limit; /* +0x68 */
    u8 unk_6A[0x6C - 0x6A];
    s16 pointCount; /* +0x6C */
    s16 ringFlag;   /* +0x6E */
    u16 pointBegin; /* +0x70 */
    s16 pointEnd;   /* +0x72 */
    u8 unk_74[0x7C - 0x74];
    f32 scale;       /* +0x7C */
    s32 segmentBits; /* +0x80: read as a 64-bit word by the length and scale paths */
    u8 unk_84[0x90 - 0x84];
    u8 subRecord[0x20]; /* +0x90 */
} PointSegmentLocal;

f32 xglPointLength();

/*
 * Length of a point segment when its low segmentBits are 3: the sum of the ring
 * edges (ringFlag set) plus the two end links, or the from-to distance. 0 otherwise.
 */
f32 pointSegmentRingLength(s32 pointSegmentIndex) {
    PointSegmentLocal *pointSegment;
    f32 lengthSum;
    s32 ringCount;
    s32 pointIndex;
    s32 k;

    lengthSum = 0.0f;
    pointSegment = &((PointSegmentLocal *) gPointSegmentTable)[pointSegmentIndex];
    if ((*(s64 *) &pointSegment->segmentBits & 3) == 3) {
        if (pointSegment->ringFlag != 0) {
            if (pointSegment->pointEnd >= (s16) pointSegment->pointBegin) {
                ringCount = pointSegment->pointEnd - (s16) pointSegment->pointBegin + 1;
            } else {
                ringCount =
                    pointSegment->pointCount - (s16) pointSegment->pointBegin + pointSegment->pointEnd + 1;
            }
            pointIndex = (s16) pointSegment->pointBegin;
            for (k = 0; k < ringCount - 1; k++, pointIndex++) {
                lengthSum += xglPointLength(&((Vector4 *) pointSegment->linkedSegment)[pointIndex],
                                        &((Vector4 *) pointSegment->linkedSegment)[pointIndex + 1]);
            }
            lengthSum +=
                xglPointLength(pointSegment->fromPoint,
                               &((Vector4 *) pointSegment->linkedSegment)[(s16) pointSegment->pointBegin]);
            lengthSum += xglPointLength(pointSegment->toPoint,
                                    &((Vector4 *) pointSegment->linkedSegment)[pointSegment->pointEnd]);
        } else {
            lengthSum = xglPointLength(pointSegment->fromPoint, pointSegment->toPoint);
        }
    }
    return lengthSum;
}

f32 slotRecordGetLength(s32 pointSegmentIndex) {
    f32 pointDistance;
    f32 linkLength;
    PointSegment *pointSegment;

    linkLength = 0.0f;
    pointSegment = &gPointSegmentTable[pointSegmentIndex];
    if ((*(s64 *) &pointSegment->segmentBits & 3) == 3) {
        pointDistance = xglPointLength(pointSegment->fromPoint, pointSegment->toPoint);

        linkLength = pointDistance;
    }
    return linkLength;
}

typedef enum ChannelFlags {
    CHANNEL_FLAGS_NONE = 0
} ChannelFlags;

typedef struct ChannelVec {
    f32 x;
    f32 y;
    f32 z;
    union {
        f32 f;
        ChannelFlags bits;
    } w;
} ChannelVec;

typedef struct ChannelLink {
    ChannelVec *positionRef;  /* +0x00 */
    ChannelVec *directionRef; /* +0x04 */
    ChannelVec *value;        /* +0x08 */
    ChannelVec *target;       /* +0x0C */
} ChannelLink;

typedef struct ChannelSource {
    ChannelVec position;  /* +0x00 */
    ChannelVec direction; /* +0x10 */
    ChannelVec anchorA;   /* +0x20 */
    u8 unk_30[0x50 - 0x30];
    ChannelVec anchorB; /* +0x50 */
    u8 unk_60[0x6A0 - 0x60];
    s32 ownerValue; /* +0x6A0 */
    u8 unk_6A4[0x6CC - 0x6A4];
    f32 boundRadius; /* +0x6CC */
} ChannelSource;

typedef struct ChannelEntryView {
    ChannelVec position;      /* +0x00: w holds the radius */
    ChannelVec direction;     /* +0x10: w holds the squared radius */
    s32 syncedValue;          /* +0x20 */
    ChannelVec *positionRef;  /* +0x24 */
    ChannelVec *directionRef; /* +0x28 */
    ChannelFlags active;      /* +0x2C */
    ChannelSource *owner;     /* +0x30 */
    u8 unk_34[0xC];
} ChannelEntryView;

/*
 * Claims the first inactive entry of the stream channel table (count D_005C11C0[15])
 * for a source with flags kind 0x60 or 0x70 and fills it from the source. Returns
 * the channel index, or -1 when every entry is in use.
 */
s32 streamChannelClaim(ChannelSource *source, s32 flags) {
    unsigned int i;
    ChannelEntryView *entry;
    f32 squared;
    ChannelVec *value;
    ChannelLink *link = (ChannelLink *) source;
    unsigned int offset;

    i = 0;
    if (D_005C11C0[15] != 0) {
        entry = ((ChannelEntryView *) gStreamChannelTable);
        do {
            offset = i << 6;
            if (entry->active == 0) {
                if ((flags & 0xF0) == 0x70) {
                    if (flags & 0x100) {
                        entry->active = flags;
                        entry->positionRef = link->positionRef;
                        entry->directionRef = link->directionRef;
                        value = link->value;
                        entry->direction = *link->target;
                        entry->syncedValue = (s32) value;
                        squared = link->target->x * link->target->x + link->target->z * link->target->z;
                        entry->direction.w.f = squared;
                        entry->position.w.f = __builtin_sqrtf(squared);
                    } else {
                        entry->active = flags;
                        UnduCheck(source, 0, D_005C11C0);
                        entry = (ChannelEntryView *) (offset +
                                                         (int) ((ChannelEntryView *) gStreamChannelTable));
                        entry->position = source->position;
                        entry->direction = source->direction;
                        squared = source->direction.x * source->direction.x +
                                  source->direction.z * source->direction.z;
                        entry->direction.w.f = squared;
                        entry->position.w.f = __builtin_sqrtf(squared);
                        ((ChannelEntryView *) gStreamChannelTable)[i].syncedValue = D_005C11C0[0];
                        ((ChannelEntryView *) gStreamChannelTable)[i].directionRef =
                            &((ChannelEntryView *) gStreamChannelTable)[i].direction;
                        ((ChannelEntryView *) gStreamChannelTable)[i].positionRef =
                            &((ChannelEntryView *) gStreamChannelTable)[i].position;
                    }
                } else if ((flags & 0xF0) == 0x60) {
                    if (flags & 0x100) {
                        entry->active = flags;
                        entry->positionRef = link->positionRef;
                        entry->directionRef = link->directionRef;
                        entry->syncedValue = (s32) link->value;
                        entry->direction.w.f = link->target->w.f * link->target->w.f;
                        entry->position.w.f = link->target->w.f;
                    } else if (flags & 0x200) {
                        entry->active = flags;
                        entry->syncedValue = source->ownerValue;
                        entry->positionRef = &source->anchorA;
                        entry->direction.w.f = source->boundRadius * source->boundRadius;
                        entry->directionRef = &source->anchorB;
                        entry->position.w.f = source->boundRadius;
                        entry->owner = source;
                    } else {
                        ChannelEntryView *slot;

                        UnduCheck(source, 0, D_005C11C0);
                        slot = (ChannelEntryView *) (offset +
                                                        (int) ((ChannelEntryView *) gStreamChannelTable));
                        slot->active = flags;
                        slot->syncedValue = D_005C11C0[0];
                        slot->position = source->position;
                        slot->direction.w.f = source->position.w.f * source->position.w.f;
                        slot->positionRef = &slot->position;
                    }
                }
                return i;
            }
            i++;
            entry++;
        } while (i < D_005C11C0[15]);
    }
    return -1;
}

void channelEntryClearActive(s32 channelIndex) {
    gStreamChannelTable[channelIndex].active = 0;
}

u8 *pointSegmentGetSubRecord(s32 pointSegmentIndex) {
    return gPointSegmentTable[pointSegmentIndex].subRecord;
}

/*
 * Queues a pending vector on a point segment whose kind (segmentBits & 0xF0) is
 * 0x20, 0x30, 0x40 or 0x50: copies source to pendingVector, saves toPoint into
 * pendingToPoint and sets the pending bits 0x20C00.
 */
void func_00279DD8(s32 pointSegmentIndex, Vector4 *newVector) {
    s32 offset = pointSegmentIndex * sizeof(PointSegment);
    s32 kind =
        ((PointSegment *) (offset + (s32) ((PointSegment *) gPointSegmentTable)))->segmentBits &
        0xF0;
    if (kind == 0x20 || kind == 0x40 || kind == 0x30 || kind == 0x50) {
        PointSegment *segment =
            (PointSegment *) (pointSegmentIndex * sizeof(PointSegment) +
                                     (s32) ((PointSegment *) gPointSegmentTable));
        ((DoublewordVector4 *) &segment->pendingVector)->vector = ((DoublewordVector4 *) newVector)->vector;
        segment->pendingToPoint = segment->toPoint;
        segment->segmentBits |= 0x20C00;
        segment->toPoint = (s32) ((Vector4 *) segment + 1);
    }
}

void slotRecordSetFlag800(s32 pointSegmentIndex, s32 isEnabled) {
    if (isEnabled != 0) {
        gPointSegmentTable[pointSegmentIndex].segmentBits |= 0x800;
        return;
    }
    gPointSegmentTable[pointSegmentIndex].segmentBits &= ~0x800;
}

void slotRecordCommitPending(s32 pointSegmentIndex) {
    s32 remainingBits;
    s32 committedTo;
    s32 segmentBits;
    segmentBits = gPointSegmentTable[pointSegmentIndex].segmentBits;
    if (segmentBits & 0x400) {
        committedTo = gPointSegmentTable[pointSegmentIndex].pendingToPoint;
        remainingBits = segmentBits & ~0xC00;
        gPointSegmentTable[pointSegmentIndex].segmentBits = remainingBits;
        gPointSegmentTable[pointSegmentIndex].toPoint = committedTo;
    }
}

/* Copies source into pendingVector when the pending bit 0x400 is set. */
void pointSegmentStorePending(s32 pointSegmentIndex, Vector4 *newVector) {
    s32 offset = pointSegmentIndex * sizeof(PointSegment);
    PointSegment *segment =
        (PointSegment *) (offset + (s32) ((PointSegment *) gPointSegmentTable));
    if (segment->segmentBits & 0x400) {
        segment->pendingVector = *newVector;
    }
}

void slotRecordSetLimit(s32 pointSegmentIndex, s16 limit) {
    if (gPointSegmentTable[pointSegmentIndex].segmentBits & 2) {
        gPointSegmentTable[pointSegmentIndex].limit = limit;
    }
}

/* Sets bit 0x20000 on a point segment whose low segmentBits are 3. */
void func_00279FB8(s32 pointSegmentIndex) {
    s32 offset = pointSegmentIndex * sizeof(PointSegment);
    PointSegment *segment =
        (PointSegment *) (offset + (s32) ((PointSegment *) gPointSegmentTable));
    if ((*(s64 *) &segment->segmentBits & 3) == 3) {
        segment->segmentBits |= 0x20000;
    }
}

void slotRecordSetScale(s32 pointSegmentIndex, f32 scale) {
    if ((*(s64 *) &gPointSegmentTable[pointSegmentIndex].segmentBits & 3) == 3) {
        gPointSegmentTable[pointSegmentIndex].scale = scale;
    }
}

s32 pointSegmentGetLinkedSegment(s32 pointSegmentIndex) {
    return gPointSegmentTable[pointSegmentIndex].linkedSegment;
}
