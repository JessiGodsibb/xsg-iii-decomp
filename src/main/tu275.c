#include "common.h"

#include "gs.h"
#include "main/xgl_direct_queue.h"
#include "vu0_macro.h"
typedef signed char s8;

typedef int s32;

s8 *func_0030E4FC(s8 *, s32);
void *memcpy(void *, const void *, unsigned int);

void textCopyTagValue(s8 *tagValueOut, s8 **cursor) {
    s8 *tagBody;
    s32 valueLength;
    s8 *tagValueStart;
    s8 *tagValueEnd;

    tagValueEnd = tagValueOut;
    tagBody = *cursor;
    tagBody += 2;
    tagValueStart = tagValueEnd;
    valueLength = func_0030E4FC(tagBody, '>') - tagBody;
    tagValueEnd += valueLength;
    memcpy(tagValueStart, tagBody, valueLength);
    *tagValueEnd = 0;
}

void rgSingletonIDTagPacket(XglDirectQueueEntry *packetQueue, s32 *queueCount, f32 *tagPosition, s32 mode);

/*
 * Appends the GS TEST and ALPHA register pairs to the direct queue, then the
 * text tag entries for tagPosition (mode 3). Callers: none in C.
 */
void textTagQueueAlphaTest(XglDirectQueueEntry *packetQueue, s32 *queueCount, f32 *tagPosition) {
    packetQueue[*queueCount].registerAddress = GS_TEST_1;
    packetQueue[*queueCount].registerValue = GS_SET_TEST(1, 0, 0, 3, 0, 0, 1, 1);
    *queueCount += 1;
    packetQueue[*queueCount].registerAddress = GS_ALPHA_1;
    packetQueue[*queueCount].registerValue = GS_SET_ALPHA(0, 1, 0, 1, 0);
    *queueCount += 1;
    rgSingletonIDTagPacket(packetQueue, queueCount, tagPosition, 3);
}

typedef struct FollowedObject {
    u8 unmodeled_00[0x70];
    AlignedVector4 position;
    f32 scaleX;
    f32 scaleY;
} FollowedObject;

typedef struct FollowCorner {
    f32 x;
    f32 y;
} FollowCorner;

typedef struct FollowSlotQuery {
    u8 unmodeled_00[4];
    FollowedObject *followedObject;
    u8 unmodeled_08[8];
    FollowCorner corner[2];
} FollowSlotQuery;

void xglStudioCameraPlaneOffset(AlignedVector4 *offset, f32 x, f32 y);

/*
 * Writes the two corner positions of a follow slot: each corner is scaled by
 * the followed object scale, offset from its position and stored in
 * cornerPositions[0] and [1].
 */
void followSlotCornerPositionsSet(AlignedVector4 *cornerPositions, FollowSlotQuery *followQuery) {
    FollowedObject *followedObject;
    AlignedVector4 cornerOffset;
    f32 scaledCornerY;

    followedObject = followQuery->followedObject;
    scaledCornerY = followedObject->scaleY * followQuery->corner[0].y;
    xglStudioCameraPlaneOffset(&cornerOffset, followedObject->scaleX * followQuery->corner[0].x, -scaledCornerY);
    Vu0AddVector(&cornerPositions[0], &followedObject->position, &cornerOffset);
    scaledCornerY = followedObject->scaleY * followQuery->corner[1].y;
    xglStudioCameraPlaneOffset(&cornerOffset, followedObject->scaleX * followQuery->corner[1].x, -scaledCornerY);
    Vu0AddVector(&cornerPositions[1], &followedObject->position, &cornerOffset);
}
