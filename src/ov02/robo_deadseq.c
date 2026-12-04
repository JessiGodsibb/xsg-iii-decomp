/*
 * OV02 original TU 72: 0x00aa4a50..0x00aa52f8 (14 functions)
 */
#include "common.h"
#include "ov02/robo.h"
#include "ov02/battle_drops.h"
#include "ov02/kmisc.h"
#include "ov02/kaogura.h"
#include "ov02/robo_deadseq.h"
#include "ov02/robo_script.h"
#include "ov02/robo_param.h"
#include "ov02/robo_menu.h"
#include "ov02/sound_effect.h"
#include "main/tu240.h"

typedef int s32;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned char u8;

#include "ov02/robo_battle.h"
#include "ov02/robo_battle_table.h"

/* Enemy death sequence timer thresholds: the voice and effect at 15, the last motion and the finish at 50. */
#define ROBO_DEADSEQ_ENEMY_EFFECT_TIME 15.0f
#define ROBO_DEADSEQ_ENEMY_FINISH_TIME 50.0f

/* The type of its definition in main/xgl_2.c; not declared in xgl_2.h: that header redefines the struct XglCamera of
 * main/tu237.h, and main/filter.c needs a u32 declaration (1 byte differs with this one). */
unsigned short xglSRand(void);

void roboDeadseqSetMotion(BattleActor *robo, s32 motionIndex);

/* Sets the actor's callback to motion 0 of roboMotionIdTable. */
void roboDeadseqSetFirstMotion(BattleActor *robo) {
    roboDeadseqSetMotion(robo, 0);
}

/* Starts the death sequence: motion 3 when the unit's stats have bit 0x80, else motion 1 for a battle key below 0x12,
 * else motion 2; then the unit rolls its drops. */
void roboDeadseqStart(BattleActor *robo)
{
    BattleUnitSide *unitSide;
    BattleStats *actorStats;

    roboActorModeEnd(robo);
    unitSide = robo->battleUnit;
    robo->sequencePhase = ROBO_DEADSEQ_PHASE_STARTED;
    actorStats = 0;
    if (unitSide != 0) {
        actorStats = unitSide->stats;
    }
    if (actorStats->motionFlags & 0x80) {
        roboDeadseqSetMotion(robo, 3);
        /* kept: the empty do/while is a codegen spacer; without it STRICT fails (the store to deadSeqState moves). */
        do { } while (0);
    } else if (robo->battleKey < 0x12U) {
        roboDeadseqSetMotion(robo, 1);
    } else {
        roboDeadseqSetMotion(robo, 2);
    }
    unitRollDrops(robo->battleUnit);
    robo->deadSeqState = 0;
    robo->deadSeqTimer = 0;
}

/* True while the death sequence is phase 1 to 3. */
s32 roboDeadseqIsActive(BattleActor *robo) {
    return robo->sequencePhase - 1 < 3U;
}

/* True when the death sequence is done (phase 3). */
s32 roboDeadseqIsDone(BattleActor *robo) {
    return robo->sequencePhase == ROBO_DEADSEQ_PHASE_DONE;
}

/* Puts the actor back to phase 0 (idle). */
void roboDeadseqReset(BattleActor *robo) {
    robo->sequencePhase = 0;
}

s32 roboRemainingEnemiesGet();
s32 roboRemainingEnemiesSet(s32);
s32 roboOrderClearKey(s32);
void publishEntryRecords(void);

/* Releases the actor's battle slot: an enemy leaves the remaining count, then its order key is cleared and its source
 * record released. */
void roboDeadseqReleaseSlot(BattleActor *robo) {
    s32 enemyCount;
    s32 orderKey;
    if (roboCurrentIsEnemy(robo) != 0) {
        enemyCount = roboRemainingEnemiesGet();
        roboRemainingEnemiesSet(enemyCount - 1);
    }
    orderKey = roboBattleUnitSlot(robo);
    roboOrderClearKey(orderKey);
    battleSourceRecordRelease((BattleSourceRecord *) robo);
    publishEntryRecords();
}

