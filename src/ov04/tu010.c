/*
 * OV04 original TU 10: 0x00a9a640..0x00a9a8d8 (4 functions)
 */
#include "common.h"
#include "ov04/tu010.h"
#include "ov04/main_calls.h"
#include "ov04/edge_buffer.h"
#include "ov04/tu018.h"

typedef struct LineSegment {
    f32 startX;
    f32 startY;
    f32 startZ;
    f32 endX;
    f32 endY;
    f32 endZ;
} LineSegment;

typedef struct EdgeTriple {
    LineSegment lineSegments[3];
} EdgeTriple;

extern EdgeTriple gEdgeTripleTable[];

void lightSetApproachTarget(void)
{
    EdgeVertexBuffer *current;
    EdgeVertexBuffer *target;
    s32 i;

    current = gScreenModeControlStorage.edgeBuffers;
    target = current + 1;
    for (i = 0; i < 7; i++) {
        current->lightVectors[i][0] = floatApproach(current->lightVectors[i][0], target->lightVectors[i][0], 4.0f);
        current->lightVectors[i][1] = floatApproach(current->lightVectors[i][1], target->lightVectors[i][1], 4.0f);
        current->lightVectors[i][2] = floatApproach(current->lightVectors[i][2], target->lightVectors[i][2], 4.0f);
    }
    for (i = 0; i < 3; i++) {
        current->light.colors[i][0] = floatApproach(current->light.colors[i][0], target->light.colors[i][0], 4.0f);
        current->light.colors[i][1] = floatApproach(current->light.colors[i][1], target->light.colors[i][1], 4.0f);
        current->light.colors[i][2] = floatApproach(current->light.colors[i][2], target->light.colors[i][2], 4.0f);
        current->light.colors[i][3] = floatApproach(current->light.colors[i][3], target->light.colors[i][3], 4.0f);
    }
}

void lightSetTargetDirection(s16 index, f32 x, f32 y, f32 z)
{
    Vector4 input;
    Vector4 normalized;
    EdgeVertexBuffer *target;

    target = &gScreenModeControlStorage.edgeBuffers[1];

    input.x = x;
    input.y = y;
    input.z = z;
    normalized = *MMathNormalizeVector2(&input, &input);
    target->light.directions[index][0] = normalized.x;
    target->light.directions[index][1] = normalized.y;
    target->light.directions[index][2] = normalized.z;
    target->light.directions[index][3] = 1.0f;
}

void lightSetTargetColor(s16 index, f32 x, f32 y, f32 z)
{
    EdgeVertexBuffer *target = &gScreenModeControlStorage.edgeBuffers[1];

    target->light.colors[index][0] = x;
    target->light.colors[index][1] = y;
    target->light.colors[index][2] = z;
    target->light.colors[index][3] = 1.0f;
}

void segmentTableLoadPoints(s16 edgeTripleIndex) {
    f32 startX;
    f32 startY;
    f32 startZ;
    f32 endX;
    f32 endY;
    f32 endZ;
    Vector4 *vertexOut;
    LineSegment *edgeSegment;
    s32 i;

    vertexOut = gScreenModeControlStorage.edgeBuffers[2].vertices;
    edgeSegment = gEdgeTripleTable[edgeTripleIndex].lineSegments;
    for (i = 0; i < 3; i++) {
        startX = edgeSegment->startX;
        startY = edgeSegment->startY;
        startZ = edgeSegment->startZ;
        endX = edgeSegment->endX;
        endY = edgeSegment->endY;
        endZ = edgeSegment->endZ;
        edgeSegment++;
        vertexOut->x = startX;
        vertexOut->y = startY;
        vertexOut->z = startZ;
        vertexOut[7].x = endX;
        vertexOut[7].y = endY;
        vertexOut[7].z = endZ;
        vertexOut->w = 1.0f;
        vertexOut[7].w = 1.0f;
        vertexOut++;
    }
}
