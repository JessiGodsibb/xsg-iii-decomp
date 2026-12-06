#include "common.h"

#include "main/TiDynamicsColl.h"
/* One 0x20-byte light record: flags at +0x00, the light position at +0x10 and its radius at +0x1C (the same record as the
   slot records of xenoActorLight.c, read here as a position plus a radius). */
typedef struct SlotLightRecord {
    int flags;
    unsigned char unmodeled_04[0xC];
    TiVector3 position; /* +0x10 */
    float radius;       /* +0x1C */
} SlotLightRecord;

typedef struct SlotLightOwner {
    unsigned char unmodeled_00[0x20];
    TiVector3 position;
} SlotLightOwner;

/* Distance between the owner's position and a light record's position. */
float slotLightDistance(const SlotLightOwner *owner, const SlotLightRecord *record) {
    TiVector3 delta;
    TiVector3 displacement;

    displacement.x = record->position.x - owner->position.x;
    displacement.y = record->position.y - owner->position.y;
    displacement.z = record->position.z - owner->position.z;
    /* kept: the copy into delta decides the emitted order. */
    delta = displacement;
    return __builtin_sqrtf(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
}

typedef struct SlotLightSlot {
    unsigned char unmodeled_00[0x90];
    TiVector3 vector;
    unsigned char unmodeled_9C[0xE4];
} SlotLightSlot;

typedef struct SlotLightOutput {
    unsigned char unmodeled_00[0x20];
    TiVector3 direction;
    unsigned char unmodeled_2C[0x64];
    TiVector3 scaled;
    unsigned char unmodeled_9C[0xE4];
} SlotLightOutput;

static SlotLightOutput D_007E7C80;

/* Zeroes the first 288 bytes (18 quadwords) of an output block with sq stores. */
static inline void SlotOutputClear(SlotLightOutput *output) {
    __asm__ __volatile__("sq $0, 0(%0)\n"
                         "sq $0, 16(%0)\n"
                         "sq $0, 32(%0)\n"
                         "sq $0, 48(%0)\n"
                         "sq $0, 64(%0)\n"
                         "sq $0, 80(%0)\n"
                         "sq $0, 96(%0)\n"
                         "sq $0, 112(%0)\n"
                         "sq $0, 128(%0)\n"
                         "sq $0, 144(%0)\n"
                         "sq $0, 160(%0)\n"
                         "sq $0, 176(%0)\n"
                         "sq $0, 192(%0)\n"
                         "sq $0, 208(%0)\n"
                         "sq $0, 224(%0)\n"
                         "sq $0, 240(%0)\n"
                         "sq $0, 256(%0)\n"
                         "sq $0, 272(%0)\n"
                         :
                         : "r"(output)
                         : "memory");
}

/* Writes the light output for one slot: a direction from the owner toward the record, and the slot vector scaled by a
   linear falloff over the record radius. The output block is the fixed D_007E7C80. */
SlotLightOutput *slotLightOutputCompute(const SlotLightOwner *owner, const SlotLightSlot *slot,
                               const SlotLightRecord *record) {
    DoublewordAlignedVector4 delta;
    DoublewordAlignedVector4 displacement;
    SlotLightOutput *output;
    float length;
    float dx;
    float dy;
    float dz;
    float weight;

    dx = record->position.x - owner->position.x;
    dy = record->position.y - owner->position.y;
    dz = record->position.z - owner->position.z;
    displacement.x = dx;
    displacement.y = dy;
    displacement.z = dz;
    displacement.w = 1.0f;
    /* kept: the copy into delta decides the emitted order. */
    delta = displacement;
    length = __builtin_sqrtf(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
    weight = 1.0f - length / record->radius;
    output = &D_007E7C80;
    SlotOutputClear(output);
    output->scaled.x = slot->vector.x * weight;
    output->scaled.y = slot->vector.y * weight;
    output->scaled.z = slot->vector.z * weight;
    if (length == 0.0f) {
        length = 1.0e-5f;
    }
    length = 1.0f / length;
    output->direction.x = delta.x * length;
    output->direction.y = delta.y * length;
    output->direction.z = delta.z * length;
    return output;
}

/* kept: the table of D_004AE160 (slots at 0, records at 0x31A0) and the loader view below (slots at 0x190, records at
   0x3330) are two objects with different layouts; each keeps its own type. */
typedef struct SlotLightTables {
    SlotLightSlot slots[33];
    unsigned char unmodeled_3180[0x20];
    SlotLightRecord records[33];
} SlotLightTables;

typedef struct SlotLightLoaderTables {
    unsigned char unmodeled_0000[0x190];
    SlotLightSlot slots[33];
    unsigned char unmodeled_3310[0x20];
    SlotLightRecord records[33];
} SlotLightLoaderTables;

extern SlotLightTables D_004AE160;
extern SlotLightLoaderTables xenoActorLightLoader;

/* Finds the nearest enabled light record inside its radius and returns its output, or 0 when none qualifies. */
SlotLightOutput *slotLightFindNearest(const SlotLightOwner *owner) {
    int bestIndex;
    float bestDistance;
    float distance;
    unsigned int i;

    bestIndex = -1;
    bestDistance = 999999.0f;
    for (i = 0; i < 33; i++) {
        if (!(xenoActorLightLoader.records[i].flags & 1)) {
            continue;
        }
        if (xenoActorLightLoader.records[i].radius == 0.0f) {
            continue;
        }
        distance = slotLightDistance(owner, &xenoActorLightLoader.records[i]);
        if (xenoActorLightLoader.records[i].radius < distance) {
            continue;
        }
        if (!(distance < bestDistance)) {
            continue;
        }
        bestDistance = distance;
        bestIndex = i;
    }
    if (bestIndex == -1) {
        return 0;
    }
    return slotLightOutputCompute(owner, &D_004AE160.slots[bestIndex], &D_004AE160.records[bestIndex]);
}

/* .bss, autobss: the uninitialized data of this file, in address order. */
static SlotLightOutput D_007E7C80;
