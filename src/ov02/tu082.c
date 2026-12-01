/*
 * OV02 original TU 82: 0x00aaca68..0x00aace98 (12 functions)
 */
#include "common.h"
#include "main/tu178.h"
#include "ov02/tu009.h"
#include "ov02/tu071.h"
#include "ov02/robo_battle.h"
#include "ov02/tu009.h"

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
    CombatCommand *battleStatEntry;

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

s32 roboCurrentIsEnemy(void);
s32 battleActorHasUnitHandle(BattleActor *actor);

/* Indexed by (current is enemy ? 2 : 0) | (side != 0). */
extern RoboSlotRange gRoboCommandSlotRanges[4];
extern const char gRoboHistorySourceFile[];          /* "robo_history.euc.c" */

/* Returns the first slot of the selected range whose unit has a handle, or -1. The first parameter is not read. */
s32 roboSideFirstSlot(s32 unused, s32 side) {
    s32 index;
    s32 slot;

    index = 0;
    if (roboCurrentIsEnemy() != 0) {
        index = 2;
    }
    if (side != 0) {
        index |= 1;
    }
    for (slot = gRoboCommandSlotRanges[index].firstSlot; slot < gRoboCommandSlotRanges[index].endSlot; slot++) {
        if (battleActorHasUnitHandle(roboBattleUnitGet(slot, gRoboHistorySourceFile, 0xB2)) != 0) {
            return slot;
        }
    }
    return -1;
}

s32 battleActorFirstOpponentSlot(BattleActor *actor);
s32 battleActorFirstAllySlot(BattleActor *actor);

/* The stored command target (an opponent or ally slot, by the slot flag), else the first such unit with a handle. */
s32 unitGetCommandTarget(BattleActor *actor, s32 slot) {
    s32 *commandSlots;
    s32 command;

    commandSlots = gUnitCommandSlots;
    /* The flag selects the first pair of command words (+0x2D4 and gUnitCommandSlots[2]). */
    if ((ov02BattleSlotGet(slot)->flags & OV02_SLOT_TARGETS_ARG_A) != 0) {
        command = unitCommandSlotActive(actor) != 0 ? commandSlots[2] : actor->commandArgA;
        /* A combined guard with the fallback in one branch: returning the command first differs by 15 words. */
        if (command == -1 || battleActorHasUnitHandle(roboBattleUnitGet(command, gRoboHistorySourceFile, 0xCD)) == 0) {
            command = battleActorFirstOpponentSlot(actor);
        }
        return command;
    }
    command = unitCommandSlotActive(actor) != 0 ? commandSlots[3] : actor->commandArgB;
    if (command == -1 || battleActorHasUnitHandle(roboBattleUnitGet(command, gRoboHistorySourceFile, 0xDD)) == 0) {
        command = battleActorFirstAllySlot(actor);
    }
    return command;
}
