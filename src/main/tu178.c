#include "common.h"
#include "main/tu178.h"
#include "main/tu060.h"
#include "main/tu118.h"

/* Adds amount to the money and stores the sum clamped to 0..INVENTORY_MONEY_MAX. */
int inventoryMoneyAdd(int amount) {
    int money;

    money = itemCountGet(INVENTORY_KIND_MONEY, 0) + amount;
    if (money > INVENTORY_MONEY_MAX) {
        amount = INVENTORY_MONEY_MAX;
    } else if (money < 0) {
        amount = 0;
    } else {
        amount = money;
    }
    return itemCountSet(INVENTORY_KIND_MONEY, 0, amount);
}

void *memset(void *destination, int value, unsigned int count);

void xglMcAgedEntriesReset(void) {
    gXglMcAgedEntries.ringWriteIndex = 0;
    gXglMcAgedEntries.ringCursor = 0;
    memset(gXglMcAgedEntries.agedEntries, 0, sizeof(gXglMcAgedEntries.agedEntries));
}

/* Returns the ring slot that holds the entry (category, itemId), or -1 when no slot does. */
int xglMcAgedEntriesFind(int category, int itemId) {
    s32 slot;

    for (slot = 0; slot < XGL_MC_AGED_ENTRY_COUNT; slot++) {
        if (gXglMcAgedEntries.agedEntries[slot].category == category &&
            gXglMcAgedEntries.agedEntries[slot].itemId == itemId) {
            return slot;
        }
    }
    return -1;
}

/* An entry already in the ring is moved to the newest slot: the other entries are compacted towards the end of
   the ring and the free slots at its start are cleared. */
void xglMcAgedEntriesPush(int category, int itemId) {
    AgedEntry entry;
    AgedEntry compacted[XGL_MC_AGED_ENTRY_COUNT];
    s32 slot;
    s32 age;
    s32 found;

    if (category > 0 && category < 8 && itemId != 0) {
        found = xglMcAgedEntriesFind(category, itemId);
        if (found != -1) {
            if (found == gXglMcAgedEntries.ringCursor) {
                return;
            }
            if (found != gXglMcAgedEntries.ringWriteIndex) {
                slot = XGL_MC_AGED_ENTRY_COUNT - 1;
                for (age = 0; age < XGL_MC_AGED_ENTRY_COUNT; age++) {
                    entry = *xglMcTableGetAgedEntry(age);
                    if (entry.category != category || entry.itemId != itemId) {
                        compacted[slot] = entry;
                        slot--;
                    }
                }
                for (; slot >= 0; slot--) {
                    compacted[slot].category = 0;
                    compacted[slot].itemId = 0;
                }
                /* plain memcpy() compiled to a call; the original copies the ring inline */
                __builtin_memcpy(gXglMcAgedEntries.agedEntries, compacted, sizeof(compacted));
                gXglMcAgedEntries.ringCursor = XGL_MC_AGED_ENTRY_COUNT - 1;
                gXglMcAgedEntries.ringWriteIndex = 0;
            }
        }
        gXglMcAgedEntries.agedEntries[gXglMcAgedEntries.ringWriteIndex].category = category;
        gXglMcAgedEntries.agedEntries[gXglMcAgedEntries.ringWriteIndex].itemId = itemId;
        gXglMcAgedEntries.ringCursor = gXglMcAgedEntries.ringWriteIndex;
        gXglMcAgedEntries.ringWriteIndex++;
        if (gXglMcAgedEntries.ringWriteIndex >= XGL_MC_AGED_ENTRY_COUNT) {
            gXglMcAgedEntries.ringWriteIndex = 0;
        }
    }
}

AgedEntry *xglMcTableGetAgedEntry(int age) {
    s32 ringIndex;

    ringIndex = (gXglMcAgedEntries.ringCursor - age) + XGL_MC_AGED_ENTRY_COUNT;
    return &gXglMcAgedEntries.agedEntries[ringIndex % XGL_MC_AGED_ENTRY_COUNT];
}

/* The image is checksummed on a by-value copy whose checksum field reads 1. */
int xglMcImageChecksum(AgedEntryRing *image, int store) {
    AgedEntryRing work;
    unsigned char *bytes;
    int i;
    u64 sum;
    u64 storedChecksum;

    work = *image;
    work.checksum = 1;
    storedChecksum = image->checksum;
    bytes = (unsigned char *) &work;
    sum = 0;
    for (i = 0; i < sizeof(work); i++) {
        sum += (u64) (unsigned char) ~*bytes++ * (i + 1);
    }
    sum = ~sum;
    if (store) {
        image->checksum = sum;
    } else if (storedChecksum != sum) {
        return 0;
    }
    return 1;
}

extern int gSavedBoostStock;
extern int gSavedBoostProgress;
extern unsigned char D_00402858[];
extern unsigned char gSoundTableRowFlags[];
extern unsigned char D_00403AF0[];
extern u8 gSaveAbortFlag;
void xglClockRead(XglClock *clock);
unsigned int xglClockDayTime2UInt(XglClock *clock_time);
void xglClockUInt2DayTime(XglClock *clock_time, unsigned int elapsed);
void soundDriverSetStreamMode(s32 streamEnable);

/* Stores the play time since the new-game clock, copies the roster, state, battle and sound tables into the image,
 * counts the save, stamps formatMark and writes the checksum. The builtin: plain memcpy is emitted as a call. */
