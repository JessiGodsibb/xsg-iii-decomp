/*
 * Battle TU 82: 0x00aaca68..0x00aace98 (12 functions). The command slots and the target lookups of a battle unit.
 */
#include "common.h"
#include "main/tu178.h"
#include "ov02/battle_data_records.h"
#include "ov02/robo.h"
#include "ov02/robo_battle.h"
#include "main/runtime.h"

typedef int s32;
typedef unsigned char u8;

/* Nonzero while the memory-card save image has flag46 clear. */
s32 roboAgedEntriesFlagClear(void) {
    return gXglMcAgedEntries.flag46 == 0;
}

s32 roboActorIsSettled(BattleActor *actor);

/* 1 when the actor is a player unit whose command slot is active. */
s32 unitCommandSlotActive(BattleActor *actor) {
    s32 isActive;

    isActive = 0;
    if (roboCurrentIsPlayer(actor) != 0) {
        isActive = roboActorIsSettled(actor) != 0;
    }
    return isActive;
}

/* Four s32 slots: the three command slots (0, 2, 3) are reset to -1; slot 1 is the current index. */
static s32 gUnitCommandSlots[4];

/* Clears the four command slots, then sets slots 0, 2 and 3 to -1. */
void unitCommandSlotsReset(void) {
    memset(&gUnitCommandSlots, 0, sizeof(gUnitCommandSlots));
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

/* Stores the selected command index in the actor, and in command slot 1 when the slot is active. */
void unitSetCommandIndex(BattleActor *actor, s32 commandIndex)
{
    /* kept: the original calls unitCommandSlotActive without the actor argument. */
    extern s32 unitCommandSlotActive();
    s32 *commandSlots;

    commandSlots = gUnitCommandSlots;
    actor->selectedCommandIndex = commandIndex;
    if (unitCommandSlotActive())
    {
        commandSlots[1] = commandIndex;
    }
}

/*
 * Stores the command argument in the actor (commandArgA when the slot targets through it, else commandArgB), and in
 * command slot 2 or 3 when the unit's command slot is active.
 */
void unitSetCommandTarget(BattleActor *actor, s32 commandIndex, s32 commandArg)
{
    /* kept: the original calls unitCommandSlotActive without the actor argument. */
    extern s32 unitCommandSlotActive();
    s32 *commandSlots;
    CombatCommand *battleSlotEntry;

    commandSlots = gUnitCommandSlots;
    battleSlotEntry = battleSlotGet(commandIndex);
    actor->selectedCommandIndex = commandIndex;
    if (battleSlotEntry->flags & BATTLE_SLOT_TARGETS_ARG_A)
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

/* The actor's linked index when the memory-card flag is clear or the argument is set, else 0x13 (meaning not explained). */
s32 unitGetLinkedIndex(BattleActor *actor, s32 commandArg) {
    if (roboAgedEntriesFlagClear() != 0 || commandArg != 0) {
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

/* Indexed by (current is enemy ? 2 : 0) | (side != 0). */
const RoboSlotRange gRoboCommandSlotRanges[4] = {
    { 0, 4 },
    { 4, 13 },
    { 4, 13 },
    { 0, 4 },
};

/* Returns the first slot of the selected range whose unit has a handle, or -1. The actor's side selects the range. */
s32 roboSideFirstSlot(BattleActor *actor, s32 side) {
    s32 slotRangeIndex;
    s32 candidateSlot;

    slotRangeIndex = 0;
    if (roboCurrentIsEnemy(actor) != 0) {
        slotRangeIndex = 2;
    }
    if (side != 0) {
        slotRangeIndex |= 1;
    }
    for (candidateSlot = gRoboCommandSlotRanges[slotRangeIndex].firstSlot; candidateSlot < gRoboCommandSlotRanges[slotRangeIndex].endSlot; candidateSlot++) {
        if (battleActorHasUnitHandle(roboBattleUnitGet(candidateSlot, "robo_history.euc.c", 0xB2)) != 0) {
            return candidateSlot;
        }
    }
    return -1;
}

s32 battleActorFirstOpponentSlot(BattleActor *actor);
s32 battleActorFirstAllySlot(BattleActor *actor);

/* The stored command target (an opponent or ally slot, by the slot flag), else the first such unit with a handle. */
s32 unitGetCommandTarget(BattleActor *actor, s32 commandIndex) {
    s32 *commandSlots;
    s32 command;

    commandSlots = gUnitCommandSlots;
    /* The flag selects the first pair of command words (+0x2D4 and gUnitCommandSlots[2]). */
    if ((battleSlotGet(commandIndex)->flags & BATTLE_SLOT_TARGETS_ARG_A) != 0) {
        command = unitCommandSlotActive(actor) != 0 ? commandSlots[2] : actor->commandArgA;
        /* A combined guard with the fallback in one branch: returning the command first differs by 15 words. */
        if (command == -1 || battleActorHasUnitHandle(roboBattleUnitGet(command, "robo_history.euc.c", 0xCD)) == 0) {
            command = battleActorFirstOpponentSlot(actor);
        }
        return command;
    }
    command = unitCommandSlotActive(actor) != 0 ? commandSlots[3] : actor->commandArgB;
    if (command == -1 || battleActorHasUnitHandle(roboBattleUnitGet(command, "robo_history.euc.c", 0xDD)) == 0) {
        command = battleActorFirstAllySlot(actor);
    }
    return command;
}

/* .bss: the uninitialized data of this file, in address order. */
static s32 gUnitCommandSlots[4];
