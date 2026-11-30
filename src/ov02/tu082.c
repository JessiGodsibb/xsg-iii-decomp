/*
 * OV02 original TU 82: 0x00aaca68..0x00aace98 (12 functions)
 */
#include "common.h"
#include "main/tu178.h"

typedef int s32;
typedef unsigned char u8;

s32 func_00AACA68(void) {
    return gXglMcAgedEntries.flag46 == 0;
}

/* The command block of a unit: the fields at +0x2CC..+0x2D8 this TU reads and writes. */
typedef struct UnitCommandBlock {
    u8 unk_00[0xE4];
    s32 primarySlot;                    /* +0xE4 */
    u8 unk_E8[0x2CC - 0xE8];
    s32 linkedIndex;                    /* +0x2CC */
    s32 commandIndex;                   /* +0x2D0 */
    s32 commandArgA;                    /* +0x2D4 */
    s32 commandArgB;                    /* +0x2D8 */
} UnitCommandBlock;

s32 roboCurrentIsPlayer(void);
s32 func_00AA6F08(void *actor);

s32 unitCommandSlotActive(UnitCommandBlock *commandBlock) {
    s32 isActive;

    isActive = 0;
    if (roboCurrentIsPlayer() != 0) {
        isActive = func_00AA6F08(commandBlock) != 0;
    }
    return isActive;
}

/* Four s32 slots: the three command slots (0, 2, 3) are reset to -1; slot 1 is the current index. */
extern s32 gUnitCommandSlots[4];
void *memset(void *dest, s32 value, s32 size);

void unitCommandSlotsReset(void) {
    memset(&gUnitCommandSlots, 0, 0x10);
    gUnitCommandSlots[0] = -1;
    gUnitCommandSlots[3] = -1;
    gUnitCommandSlots[2] = -1;
}

void unitSetLinkedIndex(UnitCommandBlock *commandBlock, s32 linkedIndex) {
    commandBlock->linkedIndex = linkedIndex;
}

/*
 * Stores the value in command slot 0 when the unit's command slot is active. The slot base is held in a local loaded
 * before the call: a plain `gUnitCommandSlots[0] = commandArg` gives 12 words instead of 15.
 */
void unitSetCommandUnitIndex(UnitCommandBlock *commandBlock, s32 commandArg) {
    s32 *commandSlots;

    commandSlots = gUnitCommandSlots;
    if (unitCommandSlotActive(commandBlock) != 0) {
        commandSlots[0] = commandArg;
    }
}

void unitSetCommandIndex(UnitCommandBlock *commandBlock, s32 commandIndex)
{
    extern s32 unitCommandSlotActive();
    s32 *commandSlots;

    commandSlots = gUnitCommandSlots;
    commandBlock->commandIndex = commandIndex;
    if (unitCommandSlotActive())
    {
        commandSlots[1] = commandIndex;
    }
}

u8 *ov02BattleSlotGet(s32 commandIndex);

void unitSetCommandTarget(UnitCommandBlock *commandBlock, s32 commandIndex, s32 commandArg)
{
    extern s32 unitCommandSlotActive();
    s32 *commandSlots;
    u8 *battleStatEntry;

    commandSlots = gUnitCommandSlots;
    battleStatEntry = ov02BattleSlotGet(commandIndex);
    commandBlock->commandIndex = commandIndex;
    if (battleStatEntry[6] & 2)
    {
        commandBlock->commandArgA = commandArg;
        if (unitCommandSlotActive(commandBlock) != 0)
        {
            commandSlots[2] = commandArg;
            return;
        }
        return;
    }
    commandBlock->commandArgB = commandArg;
    if (unitCommandSlotActive(commandBlock) != 0)
    {
        commandSlots[3] = commandArg;
    }
}

s32 unitGetLinkedIndex(UnitCommandBlock *commandBlock, s32 commandArg) {
    if (func_00AACA68() != 0 || commandArg != 0) {
        return commandBlock->linkedIndex;
    }
    return 0x13;
}

/* The slot base is held in a local (direct gUnitCommandSlots access gives 15 words instead of 16) and the active test
 * comes first (the not-active early return differs by 3 words). */
s32 unitGetCommandUnitIndex(UnitCommandBlock *commandBlock) {
    s32 *commandSlots;

    commandSlots = gUnitCommandSlots;
    if (unitCommandSlotActive(commandBlock) != 0) {
        return commandSlots[0];
    }
    return commandBlock->primarySlot;
}

/* Same shape as unitGetCommandUnitIndex. */
s32 unitGetCommandIndex(UnitCommandBlock *commandBlock) {
    s32 *commandSlots;

    commandSlots = gUnitCommandSlots;
    if (unitCommandSlotActive(commandBlock) != 0) {
        return commandSlots[1];
    }
    return commandBlock->commandIndex;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu082", func_00AACCE8);

INCLUDE_ASM("asm/nonmatchings/ov02/tu082", func_00AACDA8);
