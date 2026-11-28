/*
 * OV04 original TU 9: 0x00a9a2a0..0x00a9a640 (3 functions)
 */
#include "common.h"
#include "main/sound_driver.h"

#include "ov04/board.h"
#include "ov04/tu014.h"


void func_00A97CD0(int slot, short kind, const Vector4 *position, float scale);

void backgroundFadeUpdate(void)
{
    Vector4 position;

    if (gScreenModeControlStorage.fadeFrame != -1) {
        position.x = 9.5f;
        position.y = 0.0f;
        position.z = 9.5f;
        position.w = 1.0f;
        if (gScreenModeControlStorage.fadeFrame <= 30) {
            gScreenModeControlStorage.fadeColor.x = gScreenModeControlStorage.fadeColor.y
                = gScreenModeControlStorage.fadeColor.z = gScreenModeControlStorage.fadeColor.w
                = 1.0f - gScreenModeControlStorage.fadeFrame / 30.0f;
            if (gScreenModeControlStorage.fadeFrame == 30) {
                func_00A97CD0(5, gScreenModeControlStorage.nextKind, &position, 1.0f);
                gScreenModeControlStorage.soundHandle = soundPlay(-1, 4, gScreenModeControlStorage.nextKind - 44);
            }
            gScreenModeControlStorage.fadeFrame++;
        } else {
            gScreenModeControlStorage.fadeColor.x = gScreenModeControlStorage.fadeColor.y
                = gScreenModeControlStorage.fadeColor.z = gScreenModeControlStorage.fadeColor.w
                = (gScreenModeControlStorage.fadeFrame - 30) / 30.0f;
            if (++gScreenModeControlStorage.fadeFrame >= 60) {
                gScreenModeControlStorage.fadeFrame = -1;
            }
        }
    }
}

void segmentTableLoadPoints(short index);

void backgroundModelSet(short kind)
{
    ScreenModeControl *screen;

    if (kind == gTransformPool->slots[5].kind) {
        return;
    }
    screen = &gScreenModeControlStorage;
    if (screen->soundHandle != -1) {
        func_0018F098(screen->soundHandle);
    }
    screen->nextKind = kind;
    screen->fadeFrame = 0;
    if (kind != -1) {
        segmentTableLoadPoints(kind - 45);
    }
}

typedef signed char s8;
typedef int s32;
typedef float f32;

typedef struct EdgePoint {
    s32 x;
    s32 y;
    s32 z;
    f32 w;
} EdgePoint;

/* Not sure what the three reset vectors between the colours and end points represent. */
typedef struct EdgeVertexBuffer {
    EdgePoint points[7];
    Vector4 colors[8];
    s32 resetVectors[3][4];
    EdgePoint endPoints[6];
} EdgeVertexBuffer;

extern EdgeVertexBuffer D_00AAD0F0;
extern EdgeVertexBuffer D_00AAD270;
extern EdgeVertexBuffer gEdgeVertexBuffers;

/* Sets the defaults of the three edge vertex buffers (0x180 bytes each = 24 homogeneous vertices): zero positions
   with w = 1.0, white 1.0 entries and 0.8 at 0xD0..0xD8. */
