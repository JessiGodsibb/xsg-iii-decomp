/*
 * Battle TU 86: 0x00ab06c8..0x00ab0868 (5 functions). Sort key compare, the ready-value test and a battle stat store.
 */
#include "common.h"
#include "ov02/battle_data_records.h"
#include "ov02/battle_inventory.h"

typedef signed char s8;

typedef int s32;

typedef float f32;

typedef unsigned short u16;

typedef unsigned char u8;

/* Sort key read by entryCompareKey: a float at +4 of the entry. */
struct SortKeyEntry {
    s32 unk_00;
    f32 key;
};

/* Orders two sort entries by their key: -1, 1, or 0 when equal. */
s32 entryCompareKey(const struct SortKeyEntry *left, const struct SortKeyEntry *right) {
    f32 leftValue;
    f32 rightValue;

    leftValue = left->key;
    rightValue = right->key;
    if (leftValue < rightValue) {
        return -1;
    }
    if (rightValue < leftValue) {
        return 1;
    }
    return 0;
}

/* Returns 1 when the battle slot entryNumber has both ready bits (0x12) set, and stores its item count in *readyValue. */
s32 slotGetReadyValue(s32 entryNumber, s32 *readyValue) {
    s32 isReady;

    isReady = (battleSlotGet(entryNumber)->readyFlags & 0x12) == 0x12;
    if ((isReady != 0) && (readyValue != 0)) {
        *readyValue = battleItemCountGet(entryNumber);
    }
    return isReady;
}

#include "ov02/robo.h"
#include "main/battle_shared.h"

/* Returns 1 when some battle slot 1..64 is ready with a nonzero item count, else 0. */
s32 battleAnyReadySlotHasItems(void) {
    s32 slotNumber;
    s32 readyValue;

    for (slotNumber = 1; slotNumber < 65; slotNumber++) {
        if (slotGetReadyValue(slotNumber, &readyValue) && readyValue > 0) {
            return 1;
        }
    }
    return 0;
}

/* Returns 1 unless gSbThreadBlock.threadFlags has bit 0x2 set or the actor's battle unit faces away
 * (BATTLE_UNIT_FACING_AWAY). */
s32 battleActorIsSelectable(BattleActor *actor) {
    if (!(gSbThreadBlock.threadFlags & 2)) {
        if (!(actor->battleUnit->targetingFlags & BATTLE_UNIT_FACING_AWAY)) {
            return 1;
        }
    }
    return 0;
}

void unitSetCommandTarget();

/* Stores the stat value in the battle unit when the slot entry targets through commandArgA. unitSetCommandTarget
 * always runs first. */
void battleUnitSetStatValue(BattleActor *battleUnit, s32 battleStatIndex, s32 battleStatValue) {
    unitSetCommandTarget();
    if (battleSlotGet(battleStatIndex)->flags & BATTLE_SLOT_TARGETS_ARG_A) {
        battleActorStoreAndRefresh(battleUnit, battleStatValue);
    }
}
