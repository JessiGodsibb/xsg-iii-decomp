/*
 * OV02 original TU 77: 0x00aa7160..0x00aa7890 (10 functions)
 */
#include "common.h"
#include "main/assert_fail.h"
#include "ov02/robo_attackseq.h"
#include "ov02/robo_battle.h"
#include "ov02/robo_param.h"
#include "ov02/calc_hit.h"
#include "ov02/robo.h"
#include "ov02/robo_cmd.h"
#include "ov02/movescript.h"
#include "ov02/robo_motion.h"
#include "ov02/battle_scene.h"
#include "main/runtime.h"

typedef int s32;

static RoboAttackSeq gRoboAttackSeq;

/* The attack sequence state block. */
RoboAttackSeq *roboAttackSeqGetState(void) {
    return &gRoboAttackSeq;
}

/* Zeroes the whole attack sequence state. */
void roboAttackSeqClear(void) {
    RoboAttackSeq *attackSeq;
    attackSeq = roboAttackSeqGetState();
    memset(attackSeq, 0, sizeof(RoboAttackSeq));
}

void battleActorAdvanceMoveScript(BattleActor *);
s32 roboActorIsSettled(BattleActor *);
void robotEntryUpdateStep(s32);

/* One update of the attack sequence: moves every battle actor by its move script, runs the handler callback while
 * the sequence is in the callback phase, steps the robot entries and advances every actor again. */
void roboAttackSeqUpdate(void) {
    BattleActor *targetActor;
    s32 scriptSlot;
    s32 advanceSlot;
    s32 entryStepFlag;
    RoboAttackSeq *attackSeq;
    BattleActor *scriptActor;
    BattleActor *advanceActor;

    entryStepFlag = 0;
    attackSeq = roboAttackSeqGetState();
    scriptSlot = 0;
    do {
        scriptActor = roboBattleUnitGet(scriptSlot, "robo_attackseq.euc.c", 0x27);
        battleActorUpdateMoveScript(scriptActor);
        scriptSlot += 1;
    } while (scriptSlot < ROBO_BATTLE_UNIT_COUNT);
    if (attackSeq->attackPhase == ROBO_ATTACK_PHASE_CALLBACK) {
        if (attackSeq->handler.callback == 0) {
            assertFailed("pAS->StateFunc", "robo_attackseq.euc.c", 0x2B);
        }
        attackSeq->handler.callback();
        targetActor = attackSeq->targetActor;
        if ((battleActorHasUnitHandle(targetActor) != 0) && (roboCurrentIsPlayer(targetActor) != 0)) {
            entryStepFlag = roboActorIsSettled(targetActor) == 0;
        }
    }
    robotEntryUpdateStep(entryStepFlag);
    advanceSlot = 0;
    do {
        advanceActor = roboBattleUnitGet(advanceSlot, "robo_attackseq.euc.c", 0x3F);
        battleActorAdvanceMoveScript(advanceActor);
        advanceSlot += 1;
    } while (advanceSlot < ROBO_BATTLE_UNIT_COUNT);
}

void scKeyRangeReset(s32 key);

/* Resets the key ranges of every battle unit when a reset is requested, then clears the request. */
void roboAttackSeqResetKeyRanges(void)
{
    RoboAttackSeq *attackSeq;
    s32 index;
    BattleActor *slotActor;

    attackSeq = roboAttackSeqGetState();
    if (attackSeq->keyRangeResetRequested != 0) {
        for (index = 0; index < ROBO_BATTLE_UNIT_COUNT; index += 1) {
            slotActor = roboBattleUnitGet(index, "robo_attackseq.euc.c", 0x4B);
            if (battleActorHasUnitHandle(slotActor) != 0) {
                /* Null-guarded: slotActor->battleUnit->motionActor alone differs by 13 words. */
                scKeyRangeReset((s32) (slotActor->battleUnit != 0 ? slotActor->battleUnit->motionActor : 0));
            }
        }
        attackSeq->keyRangeResetRequested = 0;
    }
}

/* BattleActor.actorFlags: the positions keep their height. */
#define ROBO_ACTOR_FLAG_NO_HEIGHT_CLAMP 0x8

void roboAttackSeqRestoreStats(void);
void scSampleEnableClear(void);

/* Clamps the heights of the attack actor and of every record actor, makes each current height its home height, applies
 * the main record entry to every record actor, resets the actors and clears the record block. */
