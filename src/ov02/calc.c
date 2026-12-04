/*
 * OV02 original TU 59: 0x00a982e8..0x00a98ec8 (16 functions)
 */
#include "common.h"
#include "ov02/tu017.h"
#include "ov02/tu009.h"
#include "ov02/calc.h"
#include "main/battle_shared.h"
#include "ov02/tu071.h"
#include "ov02/tu014.h"
#include "ov02/tu046.h"

void func_00A988E0(BattleStats *entry, int keyA, int keyB);
void *memset(void *destination, int value, unsigned int count);

/* Keys below BATTLE_UNIT_COUNT live in pool A (10 entries); the others in pool B (5 entries). */
#define BATTLE_POOL_A_COUNT 10
#define BATTLE_POOL_B_COUNT 5

void battleEntryNoop(void) {

}

BattleStats * battleEntrySlot(int key) {
    if (!(key < BATTLE_UNIT_COUNT)) {
        return 0;
    }
    return gBattleKeySlots + (key - 1);
}

INCLUDE_ASM("asm/nonmatchings/ov02/calc", func_00A98330);

/* Bytes of the character record batUnitRecordGet returns: the head of a pool entry, which the code reads as the unit's
 * BattleStats. */
#define BATTLE_BASE_RECORD_BYTES 0x38

/* BattleStats.motionFlags bit that sets mode number 1 (BattleStats.modeNumber) in the new entry. */
#define BATTLE_BASE_FLAG_MODE_ONE 0x20

/* Rebuilds a pool entry from the base record of the key. */
void battleEntryLoadBase(BattleStats *entry, s32 key) {
    memset(entry, 0, sizeof(BattleStats));
    /* The builtin: plain memcpy is emitted as a call here (35 words differ). */
    __builtin_memcpy(entry, batUnitRecordGet(key), BATTLE_BASE_RECORD_BYTES);
    entry->lookupKey = key;
    entry->hp = entry->maxHp;
    entry->ep = entry->maxEp;
    if (entry->motionFlags & BATTLE_BASE_FLAG_MODE_ONE) {
        entry->modeNumber = 1;
    }
}

void unitSideInitEntry(BattleUnit *owner, s32 key) {
    BattleStats *ownerEntry;
    BattleStats *keySlot;

    ownerEntry = owner->stats;
    if (key < BATTLE_UNIT_COUNT) {
        keySlot = battleEntrySlot(key);
        battleEntryCopy(keySlot, ownerEntry);
    } else {
        battleEntryLoadBase(ownerEntry, key);
    }
    unitApplyEquipment(owner);
    unitApplyEquippedItems(owner);
}

extern BattleStats gBattlePoolA[];
extern BattleStats gBattlePoolB[];

/* Clears both pools. */
void battleEntryClearPools(void) {
    memset(gBattlePoolA, 0, BATTLE_POOL_A_COUNT * sizeof(BattleStats));
    memset(gBattlePoolB, 0, BATTLE_POOL_B_COUNT * sizeof(BattleStats));
}

BattleStats *battleEntryFindByKey(int key)
{
    int candidateIndex;

    for (candidateIndex = 0; candidateIndex < BATTLE_POOL_A_COUNT; candidateIndex++) {
        if (gBattlePoolA[candidateIndex].lookupKey == key) {
            return &gBattlePoolA[candidateIndex];
        }
    }
    return 0;
}

/* Attaches key to the first free entry of the pool it selects; keys below 18 first reuse the entry that already holds them. */
BattleStats *battleEntryAcquire(void *unused, int key)
{
    BattleStats *acquiredEntry;
    int candidateIndex;

    acquiredEntry = 0;
    if (key < BATTLE_UNIT_COUNT) {
        acquiredEntry = battleEntryFindByKey(key);
        if (acquiredEntry != 0) {
            return acquiredEntry;
        }
        for (candidateIndex = 0; candidateIndex < BATTLE_POOL_A_COUNT; candidateIndex++) {
            if (gBattlePoolA[candidateIndex].lookupKey == 0) {
                gBattlePoolA[candidateIndex].lookupKey = key;
                acquiredEntry = &gBattlePoolA[candidateIndex];
                break;
            }
        }
    } else {
        for (candidateIndex = 0; candidateIndex < BATTLE_POOL_B_COUNT; candidateIndex++) {
            if (gBattlePoolB[candidateIndex].lookupKey == 0) {
                gBattlePoolB[candidateIndex].lookupKey = key;
                acquiredEntry = &gBattlePoolB[candidateIndex];
                break;
            }
        }
    }
    return acquiredEntry;
}

