/* header_harvest: hand-maintained (owner header of main/tu178; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU178_H
#define INCLUDE_MAIN_TU178_H

/* Types owned by main/tu178 and shared with other TUs. */

#include "main/xgl_cd.h"
#include "main/tu176.h"
#include "main/battle_shared.h"
#include "main/tu060.h"

/* AgedEntryRing.saveCount saturates here. */
#define XGL_MC_SAVE_COUNT_MAX 0xFFFFFFFFU

/* Number of slots in the aged-entry ring of the save image. */
#define XGL_MC_AGED_ENTRY_COUNT 50

/* One slot of the aged-entry ring: an inventory category and item id (xglMcAgedEntriesPush records them). */
typedef struct AgedEntry {
    unsigned char category; /* +0x0 */
    unsigned char itemId;   /* +0x1 */
} AgedEntry;

/* Return point of a temporary scene (sceneEnterWithReturn stores it, sceneReturnRestore goes back to it). */
typedef struct SceneReturnPoint {
    DoublewordVector4 position;                                       /* +0x00: position of display model 0 */
    short valueSlotId;                                                /* +0x10: GameLoopBlock.valueSlotId */
    unsigned short rosterIndex;                                       /* +0x12: battleCurrentRosterIndexGet */
} SceneReturnPoint;

/* The battle tables the save image packs as one block at +0x2298 (0x1754 bytes). */
typedef struct SaveBattleState {
    BattleStats keySlots[BATTLE_UNIT_COUNT];                          /* +0x0000: copy of gBattleKeySlots */
    Ov02ExpRecord expRecords[BATTLE_UNIT_COUNT];                      /* +0x1050: copy of gOv02ExpRecords */
    int savedBoostStock;                                              /* +0x1680: copy of gSavedBoostStock */
    int savedBoostProgress;                                           /* +0x1684: copy of gSavedBoostProgress */
    int partyRecords[PARTY_RECORD_WORDS];                             /* +0x1688: copy of partyRecordTable */
    int enemyRecords[ENEMY_RECORD_WORDS];                             /* +0x16C8: copy of enemyRecordTable */
    BattleStatusBlock statusBlock;                                    /* +0x1728: copy of D_004CC320 */
} SaveBattleState;

/* The 0x130B0-byte memory-card save image at gXglMcAgedEntries (xglMcImagePack packs it, xglMcImageUnpack unpacks it,
   xglMcImageChecksum checksums it). The newGameCleared* members are the bytes and regions newGameStateReset zeroes. */
