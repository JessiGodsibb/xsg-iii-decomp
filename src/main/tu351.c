#include "common.h"
#include "shared.h"

#include "main/tu352.h"
typedef unsigned char u8;

typedef int s32;

typedef float f32;

#include "main/undulate.h"
#include "main/tu351.h"

unsigned char gMapCollisionObjectStorage[48];

/* The collision object at gMapCollisionObjectStorage, typed by MapCollisionObject of include/main/tu352.h. */
#define gMapCollisionObject (*(MapCollisionObject *) gMapCollisionObjectStorage)

void mapProbeInitDefault(void) {
    MapRecordGroup *probeBlock;

    func_002A70E8(&gMapCollisionObject);
    gMapCollisionObject.bits = 0x4800;
    probeBlock = func_002A6FA8(0xA00, -1);
    gMapCollisionObject.block = probeBlock;
}

/* Unpacks the four 8-bit channels of colour (top byte first, into x) into dst, each scaled to 0..1. */
void func_002A62E8(Vector4 *outColour, unsigned int colour) {
    float scale = 1.0f / 255.0f;

    outColour->x = ((colour >> 24) & 0xff) * scale;
    outColour->y = ((colour >> 16) & 0xff) * scale;
    outColour->z = ((colour >> 8) & 0xff) * scale;
    outColour->w = (colour & 0xff) * scale;
}

/* A point in world space; xglSegmentProjectRatio reads x and z only. */
typedef struct SegmentPoint {
    f32 x;                              /* +0x0 */
    f32 y;                              /* +0x4 */
    f32 z;                              /* +0x8 */
} SegmentPoint;

/* Ratio t in 0..1 of the projection of point onto the segment start -> end (x and z at +0 and +8). */
f32 xglSegmentProjectRatio(SegmentPoint *segmentStartPoint, SegmentPoint *segmentEndPoint, SegmentPoint *point)
{
  f32 startX;
  f32 startZ;
  f32 dx;
  f32 dz;
  f32 segmentRatio;
  startX = segmentStartPoint->x;
  startZ = segmentStartPoint->z;
  dx = segmentEndPoint->x - startX;
  dz = segmentEndPoint->z - startZ;
  segmentRatio = ((dx * (point->x - startX)) + (dz * (point->z - startZ))) / ((dx * dx) + (dz * dz));
  if (segmentRatio < 0.0f)
  {
    segmentRatio = 0.0f;
  }
  if (segmentRatio > 1.0f)
  {
    segmentRatio = 1.0f;
  }
  return segmentRatio;
}

void mapProbeInitTimeout(s32 timeout) {
    MapRecordGroup *probeBlock;

    func_002A70E8(&gMapCollisionObject);
    gMapCollisionObject.bits = 0x4800;
    probeBlock = func_002A6FA8(0xA00, timeout);
    gMapCollisionObject.block = probeBlock;
}

typedef struct MapColouredVertex {
    float x;
    float y;
    float z;
    unsigned int colour;
} MapColouredVertex;

f32 UnduCheck(void *, s32, void *);
void xglVectorScaleAdd(Vector4 *, const Vector4 *, float, const Vector4 *);

/* A vertex offset from the probe point: the vector view, or its four floats. */
typedef union VertexOffset {
    Vector4 v;
    f32 f[4];
} VertexOffset;

/* Blends the three vertex colours of the record hit by the probe into out, weighted by the x/z offsets of point.
 * Returns (kind & 0xF) + 1 on a hit, -1 when there is none. */
