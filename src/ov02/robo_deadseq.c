/*
 * OV02 original TU 72: 0x00aa4a50..0x00aa52f8 (14 functions)
 */
#include "common.h"
#include "ov02/tu071.h"

typedef int s32;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned char u8;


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

INCLUDE_ASM("asm/nonmatchings/ov02/robo_deadseq", func_00AA5198);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_deadseq", func_00AA5228);

extern void (*roboMotionIdTable[])(BattleActor *);

void roboDeadseqSetMotion(BattleActor *robo, s32 motionIndex) {
    void (*callback)(BattleActor *);

    callback = roboMotionIdTable[motionIndex];
    robo->callback = callback;
}
