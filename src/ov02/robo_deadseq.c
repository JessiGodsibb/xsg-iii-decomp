/*
 * OV02 original TU 72: 0x00aa4a50..0x00aa52f8 (14 functions)
 */
#include "common.h"
#include "ov02/tu071.h"

typedef int s32;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned char u8;

#include "ov02/robo_battle.h"
#include "ov02/robo_battle_table.h"

void roboDeadseqSetMotion(BattleActor *robo, s32 motionIndex);

void roboDeadseqSetFirstMotion(BattleActor *robo) {
    roboDeadseqSetMotion(robo, 0);
}

s32 func_00A871E8(void *);
s32 roboActorModeEnd();

void roboDeadseqStart(BattleActor *robo)
{
    BattleUnitSide *unitSide;
    BattleStats *stats;

    roboActorModeEnd();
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
    func_00A871E8(robo->battleUnit);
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
s32 func_00AA1300(s32);
s32 roboCurrentIsEnemy();
s32 roboOrderClearKey(s32);
void publishEntryRecords(void);
s32 battleSourceRecordRelease(s32);

void roboDeadseqReleaseSlot(s32 releasedIndex) {
    s32 enemyCount;
    s32 orderKey;
    if (roboCurrentIsEnemy() != 0) {
        enemyCount = roboRemainingEnemiesGet();
        roboRemainingEnemiesSet(enemyCount - 1);
    }
    orderKey = func_00AA1300(releasedIndex);
    roboOrderClearKey(orderKey);
    battleSourceRecordRelease(releasedIndex);
    publishEntryRecords();
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_deadseq", func_00AA4B88);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_deadseq", func_00AA4D00);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_deadseq", func_00AA4EB0);

void roboDeadseqNoop(void) {

}

void roboDeadseqFinish(BattleActor *robo) {
    robo->sequencePhase = 3;
    robo->actorFlags |= 0x800;
}

s32 battleActorHasUnitHandle(BattleActor *actor);
extern const char gRoboDeadseqSourceFile[];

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
            stats = robo->battleUnit != 0 ? robo->battleUnit->stats : 0;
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
