/*
 * OV02 original TU 84: 0x00aad1c8..0x00aad248 (3 functions)
 */
#include "common.h"
#include "ov02/tu083.h"

typedef int s32;
typedef unsigned char u8;
s32 pxyModelRenderStateLoadLight(s32);
s32 lightBlockGet();

void pxyLoadCurrentLight(void) {
    s32 currentLight;
    currentLight = lightBlockGet();
    pxyModelRenderStateLoadLight(currentLight);
}

void pxyObjectResetWord1B4(RoboBattleState *object) {
    object->applyFacingOffset.value = 0;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu084", monsRecordSetFacingOffset);