void xglMcImagePack(void) {
    XglClock now;
    SaveBattleState *battle;

    xglClockRead(&now);
    xglClockUInt2DayTime(&gXglMcAgedEntries.playTime, xglClockDayTime2UInt(&now) - gSaveGameHeader.startTime);
    __builtin_memcpy(&gXglMcAgedEntries.rosterTable, &gBattleRosterTable, sizeof(gBattleRosterTable));
    stateSave(&gXglMcAgedEntries.savedState);
    battle = &gXglMcAgedEntries.battle;
    __builtin_memcpy(battle->keySlots, gBattleKeySlots, sizeof(battle->keySlots));
    __builtin_memcpy(battle->expRecords, gExpRecords, sizeof(battle->expRecords));
    battle->savedBoostStock = gSavedBoostStock;
    battle->savedBoostProgress = gSavedBoostProgress;
    __builtin_memcpy(battle->partyRecords, partyRecordTable, sizeof(battle->partyRecords));
    __builtin_memcpy(battle->enemyRecords, enemyRecordTable, sizeof(battle->enemyRecords));
    __builtin_memcpy(&battle->statusBlock, &gBattleStatusBlock, sizeof(gBattleStatusBlock));
    __builtin_memcpy(gXglMcAgedEntries.newGameClearedRegion157C, D_00402858,
                     sizeof(gXglMcAgedEntries.newGameClearedRegion157C));
    __builtin_memcpy(gXglMcAgedEntries.newGameClearedRegion146D, D_00403AF0,
                     sizeof(gXglMcAgedEntries.newGameClearedRegion146D));
    __builtin_memcpy(gXglMcAgedEntries.newGameClearedRegion147C, gSoundTableRowFlags,
                     sizeof(gXglMcAgedEntries.newGameClearedRegion147C));
    gXglMcAgedEntries.saveAbortFlag = gSaveAbortFlag;
    if (gGameLoopRuntimeStorage.flags & 0x8000000) {
        gXglMcAgedEntries.newGameClearedFlag4B = 1;
    }
    if (gGameLoopRuntimeStorage.valueSlotId == 0x1DB0) {
        gXglMcAgedEntries.map1DB0SaveCount++;
    }
    gXglMcAgedEntries.formatMark = 1;
    if (gXglMcAgedEntries.saveCount < XGL_MC_SAVE_COUNT_MAX) {
        gXglMcAgedEntries.saveCount++;
    }
    xglMcImageChecksum(&gXglMcAgedEntries, 1);
}

/* Moves the new-game clock back by the saved play time and copies every table xglMcImagePack packs back out; the
 * caller restores the state record. A pending save abort is kept in the image, otherwise the image's flag is taken. */
void xglMcImageUnpack(void) {
    XglClock now;
    unsigned int playTime;
    SaveBattleState *battle;

    xglClockRead(&now);
    playTime = xglClockDayTime2UInt(&gXglMcAgedEntries.playTime);
    gSaveGameHeader.startTime = xglClockDayTime2UInt(&now) - playTime;
    __builtin_memcpy(&gBattleRosterTable, &gXglMcAgedEntries.rosterTable, sizeof(gBattleRosterTable));
    battle = &gXglMcAgedEntries.battle;
    __builtin_memcpy(gBattleKeySlots, battle->keySlots, sizeof(battle->keySlots));
    __builtin_memcpy(gExpRecords, battle->expRecords, sizeof(battle->expRecords));
    gSavedBoostStock = battle->savedBoostStock;
    gSavedBoostProgress = battle->savedBoostProgress;
    __builtin_memcpy(partyRecordTable, battle->partyRecords, sizeof(battle->partyRecords));
    __builtin_memcpy(enemyRecordTable, battle->enemyRecords, sizeof(battle->enemyRecords));
    __builtin_memcpy(&gBattleStatusBlock, &battle->statusBlock, sizeof(gBattleStatusBlock));
    __builtin_memcpy(D_00402858, gXglMcAgedEntries.newGameClearedRegion157C,
                     sizeof(gXglMcAgedEntries.newGameClearedRegion157C));
    __builtin_memcpy(D_00403AF0, gXglMcAgedEntries.newGameClearedRegion146D,
                     sizeof(gXglMcAgedEntries.newGameClearedRegion146D));
    __builtin_memcpy(gSoundTableRowFlags, gXglMcAgedEntries.newGameClearedRegion147C,
                     sizeof(gXglMcAgedEntries.newGameClearedRegion147C));
    soundDriverSetStreamMode(gXglMcAgedEntries.flag28);
    if (gSaveAbortFlag == 0) {
        gSaveAbortFlag = gXglMcAgedEntries.saveAbortFlag;
    } else if (gXglMcAgedEntries.saveAbortFlag == 0) {
        gXglMcAgedEntries.saveAbortFlag = 1;
    }
}

/* Scaffold data of this TU: every object is zero in the original image. */
u64 D_004B3790 = 0;
unsigned char gSaveThumbnailEncoded[4824] = { 0 };
unsigned char gSeVoiceBitRowTemplate[216] = { 0 };
unsigned char D_004B4B48[1072] = { 0 };
unsigned char D_004B4F78[2656] = { 0 };
unsigned char D_004B59D8[69144] = { 0 };

int gSavedBoostStock = 0;
int gSavedBoostProgress = 0;
