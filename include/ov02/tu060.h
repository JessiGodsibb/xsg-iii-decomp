/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_OV02_TU060_H
#define INCLUDE_OV02_TU060_H

/* Types owned by ov02/tu060 and shared with other TUs (unified 2026-11-20 from the TU-local copies; offsets measured with the compiler). */

#include "shared.h"
#include "main/tu141.h"
#include "main/xenoActor.h"
#include "ov02/command_queue.h"
#include "ov02/unit_cmd_vanish.h"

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

/* A battle unit. */
struct BattleUnit {
    unsigned char unmodeled_00[0xC];    /* +0x00 */
    unsigned int targetingFlags;        /* +0x0C: BATTLE_UNIT_* */
    CommandQueue commandQueue;          /* +0x10: the command queue header */
    unsigned char unmodeled_28[0x30 - 0x28];
    unsigned char commandQueueStorage[0x20]; /* +0x30 */
    unsigned char unmodeled_50[0x2B0 - 0x50];
    struct BattleStats *stats;          /* +0x2B0 (ov02/robo.h) */
    struct XenoActor *motionActor;      /* +0x2B4: zero when the unit has no motion actor */
    struct XenoActor *children[UNIT_CHILD_ACTOR_COUNT]; /* +0x2B8 */
    unsigned char unmodeled_2C8[0x2D0 - 0x2C8];
    /* +0x2D0: the short z move set up by unitSetupShortStep, indexed by BATTLE_UNIT_STEP_*. */
    AlignedVector4 stepVectors[3];
    struct FadeTask *fade;              /* +0x300: the running fade task, 0 when none runs */
};

#endif
