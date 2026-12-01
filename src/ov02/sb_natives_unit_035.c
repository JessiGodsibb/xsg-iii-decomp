#include "common.h"
#include "ov02/tu036.h"
#include "ov02/sb_natives_unit_035.h"
#include "shared.h"
#include "main/sef_117.h"

#include "main/xenoActor.h"
#include "ov02/tu018.h"
#include "ov02/tu060.h"

struct XenoLight;
/* The runtime position and direction; unit_cmd.c copies them whole into every battle actor's color and colorBlock. */
extern DoublewordVector4 runtimePos;
extern DoublewordVector4 runtimeDir;
extern XenoLight lightBlock;
void func_001975C8(XenoLight *light);
void pxyModelRenderStateLoadLight(XenoLight *light);

struct BattleUnit;

int monsActiveSlotsGet(struct MonsActorRecord ***slots);
int unitTblGet(int side, BattleUnit ***table);
struct SbThread;
int vmArgGet(struct SbThread *call, int index);
float vmArgFloatGet(struct SbThread *call, int index);
/* Script command: fills the runtime position and direction from the call's arguments, then fogs the units that the
 * flags select. */
int runtimeSetFog(struct SbThread *call)
{
    int fogTargetFlags;

    fogTargetFlags = vmArgGet(call, 1);
    runtimePos.vector.x = vmArgFloatGet(call, 2);
    runtimePos.vector.y = vmArgFloatGet(call, 3);
    runtimePos.vector.z = vmArgFloatGet(call, 4);
    runtimePos.vector.w = vmArgFloatGet(call, 5);
    runtimeDir.vector.x = vmArgGet(call, 6);
    runtimeDir.vector.y = vmArgGet(call, 7);
    runtimeDir.vector.z = vmArgGet(call, 8);
    if (fogTargetFlags & 1) {
        monsActorSetFog(&runtimePos, &runtimeDir);
    }
    if (fogTargetFlags & 2) {
        unitTblBodySetFog(&runtimePos, &runtimeDir);
    }
    return 1;
}

void monsActorSetFog(DoublewordVector4 *pos, DoublewordVector4 *dir)
{
    struct MonsActorRecord **slots;
    struct MonsActorRecord **active;
    struct XenoActor *actor;

    monsActiveSlotsGet(&slots);
    active = slots;
    actor = active[0]->actor;
    actor->drawFlags |= 1;
    actor->color[0] = pos->vector.x;
    actor->color[1] = pos->vector.y;
    actor->color[2] = pos->vector.z;
    actor->color[3] = pos->vector.w;
    actor->colorBlock[0] = dir->vector.x;
    actor->colorBlock[1] = dir->vector.y;
    actor->colorBlock[2] = dir->vector.z;
    sefSetFogOverride(&pos->vector, &dir->vector);
}

/* Fogs every unit of side 2: each non-null unit's actor gets the flag bit and the pos and dir values. */
void unitTblBodySetFog(DoublewordVector4 *pos, DoublewordVector4 *dir)
{
    BattleUnit **units;
    BattleUnit *battleUnit;
    struct XenoActor *actor;
    int sideTwoUnitCount;
    int i;

    sideTwoUnitCount = unitTblGet(2, &units);
    for (i = 0; i < sideTwoUnitCount; i++) {
        battleUnit = units[i];
        if (battleUnit != 0) {
            actor = battleUnit->motionActor;
            actor->drawFlags |= 1;
            actor->color[0] = pos->vector.x;
            actor->color[1] = pos->vector.y;
            actor->color[2] = pos->vector.z;
            actor->color[3] = pos->vector.w;
            actor->colorBlock[0] = dir->vector.x;
            actor->colorBlock[1] = dir->vector.y;
            actor->colorBlock[2] = dir->vector.z;
        }
    }
}

/* Hands out the addresses of the runtime position and direction vectors through its out-pointers. */
void runtimeFogPtrGet(DoublewordVector4 **pos, DoublewordVector4 **dir)
{
    *pos = &runtimePos;
    *dir = &runtimeDir;
}

