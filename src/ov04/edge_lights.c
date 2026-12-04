/*
 * OV04 original TU 10: 0x00a9a640..0x00a9a8d8 (4 functions)
 */
#include "common.h"
#include "ov04/edge_lights.h"
#include "ov04/main_calls.h"
#include "ov04/edge_buffer.h"
#include "ov04/get.h"

/* The three edgeBuffers: the current light set, its target and the actors' light set (the third also holds the segment endpoints). */

/* Light set sizes: the seven vectors of the light set (six directions and the view direction) and its three colours. */
#define EDGE_LIGHT_VECTOR_COUNT 7
#define EDGE_LIGHT_COLOR_COUNT 3

/* Each EdgeTriple holds three line segments. */
#define EDGE_TRIPLE_SEGMENT_COUNT 3

typedef struct LineSegment {
    f32 startX;
    f32 startY;
    f32 startZ;
    f32 endX;
    f32 endY;
    f32 endZ;
} LineSegment;

typedef struct EdgeTriple {
    LineSegment lineSegments[EDGE_TRIPLE_SEGMENT_COUNT];
} EdgeTriple;

/* Index of the first end vertex in EdgeVertexBuffer.vertices: starts are 0..2, ends 7..9 (see edge_buffer.h). */
#define EDGE_SEGMENT_END_VERTEX 7

extern EdgeTriple gEdgeTripleTable[];

/* Moves the current light set (edgeBuffers[0]) towards the target one (edgeBuffers[1]) by 4.0 per call:
   the seven direction vectors and the first three colours. Called from the loop of tu020 (loading screen). */
void lightSetApproachTarget(void)
{
    EdgeVertexBuffer *currentLights;
    EdgeVertexBuffer *targetLights;
    s32 i;

    currentLights = &gScreenModeControlStorage.edgeBuffers[EDGE_BUFFER_CURRENT];
    targetLights = currentLights + 1;
    for (i = 0; i < EDGE_LIGHT_VECTOR_COUNT; i++) {
        currentLights->lightVectors[i][0] = floatApproach(currentLights->lightVectors[i][0], targetLights->lightVectors[i][0], 4.0f);
        currentLights->lightVectors[i][1] = floatApproach(currentLights->lightVectors[i][1], targetLights->lightVectors[i][1], 4.0f);
        currentLights->lightVectors[i][2] = floatApproach(currentLights->lightVectors[i][2], targetLights->lightVectors[i][2], 4.0f);
    }
    for (i = 0; i < EDGE_LIGHT_COLOR_COUNT; i++) {
        currentLights->light.colors[i][0] = floatApproach(currentLights->light.colors[i][0], targetLights->light.colors[i][0], 4.0f);
        currentLights->light.colors[i][1] = floatApproach(currentLights->light.colors[i][1], targetLights->light.colors[i][1], 4.0f);
        currentLights->light.colors[i][2] = floatApproach(currentLights->light.colors[i][2], targetLights->light.colors[i][2], 4.0f);
        currentLights->light.colors[i][3] = floatApproach(currentLights->light.colors[i][3], targetLights->light.colors[i][3], 4.0f);
    }
}

/* Normalizes (x, y, z) and stores it as direction index of the target light set (edgeBuffers[1]), with w = 1. */
void lightSetTargetDirection(s16 directionIndex, f32 x, f32 y, f32 z)
{
    Vector4 directionInput;
    Vector4 normalizedDirection;
    EdgeVertexBuffer *targetLights;

    targetLights = &gScreenModeControlStorage.edgeBuffers[EDGE_BUFFER_TARGET];

    directionInput.x = x;
    directionInput.y = y;
    directionInput.z = z;
    normalizedDirection = *MMathNormalizeVector2(&directionInput, &directionInput);
    targetLights->light.directions[directionIndex][0] = normalizedDirection.x;
    targetLights->light.directions[directionIndex][1] = normalizedDirection.y;
    targetLights->light.directions[directionIndex][2] = normalizedDirection.z;
    targetLights->light.directions[directionIndex][3] = 1.0f;
}

/* Stores (x, y, z) with alpha 1 as colour index of the target light set (edgeBuffers[1]). */
void lightSetTargetColor(s16 colorIndex, f32 x, f32 y, f32 z)
{
    EdgeVertexBuffer *targetLights = &gScreenModeControlStorage.edgeBuffers[EDGE_BUFFER_TARGET];

    targetLights->light.colors[colorIndex][0] = x;
    targetLights->light.colors[colorIndex][1] = y;
    targetLights->light.colors[colorIndex][2] = z;
    targetLights->light.colors[colorIndex][3] = 1.0f;
}

/* Copies the three line segments of gEdgeTripleTable[edgeTripleIndex] into edgeBuffers[2].vertices: the start
   points in vertices 0..2 and the end points in vertices 7..9. */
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

    vertexOut = gScreenModeControlStorage.edgeBuffers[EDGE_BUFFER_ACTOR].vertices;
    edgeSegment = gEdgeTripleTable[edgeTripleIndex].lineSegments;
    for (i = 0; i < EDGE_TRIPLE_SEGMENT_COUNT; i++) {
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
        vertexOut[EDGE_SEGMENT_END_VERTEX].x = endX;
        vertexOut[EDGE_SEGMENT_END_VERTEX].y = endY;
        vertexOut[EDGE_SEGMENT_END_VERTEX].z = endZ;
        vertexOut->w = 1.0f;
        vertexOut[EDGE_SEGMENT_END_VERTEX].w = 1.0f;
        vertexOut++;
    }
}
