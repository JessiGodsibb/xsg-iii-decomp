/*
 * OV02 original TU 81: 0x00aabe08..0x00aaca68 (26 functions)
 */
#include "common.h"
#include "main/assert_fail.h"
#include "ov02/robo_battle.h"
#include "ov02/robo_param.h"
#include "ov02/tu009.h"
#include "ov02/tu071.h"
#include "ov02/tu013.h"
#include "ov02/tu074.h"
#include "ov02/tu081.h"
#include "ov02/tu085.h"

typedef signed char s8;
typedef int s32;
typedef unsigned int u32;
typedef short s16;
typedef unsigned char u8;

s32 memset();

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

INCLUDE_ASM("asm/nonmatchings/ov02/tu081", func_00AABE68);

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

INCLUDE_ASM("asm/nonmatchings/ov02/tu081", queuePush);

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
void seStartDefaultVoice(s32);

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
    func_00AA5B20(commandUnit, 3, 0, 0);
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
    ov02AdjustRollDown(1, commandUnit->commandTargetIndex);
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

s32 queueIsValidSlot(s32 commandIndex, u32 slotNumber) {
    s32 isValid;

    if ((commandIndex >= 0x12) || (isValid = 1, ((slotNumber < 8U) == 0))) {
        isValid = 0;
    }
    return isValid;
}

/* True when the command index is below 0x12 and the slot is 8. Returning the && expression itself differs by 6 words. */
s32 func_00AAC6C0(s32 commandIndex, s32 slotNumber) {
    if (commandIndex < 0x12 && slotNumber == 8) {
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
    if (!(parameterIndex < ROBO_COMMAND_WEAPON_COUNT)) {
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

INCLUDE_ASM("asm/nonmatchings/ov02/tu081", queueGetTechNumber);

s32 queueGetSlotCount(BattleActor *unusedActor) {
    return 6;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu081", queueGetCommandInfo);
