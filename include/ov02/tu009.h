#ifndef INCLUDE_OV02_TU009_H
#define INCLUDE_OV02_TU009_H

#include "ov02/tu003.h"
#include "ov02/tu046.h"

#include "shared.h"

/* CombatCommand.flags */
#define OV02_SLOT_OWNER_VOICE 0x01      /* unitCmdPlayOwnerSound plays the command's sound */
#define OV02_SLOT_TARGETS_ARG_A 0x02    /* the command targets through commandArgA, not commandArgB */
#define OV02_SLOT_REFRESH_ON_DONE 0x20  /* unitCmdStartSlotCode and unitCmdStartSlotCodeRefresh refresh when the actor is done */
#define OV02_SLOT_HOLD_STEP 0x40        /* unitCmdShortStep skips the z move of its step 1 */

/* CombatCommand.moveFlags: the command neither sets up nor runs its short z move. */
#define OV02_SLOT_NO_SHORT_STEP 0x80

/* A drop record (0x14 bytes) of an enemy unit. */
typedef struct DropRecord {
    s32 unk_00 __attribute__((packed));
    s16 unk_04;
    s16 unk_06;
    u8 chanceB;                         /* +0x08 */
    u8 chanceA;                         /* +0x09 */
    u8 unk_0A;
    u8 itemB;                           /* +0x0B */
    u8 itemA;                           /* +0x0C */
    u8 firstCategory;                   /* +0x0D: 0 when there is no first drop */
    u8 countB;                          /* +0x0E */
    u8 countA;                          /* +0x0F */
    u8 firstId;                         /* +0x10 */
    u8 unmodeled_11[0x14 - 0x11];
} DropRecord;

DropRecord *ov02DropRecordGet(s32 entryNumber);

u8 *ov02DataSectionGet(s32 sectionOffset);
u8 *ov02NameOrHelpGet(u8 *table, s16 *offsets, s32 field);
u8 *ov02NameOrHelpGetB(u8 *table, s16 *offsets, s32 field);
u8 *ov02ProfileEntryGet(s32 entryNumber);
u8 *ov02DefEntryGet(s32 entryNumber);
u8 *ov02SequenceEntryGet(s32 entryNumber);

/* The command record entryNumber of each table, 0 for entry 0. */
CombatCommand *ov02ChunkedEntryGet(s32 entryNumber);
CombatCommand *ov02ItemEntryGet(s32 entryNumber);
CombatCommand *ov02SlotEntryGet(s32 entryNumber);
CombatCommand *ov02ActionEntryGet(s32 entryNumber);
CombatCommand *ov02BattleSlotGet(s32 entryNumber);

u8 *ov02WordEntryGet(s32 entryNumber);

#endif /* INCLUDE_OV02_TU009_H */
