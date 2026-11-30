#ifndef INCLUDE_OV02_TU009_H
#define INCLUDE_OV02_TU009_H

typedef unsigned char u8;

typedef int s32;

/* Ov02BattleSlot.flags */
#define OV02_SLOT_OWNER_VOICE 0x01      /* unitCmdPlayOwnerSound plays the command's sound */
#define OV02_SLOT_TARGETS_ARG_A 0x02    /* the command targets through commandArgA, not commandArgB */
#define OV02_SLOT_REFRESH_ON_DONE 0x20  /* unitCmdStartSlotCode and unitCmdStartSlotCodeRefresh refresh when the actor is done */
#define OV02_SLOT_HOLD_STEP 0x40        /* unitCmdShortStep skips the z move of its step 1 */

/* Ov02BattleSlot.moveFlags: the command neither sets up nor runs its short z move. */
#define OV02_SLOT_NO_SHORT_STEP 0x80

/* One battle slot record of the ov02 data file (0x28 bytes), as ov02BattleSlotGet returns it. */
typedef struct Ov02BattleSlot {
    unsigned char unmodeled_00[0x4];
    unsigned short readyFlags;          /* +0x04 */
    unsigned char flags;                /* +0x06: OV02_SLOT_* */
    unsigned char unmodeled_07[0x09 - 0x07];
    unsigned char classFlags;           /* +0x09 */
    unsigned short moveFlags;           /* +0x0A */
    unsigned char unmodeled_0C[0x1D - 0x0C];
    signed char code;                   /* +0x1D: the command code passed to func_00A8AD20 */
    unsigned char unmodeled_1E[0x28 - 0x1E];
} Ov02BattleSlot;

Ov02BattleSlot *ov02BattleSlotGet(s32 entryNumber);

#endif /* INCLUDE_OV02_TU009_H */
