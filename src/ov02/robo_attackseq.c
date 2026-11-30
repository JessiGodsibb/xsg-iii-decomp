/*
 * OV02 original TU 77: 0x00aa7010..0x00aa7890 (11 functions)
 */
#include "common.h"
#include "ov02/tu071.h"
#include "ov02/robo_attackseq.h"

INCLUDE_ASM("asm/nonmatchings/ov02/robo_attackseq", func_00AA7010);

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
void assertFailed(const char *message, const char *file, int line);
#include "ov02/robo_battle.h"
s32 roboCurrentIsPlayer(BattleActor *);
s32 battleActorHasUnitHandle(BattleActor *);
void func_00AA6148(s32);
void func_00AA6348(s32);
s32 func_00AA6F08(BattleActor *);
void robotEntryUpdateStep(s32);

void roboAttackSeqUpdate(void) {
    BattleActor *targetActor;
    s32 robotIndex;
    s32 secondRobotIndex;
    s32 flag;
    RoboAttackSeq *attackSeq;
    s32 robotUnit;
    s32 secondRobotUnit;

    flag = 0;
    attackSeq = roboAttackSeqGetState();
    robotIndex = 0;
    do {
        robotUnit = roboBattleUnitGet(robotIndex, gRoboAttackSeqFileName, 0x27);
        func_00AA6148(robotUnit);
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
    if (attackSeq->unk_34 != 0) {
        for (index = 0; index < ROBO_BATTLE_UNIT_COUNT; index += 1) {
            unit = roboBattleUnitGet(index, gRoboAttackSeqFileName, 0x4B);
            if (battleActorHasUnitHandle(unit) != 0) {
                /* Null-guarded: unit->battleUnit->motionActor alone differs by 13 words. */
                scKeyRangeReset((s32) (unit->battleUnit != 0 ? unit->battleUnit->motionActor : 0));
            }
        }
        attackSeq->unk_34 = 0;
    }
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_attackseq", func_00AA7348);

s32 queueIsExhausted(BattleActor *);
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

/* Stats of the actor's battle unit, null without a unit. A macro because the same expression written as a static
 * inline function leaves roboAttackSeqSaveStats 6 words short. */
#define ROBO_ACTOR_STATS(actor) ((actor)->battleUnit != 0 ? (actor)->battleUnit->stats : 0)

/* Saves BattleStats.unk_11/unk_10 of every unit. */
void roboAttackSeqSaveStats(void) {
    RoboAttackSeq *attackSeq;
    s32 index;
    BattleActor *unit;

    attackSeq = roboAttackSeqGetState();
    attackSeq->hasSavedStats = 1;
    for (index = 0; index < ROBO_BATTLE_UNIT_COUNT; index++) {
        unit = roboBattleUnitGet(index, gRoboAttackSeqFileName, 0x103);
        if (battleActorHasUnitHandle(unit) != 0) {
            attackSeq->savedStats[index].unk_11 = ROBO_ACTOR_STATS(unit)->unk_11;
            attackSeq->savedStats[index].unk_10 = ROBO_ACTOR_STATS(unit)->unk_10;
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
                ROBO_ACTOR_STATS(unit)->unk_11 = attackSeq->savedStats[index].unk_11;
                ROBO_ACTOR_STATS(unit)->unk_10 = attackSeq->savedStats[index].unk_10;
            }
        }
        attackSeq->hasSavedStats = 0;
    }
}
