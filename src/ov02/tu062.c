/*
 * OV02 original TU 62: 0x00a9a978..0x00a9acf0 (7 functions)
 */
#include "common.h"
#include "ov02/tu060.h"

INCLUDE_ASM("asm/nonmatchings/ov02/tu062", func_00A9A978);

typedef signed char s8;
typedef int s32;

/* The limit record counterReachesLimit reads: the limit is at +0x08. */
typedef struct LimitRecord {
    unsigned char unmodeled_00[0x8];
    s32 limit;                          /* +0x08 */
} LimitRecord;

/* Returns 1 when the waited frames of the unit command have reached the limit of limit, 0 while still below. */
s32 counterReachesLimit(BattleUnit *battleUnit, LimitRecord *limit)
{
  if (battleUnit->commandQueue.commandWaitFrames < limit->limit)
  {
    return 0;
  }
  return 1;
}

s32 monsSessionTryEnd();

s32 unitTryStartPending(void) {
    return monsSessionTryEnd() != 0;
}

void func_00A8AD20(BattleUnit *battleUnit, s32 command);
void unitRefreshPhase(BattleUnit *battleUnit);

/* Starts the command once (func_00A8AD20 with 7, sets targetingFlags bit 0x2000), then refreshes the phase and reports
 * done once the count has reached UNIT_CMD_START_WAIT_FRAMES. */
/* Frames unitCmdStartCode7 waits before it refreshes the phase. */
#define UNIT_CMD_START_WAIT_FRAMES 0x18

s32 unitCmdStartCode7(BattleUnit *battleUnit) {
    if (battleUnit->commandQueue.commandSteps == 0) {
        func_00A8AD20(battleUnit, 7);
        battleUnit->targetingFlags |= 0x2000;
        battleUnit->commandQueue.commandSteps += 1;
    } else if (battleUnit->commandQueue.commandWaitFrames >= UNIT_CMD_START_WAIT_FRAMES) {
        unitRefreshPhase(battleUnit);
        return 1;
    }
    return 0;
}

s32 soundSlotsAllFree();

void unitPollBusyState(void) {
    soundSlotsAllFree();
}

#include "shared.h"

/* Number of child actor slots a battle unit keeps (unit->children, 4 words from +0x2B8). */
#define UNIT_CHILD_COUNT 4
/* Actor draw-flag bit that marks an actor as fading (set by the fade start, cleared by the fade end). */
#define ACTOR_STATE_FADING 0x10000
/* Fade progress per frame: 1/15 as a single-precision word (0x3D888889). */
#define FADE_DEFAULT_STEP (1.0f / 15.0f)

#include "main/xenoActor.h"
#include "ov02/tu060.h"
#include "ov02/tu062.h"

struct FadeTask *battleTaskClaim(void);
void battleTaskRelease(struct FadeTask *task);
void unitFadeOutStep(struct FadeTask *task);

struct FadeTask *unitFadeOutStart(BattleUnit *battleUnit)
{
    struct FadeTask *task;
    struct XenoActor *actor;
    int childIndex;

    task = battleTaskClaim();
    if (task == 0) {
        return task;
    }
    task->progress = 1.0f;
    task->step = FADE_DEFAULT_STEP;
    task->unit = battleUnit;
    task->update = unitFadeOutStep;
    actor = battleUnit->motionActor;
    task->draw = 0;
    actor->drawFlags |= ACTOR_STATE_FADING;
    actor->alpha = task->progress;
    for (childIndex = 0; childIndex < UNIT_CHILD_COUNT; childIndex++) {
        if (battleUnit->children[childIndex] != 0) {
            battleUnit->children[childIndex]->drawFlags |= ACTOR_STATE_FADING;
            battleUnit->children[childIndex]->alpha = task->progress;
        }
    }
    battleUnit->fade = task;
    return task;
}

/*
 * unitFadeOutStep (fade-out step): progress falls by step. At 0.0 or below the
 * unit's actor and every child actor go to alpha 0, the task is released and
 * unit->fade is cleared. Otherwise the progress is written as alpha to the
 * unit's actor and to each child actor.
 */
void unitFadeOutStep(struct FadeTask *task) {
    struct BattleUnit *battleUnit;
    float progress;
    int childIndex;

    battleUnit = task->unit;
    progress = task->progress - task->step;
    task->progress = progress;
    if (progress <= 0.0f) {
        battleUnit->motionActor->alpha = 0.0f;
        for (childIndex = 0; childIndex < UNIT_CHILD_COUNT; childIndex++) {
            if (battleUnit->children[childIndex] != 0) {
                battleUnit->children[childIndex]->alpha = 0.0f;
            }
        }
        battleTaskRelease(task);
        battleUnit->fade = 0;
        return;
    }
    battleUnit->motionActor->alpha = progress;
    for (childIndex = 0; childIndex < UNIT_CHILD_COUNT; childIndex++) {
        if (battleUnit->children[childIndex] != 0) {
            battleUnit->children[childIndex]->alpha = task->progress;
        }
    }
}