typedef struct AgedEntryRing {
    u64 formatMark;                                                   /* +0x00: the pack stores 1 */
    u64 checksum;                                                     /* +0x08: complemented weighted byte sum */
    unsigned int saveCount;                                           /* +0x10: saves of this game, stops at
                                                                         XGL_MC_SAVE_COUNT_MAX; zeroed by the new-game
                                                                         reset */
    unsigned int map1DB0SaveCount;                                    /* +0x14: saves made on map 0x1DB0 (a placement
                                                                         start moves such a save to map 0x5A0); zeroed
                                                                         by the new-game reset */
    XglClock newGameClock;                                            /* +0x18: clock read when a new game starts */
    unsigned char unmodeled_0020[0x28 - 0x20];                        /* +0x20 */
    unsigned char flag28;                                             /* +0x28: soundDriverSetStreamMode argument */
    unsigned char unmodeled_0029[0x32 - 0x29];                        /* +0x29 */
    short screenOffsetX;                                              /* +0x32: screen X offset step of the monitor setup */
    short screenOffsetY;                                              /* +0x34: screen Y offset step of the monitor setup */
    unsigned char unmodeled_0036[0x3A - 0x36];                        /* +0x36 */
    short screenLevel;                                                /* +0x3A: level handed to testStoreScaledLevel */
    unsigned char unmodeled_003C[0x3E - 0x3C];                        /* +0x3C */
    unsigned char option3E;                                           /* +0x3E: one of the gXglMcOption3ETable entries */
    unsigned char flag3F;                                             /* +0x3F: movie text captions are drawn when nonzero
                                                                          (captionStepText, captionDrawCues) */
    unsigned char unmodeled_0040[0x42 - 0x40];                        /* +0x40 */
    unsigned char flag42;                                             /* +0x42 */
    unsigned char unmodeled_0043[0x46 - 0x43];                        /* +0x43 */
    unsigned char flag46;                                             /* +0x46: ov02 func_00AACA68 tests it for 0 */
    unsigned char flag47;                                             /* +0x47 */
    unsigned char unmodeled_0048[0x4A - 0x48];                        /* +0x48 */
    unsigned char newGameClearedFlag4A;                               /* +0x4A */
    unsigned char newGameClearedFlag4B;                               /* +0x4B */
    unsigned char unmodeled_004C[0x50 - 0x4C];                        /* +0x4C */
    XglClock playTime;                                                /* +0x50: play time when the image was packed */
    unsigned char unmodeled_0058[0x1058 - 0x58];                      /* +0x58 */
    BattleRosterTable rosterTable;                                    /* +0x1058: copy of gBattleRosterTable */
    unsigned char unmodeled_1308[0x1310 - 0x1308];                    /* +0x1308 */
    SceneReturnPoint sceneReturn;                                     /* +0x1310: way back from a temporary scene */
    unsigned char unmodeled_1328[0x1330 - 0x1328];                    /* +0x1328 (sceneReturn is 0x18 bytes, 8-aligned) */
    unsigned char newGameClearedRegion1330[0x1408 - 0x1330];          /* +0x1330 */
    AgedEntry agedEntries[XGL_MC_AGED_ENTRY_COUNT];                   /* +0x1408 */
    unsigned char saveAbortFlag;                                      /* +0x146C: gSaveAbortFlag at the save */
    unsigned char newGameClearedRegion146D[0x147C - 0x146D];          /* +0x146D: copy of D_00403AF0 */
    unsigned char newGameClearedRegion147C[0x157C - 0x147C];          /* +0x147C: copy of gSoundTableRowFlags */
    unsigned char newGameClearedRegion157C[0x177C - 0x157C];          /* +0x157C: copy of D_00402858 */
    unsigned char unmodeled_177C[0x1838 - 0x177C];                    /* +0x177C */
    StateSaveImage savedState;                                        /* +0x1838: written by stateSave */
    unsigned char unmodeled_2278[0x2298 - 0x2278];                    /* +0x2278 */
    SaveBattleState battle;                                           /* +0x2298 */
    unsigned char unmodeled_39EC[0x3A0C - 0x39EC];                    /* +0x39EC */
    unsigned char newGameClearedRegion3A0C[0x1302C - 0x3A0C];         /* +0x3A0C */
    unsigned char unmodeled_1302C[0x130AA - 0x1302C];                 /* +0x1302C */
    unsigned char ringWriteIndex;                                     /* +0x130AA: slot the next entry goes to */
    unsigned char ringCursor;                                         /* +0x130AB: slot of the newest entry */
    unsigned char unmodeled_130AC[0x130B0 - 0x130AC];                 /* +0x130AC */
} AgedEntryRing;

extern AgedEntryRing gXglMcAgedEntries;
/* gXglMcAgedEntries.savedState under the symbol of its own address (0x004B4F78 = 0x004B3740 + 0x1838): the
   placement starts and the title screen restore the state from it. */
extern StateSaveImage gSavedPlacement;

/* Adds amount to the money (inventory category INVENTORY_KIND_MONEY) clamped to 0..99999999; returns itemCountSet's
   result. */
int inventoryMoneyAdd(int amount);

/* Empties the aged-entry ring: both indices to 0 and every slot cleared. */
void xglMcAgedEntriesReset(void);
/* Returns the ring slot written age entries before the newest one. Requires 0 <= age < XGL_MC_AGED_ENTRY_COUNT;
   age 0 selects ringCursor. */
AgedEntry *xglMcTableGetAgedEntry(int age);

/* Returns the ring slot that holds the entry (category, itemId), or -1. */
int xglMcAgedEntriesFind(int category, int itemId);
/* Makes (category, itemId) the newest entry of the aged-entry ring (category 1..7, itemId nonzero; itemCountSet
   calls it when a count grows). */
void xglMcAgedEntriesPush(int category, int itemId);
/* Checksums the save image: the complement of the sum of (~byte * position) over the image with checksum taken as 1.
   store != 0 writes it to image->checksum and returns 1; otherwise returns whether the stored checksum agrees. */
int xglMcImageChecksum(AgedEntryRing *image, int store);
/* Packs the game state into gXglMcAgedEntries before a card write and checksums it. */
void xglMcImagePack(void);
/* Copies the game state back from gXglMcAgedEntries after a card load. */
void xglMcImageUnpack(void);


#endif /* INCLUDE_MAIN_TU178_H */
