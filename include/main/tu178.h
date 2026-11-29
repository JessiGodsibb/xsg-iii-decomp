/* header_harvest: hand-maintained (owner header of main/tu178; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU178_H
#define INCLUDE_MAIN_TU178_H

/* Types owned by main/tu178 and shared with other TUs. */

#include "main/xgl_cd.h"

/* Number of slots in the aged-entry ring of the save image. */
#define XGL_MC_AGED_ENTRY_COUNT 50

/* The 0x130B0-byte memory-card save image at gXglMcAgedEntries. The newGameCleared* members are the bytes and regions
   newGameStateReset zeroes; nothing else about them is known yet. */
typedef struct AgedEntryRing {
    unsigned char unmodeled_0000[0x10];                               /* +0x0000 */
    int newGameCounters[2];                                           /* +0x10: zeroed by the new-game reset */
    XglClock newGameClock;                                            /* +0x18: clock read when a new game starts */
    unsigned char unmodeled_0020[0x28 - 0x20];                        /* +0x20 */
    unsigned char flag28;                                             /* +0x28: soundDriverSetStreamMode argument */
    unsigned char unmodeled_0029[0x32 - 0x29];                        /* +0x29 */
    short screenOffsetX;                                              /* +0x32: screen X offset step of the monitor setup */
    short screenOffsetY;                                              /* +0x34: screen Y offset step of the monitor setup */
    unsigned char unmodeled_0036[0x3A - 0x36];                        /* +0x36 */
    short screenLevel;                                                /* +0x3A: level handed to testStoreScaledLevel */
    unsigned char unmodeled_003C[0x3F - 0x3C];                        /* +0x3C */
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
    unsigned char unmodeled_004C[0x1330 - 0x4C];                      /* +0x4C */
    unsigned char newGameClearedRegion1330[0x1408 - 0x1330];          /* +0x1330 */
    unsigned short agedEntries[XGL_MC_AGED_ENTRY_COUNT];              /* +0x1408 */
    unsigned char unmodeled_146C[0x146D - 0x146C];                    /* +0x146C */
    unsigned char newGameClearedRegion146D[0x147C - 0x146D];          /* +0x146D */
    unsigned char newGameClearedRegion147C[0x157C - 0x147C];          /* +0x147C */
    unsigned char newGameClearedRegion157C[0x177C - 0x157C];          /* +0x157C */
    unsigned char unmodeled_177C[0x184C - 0x177C];                    /* +0x177C */
    int progress;                                                     /* +0x184C: story progress the synopsis screen reads */
    unsigned char unmodeled_1850[0x21A1 - 0x1850];                    /* +0x1850 */
    signed char skipLimit;                                            /* +0x21A1 */
    unsigned char unmodeled_21A2[0x3A0C - 0x21A2];                    /* +0x21A2 */
    unsigned char newGameClearedRegion3A0C[0x1302C - 0x3A0C];         /* +0x3A0C */
    unsigned char unmodeled_1302C[0x130AA - 0x1302C];                 /* +0x1302C */
    signed char ringWriteIndex;                                       /* +0x130AA: slot the next entry goes to */
    unsigned char ringCursor;                                         /* +0x130AB: slot of the newest entry */
    unsigned char unmodeled_130AC[0x130B0 - 0x130AC];                 /* +0x130AC */
} AgedEntryRing;

extern AgedEntryRing gXglMcAgedEntries;

/* Empties the aged-entry ring: both indices to 0 and every slot cleared. */
void xglMcAgedEntriesReset(void);
/* Returns the ring slot written age entries before the newest one. Requires 0 <= age < XGL_MC_AGED_ENTRY_COUNT;
   age 0 selects ringCursor. */
unsigned short *xglMcTableGetAgedEntry(int age);

/* Rolls/stores a random-table value: rndKind selects the table, rndIndex the entry (asm: reads a0 and a1). */
int func_002246E8(int rndKind, int rndIndex);

#endif /* INCLUDE_MAIN_TU178_H */
