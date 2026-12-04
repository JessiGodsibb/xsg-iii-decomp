/*
 * OV02 original TU 81: 0x00aabe08..0x00aaca68 (26 functions)
 */
#include "common.h"
#include "main/assert_fail.h"
#include "ov02/robo_battle.h"
#include "ov02/robo_param.h"
#include "ov02/battle_data_records.h"
#include "ov02/robo.h"
#include "ov02/battle_inventory.h"
#include "ov02/robo_motion.h"
#include "ov02/robo_cmd.h"
#include "ov02/robo_menu.h"
#include "ov02/sound_effect.h"
#include "main/runtime.h"

typedef int s32;
typedef unsigned int u32;
typedef short s16;

/* Command index limit of queueIsValidSlot and queueIsSlotEightCommand: the valid command indices are 0 to 17. */
#define ROBO_COMMAND_INDEX_LIMIT 0x12

/* Clears the 0x7C bytes from commandCount on and sets both command targets to -1. */
void queueReset(BattleActor *commandUnit)
{
  memset(&commandUnit->commandCount, 0, 0x7C);
  commandUnit->commandArgB = -1;
  commandUnit->commandArgA = -1;
  queueClearCommands(commandUnit);
}

/*
 * Clears the command state and sets unk_270 to -1. The statement order is codegen-forcing: ascending offset order
 * (count, index, flag, +0x26C, +0x270) differs by 3 words.
 */
