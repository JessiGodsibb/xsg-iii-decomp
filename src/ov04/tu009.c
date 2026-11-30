/*
 * OV04 original TU 9: 0x00a9a2a0..0x00a9a640 (3 functions)
 */
#include "common.h"
#include "main/sound_driver.h"

#include "ov04/board.h"
#include "ov04/edge_buffer.h"
#include "ov04/tu014.h"
#include "ov04/tu007.h"
#include "ov04/tu010.h"
#include "ov04/tu009.h"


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
                transformSlotSetup(5, gScreenModeControlStorage.nextKind, &position, 1.0f);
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


void backgroundModelSet(short kind)
{
    if (kind == gTransformPool->slots[5].kind) {
        return;
    }
    if (gScreenModeControlStorage.soundHandle != -1) {
        func_0018F098(gScreenModeControlStorage.soundHandle);
    }
    gScreenModeControlStorage.nextKind = kind;
    gScreenModeControlStorage.fadeFrame = 0;
    if (kind != -1) {
        segmentTableLoadPoints(kind - 45);
    }
}

/* Initializes each 0x180-byte buffer. The colour slots at +0x70 also hold
   segment ends in edgeBuffers[2]. */
void ov04InitEntryDefaults(void)
{
    EdgeVertexBuffer *vertexBuffer;
    s32 edgeBufferPass;

    vertexBuffer = 0;
    edgeBufferPass = 0;
    do {
        switch (edgeBufferPass) {
          case 0:
            vertexBuffer = &gScreenModeControlStorage.edgeBuffers[0];
            break;

          case 2:
            vertexBuffer = &gScreenModeControlStorage.edgeBuffers[2];
            break;

          case 1:
            /* Both branches are needed to preserve the original branch layout. */
            if (vertexBuffer) {
                vertexBuffer = &gScreenModeControlStorage.edgeBuffers[1];
                break;
            } else {
                vertexBuffer = &gScreenModeControlStorage.edgeBuffers[1];
                break;
            }
        }

        edgeBufferPass += 1;
        vertexBuffer->clearBits.directions[0].x = 0;
        vertexBuffer->clearBits.directions[0].y = 0;
        vertexBuffer->clearBits.directions[0].z = 0;
        vertexBuffer->light.directions[0][3] = 1.0f;
        vertexBuffer->clearBits.directions[1].x = 0;
        vertexBuffer->clearBits.directions[1].y = 0;
        vertexBuffer->clearBits.directions[1].z = 0;
        vertexBuffer->light.directions[1][3] = 1.0f;
        vertexBuffer->clearBits.directions[2].x = 0;
        vertexBuffer->clearBits.directions[2].y = 0;
        vertexBuffer->clearBits.directions[2].z = 0;
        vertexBuffer->light.directions[2][3] = 1.0f;
        vertexBuffer->clearBits.directions[3].x = 0;
        vertexBuffer->clearBits.directions[3].y = 0;
        vertexBuffer->clearBits.directions[3].z = 0;
        vertexBuffer->light.directions[3][3] = 1.0f;
        vertexBuffer->clearBits.directions[4].z =
            (vertexBuffer->clearBits.directions[4].y = (vertexBuffer->clearBits.directions[4].x = 0));
        vertexBuffer->light.directions[4][3] = 1.0f;
        vertexBuffer->clearBits.directions[5].x = 0;
        vertexBuffer->clearBits.directions[5].y = 0;
        vertexBuffer->clearBits.directions[5].z = 0;
        vertexBuffer->light.directions[5][3] = 1.0f;
        vertexBuffer->clearBits.viewDirection.x = 0;
        vertexBuffer->clearBits.viewDirection.y = 0;
        vertexBuffer->clearBits.viewDirection.z = 0;
        vertexBuffer->light.viewDirection.w = 1.0f;
        vertexBuffer->light.colors[0][0] = 1.0f;
        vertexBuffer->light.colors[0][1] = 1.0f;
        vertexBuffer->light.colors[0][2] = 1.0f;
        vertexBuffer->light.colors[0][3] = 1.0f;
        vertexBuffer->light.colors[1][0] = 1.0f;
        vertexBuffer->light.colors[1][1] = 1.0f;
        vertexBuffer->light.colors[1][2] = 1.0f;
        vertexBuffer->light.colors[1][3] = 1.0f;
        vertexBuffer->light.colors[2][0] = 1.0f;
        vertexBuffer->light.colors[2][1] = 1.0f;
        vertexBuffer->light.colors[2][2] = 1.0f;
        vertexBuffer->light.colors[2][3] = 1.0f;
        vertexBuffer->light.colors[3][0] = 1.0f;
        vertexBuffer->light.colors[3][1] = 1.0f;
        vertexBuffer->light.colors[3][2] = 1.0f;
        vertexBuffer->light.colors[3][3] = 1.0f;
        vertexBuffer->light.colors[4][0] = 1.0f;
        vertexBuffer->light.colors[4][1] = 1.0f;
        vertexBuffer->light.colors[4][2] = 1.0f;
        vertexBuffer->light.colors[4][3] = 1.0f;
        vertexBuffer->light.colors[5][0] = 1.0f;
        vertexBuffer->light.colors[5][1] = 1.0f;
        vertexBuffer->light.colors[5][2] = 1.0f;
        vertexBuffer->light.colors[5][3] = 1.0f;
        vertexBuffer->light.ambientColor.x = 0.8f;
        vertexBuffer->light.ambientColor.y = 0.8f;
        vertexBuffer->light.ambientColor.z = 0.8f;
        vertexBuffer->light.ambientColor.w = 1.0f;
        vertexBuffer->light.ambientColorLower.x = 1.0f;
        vertexBuffer->light.ambientColorLower.y = 1.0f;
        vertexBuffer->light.ambientColorLower.z = 1.0f;
        vertexBuffer->light.ambientColorLower.w = 1.0f;
        vertexBuffer->clearBits.shadows[0].x = 0;
        vertexBuffer->clearBits.shadows[0].y = 0;
        vertexBuffer->clearBits.shadows[0].z = 0;
        vertexBuffer->clearBits.shadows[0].w = 0;
        vertexBuffer->clearBits.shadows[1].x = 0;
        vertexBuffer->clearBits.shadows[1].y = 0;
        vertexBuffer->clearBits.shadows[1].z = 0;
        vertexBuffer->clearBits.shadows[1].w = 0;
        vertexBuffer->clearBits.shadows[2].x = 0;
        vertexBuffer->clearBits.shadows[2].y = 0;
        vertexBuffer->clearBits.shadows[2].z = 0;
        vertexBuffer->clearBits.shadows[2].w = 0;
        vertexBuffer->clearBits.pointPositions[0].x = 0;
        vertexBuffer->clearBits.pointPositions[0].y = 0;
        vertexBuffer->clearBits.pointPositions[0].z = 0;
        vertexBuffer->light.pointPositions[0][3] = 1.0f;
        vertexBuffer->clearBits.pointPositions[1].x = 0;
        vertexBuffer->clearBits.pointPositions[1].y = 0;
        vertexBuffer->clearBits.pointPositions[1].z = 0;
        vertexBuffer->light.pointPositions[1][3] = 1.0f;
        vertexBuffer->clearBits.pointPositions[2].x = 0;
        vertexBuffer->clearBits.pointPositions[2].y = 0;
        vertexBuffer->clearBits.pointPositions[2].z = 0;
        vertexBuffer->light.pointPositions[2][3] = 1.0f;
        vertexBuffer->clearBits.pointColors[0].x = 0;
        vertexBuffer->clearBits.pointColors[0].y = 0;
        vertexBuffer->clearBits.pointColors[0].z = 0;
        vertexBuffer->light.pointColors[0][3] = 1.0f;
        vertexBuffer->clearBits.pointColors[1].x = 0;
        vertexBuffer->clearBits.pointColors[1].y = 0;
        vertexBuffer->clearBits.pointColors[1].z = 0;
        vertexBuffer->light.pointColors[1][3] = 1.0f;
        vertexBuffer->clearBits.pointColors[2].x = 0;
        vertexBuffer->clearBits.pointColors[2].y = 0;
        vertexBuffer->clearBits.pointColors[2].z = 0;
        vertexBuffer->light.pointColors[2][3] = 1.0f;
    } while (edgeBufferPass < 3);
}