/* Sets up the light block through two helpers, then returns 1. */
int initLight(void)
{
    XenoLight *light;

    light = lightBlockGet();
    func_001975C8(light);
    pxyModelRenderStateLoadLight(light);
    return 1;
}

/* Returns the light block that initLight and runtime.setLight start from. */
XenoLight *lightBlockGet(void) {
    return &lightBlock;
}

#include "quadword.h"
#include "main/tu141.h"

int vmArgTagIsZero(struct SbThread *call, int index);
#define VECTOR_ZERO_W(vector) \
    __asm__ __volatile__("sqc2 vf0, 0(%0)\n" : : "r" (vector) : "memory")

/* bat.setLight kinds: 0-2 the directional lights (sDir/sCol 0-2), 3 the view light (sDir 6, sCol 6), 4 the lower
 * ambient colour (sCol 7), 5-7 the shadow directions (sSha 0-2). */
#define LIGHT_KIND_VIEW 3
#define LIGHT_KIND_AMBIENT_LOWER 4
#define LIGHT_KIND_SHADOW 5

/* One quadword copy. An inline function, not the macro directly: its asm keeps one source line for every caller, so
 * the compiler merges the three identical bodies of kinds 0-2 after register allocation. */
static inline void lightCopy(Vector4 *destination, AlignedVector4 *source)
{
    QuadwordCopyT0(destination, source);
}

int batSetLight(struct SbThread *call)
{
    XglLightSet *light;
    AlignedVector4 color;
    AlignedVector4 direction;
    AlignedVector4 *dir;
    int kind;
    int index;

    light = (XglLightSet *) lightBlockGet();
    VECTOR_ZERO_W(&color);
    VECTOR_ZERO_W(&direction);
    kind = vmArgGet(call, 1);
    color.x = vmArgGet(call, 2) * (1.0f / 255.0f);
    color.y = vmArgGet(call, 3) * (1.0f / 255.0f);
    color.z = vmArgGet(call, 4) * (1.0f / 255.0f);
    direction.x = vmArgFloatGet(call, 5);
    direction.y = vmArgFloatGet(call, 6);
    direction.z = vmArgFloatGet(call, 7);
    /* The copies below go through this pointer: the &direction above then stays a block-local pseudo in $16. */
    dir = &direction;
    if (vmArgTagIsZero(call, 2)) {
        color.x = 0.5f;
        color.y = 0.5f;
        color.z = 0.5f;
    }
    if (vmArgTagIsZero(call, 5)) {
        direction.x = 0.0f;
        direction.y = 0.0f;
        direction.z = 1.0f;
    }
    /* Kinds 0-2 as three identical bodies (merged by the compiler): their extra uses raise the priority of dir. */
    switch (kind) {
    case 0:
        lightCopy((Vector4 *) light->directions[kind], dir);
        lightCopy((Vector4 *) light->colors[kind], &color);
        break;
    case 1:
        lightCopy((Vector4 *) light->directions[kind], dir);
        lightCopy((Vector4 *) light->colors[kind], &color);
        break;
    case 2:
        lightCopy((Vector4 *) light->directions[kind], dir);
        lightCopy((Vector4 *) light->colors[kind], &color);
        break;
    case LIGHT_KIND_VIEW:
        lightCopy(&light->viewDirection, dir);
        lightCopy(&light->ambientColor, &color);
        break;
    case LIGHT_KIND_AMBIENT_LOWER:
        lightCopy(&light->ambientColorLower, &color);
        break;
    case LIGHT_KIND_SHADOW:
    case LIGHT_KIND_SHADOW + 1:
    case LIGHT_KIND_SHADOW + 2:
        index = kind - LIGHT_KIND_SHADOW;
        lightCopy(&light->shadows[index], dir);
        if (vmArgTagIsZero(call, 2) || vmArgTagIsZero(call, 5)) {
            light->shadows[index].w = 0.0f;
        }
        break;
    }
    pxyModelRenderStateLoadLight((XenoLight *) light);
    unitTblBodySetLight(light);
    return 1;
}