void ov04InitEntryDefaults(void)
{
    EdgeVertexBuffer *vertexBuffer;
    s32 edgeBufferPass;

    vertexBuffer = 0;
    edgeBufferPass = 0;
    do {
        switch (edgeBufferPass) {
          case 0:
            vertexBuffer = &D_00AAD0F0;
            break;

          case 2:
            vertexBuffer = &gEdgeVertexBuffers;
            break;

          case 1:
            /* Both branches are needed to preserve the original branch layout. */
            if (vertexBuffer) {
                vertexBuffer = &D_00AAD270;
                break;
            } else {
                vertexBuffer = &D_00AAD270;
                break;
            }
        }

        edgeBufferPass += 1;
        vertexBuffer->points[0].x = 0;
        vertexBuffer->points[0].y = 0;
        vertexBuffer->points[0].z = 0;
        vertexBuffer->points[0].w = 1.0f;
        vertexBuffer->points[1].x = 0;
        vertexBuffer->points[1].y = 0;
        vertexBuffer->points[1].z = 0;
        vertexBuffer->points[1].w = 1.0f;
        vertexBuffer->points[2].x = 0;
        vertexBuffer->points[2].y = 0;
        vertexBuffer->points[2].z = 0;
        vertexBuffer->points[2].w = 1.0f;
        vertexBuffer->points[3].x = 0;
        vertexBuffer->points[3].y = 0;
        vertexBuffer->points[3].z = 0;
        vertexBuffer->points[3].w = 1.0f;
        vertexBuffer->points[4].z = (vertexBuffer->points[4].y = (vertexBuffer->points[4].x = 0));
        vertexBuffer->points[4].w = 1.0f;
        vertexBuffer->points[5].x = 0;
        vertexBuffer->points[5].y = 0;
        vertexBuffer->points[5].z = 0;
        vertexBuffer->points[5].w = 1.0f;
        vertexBuffer->points[6].x = 0;
        vertexBuffer->points[6].y = 0;
        vertexBuffer->points[6].z = 0;
        vertexBuffer->points[6].w = 1.0f;
        vertexBuffer->colors[0].x = 1.0f;
        vertexBuffer->colors[0].y = 1.0f;
        vertexBuffer->colors[0].z = 1.0f;
        vertexBuffer->colors[0].w = 1.0f;
        vertexBuffer->colors[1].x = 1.0f;
        vertexBuffer->colors[1].y = 1.0f;
        vertexBuffer->colors[1].z = 1.0f;
        vertexBuffer->colors[1].w = 1.0f;
        vertexBuffer->colors[2].x = 1.0f;
        vertexBuffer->colors[2].y = 1.0f;
        vertexBuffer->colors[2].z = 1.0f;
        vertexBuffer->colors[2].w = 1.0f;
        vertexBuffer->colors[3].x = 1.0f;
        vertexBuffer->colors[3].y = 1.0f;
        vertexBuffer->colors[3].z = 1.0f;
        vertexBuffer->colors[3].w = 1.0f;
        vertexBuffer->colors[4].x = 1.0f;
        vertexBuffer->colors[4].y = 1.0f;
        vertexBuffer->colors[4].z = 1.0f;
        vertexBuffer->colors[4].w = 1.0f;
        vertexBuffer->colors[5].x = 1.0f;
        vertexBuffer->colors[5].y = 1.0f;
        vertexBuffer->colors[5].z = 1.0f;
        vertexBuffer->colors[5].w = 1.0f;
        vertexBuffer->colors[6].x = 0.8f;
        vertexBuffer->colors[6].y = 0.8f;
        vertexBuffer->colors[6].z = 0.8f;
        vertexBuffer->colors[6].w = 1.0f;
        vertexBuffer->colors[7].x = 1.0f;
        vertexBuffer->colors[7].y = 1.0f;
        vertexBuffer->colors[7].z = 1.0f;
        vertexBuffer->colors[7].w = 1.0f;
        vertexBuffer->resetVectors[0][0] = 0;
        vertexBuffer->resetVectors[0][1] = 0;
        vertexBuffer->resetVectors[0][2] = 0;
        vertexBuffer->resetVectors[0][3] = 0;
        vertexBuffer->resetVectors[1][0] = 0;
        vertexBuffer->resetVectors[1][1] = 0;
        vertexBuffer->resetVectors[1][2] = 0;
        vertexBuffer->resetVectors[1][3] = 0;
        vertexBuffer->resetVectors[2][0] = 0;
        vertexBuffer->resetVectors[2][1] = 0;
        vertexBuffer->resetVectors[2][2] = 0;
        vertexBuffer->resetVectors[2][3] = 0;
        vertexBuffer->endPoints[0].x = 0;
        vertexBuffer->endPoints[0].y = 0;
        vertexBuffer->endPoints[0].z = 0;
        vertexBuffer->endPoints[0].w = 1.0f;
        vertexBuffer->endPoints[1].x = 0;
        vertexBuffer->endPoints[1].y = 0;
        vertexBuffer->endPoints[1].z = 0;
        vertexBuffer->endPoints[1].w = 1.0f;
        vertexBuffer->endPoints[2].x = 0;
        vertexBuffer->endPoints[2].y = 0;
        vertexBuffer->endPoints[2].z = 0;
        vertexBuffer->endPoints[2].w = 1.0f;
        vertexBuffer->endPoints[3].x = 0;
        vertexBuffer->endPoints[3].y = 0;
        vertexBuffer->endPoints[3].z = 0;
        vertexBuffer->endPoints[3].w = 1.0f;
        vertexBuffer->endPoints[4].x = 0;
        vertexBuffer->endPoints[4].y = 0;
        vertexBuffer->endPoints[4].z = 0;
        vertexBuffer->endPoints[4].w = 1.0f;
        vertexBuffer->endPoints[5].x = 0;
        vertexBuffer->endPoints[5].y = 0;
        vertexBuffer->endPoints[5].z = 0;
        vertexBuffer->endPoints[5].w = 1.0f;
    } while (edgeBufferPass < 3);
}
