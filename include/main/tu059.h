/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU059_H
#define INCLUDE_MAIN_TU059_H

/* Types owned by main/tu059 (the effect command table) and shared with main/tu058. */

/* One 16-byte record of the list at +0x2D4; byte 0x0F is cleared when a record is appended. */
typedef struct EffectRecordHead {
    unsigned char assetName[0xF];
    signed char nameTerminator;
} EffectRecordHead;

/* Capacities of the EffectLookupLists arrays. */
#define COMMAND_KEY_PAIR_MAX 32
#define COMMAND_KEY_TRIPLE_MAX 4
#define COMMAND_KEY_LIST_MAX 32

/* Table of keys to submit (func_001B8508); each count is followed by its key array. tu058 fills the same 0x304-byte
 * block: matchIds holds the matched ids, effectIndexes the effect indexes. */
typedef struct EffectLookupLists {
    int effectKey;                    /* 0x000 */
    unsigned int mode;                /* 0x004 */
    int modeRecordKey;                /* 0x008: key table 1 key of the mode line's record name */
    int pairCount;                    /* 0x00C */
    int pairKeysA[COMMAND_KEY_PAIR_MAX];                /* 0x010 */
    int pairKeysB[COMMAND_KEY_PAIR_MAX];                /* 0x090 */
    int tripleCount;                  /* 0x110 */
    int tripleKeysA[COMMAND_KEY_TRIPLE_MAX];               /* 0x114 */
    int tripleKeysB[COMMAND_KEY_TRIPLE_MAX];               /* 0x124 */
    int tripleKeysC[COMMAND_KEY_TRIPLE_MAX];               /* 0x134 */
    int listCountA;                   /* 0x144 */
    int listKeysA[COMMAND_KEY_LIST_MAX];                /* 0x148 */
    int matchIdCount;                   /* 0x1C8 */
    int matchIds[COMMAND_KEY_LIST_MAX];                /* 0x1CC */
    int effectIndexCount;                   /* 0x24C */
    int effectIndexes[COMMAND_KEY_LIST_MAX];                /* 0x250 */
    int effectRecordCount;            /* 0x2D0 */
    EffectRecordHead effectRecords[3]; /* 0x2D4 */
} EffectLookupLists;

#endif
