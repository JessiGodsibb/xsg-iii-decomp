/*
 * OV02 original TU 77: 0x00aa7010..0x00aa7890 (11 functions)
 */
#include "common.h"
#include "main/assert_fail.h"
#include "ov02/robo_attackseq.h"
#include "ov02/robo_battle.h"
#include "ov02/robo_param.h"
#include "ov02/tu003.h"
#include "ov02/tu071.h"
#include "ov02/tu081.h"
#include "ov02/tu067.h"
#include "ov02/tu074.h"
#include "ov02/tu051.h"

extern const char gRoboParamSourceFile[];
extern const char gRoboTechAssert[];
extern const s32 gRoboModeChanceBonus[4]; /* indexed by BattleStats.activeMode */

INCLUDE_ASM("asm/nonmatchings/ov02/robo_attackseq", roboAttackBonusChanceGet);

typedef int s32;

extern RoboAttackSeq gRoboAttackSeq;

RoboAttackSeq *roboAttackSeqGetState(void) {
    return &gRoboAttackSeq;
}

void *memset(void *destination, s32 value, s32 size);

void roboAttackSeqClear(void) {
    RoboAttackSeq *attackSeq;
    attackSeq = roboAttackSeqGetState();
    memset(attackSeq, 0, sizeof(RoboAttackSeq));
}

extern char gRoboAttackSeqFileName[];
extern char gRoboAttackSeqCallbackMessage[];
void func_00AA6348(BattleActor *);
s32 func_00AA6F08(BattleActor *);
void robotEntryUpdateStep(s32);

void roboAttackSeqUpdate(void) {
    BattleActor *targetActor;
    s32 robotIndex;
    s32 secondRobotIndex;
    s32 flag;
    RoboAttackSeq *attackSeq;
    BattleActor *robotUnit;
    BattleActor *secondRobotUnit;

    flag = 0;
    attackSeq = roboAttackSeqGetState();
    robotIndex = 0;
    do {
        robotUnit = roboBattleUnitGet(robotIndex, gRoboAttackSeqFileName, 0x27);
        battleActorUpdateMoveScript(robotUnit);
        robotIndex += 1;
    } while (robotIndex < ROBO_BATTLE_UNIT_COUNT);
    if (attackSeq->attackPhase == 1) {
        if (attackSeq->handler.callback == 0) {
            assertFailed(gRoboAttackSeqCallbackMessage, gRoboAttackSeqFileName, 0x2B);
        }
        attackSeq->handler.callback();
        targetActor = attackSeq->targetActor;
        if ((battleActorHasUnitHandle(targetActor) != 0) && (roboCurrentIsPlayer(targetActor) != 0)) {
            flag = func_00AA6F08(targetActor) == 0;
        }
    }
    robotEntryUpdateStep(flag);
    secondRobotIndex = 0;
    do {
        secondRobotUnit = roboBattleUnitGet(secondRobotIndex, gRoboAttackSeqFileName, 0x3F);
        func_00AA6348(secondRobotUnit);
        secondRobotIndex += 1;
    } while (secondRobotIndex < ROBO_BATTLE_UNIT_COUNT);
}

void scKeyRangeReset(s32 key);

void roboAttackSeqResetKeyRanges(void)
{
    RoboAttackSeq *attackSeq;
    s32 index;
    BattleActor *unit;

    attackSeq = roboAttackSeqGetState();
    if (attackSeq->keyRangeResetRequested != 0) {
        for (index = 0; index < ROBO_BATTLE_UNIT_COUNT; index += 1) {
            unit = roboBattleUnitGet(index, gRoboAttackSeqFileName, 0x4B);
            if (battleActorHasUnitHandle(unit) != 0) {
                /* Null-guarded: unit->battleUnit->motionActor alone differs by 13 words. */
                scKeyRangeReset((s32) (unit->battleUnit != 0 ? unit->battleUnit->motionActor : 0));
            }
        }
        attackSeq->keyRangeResetRequested = 0;
    }
}

/* BattleActor.actorFlags: the positions keep their height. */
#define ROBO_ACTOR_FLAG_NO_HEIGHT_CLAMP 0x8

void roboAttackSeqRestoreStats(void);
void scSampleEnableClear(void);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_attackseq", roboAttackSeqEnd);

s32 roboBattleFlowSetState(s32 kind, const char *file, s32 line);

void roboAttackSeqSetState(BattleActor *targetActor, s32 flag) {
    RoboAttackSeq *attackSeq;

    attackSeq = roboAttackSeqGetState();
    if ((queueIsExhausted(targetActor) != 0) || (flag != 0)) {
        attackSeq->attackPhase = 3;
        roboBattleFlowSetState(8, gRoboAttackSeqFileName, 0x9F);
        return;
    }
    attackSeq->attackPhase = 2;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_attackseq", func_00AA74F0);

s32 roboAttackSeqIsActive(void) {
    return roboAttackSeqGetState()->attackPhase == 1;
}

/* Saves BattleStats.evadeRate and hitRate of every unit. */
void roboAttackSeqSaveStats(void) {
    RoboAttackSeq *attackSeq;
    s32 index;
    BattleActor *unit;

    attackSeq = roboAttackSeqGetState();
    attackSeq->hasSavedStats = 1;
    for (index = 0; index < ROBO_BATTLE_UNIT_COUNT; index++) {
        unit = roboBattleUnitGet(index, gRoboAttackSeqFileName, 0x103);
        if (battleActorHasUnitHandle(unit) != 0) {
            attackSeq->savedStats[index].evadeRate = ROBO_ACTOR_STATS(unit)->evadeRate;
            attackSeq->savedStats[index].hitRate = ROBO_ACTOR_STATS(unit)->hitRate;
        }
    }
}

/* Writes the values saved by roboAttackSeqSaveStats back, once. */
void roboAttackSeqRestoreStats(void) {
    RoboAttackSeq *attackSeq;
    s32 index;
    BattleActor *unit;

    attackSeq = roboAttackSeqGetState();
    if (attackSeq->hasSavedStats != 0) {
        for (index = 0; index < ROBO_BATTLE_UNIT_COUNT; index++) {
            unit = roboBattleUnitGet(index, gRoboAttackSeqFileName, 0x116);
            if (battleActorHasUnitHandle(unit) != 0) {
                ROBO_ACTOR_STATS(unit)->evadeRate = attackSeq->savedStats[index].evadeRate;
                ROBO_ACTOR_STATS(unit)->hitRate = attackSeq->savedStats[index].hitRate;
            }
        }
        attackSeq->hasSavedStats = 0;
    }
}
