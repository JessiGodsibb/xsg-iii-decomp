/*
 * OV02 original TU 70: 0x00aa1908..0x00aa2268 (17 functions)
 */
#include "common.h"
#include "ov02/tu071.h"
#include "ov02/robo_battle_table.h"
#include "ov02/robo_battle.h"
#include "main/assert_fail.h"
#include "ov02/tu071.h"
#include "ov02/robo_order.h"

typedef int s32;
typedef signed char s8;
typedef unsigned char u8;

/* Whether an order entry still takes part in the order. */
typedef enum RoboOrderEntryState {
    ROBO_ORDER_ENTRY_INACTIVE,
    ROBO_ORDER_ENTRY_ACTIVE
} RoboOrderEntryState;

/* One entry of the robo order table: a key and an active flag. */
typedef struct RoboOrderEntry {
    s32 key;                        /* 0x00 */
    /* An enum, not s32: with s32 the insert in roboOrderInsertBefore orders its two stores differently (8 words; the
     * enum's own alias set lets the key store go first). */
    RoboOrderEntryState active;     /* 0x04: cleared by roboOrderClearKey */
} RoboOrderEntry;

/* The robo order table at gRoboOrderTable, 0x78 bytes. */
typedef struct RoboOrderTable {
    RoboOrderEntry orderEntries[13];     /* 0x00..0x67 */
    s32 orderEntryCount;                 /* 0x68 */
    u8 unk_6C[4];
    s32 orderCursor;                     /* 0x70: -1 after reset */
    s32 currentKey;                      /* 0x74: key of the entry the order last stopped on */
} RoboOrderTable;

extern RoboOrderTable gRoboOrderTable;

s32 roboOrderGetCurrentUnit(void) {
    return gRoboBattleTable.orderCurrentUnit;
}

void roboOrderSetCurrentUnit(s32 unitId) {
    gRoboBattleTable.orderCurrentUnit = unitId;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_order", func_00AA1928);

extern const char gRoboOrderCallerFile[];
void roboOrderReset(void);
s32 roboOrderAdvance(s32 mode);

/* Marks units for a half turn (mode 1: the enemy slots, mode 2: the player slots), resets the order and advances it. */
s32 roboOrderStart(s32 mode) {
    s32 slot;
    BattleActor *actor;

    if (mode == 1) {
        for (slot = ROBO_BATTLE_PLAYER_COUNT; slot < ROBO_BATTLE_UNIT_COUNT; slot++) {
            actor = roboBattleUnitGet(slot, gRoboOrderCallerFile, 0x34);
            if (battleActorHasUnitHandle(actor) != 0) {
                actor->battleUnit->targetingFlags |= BATTLE_UNIT_FACING_AWAY;
            }
        }
    }
    if (mode == 2) {
        for (slot = 0; slot < ROBO_BATTLE_PLAYER_COUNT; slot++) {
            actor = roboBattleUnitGet(slot, gRoboOrderCallerFile, 0x3E);
            if (battleActorHasUnitHandle(actor) != 0) {
                actor->battleUnit->targetingFlags |= BATTLE_UNIT_FACING_AWAY;
            }
        }
    }
    roboOrderReset();
    return roboOrderAdvance(mode);
}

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
                orderEntry->active = ROBO_ORDER_ENTRY_INACTIVE;
            }
            remaining -= 1;
            orderEntry += 1;
        } while (remaining != 0);
    }
    return lastKey;
}


void roboOrderAdvanceDefault(void) {
    roboOrderAdvance(0);
}

extern const char gRoboOrderListFullAssert[];

