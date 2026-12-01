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

INCLUDE_ASM("asm/nonmatchings/ov02/tu080", ov02DebugCameraUpdate);
