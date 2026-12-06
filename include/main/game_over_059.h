/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_GAME_OVER_059_H
#define INCLUDE_MAIN_GAME_OVER_059_H

#include "shared.h"

/* The 0x44-byte (17-word) game-over record: word [slot - 1] holds slot 1..16's value. Owned by main/game_over_059. */
extern int D_0031A560[];

/* Slots 1..16 of the record D_0031A560. */
#define GAME_OVER_SLOT_COUNT 16
/* Size in bytes of the record D_0031A560. */
#define GAME_OVER_RECORD_SIZE 0x44
/* Entries of D_00319990, ids 1..0xC2. */
#define GAME_OVER_ENTRY_COUNT 0xC2
/* Ids below this one return a scratch copy keyed from the slot value. */
#define GAME_OVER_FIRST_STATIC_ID 13

/* One 12-byte entry of the game-over table. */
typedef struct GameOverTableEntry {
    int key;                    /* 0x00: loaded as the roster slot's first record (tu060) */
    int secondRecordKey;        /* 0x04: loaded as the roster slot's second record */
    int cursorPayloadKey;       /* 0x08: loaded as the payload of the entry under the roster cursor */
} GameOverTableEntry;

int func_001B5B78(int slot);
int func_001B5C38(unsigned int slot, int value);
GameOverTableEntry *gameOverGetEntry(int id);
int func_001B5D30(int key);
void *gameOverSlotAt(int slotNumber);

#endif
