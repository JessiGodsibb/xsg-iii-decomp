/*
 * OV02 original TU 72: 0x00aa4a50..0x00aa52f8 (14 functions)
 */
#include "common.h"
#include "ov02/tu071.h"
#include "ov02/tu016.h"
#include "ov02/tu063.h"
#include "ov02/tu065.h"
#include "ov02/robo_deadseq.h"
#include "ov02/robo_script.h"
#include "ov02/robo_param.h"
#include "ov02/tu085.h"
#include "ov02/tu090.h"
#include "main/tu240.h"

typedef int s32;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned char u8;

#include "ov02/robo_battle.h"
#include "ov02/robo_battle_table.h"

/* The type of its definition in main/xgl_2.c; not declared in xgl_2.h: that header redefines the struct XglCamera of
 * main/tu237.h, and main/filter.c needs a u32 declaration (1 byte differs with this one). */
unsigned short xglSRand(void);

void roboDeadseqSetMotion(BattleActor *robo, s32 motionIndex);

void roboDeadseqSetFirstMotion(BattleActor *robo) {
    roboDeadseqSetMotion(robo, 0);
}

void roboDeadseqStart(BattleActor *robo)
{
    BattleUnitSide *unitSide;
    BattleStats *stats;

    roboActorModeEnd(robo);
    unitSide = robo->battleUnit;
    robo->sequencePhase = 1;
    stats = 0;
    if (unitSide != 0) {
        stats = unitSide->stats;
    }
    if (stats->motionFlags & 0x80) {
        roboDeadseqSetMotion(robo, 3);
        do { } while (0);
    } else if ((u32) robo->battle_key < 0x12U) {
        roboDeadseqSetMotion(robo, 1);
    } else {
        roboDeadseqSetMotion(robo, 2);
    }
    unitRollDrops(robo->battleUnit);
    robo->deadSeqState = 0;
    robo->deadSeqTimer = 0;
}

s32 roboDeadseqIsActive(BattleActor *robo) {
    return robo->sequencePhase - 1 < 3U;
}

s32 roboDeadseqIsDone(BattleActor *robo) {
    return robo->sequencePhase == 3;
}

void roboDeadseqReset(BattleActor *robo) {
    robo->sequencePhase = 0;
}

s32 roboRemainingEnemiesGet();
s32 roboRemainingEnemiesSet(s32);
s32 roboOrderClearKey(s32);
void publishEntryRecords(void);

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
        robo->sequencePhase = 2;
        func_00AB1AE8(gRoboDeadseqThinkName, 5, robo, 0, 0);
        robo->deadSeqState = 1;
    } else if (robo->deadSeqState == 1) {
        if (robo->deadSeqTimer >= 15.0f) {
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
        if (robo->deadSeqTimer >= 50.0f) {
            roboDeadseqSetMotion(robo, 4);
            roboDeadseqFinish(robo);
            robo->deadSeqState = 3;
        }
    }
    robo->deadSeqTimer += xglCameraGetDefaultScale();
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_deadseq", func_00AA4EB0);

void roboDeadseqNoop(void) {

}

void roboDeadseqFinish(BattleActor *robo) {
    robo->sequencePhase = 3;
    robo->actorFlags |= 0x800;
}

/* True when no unit with a handle is in death sequence phase 1 or 2. */
s32 roboDeadseqNoneInProgress(void) {
    s32 index;
    s32 result;
    BattleActor *robo;

    result = 1;
    for (index = 0; index < ROBO_BATTLE_UNIT_COUNT; index++) {
        robo = roboBattleUnitGet(index, gRoboDeadseqSourceFile, 0x173);
        if (battleActorHasUnitHandle(robo) != 0 && (u32) (robo->sequencePhase - 1) < 2) {
            result = 0;
            break;
        }
    }
    return result;
}

s32 func_00AA5228(void) {
    s32 index;
    s32 found;
    BattleActor *robo;
    BattleStats *stats;

    found = 0;
    for (index = 0; index < ROBO_BATTLE_UNIT_COUNT; index++) {
        robo = roboBattleUnitGet(index, gRoboDeadseqSourceFile, 0x185);
        if (battleActorHasUnitHandle(robo) != 0 && robo->sequencePhase == 2) {
            stats = ROBO_ACTOR_STATS(robo);
            if (stats->motionFlags & 0x80) {
                found = 1;
                break;
            }
        }
    }
    return found;
}

extern void (*roboMotionIdTable[])(BattleActor *);

void roboDeadseqSetMotion(BattleActor *robo, s32 motionIndex) {
    void (*callback)(BattleActor *);

    callback = roboMotionIdTable[motionIndex];
    robo->callback = callback;
}
