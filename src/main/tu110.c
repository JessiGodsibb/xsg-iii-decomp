#include "common.h"
#include "shared.h"

/* kept: the 0.01 literal lives in its own .rodata run (0x530E88), so the native is its own object. */

struct SbThread;
s32 vmArgGet(struct SbThread *thread, s32 argIndex);
double dpmul(double lhs, double rhs);
float dptofp(double value);
void cameraOffsetSet(f32 x, f32 y);

/* Script native: reads two numbers, scales each by 0.01 and sets the camera offset (X, then Y). */
s32 scriptCameraSetOffset(struct SbThread *vm) {
    float offsetX;
    float offsetY;

    offsetX = dptofp(dpmul((float) vmArgGet(vm, 1), 0.01));
    offsetY = dptofp(dpmul((float) vmArgGet(vm, 2), 0.01));
    cameraOffsetSet(offsetX, offsetY);
    return 1;
}
