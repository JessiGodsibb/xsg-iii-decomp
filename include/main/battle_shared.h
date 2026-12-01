/* header_harvest: hand-maintained (objects shared by main and the ov02 battle overlay; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_BATTLE_SHARED_H
#define INCLUDE_MAIN_BATTLE_SHARED_H

/* Objects of src/main/battle_shared.c (and gSbThreadBlock of src/main/sb_thread_block.c), which the battle overlay (ov02)
 * and main read and write. */

/* Battle units: the key slots and the experience records have one entry each. */
#define BATTLE_UNIT_COUNT 18

typedef struct SbThreadEntry {
    int entryWord0;                   /* +0x00 */
    int entryWord4;                   /* +0x04: copied into SbThreadBlock.unk_00 */
    int threadSlot;                   /* +0x08 */
} SbThreadEntry;

/* The thread table made by RgDispModelFindByActor; its SbThreadEntry array starts at +0x150. */
typedef struct SbThreadEntryTable {
    int tableFlags;                   /* +0x00 */
    unsigned char unk_004[0x10 - 0x4];
    int tableTypeId;                   /* +0x10: must be 4 to start the threads */
    unsigned char unk_014[0x28 - 0x14];
    int unk_28;                       /* +0x28: passed to sbNativeHandlerMessagePost */
    unsigned char unk_2C[0x150 - 0x2C];
    SbThreadEntry threadEntries[1];   /* +0x150 */
} SbThreadEntryTable;

/* SbThreadBlock.threadFlags bit set by main gameSuspendSoundThreads when it saves currentThreadSlot. */
#define SB_THREAD_SLOT_SAVED 0x20

typedef struct SbThreadBlock {
    int unk_00;                       /* +0x00 */
    int unk_04;                       /* +0x04 */
    int unk_08[4];                    /* +0x08: 16 bytes copied from the game loop runtime */
    int threadFlags;                  /* +0x18 */
    int resumeAction;                 /* +0x1C: selects the resume action in func_001BDEC8; runWithStateBlockOnce skips its run when it is 2 */
    int threadMode;                   /* +0x20 */
    int currentThreadSlot;            /* +0x24 */
    SbThreadEntryTable *threadEntryTable; /* +0x28 */
} SbThreadBlock;

/* One 232-byte entry of the two lookup pools of src/ov02/calc.c; its lookup key is the halfword at +62. */
typedef struct BattlePoolLookup {
    unsigned char unmodeled_00[8];
    int word56;
    unsigned short half60;
    short key;
    unsigned char unmodeled_10[64];
    unsigned char unmodeled_50[2];
    unsigned short half130;
    unsigned char unmodeled_54[4];
    unsigned short half136;
    unsigned char unmodeled_5C[4];
    unsigned short half142;
    unsigned char unmodeled_60[88];
} BattlePoolLookup;

typedef struct BattlePoolEntry {
    unsigned char unmodeled_00[6];
    short unk_06;
    short unk_08;
    short unk_0A;
    short unk_0C;
    unsigned char unmodeled_0E[2];
    signed char unk_10;
    signed char unk_11;
    signed char unk_12;
    signed char unk_13;
    unsigned char unk_14;
    unsigned char unmodeled_15[27];
    BattlePoolLookup keyBlock;
} BattlePoolEntry;

typedef struct Ov02ExpRecord {
    int exp;                            /* +0x00 */
    int expToNext;                      /* +0x04: points left to the next level */
    int expPoints;                      /* +0x08 */
    unsigned short growth[11];          /* +0x0C: the applied part of Ov02FormEntry's growth targets */
    unsigned char slotFlags[11];        /* +0x22: one bit per slot number */
    unsigned char itemFlags[11];        /* +0x2D: one bit per item number */
    unsigned char flagBits[15];         /* +0x38 */
    unsigned char unmodeled_47[1];
    short actionKeys[4];                /* +0x48: action numbers, 0 for a free entry */
    union {                             /* +0x50: the use count of each action key */
        unsigned short up;
        short sv;
    } actionCounts[4];
} Ov02ExpRecord;

/* The battle counters of one party member. */
typedef struct Ov02PlayerCounter {
    signed char level;                  /* +0x00 */
    int battleEntryCount;               /* +0x04 */
    int ownerSlotCount;                 /* +0x08 */
    short unk_0C;                       /* +0x0C: BattleStats +0x40, +0x42 and +0x50..+0x56 */
    short unk_0E;
    short unk_10;
    short targetEntries[3];             /* +0x12 */
} Ov02PlayerCounter;

/* The battle counters of one of the units 13..16. */
typedef struct Ov02WideCounter {
    int battleEntryCount;               /* +0x00 */
    short unk_04;                       /* +0x04: BattleStats +0x40, +0x42 and +0x58..+0x70 */
    short unk_06;
    short unk_08;
    short unk_0A;
    short unk_0C;
    short motionEntries[10];            /* +0x0E */
} Ov02WideCounter;

/* The battles of one mode, then the ones with a formation of gListedFormationIds. */
typedef struct Ov02ModeCounter {
    int count;                          /* +0x00 */
    int frames;                         /* +0x04 */
    int value;                          /* +0x08 */
    int listedCount;                    /* +0x0C */
    int listedFrames;                   /* +0x10 */
    int listedValue;                    /* +0x14 */
} Ov02ModeCounter;

typedef struct Ov02CounterBody {
    Ov02PlayerCounter players[10];      /* +0x000 */
    Ov02WideCounter wides[4];           /* +0x0F0 */
    Ov02ModeCounter modes[2];           /* +0x180 */
    int itemUses[88];                   /* +0x1B0: the use count; the top bit is set when a unit owns the item */
    int slotUses[88];                   /* +0x310 */
    int actionUses[54];                 /* +0x470 */
} Ov02CounterBody;

typedef struct Ov02BattleCounterBlock {
    int unk_000;
    int unk_004;
    Ov02CounterBody body;               /* +0x008 */
    int unk_550;
    int battleCount;                    /* +0x554 */
    int endedCount;                     /* +0x558: battles with the advance status 3 */
    int random;                         /* +0x55C */
    int unk_560;
    int eventCountA;            /* +0x564 */
    int eventCountB;            /* +0x568 */
} Ov02BattleCounterBlock;

/* One word per party / enemy record; the save code copies both tables whole. */
#define PARTY_RECORD_WORDS 16
#define ENEMY_RECORD_WORDS 24

/* The battle status words the save code copies: +0x00 compared with 0x63 in ov02. */
typedef struct BattleStatusBlock {
    int statusWords[11];
} BattleStatusBlock;

/* The battle data file loaded by ov02: a section table, then the sections. */
#define BATTLE_DATA_BYTES 0x20000

extern SbThreadBlock gSbThreadBlock;
extern BattlePoolEntry gBattleKeySlots[];
extern Ov02ExpRecord gOv02ExpRecords[];
extern int partyRecordTable[];
extern int enemyRecordTable[];
extern BattleStatusBlock D_004CC320;
extern Ov02BattleCounterBlock gOv02BattleCounters;
extern unsigned char ov02DataSectionTable[];

#endif