void roboOrderAppend(s32 slot) {
    s32 index;

    if (gRoboOrderTable.orderEntryCount >= ROBO_BATTLE_UNIT_COUNT) {
        assertFailed(gRoboOrderListFullAssert, gRoboOrderCallerFile, 0x7E);
    }
    roboBattleUnitGet(slot, gRoboOrderCallerFile, 0x81);
    gRoboOrderTable.orderEntries[gRoboOrderTable.orderEntryCount].key = slot;
    /* The count is held in index: orderEntries[orderEntryCount++] differs by 10 words. */
    index = gRoboOrderTable.orderEntryCount;
    gRoboOrderTable.orderEntryCount = index + 1;
    gRoboOrderTable.orderEntries[index].active = ROBO_ORDER_ENTRY_ACTIVE;
}

extern const char gRoboOrderKeyMissingMessage[];               /* EUC-JP "replacement source not found" */
extern const char gRoboOrderPosRangeAssert[];               /* "0 <= pOrder->nPos" */

/* Inserts an active entry for newKey in front of the entry keyed key, keeps the cursor on the same entry and
 * refreshes the current key; logs an error when key is not in the order. */
void roboOrderInsertBefore(s32 key, s32 newKey) {
    RoboOrderTable *order = &gRoboOrderTable;
    s32 index;
    s32 i;

    index = -1;
    for (i = 0; i < order->orderEntryCount + 1; i++) {
        if (order->orderEntries[i].key == key) {
            index = i;
            break;
        }
    }
    if (index == -1) {
        func_001936F0(gRoboOrderCallerFile, 0x9C, gRoboOrderKeyMissingMessage);
        return;
    }
    {
        /* Copies counted from the last entry: the plain downward loop from orderEntryCount to index differs by 15
         * words. */
        s32 last = order->orderEntryCount - 1;

        for (i = 0; i < order->orderEntryCount - index; i++) {
            order->orderEntries[last - i + 1] = order->orderEntries[last - i];
        }
    }
    order->orderEntries[index].key = newKey;
    order->orderEntries[index].active = ROBO_ORDER_ENTRY_ACTIVE;
    order->orderEntryCount++;
    if (index < order->orderCursor) {
        order->orderCursor++;
    }
    if (order->orderCursor < 0) {
        assertFailed(gRoboOrderPosRangeAssert, gRoboOrderCallerFile, 0xAF);
    }
    order->currentKey = order->orderEntries[order->orderCursor].key;
}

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

void func_00AA1FA0(s32 mode);

/* Advances the order to the next unit that has a handle and a nonzero stats amount and stores its key as the current
 * key. Past the last entry it calls func_00AA1FA0(mode) and returns 1, otherwise 0. */
s32 roboOrderAdvance(s32 mode) {
    /* Table held in a local: direct gRoboOrderTable access gives 81 words, not 74. */
    RoboOrderTable *order = &gRoboOrderTable;
    BattleActor *actor;
    s32 pastEnd;

    pastEnd = 0;
    /* The bound is tested inside the loop: as the for condition (with the end test after the
     * loop) it is copied to the loop entry: 83 words instead of 74. */
    for (order->orderCursor++;; order->orderCursor++) {
        if (order->orderCursor >= order->orderEntryCount) {
            func_00AA1FA0(mode);
            pastEnd = 1;
            break;
        }
        actor = roboBattleUnitGet(order->orderEntries[order->orderCursor].key, gRoboOrderCallerFile, 0xE3);
        if (battleActorHasUnitHandle(actor) != 0 && ROBO_ACTOR_STATS(actor)->hp != 0) {
            roboBattleUnitGet(order->orderEntries[order->orderCursor].key, gRoboOrderCallerFile, 0xE8);
            if (order->orderCursor < 0) {
                assertFailed(gRoboOrderPosRangeAssert, gRoboOrderCallerFile, 0xED);
            }
            order->currentKey = order->orderEntries[order->orderCursor].key;
            break;
        }
    }
    return pastEnd;
}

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
        firstRank = roboBattleUnitSlot(firstActor);
        secondRank = roboBattleUnitSlot(secondActor);
    }
    return firstRank - secondRank;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_order", func_00AA1FA0);
