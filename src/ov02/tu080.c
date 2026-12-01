/*
 * OV02 original TU 80: 0x00aabbc8..0x00aabe08 (4 functions)
 */
#include "common.h"
#include "main/xgl_2.h"
#include "main/tu007.h"

typedef int s32;
typedef unsigned char u8;
typedef float f32;
extern s32 gActiveEntryIndex;
extern s32 gActiveEntryTable[];

s32 activeEntryIndexGet(void) {
    return gActiveEntryIndex;
}

s32 activeEntryGet(void) {
    return gActiveEntryTable[gActiveEntryIndex];
}

f32 ov02CameraYawOpposite(void) {
    return xglStudioGetCamera2(0)->travel.rotation.y + 3.1415927f;
}

/* The face buttons, R1 and R2 are the debug camera's own; the camera pad override does not receive them. */
#define DEBUG_CAMERA_RESERVED_BUTTONS (PAD_R2 | PAD_R1 | PAD_TRIANGLE | PAD_CIRCLE | PAD_CROSS | PAD_SQUARE)
#define YAW_SNAP_STEP 0.5235988f      /* pi / 6 */
#define YAW_SNAP_TOLERANCE 0.2617994f /* pi / 12 */
#define YAW_FULL_TURN 6.2831855f      /* 2 * pi */
#define DEBUG_CAMERA_FOCUS 12.0f

float func_001971E8(float angle);
void xglCameraSetPadPort(XglCamera *camera, int port);
void func_00193850(int held, int pressed, int repeated, int rightX, int rightY, int leftX, int leftY);

/* Debug camera pad handling on port 0: triangle snaps the yaw to the nearest 30 degree step, square zeroes
 * the pitch, and the remaining buttons and sticks drive the camera through the pad override. */
void ov02DebugCameraUpdate(void) {
    XglCamera *camera;
    PadRecordUnaligned pad;
    float yaw;
    float target;

    camera = xglStudioGetCamera2(0);
    pad = *(PadRecordUnaligned *) padGetPortData(0);
    camera->cameraState = 2;
    if (pad.pressed & PAD_TRIANGLE) {
        yaw = func_001971E8(camera->travel.rotation.y);
        for (target = 0.0f; target < YAW_FULL_TURN; target += YAW_SNAP_STEP) {
            if (__builtin_fabsf(yaw - target) < YAW_SNAP_TOLERANCE) {
                camera->travel.rotation.y = target;
                break;
            }
        }
    }
    if (pad.pressed & PAD_SQUARE) {
        /* Through the union (alias set 0): the plain travel.rotation.x store was compiled and loses the
         * reload of pad.pressed after it (3 rows, 2 words short). */
        ((Vector4Elements *) &camera->travel.rotation)->component[0] = 0.0f;
    }
    camera->travel.focus = DEBUG_CAMERA_FOCUS;
    pad.held &= ~DEBUG_CAMERA_RESERVED_BUTTONS;
    pad.pressed &= ~DEBUG_CAMERA_RESERVED_BUTTONS;
    pad.repeated &= ~DEBUG_CAMERA_RESERVED_BUTTONS;
    xglCameraSetPadPort(camera, 1);
    func_00193850(pad.held, pad.pressed, pad.repeated, pad.rightX, pad.rightY, pad.leftX, pad.leftY);
}
