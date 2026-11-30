/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_OV02_TU000_H
#define INCLUDE_OV02_TU000_H

/* The advance block of ov02/tu000 (gAdvanceBlock, handed out by advanceBlockGet). */
typedef struct AdvanceBlock {
    int advanceStatus;                  /* +0x00 */
    unsigned char unk_04[0x4];
    int pending;                        /* +0x08 */
    int advanceState;                   /* +0x0C */
    unsigned char unk_10[0x30 - 0x10];
    int releaseSide;                    /* +0x30: unitCmdFadeOut stores 1 for a player unit, 2 for an enemy unit */
    unsigned char unk_34[0x3C - 0x34];
} AdvanceBlock;

AdvanceBlock *advanceBlockGet(void);

#endif /* INCLUDE_OV02_TU000_H */
