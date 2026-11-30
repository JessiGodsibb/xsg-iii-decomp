/*
 * OV02 original TU 70: 0x00aa1908..0x00aa2268 (17 functions)
 */
#include "common.h"
#include "ov02/robo_battle_table.h"

typedef int s32;
typedef signed char s8;
typedef unsigned char u8;

/* One entry of the robo order table: a key and an active flag. */
typedef struct RoboOrderEntry {
    s32 key;                        /* 0x00 */
    s32 active;                     /* 0x04: cleared by roboOrderClearKey */
} RoboOrderEntry;

/* The robo order table at gRoboOrderTable, 0x78 bytes. */
typedef struct RoboOrderTable {
    RoboOrderEntry orderEntries[13];     /* 0x00..0x67 */
    s32 orderEntryCount;                 /* 0x68 */
    u8 unk_6C[4];
    s32 orderCursor;                     /* 0x70: -1 after reset */
    u8 unk_74[4];
} RoboOrderTable;

extern RoboOrderTable gRoboOrderTable;

s32 roboOrderGetCurrentUnit(void) {
    return gRoboBattleTable.orderCurrentUnit;
}

void roboOrderSetCurrentUnit(s32 unitId) {
    gRoboBattleTable.orderCurrentUnit = unitId;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_order", func_00AA1928);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_order", func_00AA1988);

void *memset(void *, s32, s32);

void roboOrderReset(void) {
    memset(&gRoboOrderTable, 0, 0x78);
    gRoboOrderTable.orderCursor = -1;
}

s32 roboOrderCursorOutOfRange(void)
{
    s32 cursorOutOfRange;

    cursorOutOfRange = 0;
    if ((gRoboOrderTable.orderCursor < 0) || (gRoboOrderTable.orderCursor >= gRoboOrderTable.orderEntryCount))
    {
        cursorOutOfRange = 1;
    }
    return cursorOutOfRange;
}

s32 roboOrderGetCounter(void) {
    return gRoboOrderTable.orderEntryCount;
}

s32 roboOrderClearKey(s32 key) {
    RoboOrderEntry *orderEntry;
    s32 lastKey;
    s32 remaining;

    lastKey = (s32) &gRoboOrderTable;
    remaining = gRoboOrderTable.orderEntryCount;
    if (remaining > 0) {
        orderEntry = gRoboOrderTable.orderEntries;
        do {
            lastKey = orderEntry->key;
            if (lastKey == key) {
                orderEntry->active = 0;
            }
            remaining -= 1;
            orderEntry += 1;
        } while (remaining != 0);
    }
    return lastKey;
}

s32 func_00AA1DE0(s32);

void roboOrderAdvanceDefault(void) {
    func_00AA1DE0(0);
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_order", roboOrderAppend);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_order", func_00AA1C00);

s32 roboOrderEntryKey(s32 orderEntryIndex) {
    return gRoboOrderTable.orderEntries[orderEntryIndex].key;
}

s32 roboOrderEntryFindByKey(s32 key) {
    /* Table held in a local: with direct gRoboOrderTable access the function is 21 words, not 22. */
    RoboOrderTable *table = &gRoboOrderTable;
    s32 index;

    for (index = 0; index < table->orderEntryCount; index++) {
        if (table->orderEntries[index].active != 0 && table->orderEntries[index].key == key) {
            return index;
        }
    }
    return -1;
}

s32 roboOrderGetFlag(void) {
    return gRoboOrderTable.orderCursor;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_order", func_00AA1DE0);

extern const char gRoboOrderCallerFile[];
#include "ov02/robo_battle.h"
s32 func_00AA1300(BattleActor *);
s32 roboParamRollScore(BattleActor *);

s32 roboOrderCompare(s32 *firstUnitId, s32 *secondUnitId) {
    BattleActor *firstActor;
    BattleActor *secondActor;
    s32 firstRank;
    s32 secondRank;

    firstActor = roboBattleUnitGet(*firstUnitId, gRoboOrderCallerFile, 0xFB);
    secondActor = roboBattleUnitGet(*secondUnitId, gRoboOrderCallerFile, 0xFC);
    firstRank = roboParamRollScore(firstActor);
    secondRank = roboParamRollScore(secondActor);
    if (firstRank == secondRank) {
        firstRank = func_00AA1300(firstActor);
        secondRank = func_00AA1300(secondActor);
    }
    return firstRank - secondRank;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_order", func_00AA1FA0);