void roboAttackSeqEnd(void) {
    RoboAttackSeq *attackSeq;
    CombatSession *recordBlock;
    Combatant *mainAttacker;
    BattleActor *actor;
    s32 i;

    attackSeq = roboAttackSeqGetState();
    recordBlock = battleRecordBlockGet();
    mainAttacker = recordBlock->attackers;
    attackSeq->attackPhase = 0;
    moveScriptClampHeight(&attackSeq->attackActor->position);
    /* Stored through the DoublewordVector4 union (alias set 0, as the original's store): the plain
     * `attackSeq->attackActor->homePosition.y = attackSeq->attackActor->position.y;` does not reload attackActor for
     * the reset call (2 words differ). */
    ((DoublewordVector4 *) &attackSeq->attackActor->homePosition)->vector.y = attackSeq->attackActor->position.y;
    battleActorStateReset(attackSeq->attackActor, 0);
    roboAttackSeqRestoreStats();
    for (i = 0; i < recordBlock->targetCount; i++) {
        actor = roboBattleActorFindByUnit(recordBlock->targets[i].unit);
        if (battleActorHasUnitHandle(actor) != 0) {
            if ((actor->actorFlags & ROBO_ACTOR_FLAG_NO_HEIGHT_CLAMP) == 0) {
                moveScriptClampHeight(&actor->position);
                moveScriptClampHeight(&actor->targetPosition);
            }
            actor->homePosition.y = actor->position.y;
            calcStatAtk(mainAttacker, &recordBlock->targets[i]);
            battleActorStateReset(actor, 0);
        }
    }
    scSampleEnableClear();
    battleRecordBlockClear();
}

s32 roboBattleFlowSetState(s32 kind, const char *file, s32 line);

/* Sets the phase after a queued command: 3 when the queue is exhausted or flag is set, else 2. */
void roboAttackSeqSetState(BattleActor *targetActor, s32 flag) {
    RoboAttackSeq *attackSeq;

    attackSeq = roboAttackSeqGetState();
    if ((queueIsExhausted(targetActor) != 0) || (flag != 0)) {
        attackSeq->attackPhase = 3;
        roboBattleFlowSetState(8, "robo_attackseq.euc.c", 0x9F);
        return;
    }
    attackSeq->attackPhase = 2;
}

const int gRoboAttackSeqFullWeights[4] = {
    128, 128, 128, 128
};
const int gRoboAttackSeqMaskTable[20] = {
    128, 0, 0, 128, 0, 128, 0, 128,
    0, 0, 128, 128, 128, 128, 0, 128,
    128, 0, 128, 128
};

INCLUDE_ASM("asm/nonmatchings/ov02/robo_attackseq", func_00AA74F0);

/* Nonzero while the attack sequence is in the callback phase. */
s32 roboAttackSeqIsActive(void) {
    return roboAttackSeqGetState()->attackPhase == ROBO_ATTACK_PHASE_CALLBACK;
}

/* Saves BattleStats.evadeRate and hitRate of every unit. */
void roboAttackSeqSaveStats(void) {
    RoboAttackSeq *attackSeq;
    s32 index;
    BattleActor *slotActor;

    attackSeq = roboAttackSeqGetState();
    attackSeq->hasSavedStats = 1;
    for (index = 0; index < ROBO_BATTLE_UNIT_COUNT; index++) {
        slotActor = roboBattleUnitGet(index, "robo_attackseq.euc.c", 0x103);
        if (battleActorHasUnitHandle(slotActor) != 0) {
            attackSeq->savedStats[index].evadeRate = ROBO_ACTOR_STATS(slotActor)->evadeRate;
            attackSeq->savedStats[index].hitRate = ROBO_ACTOR_STATS(slotActor)->hitRate;
        }
    }
}

/* Writes the values saved by roboAttackSeqSaveStats back, once. */
void roboAttackSeqRestoreStats(void) {
    RoboAttackSeq *attackSeq;
    s32 index;
    BattleActor *slotActor;

    attackSeq = roboAttackSeqGetState();
    if (attackSeq->hasSavedStats != 0) {
        for (index = 0; index < ROBO_BATTLE_UNIT_COUNT; index++) {
            slotActor = roboBattleUnitGet(index, "robo_attackseq.euc.c", 0x116);
            if (battleActorHasUnitHandle(slotActor) != 0) {
                ROBO_ACTOR_STATS(slotActor)->evadeRate = attackSeq->savedStats[index].evadeRate;
                ROBO_ACTOR_STATS(slotActor)->hitRate = attackSeq->savedStats[index].hitRate;
            }
        }
        attackSeq->hasSavedStats = 0;
    }
}

/* .bss: the uninitialized data of this file, in address order. */
static RoboAttackSeq gRoboAttackSeq;
