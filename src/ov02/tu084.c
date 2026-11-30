/*
 * OV02 original TU 84: 0x00aad1c8..0x00aad248 (3 functions)
 */
#include "common.h"
#include "shared.h"
#include "ov02/tu071.h"
#include "ov02/tu083.h"

typedef int s32;
typedef unsigned char u8;
s32 pxyModelRenderStateLoadLight(s32);
s32 lightBlockGet();

void xglVectorLookRotation(Vector4 *rotation, const Vector4 *from, const Vector4 *to);

void pxyLoadCurrentLight(void) {
    s32 currentLight;
    currentLight = lightBlockGet();
    pxyModelRenderStateLoadLight(currentLight);
}

void pxyObjectResetWord1B4(RoboBattleState *object) {
    object->applyFacingOffset.value = 0;
}

void monsRecordSetFacingOffset(RoboBattleState *object, BattleActor *source, BattleActor *target) {
    Vector4 rotation;

    xglVectorLookRotation(&rotation, &source->homePosition, &target->homePosition);
    object->facingOffset = rotation.y - source->homeRotation.vector.y;
    object->applyFacingOffset.value = 1;
}
