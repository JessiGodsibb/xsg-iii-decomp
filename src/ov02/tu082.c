/*
 * OV02 original TU 82: 0x00aaca68..0x00aace98 (12 functions)
 */
#include "common.h"
#include "main/tu178.h"
#include "ov02/tu009.h"
#include "ov02/tu071.h"

typedef int s32;
typedef unsigned char u8;

s32 func_00AACA68(void) {
    return gXglMcAgedEntries.flag46 == 0;
}

s32 roboCurrentIsPlayer(void);
s32 func_00AA6F08(BattleActor *actor);

s32 unitCommandSlotActive(BattleActor *actor) {
    s32 isActive;

    isActive = 0;
    if (roboCurrentIsPlayer() != 0) {
        isActive = func_00AA6F08(actor) != 0;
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

void unitSetLinkedIndex(BattleActor *actor, s32 linkedIndex) {
    actor->linkedIndex = linkedIndex;
}

/*
 * Stores the value in command slot 0 when the unit's command slot is active. The slot base is held in a local loaded
 * before the call: a plain `gUnitCommandSlots[0] = commandArg` gives 12 words instead of 15.
 */
void unitSetCommandUnitIndex(BattleActor *actor, s32 commandArg) {
    s32 *commandSlots;

    commandSlots = gUnitCommandSlots;
    if (unitCommandSlotActive(actor) != 0) {
        commandSlots[0] = commandArg;
    }
}

void unitSetCommandIndex(BattleActor *actor, s32 commandIndex)
{
    extern s32 unitCommandSlotActive();
    s32 *commandSlots;

    commandSlots = gUnitCommandSlots;
    actor->selectedCommandIndex = commandIndex;
    if (unitCommandSlotActive())
    {
        commandSlots[1] = commandIndex;
    }
}

void unitSetCommandTarget(BattleActor *actor, s32 commandIndex, s32 commandArg)
{
    extern s32 unitCommandSlotActive();
    s32 *commandSlots;
    Ov02BattleSlot *battleStatEntry;

    commandSlots = gUnitCommandSlots;
    battleStatEntry = ov02BattleSlotGet(commandIndex);
    actor->selectedCommandIndex = commandIndex;
    if (battleStatEntry->flags & OV02_SLOT_TARGETS_ARG_A)
    {
        actor->commandArgA = commandArg;
        if (unitCommandSlotActive(actor) != 0)
        {
            commandSlots[2] = commandArg;
            return;
        }
        return;
    }
    actor->commandArgB = commandArg;
    if (unitCommandSlotActive(actor) != 0)
    {
        commandSlots[3] = commandArg;
    }
}

s32 unitGetLinkedIndex(BattleActor *actor, s32 commandArg) {
    if (func_00AACA68() != 0 || commandArg != 0) {
        return actor->linkedIndex;
    }
    return 0x13;
}

/* The slot base is held in a local (direct gUnitCommandSlots access gives 15 words instead of 16) and the active test
 * comes first (the not-active early return differs by 3 words). */
s32 unitGetCommandUnitIndex(BattleActor *actor) {
    s32 *commandSlots;

    commandSlots = gUnitCommandSlots;
    if (unitCommandSlotActive(actor) != 0) {
        return commandSlots[0];
    }
    return actor->unitIndex;
}

/* Same shape as unitGetCommandUnitIndex. */
s32 unitGetCommandIndex(BattleActor *actor) {
    s32 *commandSlots;

    commandSlots = gUnitCommandSlots;
    if (unitCommandSlotActive(actor) != 0) {
        return commandSlots[1];
    }
    return actor->selectedCommandIndex;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu082", func_00AACCE8);

INCLUDE_ASM("asm/nonmatchings/ov02/tu082", func_00AACDA8);
