/*
 * OV02 original TU 36: 0x00a8d710..0x00a8d900 (4 functions)
 */
#include "common.h"
#include "ov02/tu036.h"
#include "ov02/mons_slot.h"
#include "shared.h"

#include "main/tu141.h"
#include "ov02/tu060.h"
#include "ov02/unit_tbl.h"

/* Copies the light block into the actor of every unit of unitTblGet(2). */
void unitTblBodySetLight(XenoLight *light)
{
    BattleUnit **units;
    int sideTwoUnitCount;
    int sideTwoUnitIndex;

    sideTwoUnitCount = unitTblGet(2, &units);
    for (sideTwoUnitIndex = 0; sideTwoUnitIndex < sideTwoUnitCount; sideTwoUnitIndex++) {
        if (units[sideTwoUnitIndex] != 0) {
            units[sideTwoUnitIndex]->motionActor->light = *light;
        }
    }
}

extern f32 unitTblCachedFloat;
int vmArgGet(int vm, int index);
int sbNativeRandomFacing(int vm)
{
    struct MonsActorRecord **slots[4];
    int low = vmArgGet(vm, 1);
    int range = vmArgGet(vm, 2);
    int limit;
    f32 angle;

    monsActiveSlotsGet(slots);
    range -= low;
    limit = -range;
    if (range >= 0) {
        limit = range;
    }
    angle = rnd(limit) + low;
    unitTblCachedFloat = angle * 0.017453292f;
    return 1;
}

f32 unitTblGetCachedFloat(void) {
    return unitTblCachedFloat;
}

s32 vmArgGet(s32 vm, s32 index);

/* Byte-to-unit colour scale: 1 / 255. */
#define COLOR_BYTE_SCALE 0.003921569f

/* Takes three colour bytes from script arguments 1..3, alpha is 1. */
s32 sbNativeSetColor(s32 vm) {
    Vector4 color;
    f32 blueByte;

    color.x = vmArgGet(vm, 1) * COLOR_BYTE_SCALE;
    color.y = vmArgGet(vm, 2) * COLOR_BYTE_SCALE;
    blueByte = vmArgGet(vm, 3);
    color.w = 1.0f;
    color.z = blueByte * COLOR_BYTE_SCALE;
    monsColorStore((DoublewordVector4 *) &color);
    return 1;
}