/* Clears the key of the owner's pool entry; returns 1 when the owner has one, else 0. */
int battleEntryRelease(BattleUnit *owner)
{
    BattleStats *ownerPoolEntry;

    ownerPoolEntry = owner->stats;
    if (ownerPoolEntry != 0) {
        ownerPoolEntry->lookupKey = 0;
        return 1;
    }
    return 0;
}

/* Copies a pool entry and applies the per-key fix-up of keys 13..16. */
void battleEntryCopy(BattleStats *keySlot, BattleStats *ownerPoolEntry)
{
    *ownerPoolEntry = *keySlot;
    switch (ownerPoolEntry->lookupKey) {
    case 13:
        func_00A988E0(ownerPoolEntry, 7, 6);
        return;
    case 14:
        func_00A988E0(ownerPoolEntry, 3, 4);
        return;
    case 15:
        func_00A988E0(ownerPoolEntry, 5, 1);
        return;
    case 16:
        func_00A988E0(ownerPoolEntry, 2, 0);
        break;
    }
}

INCLUDE_ASM("asm/nonmatchings/ov02/calc", func_00A988E0);

/* Attaches the pool entry of every key from 1 to 17 to a local owner and copies it. */
void calcPara2Org(void)
{
    BattleUnit owner;
    BattleStats *foundEntry;
    int key;

    for (key = 1; key < BATTLE_UNIT_COUNT; key++) {
        foundEntry = battleEntryFindByKey(key);
        if (foundEntry != 0) {
            owner.stats = foundEntry;
            calcPara2OrgSub(&owner);
        }
    }
}

/* Copies the owner's pool entry into the entry allocated for its key; zero HP becomes 1. */
void calcPara2OrgSub(BattleUnit *owner)
{
    BattleStats *ownerPoolEntry;
    BattleStats *keySlotEntry;
    int hp;

    ownerPoolEntry = owner->stats;
    keySlotEntry = battleEntrySlot(ownerPoolEntry->lookupKey);
    hp = ownerPoolEntry->hp;
    keySlotEntry->hp = hp;
    if (hp == 0) {
        keySlotEntry->hp = 1;
    }
    keySlotEntry->ep = ownerPoolEntry->ep;
    keySlotEntry->skillPoints = ownerPoolEntry->skillPoints;
    keySlotEntry->unk_8E = ownerPoolEntry->unk_8E;
    keySlotEntry->currentPoints = ownerPoolEntry->currentPoints;
}

/* The two unit records and the pool entry each one owns. */
extern BattleUnit gUnitSideRecords[];
extern BattleStats gUnitSideEntries[];

/* Builds unit record `recordSlot` for the key, caps a key slot's amounts by the new entry's caps, and returns the record. */
BattleUnit *unitSideSetup(s32 unitId, s32 recordSlot) {
    BattleStats *ownerEntry = &gUnitSideEntries[recordSlot];

    gUnitSideRecords[recordSlot].stats = ownerEntry;
    if (unitId < BATTLE_UNIT_COUNT) {
        battleEntryCopy(battleEntrySlot(unitId), ownerEntry);
        unitApplyEquipment(&gUnitSideRecords[recordSlot]);
        unitApplyEquippedItems(&gUnitSideRecords[recordSlot]);
        {
            /* The locals: reading through gUnitSideRecords[recordSlot].stats without the owner local differs (41 words);
             * with owner but no caps local, 12 words differ. */
            BattleUnit *owner = &gUnitSideRecords[recordSlot];
            BattleStats *keySlot = battleEntrySlot(unitId);
            BattleStats *caps = owner->stats;

            if (caps->maxHp < keySlot->hp) {
                keySlot->hp = caps->maxHp;
            }
            if (caps->maxEp < keySlot->ep) {
                keySlot->ep = caps->maxEp;
            }
        }
    } else {
        battleEntryLoadBase(ownerEntry, unitId);
        unitApplyEquippedItems(&gUnitSideRecords[recordSlot]);
    }
    return &gUnitSideRecords[recordSlot];
}

BattleUnit *unitSideGet(s32 unitId) {
    return unitSideSetup(unitId, 0);
}

BattleUnit *unitSideTouch(s32 unitId) {
    return unitSideSetup(unitId, 1);
}