void queueClearCommands(BattleActor *commandUnit) {
    commandUnit->unk_270 = -1;
    commandUnit->commandCount = 0;
    commandUnit->execRequested = 0;
    commandUnit->unk_26C = 0;
    commandUnit->commandIndex = 0;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_cmd", func_00AABE68);

/* The command at commandIndex, or 0 when the index is past the end of the queue. */
s32 queueGetCurrent(BattleActor *commandUnit) {
    s32 commandIndex;
    s32 commandCount;

    commandCount = commandUnit->commandCount;
    if (commandCount > 0) {
        commandIndex = commandUnit->commandIndex;
        if (commandIndex < commandCount) {
            return commandUnit->commands[commandIndex];
        }
    }
    return 0;
}

/* Moves the command index one step on, up to the end of the queue. */
void queueAdvance(BattleActor *commandUnit) {
    s32 commandIndex;

    commandIndex = commandUnit->commandIndex;
    if (commandIndex < commandUnit->commandCount) {
        commandUnit->commandIndex = commandIndex + 1;
    }
}

extern const char queueSourceFile[];
extern const char gQueueCommandLimitAssert[];
extern const char gQueueCommandLimitAssertFormat[];
extern const char gQueueExecRequestedMessage[];
extern const char gQueueNoTechMessage[];
extern const char gQueueEnergyShortMessage[];

void queueRestartWithValue(BattleActor *commandUnit, s32 commandId) {
    queueClearCommands(commandUnit);
    queuePush(commandUnit, commandId);
    queueAssertNotEmptyAndFlag(commandUnit);
}

void queuePush(BattleActor *commandUnit, s32 commandId) {
    RoboCommandInfo info;
    s32 commandCount;
    s32 *countPtr;

    if (commandUnit->commandCount >= (s32) (sizeof(commandUnit->commands) / sizeof(commandUnit->commands[0]))) {
        func_001936A8(gQueueCommandLimitAssert, queueSourceFile, 0xA8, gQueueCommandLimitAssertFormat,
                      commandUnit->messageParam, commandId);
    }
    if (commandUnit->execRequested != 0) {
        func_001936F0(queueSourceFile, 0xAB, gQueueExecRequestedMessage);
        return;
    }
    if ((u32) (commandId - ROBO_COMMAND_WEAPON_FIRST) < ROBO_COMMAND_WEAPON_COUNT) {
        queueGetCommandInfo(commandUnit, commandId, &info);
        if (info.hasTech == 0) {
            func_001936F0(queueSourceFile, 0xB4, gQueueNoTechMessage, commandUnit->messageParam, commandId);
            return;
        }
        if (info.affordable == 0) {
            func_001936F0(queueSourceFile, 0xB9, gQueueEnergyShortMessage, commandUnit->messageParam, info.name,
                          info.cost);
            return;
        }
    }
    /* Plain commands[commandCount++] (9 words) and the other plain increment forms (6 words or more) differ; the count
     * is updated through a pointer. */
    countPtr = &commandUnit->commandCount;
    commandCount = *countPtr;
    *countPtr = commandCount + 1;
    commandUnit->commands[commandCount] = commandId;
}

void queueSetPair(BattleActor *commandUnit, s32 commandTargetIndex, s32 secondarySlot) {
    commandUnit->commandTargetIndex = commandTargetIndex;
    commandUnit->secondarySlot = secondarySlot;
}

void queuePop(BattleActor *commandUnit) {
    s32 commandCount;

    commandCount = commandUnit->commandCount;
    if (commandCount > 0) {
        commandUnit->commandCount = commandCount - 1;
    }
}

extern const char queueNotEmptyAssertText[];

void queueAssertNotEmptyAndFlag(BattleActor *commandUnit) {
    if (queueIsEmpty(commandUnit) != 0) {
        func_001936F0(queueSourceFile, 0xD3, queueNotEmptyAssertText);
    }
    commandUnit->execRequested = 1;
}

s32 queueIsEmpty(BattleActor *commandUnit) {
    return commandUnit->commandCount == 0;
}

s32 queueIsAtStart(BattleActor *commandUnit) {
    s32 isOnFirstCommand;

    isOnFirstCommand = 0;
    if (commandUnit->commandCount > 0) {
        isOnFirstCommand = commandUnit->commandIndex == 0;
    }
    return isOnFirstCommand;
}

s32 queueIsExhausted(BattleActor *commandUnit)
{
  return commandUnit->commandCount <= commandUnit->commandIndex;
}

s32 roboCommandSubmitQueued();

void queueRunPrimaryAction(void) {
    extern s32 roboBattleFlowSetState(s32, const char *, s32);
    roboCommandSubmitQueued();
    roboBattleFlowSetState(2, queueSourceFile, 0xF2);
}

s32 roboCommandSubmitLookup();

void queueRunSecondaryAction(void) {
    extern s32 roboBattleFlowSetState(s32, const char *, s32);
    roboCommandSubmitLookup();
    roboBattleFlowSetState(2, queueSourceFile, 0xFA);
}

void roboActorModeStart(void *, s32);
void func_00AAB820(s32, void *, void *, const char *, s32);

void queueCommitWithMode(BattleActor *commandUnit, s32 commitMode) {
    extern void roboBattleFlowSetState(s32, const char *, s32);
    void *primaryUnit;
    primaryUnit = roboBattleUnitGet(commandUnit->unitIndex, queueSourceFile, 0x100);
    func_00AAB820(0x16, commandUnit, primaryUnit, queueSourceFile, 0x100);
    seStartDefaultVoice(0x24);
    roboActorModeStart(commandUnit, commitMode);
    publishEntryRecords();
    roboBattleFlowSetState(3, queueSourceFile, 0x108);
    queueAdvance(commandUnit);
}

/* Queue commit that plays voice 0x25, spawns the actor event 0x13, starts motion 3 and sets flow state 6. */
void queueCommitWithEvent(BattleActor *commandUnit) {
    extern s32 roboBattleFlowSetState(s32, const char *, s32);
    void *primaryUnit;

    seStartDefaultVoice(0x25);
    primaryUnit = roboBattleUnitGet(commandUnit->unitIndex, queueSourceFile, 0x112);
    func_00AAB820(0x16, commandUnit, primaryUnit, queueSourceFile, 0x112);
    battleActorSetDispatchMode(commandUnit, 1);
    battleActorSpawnEvent(commandUnit, commandUnit, ROBO_EFFECT_CATEGORY, 0x13);
    battleActorStateSet(commandUnit, 3, 0, 0);
    roboBattleFlowSetState(6, queueSourceFile, 0x11B);
    queueAdvance(commandUnit);
}

void queueSkipCurrent(BattleActor *commandUnit) {
    extern s32 roboBattleFlowSetState(s32, const char *, s32);
    roboBattleFlowSetState(5, queueSourceFile, 0x123);
    queueAdvance(commandUnit);
}

s32 roboCommandSubmitSlot(void *);

void queueRunTertiaryAction(BattleActor *commandUnit) {
    extern s32 roboBattleFlowSetState(s32, const char *, s32);
    battleInventoryTakeOne(1, commandUnit->commandTargetIndex);
    roboCommandSubmitSlot(commandUnit);
    roboBattleFlowSetState(2, queueSourceFile, 0x131);
}

void queueCommitAndActivate(BattleActor *commandUnit) {
    extern void roboBattleFlowSetState(s32, const char *, s32);
    void *primaryUnit;
    primaryUnit = roboBattleUnitGet(commandUnit->unitIndex, queueSourceFile, 0x137);
    func_00AAB820(0x1B, commandUnit, primaryUnit, queueSourceFile, 0x137);
    battleActorSetDispatchMode(commandUnit, 1);
    roboBattleFlowSetState(0xC, queueSourceFile, 0x13B);
    queueAdvance(commandUnit);
}

/* A command index below ROBO_COMMAND_INDEX_LIMIT with a slot number below 8 is a valid slot. */
s32 queueIsValidSlot(s32 commandIndex, u32 slotNumber) {
    s32 isValid;

    if ((commandIndex >= ROBO_COMMAND_INDEX_LIMIT) || (isValid = 1, ((slotNumber < 8U) == 0))) {
        isValid = 0;
    }
    return isValid;
}

/* True when the command index is below ROBO_COMMAND_INDEX_LIMIT and the slot is 8. Returning the && expression
 * itself differs by 6 words. */
s32 queueIsSlotEightCommand(s32 commandIndex, s32 slotNumber) {
    if (commandIndex < ROBO_COMMAND_INDEX_LIMIT && slotNumber == 8) {
        return 1;
    }
    return 0;
}

extern s32 queueSlotValueIndices[];

s16 queueGetSlotValue(BattleActor *commandUnit, s32 slotId) {
    BattleUnitSide *unitSide;
    BattleStats *stats;
    u32 parameterIndex;

    parameterIndex = slotId - ROBO_COMMAND_WEAPON_FIRST;
    if (parameterIndex >= ROBO_COMMAND_WEAPON_COUNT) {
        return 0;
    }
    unitSide = commandUnit->battleUnit;
    stats = 0;
    if (unitSide != 0) {
        stats = unitSide->stats;
    }
    return stats->weapons[queueSlotValueIndices[parameterIndex]];
}

extern const char gQueueNormalTechAssert[];
extern const char gQueueWeaponDataAssert[];

s32 queueGetTechNumber(BattleActor *commandUnit, s32 commandId) {
    s16 *normalTechs;
    s32 techIndex;
    s32 slotValue;
    s16 *techEntry;
    EquipRecord *weapon;

    techIndex = -1;
    normalTechs = roboParamTouchKey(commandUnit);
    if (normalTechs == 0) {
        assertFailed(gQueueNormalTechAssert, queueSourceFile, 0x166);
    }
    if (roboCurrentIsPlayer(commandUnit) != 0) {
        if (queueIsValidSlot(commandUnit->battleKey, commandId) != 0) {
            slotValue = queueGetSlotValue(commandUnit, commandId);
            if (slotValue != 0) {
                weapon = battleTemplateEntryGet(slotValue);
                if (weapon == 0) {
                    assertFailed(gQueueWeaponDataAssert, queueSourceFile, 0x170);
                }
                techIndex = weapon->techNumber - 1;
            }
        } else if (queueIsSlotEightCommand(commandUnit->battleKey, commandId) != 0) {
            techIndex = ROBO_NORMAL_TECH_COUNT - 1;
        }
    } else {
        techIndex = commandId - ROBO_COMMAND_WEAPON_FIRST;
    }
    /* Plain normalTechs[techIndex] compiled one word off (addu operand order); a local element pointer fixes the order. */
    if ((u32) techIndex < ROBO_NORMAL_TECH_COUNT) {
        techEntry = normalTechs + techIndex;
        return *techEntry;
    }
    return 0;
}

s32 roboCommandWeaponFirstGet(BattleActor *unusedActor) {
    return ROBO_COMMAND_WEAPON_FIRST;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_cmd", queueGetCommandInfo);
