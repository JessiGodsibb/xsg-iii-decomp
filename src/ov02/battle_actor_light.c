/*
 * OV02 original TU 36: 0x00a8d710..0x00a8d900 (4 functions)
 */
#include "common.h"
#include "ov02/battle_actor_light.h"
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

/* Degrees to radians: pi / 180. */
#define DEG_TO_RAD 0.017453292f

extern f32 unitTblCachedFloat;
int vmArgGet(int vm, int index);
/* Script command: stores a random angle, in radians, between argument 1 and argument 2 (degrees) in unitTblCachedFloat.
 * The spread is the absolute difference of the two arguments. */
int sbNativeRandomFacing(int vm)
{
    struct MonsActorRecord **activeSlots[4];
    int minAngle = vmArgGet(vm, 1);
    int angleSpan = vmArgGet(vm, 2);
    int spread;
    f32 angle;

    monsActiveSlotsGet(activeSlots);
    angleSpan -= minAngle;
    spread = -angleSpan;
    if (angleSpan >= 0) {
        spread = angleSpan;
    }
    angle = rnd(spread) + minAngle;
    unitTblCachedFloat = angle * DEG_TO_RAD;
    return 1;
}

/* Returns the cached angle that sbNativeRandomFacing stored. */
f32 unitTblGetCachedFloat(void) {
    return unitTblCachedFloat;
}

s32 vmArgGet(s32 vm, s32 index);

/* Byte-to-unit colour scale: 1 / 255. */
#define COLOR_BYTE_SCALE 0.003921569f

/* Script command: takes three colour bytes from arguments 1..3 into the colour, alpha is 1. */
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

/* .bss: the uninitialized data of this file, in address order. */
f32 unitTblCachedFloat;