s32 func_002A64D8(Vector4 *outColour, SegmentPoint *point) {
    MapRecordGroup *hitBlock;
    MapColouredVertex *vertices;
    MapColouredVertex *vertex;
    MapRecord *hitRecord;
    f32 vertexWeight[3];
    Vector4 vertexColour[3];
    VertexOffset vertexOffset[3];
    f32 segmentRatioFirst;
    f32 segmentRatioSecond;
    f32 segmentRatioThird;
    f32 weightSum;
    /* kept: always 0; the 0 store on the last branch and this index decide the emitted order. */
    s32 firstWeight = 0;

    if (gMapCollisionObject.block == 0) {
        outColour->x = 0.0f;
        outColour->y = 0.0f;
        outColour->z = 0.0f;
        outColour->w = 0.0f;
        return -1;
    }
    if (UnduCheck(point, 0, &gMapCollisionObject) == -1000.0f) {
        outColour->x = 0.0f;
        outColour->y = 0.0f;
        outColour->z = 0.0f;
        outColour->w = 0.0f;
        return -1;
    }
    hitRecord = gMapCollisionObject.record;
    if (hitRecord == 0) {
        outColour->x = 0.0f;
        outColour->y = 0.0f;
        outColour->z = 0.0f;
        outColour->w = 0.0f;
    } else {
        hitBlock = gMapCollisionObject.block;
        vertices = (MapColouredVertex *) hitBlock->vertices;
        vertex = &vertices[hitRecord->vertexIndex[0]];
        func_002A62E8(&vertexColour[0], vertex->colour);
        vertex = &vertices[hitRecord->vertexIndex[1]];
        func_002A62E8(&vertexColour[1], vertex->colour);
        vertex = &vertices[hitRecord->vertexIndex[2]];
        func_002A62E8(&vertexColour[2], vertex->colour);
        vertexOffset[0].v.x = vertices[hitRecord->vertexIndex[0]].x - point->x;
        vertexOffset[0].v.z = vertices[hitRecord->vertexIndex[0]].z - point->z;
        vertexOffset[1].v.x = vertices[hitRecord->vertexIndex[1]].x - point->x;
        vertexOffset[1].v.z = vertices[hitRecord->vertexIndex[1]].z - point->z;
        vertexOffset[2].v.x = vertices[hitRecord->vertexIndex[2]].x - point->x;
        vertexOffset[2].v.z = vertices[hitRecord->vertexIndex[2]].z - point->z;
        vertexWeight[0] = vertexOffset[0].v.z * vertexOffset[1].v.x - vertexOffset[0].v.x * vertexOffset[1].v.z;
        vertexWeight[1] = vertexOffset[1].v.z * vertexOffset[2].v.x - vertexOffset[1].v.x * vertexOffset[2].v.z;
        vertexWeight[2] = vertexOffset[2].v.z * vertexOffset[0].v.x - vertexOffset[2].v.x * vertexOffset[0].v.z;
        /* kept: the vertices are read as SegmentPoint (x and z at +0 and +8); the point prototype of main/tu351.h takes SegmentPoint, so one typedef cannot serve both. */
        segmentRatioFirst = xglSegmentProjectRatio((SegmentPoint *) &vertices[hitRecord->vertexIndex[0]],
                                        (SegmentPoint *) &vertices[hitRecord->vertexIndex[1]], point);
        segmentRatioSecond = xglSegmentProjectRatio((SegmentPoint *) &vertices[hitRecord->vertexIndex[1]],
                                        (SegmentPoint *) &vertices[hitRecord->vertexIndex[2]], point);
        segmentRatioThird = xglSegmentProjectRatio((SegmentPoint *) &vertices[hitRecord->vertexIndex[2]],
                                        (SegmentPoint *) &vertices[hitRecord->vertexIndex[0]], point);
        if (vertexWeight[0] != 0.0f) {
            vertexWeight[0] = 1.0f / vertexWeight[0];
        }
        if (vertexWeight[1] != 0.0f) {
            vertexWeight[1] = 1.0f / vertexWeight[1];
        }
        if (vertexWeight[2] != 0.0f) {
            vertexWeight[2] = 1.0f / vertexWeight[2];
            firstWeight = 0;
        }
        weightSum = vertexWeight[0] + vertexWeight[1] + vertexWeight[2];
        vertexWeight[0] = vertexWeight[firstWeight] / weightSum;
        vertexWeight[1] = vertexWeight[1] / weightSum;
        vertexWeight[2] = vertexWeight[2] / weightSum;
        outColour->w = 0.0f;
        outColour->z = 0.0f;
        outColour->y = 0.0f;
        outColour->x = 0.0f;
        xglVectorScaleAdd(outColour, &vertexColour[0], vertexWeight[0] * (1.0f - segmentRatioFirst), outColour);
        xglVectorScaleAdd(outColour, &vertexColour[1], vertexWeight[0] * segmentRatioFirst, outColour);
        xglVectorScaleAdd(outColour, &vertexColour[1], vertexWeight[1] * (1.0f - segmentRatioSecond), outColour);
        xglVectorScaleAdd(outColour, &vertexColour[2], vertexWeight[1] * segmentRatioSecond, outColour);
        xglVectorScaleAdd(outColour, &vertexColour[2], vertexWeight[2] * (1.0f - segmentRatioThird), outColour);
        xglVectorScaleAdd(outColour, &vertexColour[0], vertexWeight[2] * segmentRatioThird, outColour);
        return (gMapCollisionObject.kind & 0xf) + 1;
    }
    return -1;
}
