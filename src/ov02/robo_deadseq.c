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

typedef int s32;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned char u8;

#include "ov02/robo_battle.h"
#include "ov02/robo_battle_table.h"
#include "ov02/tu090.h"
#include "main/tu240.h"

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
    robo->unk_254 = 0;
    robo->unk_258 = 0;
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
/* ov02/tu085 reads the actor through its own record view. */
void battleSourceRecordRelease(void *releasedRecord);

void roboDeadseqReleaseSlot(BattleActor *robo) {
    s32 enemyCount;
    s32 orderKey;
    if (roboCurrentIsEnemy(robo) != 0) {
        enemyCount = roboRemainingEnemiesGet();
        roboRemainingEnemiesSet(enemyCount - 1);
    }
    orderKey = roboBattleUnitSlot(robo);
    roboOrderClearKey(orderKey);
    battleSourceRecordRelease(robo);
    publishEntryRecords();
}

extern const char gRoboDeadseqThinkName[];
extern const char gRoboDeadseqSourceFile[];
s32 func_00AAB820(s32, void *, void *, const char *, s32);
s32 func_001EA050(s32 effectHandle);
s32 func_001973D0(float value, float reference, float tolerance);
u32 xglSRand(void);
void func_00AB6460(BattleActor *actor, s32 motionIndex);
void roboDeadseqFinish(BattleActor *robo);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_deadseq", roboDeadseqUpdatePlayer);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_deadseq", roboDeadseqUpdateEnemy);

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