extern const char gRoboDeadseqThinkName[];
extern const char gRoboDeadseqSourceFile[];
s32 func_00AAB820(s32, void *, void *, const char *, s32);
s32 func_001EA050(s32 effectHandle);
s32 func_001973D0(float value, float reference, float tolerance);
void func_00AB6460(BattleActor *actor, s32 motionIndex);
void roboDeadseqFinish(BattleActor *robo);

/* The death sequence of a player, a state machine: deadSeqState is the state (0 start, 1 wait, 2 motion watch).
 * deadSeqTimer is the sequence timer, advanced by the camera default scale every call. */
void roboDeadseqUpdatePlayer(BattleActor *robo)
{
    if (robo->deadSeqState == 0) {
        if (func_001EA050(robo->unk_230[1]) == 0) {
            func_00AB1AE8(gRoboDeadseqThinkName, 5, robo, 0, 0);
            battleActorSoundStart(robo, 8);
            robo->sequencePhase = 2;
            if (soundSlotsAllFree() != 0) {
                func_00AAB820(0x17, robo, roboBattleUnitGet(robo->unitIndex, gRoboDeadseqSourceFile, 0x81),
                              gRoboDeadseqSourceFile, 0x81);
                battleActorApplyPendingHalfTurn(robo);
                battleActorSetDispatchMode(robo, 1);
                battleActorRequestSlotState(robo);
                func_00AB6460(robo, (xglSRand() & 1) + 2);
            }
            robo->deadSeqState = 1;
        }
    } else if (robo->deadSeqState == 1) {
        if (soundSlotsAllFree() != 0) {
            battleActorReset(robo);
            roboDeadseqReleaseSlot(robo);
            robo->deadSeqState = 2;
        }
    } else if (robo->deadSeqState == 2) {
        if (func_001973D0(robo->ratioShadow, robo->ratio, 0.05f) != 0) {
            roboDeadseqSetMotion(robo, 4);
            roboDeadseqFinish(robo);
        }
    }
    robo->deadSeqTimer += xglCameraGetDefaultScale();
}

/* The death sequence of an enemy, by BattleActor.deadSeqState: start the think script, after 15 time units play the voice
 * and effect for the unit's motion flags and release its slot, after 50 set the last motion and finish. */
