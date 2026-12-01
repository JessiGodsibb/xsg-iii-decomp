/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_OV02_TU060_H
#define INCLUDE_OV02_TU060_H

/* Types owned by ov02/tu060 and shared with other TUs (unified 2026-11-20 from the TU-local copies; offsets measured with the compiler). */

#include "shared.h"
#include "main/tu141.h"
#include "main/xenoActor.h"
#include "ov02/tu006.h"
#include "ov02/tu062.h"

/* BattleUnit.targetingFlags bits: a command of the unit is running; the unit's actors are hidden
 * (unitSetDrawFlagTree); the target pickers of tu055 skip the unit. */
#define BATTLE_UNIT_COMMAND_ACTIVE 0x01
#define BATTLE_UNIT_HIDDEN 0x02
#define BATTLE_UNIT_UNTARGETABLE 0x8000

/* BattleUnit.children, the child actors. */
#define UNIT_CHILD_ACTOR_COUNT 4

/* BattleUnit.stepVectors. */
enum {
    BATTLE_UNIT_STEP_VELOCITY,          /* per frame */
    BATTLE_UNIT_STEP_ACCELERATION,      /* cleared by unitSetupShortStep */
    BATTLE_UNIT_STEP_TARGET             /* destination */
};

typedef struct BattleUnit BattleUnit;

/* The part of a pool entry that ov02/tu061 and the lookup key readers use. */
typedef struct BattleUnitLookupKeyView BattleUnitLookupKeyView;

/* Partial actor: the light block sits at +0x140, the bytes before it are not claimed here. */
typedef struct LightActor {
    unsigned char unmodeled_000[0x140];
    XglLightSet light;                  /* +0x140 */
} LightActor;

/* Partial battle unit: only the actor pointer at +0x2B4 is claimed. */
struct BattleUnit {
    unsigned char unmodeled_00[0xC];    /* +0x00 */
    unsigned int targetingFlags;                 /* +0x0C */
    CommandQueue commandQueue;          /* +0x10: the command queue header */
    unsigned char unmodeled_28[0x2B0 - 0x28];
    union {                             /* +0x2B0: one pointer, seen through three partial records */
        struct BattleUnitLookupKeyView *lookupKeyRecord; /* lookupKey at +0x3E */
        struct UnitBitTable *bitTable;   /* byBit[2][32] at +0x90 */
        struct BattleStats *stats;
    };
    union {                             /* +0x2B4: the motionActor's motion actor */
        struct XenoActor *motionActor;
        struct LightActor *lightActor;  /* lights at +0x140 of the same actor */
    };
    struct XenoActor *children[UNIT_CHILD_ACTOR_COUNT]; /* +0x2B8 */
    unsigned char unmodeled_2C8[0x2D0 - 0x2C8];
    /* +0x2D0: the short z move set up by unitSetupShortStep, indexed by BATTLE_UNIT_STEP_*. */
    Vector4 stepVectors[3];
    struct FadeTask *fade;              /* +0x300: the running fade task, 0 when none runs */
};

/* The part of a pool entry that ov02/tu061 and the lookup key readers use. */
struct BattleUnitLookupKeyView {
    unsigned char unmodeled_00[0x1C];
    short gridX;                        /* +0x1C: shifted left by 12 before srsReleaseEffectRecordsByKey */
    unsigned char unmodeled_1E[0x3E - 0x1E];
    short lookupKey;                    /* +0x3E: below BATTLE_UNIT_COUNT for a player unit */
    unsigned char unmodeled_40[0x72 - 0x40];
    short tblSlot;                      /* +0x72: the slot unitTblSet returned for the unit */
    unsigned char unmodeled_74[0x78 - 0x74];
    float targetX;                      /* +0x78: first percent / 100 */
    float targetZ;                      /* +0x7C: second percent / 100 */
    short moveState;                    /* +0x80: cleared when the arrive command starts */
};

#endif