void roboDeadseqUpdateEnemy(BattleActor *robo)
{
    if (robo->deadSeqState == 0) {
        robo->sequencePhase = ROBO_DEADSEQ_PHASE_RUNNING;
        func_00AB1AE8(gRoboDeadseqThinkName, 5, robo, 0, 0);
        robo->deadSeqState = 1;
    } else if (robo->deadSeqState == 1) {
        if (robo->deadSeqTimer >= ROBO_DEADSEQ_ENEMY_EFFECT_TIME) {
            roboBattleUnitSlot(robo);
            if (ROBO_ACTOR_STATS(robo)->motionFlags & 0x01) {
                seStartDefaultVoice(0x2A);
                battleActorSpawnEvent(robo, robo, ROBO_EFFECT_CATEGORY, 0x0E);
            } else if (ROBO_ACTOR_STATS(robo)->motionFlags & 0x02) {
                seStartDefaultVoice(0x29);
                battleActorSpawnEvent(robo, robo, ROBO_EFFECT_CATEGORY, 0x0D);
            } else {
                seStartDefaultVoice(0x28);
                battleActorSpawnEvent(robo, robo, ROBO_EFFECT_CATEGORY, 0x0F);
            }
            vectorRowsZero(&robo->vectorRows);
            battleActorReset(robo);
            textResetMode();
            roboDeadseqReleaseSlot(robo);
            robo->deadSeqState = 2;
        }
    } else if (robo->deadSeqState == 2) {
        if (robo->deadSeqTimer >= ROBO_DEADSEQ_ENEMY_FINISH_TIME) {
            roboDeadseqSetMotion(robo, 4);
            roboDeadseqFinish(robo);
            robo->deadSeqState = 3;
        }
    }
    robo->deadSeqTimer += xglCameraGetDefaultScale();
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_deadseq", func_00AA4EB0);

/* Does nothing. */
void roboDeadseqNoop(void) {

}

/* Sets phase 3 (done) and flags the actor for removal (ROBO_ACTOR_FLAG_DEAD_SEQ_DONE). */
void roboDeadseqFinish(BattleActor *robo) {
    robo->sequencePhase = ROBO_DEADSEQ_PHASE_DONE;
    robo->actorFlags |= ROBO_ACTOR_FLAG_DEAD_SEQ_DONE;
}

/* True when no unit with a handle is in death sequence phase 1 or 2. */
s32 roboDeadseqNoneInProgress(void) {
    s32 battleSlotIndex;
    s32 noneInProgress;
    BattleActor *robo;

    noneInProgress = 1;
    for (battleSlotIndex = 0; battleSlotIndex < ROBO_BATTLE_UNIT_COUNT; battleSlotIndex++) {
        robo = roboBattleUnitGet(battleSlotIndex, gRoboDeadseqSourceFile, 0x173);
        if (battleActorHasUnitHandle(robo) != 0 && (u32) (robo->sequencePhase - ROBO_DEADSEQ_PHASE_STARTED) < 2) {
            noneInProgress = 0;
            break;
        }
    }
    return noneInProgress;
}

/* True when a unit with a handle is in phase 2 and its stats have motion flag 0x80. (Placeholder name: no caller in src/ov02.) */
s32 roboDeadseqAnyMotionFlagged(void) {
    s32 battleSlotIndex;
    s32 found;
    BattleActor *robo;
    BattleStats *actorStats;

    found = 0;
    for (battleSlotIndex = 0; battleSlotIndex < ROBO_BATTLE_UNIT_COUNT; battleSlotIndex++) {
        robo = roboBattleUnitGet(battleSlotIndex, gRoboDeadseqSourceFile, 0x185);
        if (battleActorHasUnitHandle(robo) != 0 && robo->sequencePhase == ROBO_DEADSEQ_PHASE_RUNNING) {
            actorStats = ROBO_ACTOR_STATS(robo);
            if (actorStats->motionFlags & 0x80) {
                found = 1;
                break;
            }
        }
    }
    return found;
}

extern void (* const roboMotionIdTable[])(BattleActor *);

/* Sets the actor's callback to the motion roboMotionIdTable[motionIndex]. */
void roboDeadseqSetMotion(BattleActor *robo, s32 motionIndex) {
    void (*callback)(BattleActor *);

    callback = roboMotionIdTable[motionIndex];
    robo->callback = callback;
}

/* .rodata: the name strings, the Shift-JIS text of func_00AA4EB0, its float constants and the motion table, in address order. */
void func_00AA4EB0(BattleActor *robo);

const char gRoboDeadseqThinkName[8] = "think";
const char gRoboDeadseqSourceFile[24] = "robo_deadseq.euc.c";
/* JP: 同時発生のため特殊死亡をスキップ %s
 * EN: Skipping the special death because of a simultaneous occurrence %s */
const char gRoboDeadseqSkipFormat[48] = "\xc6" "\xb1" "\xbb" "\xfe" "\xc8" "\xaf" "\xc0" "\xb8" "\xa4" "\xce" "\xa4" "\xbf" "\xa4" "\xe1" "\xc6" "\xc3" "\xbc" "\xec" "\xbb" "\xe0" "\xcb" "\xb4" "\xa4" "\xf2" "\xa5" "\xb9" "\xa5" "\xad" "\xa5" "\xc3" "\xa5" "\xd7" " %s";
const float gRoboDeadseqHeightOffsets[4] = {
    0.0f, -15.0f, -90.0f, 0.0f
};
void (* const roboMotionIdTable[8])(BattleActor *) = {
    roboDeadseqReset,
    roboDeadseqUpdatePlayer,
    roboDeadseqUpdateEnemy,
    func_00AA4EB0,
    roboDeadseqNoop
};
