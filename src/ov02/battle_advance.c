/*
 * Battle advance: the turn loop of the battle. It picks the next unit, runs the unit's command
 * menu, queues the commands and the turn result motions.
 * Original TU 0: 0x00a80000..0x00a81558 (33 functions)
 */
#include "common.h"
#include "ov02/tu060.h"
#include "main/tu007.h"
#include "ov02/battle_data_records.h"
#include "ov02/unit_tbl.h"
#include "ov02/unit_cmd.h"
#include "ov02/battle_counters.h"
#include "ov02/battle_think.h"
#include "ov02/mons_session.h"
#include "ov02/unit_target_submit.h"
#include "ov02/battle_turn_order.h"
#include "ov02/scene_layout_text.h"
#include "ov02/battle_menu.h"
#include "ov02/battle_unit_panel.h"
#include "ov02/targeting_slot.h"
#include "ov02/battle_sef.h"
#include "ov02/target_queue.h"
#include "ov02/data_vpad.h"
#include "ov02/combat_session_place.h"
#include "ov02/calc_hit.h"
#include "ov02/battle_advance.h"
#include "ov02/robo.h"
#include "main/battle_shared.h"
#include "ov02/battle_stat_flags.h"
#include "ov02/battle_sound_slots.h"
#include "ov02/command_usable.h"

/* gAdvanceBlock.advanceStatus values, set by advanceCheckResult: side 1 down, side 0 down, release 1, release 2. */
#define ADVANCE_STATUS_SIDE1_DOWN 1
#define ADVANCE_STATUS_SIDE0_DOWN 2
#define ADVANCE_STATUS_RELEASE_SIDE1 3
#define ADVANCE_STATUS_RELEASE_SIDE2 4

/* The menu timer (gAdvanceMenuTimer): held up or down sets it to ADVANCE_MENU_TIMER_HOLD, and the primary
 * target is applied when it reaches ADVANCE_MENU_TIMEOUT. */
#define ADVANCE_MENU_TIMEOUT 0x12C
#define ADVANCE_MENU_TIMER_HOLD 0x12D

/* Sound effects of the advance menus: CIRCLE confirms (2), an empty choice is refused (3),
 * CROSS cancels (6). */
#define SE_VOICE_CONFIRM 2
#define SE_VOICE_REFUSE 3
#define SE_VOICE_CANCEL 6

static AdvanceBlock gAdvanceBlock;
void *memset(void *destination, int value, unsigned int count);

/* Clears the advance block and makes it pending at step 1. */
void advanceInit(void) {
    memset(&gAdvanceBlock, 0, sizeof(gAdvanceBlock));
    gAdvanceBlock.pending = 1;
    gAdvanceBlock.advanceState = 0;
}

AdvanceBlock *advanceBlockGet(void) {
    return &gAdvanceBlock;
}

/* Runs one frame of the advance: the boost input, the pending step and the state machine.
 * Returns whether the battle is finished. */
s32 advanceUpdate(void)
{
    advanceBoostInput();
    if (gAdvanceBlock.pending != 0)
    {
        advanceStepPending();
    }
    if (gAdvanceBlock.advanceState != 0)
    {
        contextAdvanceState();
    }
    return advanceIsFinished();
}

/* Runs the pending step: 1 picks the next unit and falls through to 2, which waits until the
 * target is ready and then falls through to 3, which runs the current entry. */
void advanceStepPending(void)
{
    switch (gAdvanceBlock.pending)
    {
    case 1:
        advanceNextUnit();
        /* fallthrough */
    case 2:
        if (advanceTargetReady() == 0)
        {
            return;
        }
    case 3:
        advanceRunCurrentEntry(0);
    }
}

/* Picks the next unit of the turn order. A finished round faces the units front, clears the
 * counters and resets the vpad. Then the unit becomes the target and script event 4 is sent. */
void advanceNextUnit(void)
{
    ScriptEvent event;
    s32 turnOrderCount;
    BattleUnit *battleUnit;

    if (battleTurnOrderIsDone() != 0) {
        battleUnitsFaceFront();
        gAdvanceBlock.roundCount = gAdvanceBlock.roundCount + 1;
        battleCountersReset();
        dataVPadReset();
    }
    battleUnit = battleTurnOrderNext(&turnOrderCount);
    gAdvanceBlock.pending = 2;
    gAdvanceBlock.target = battleUnit;
    if (turnOrderCount > 0) {
        vpadApplyCountLimit(battleUnit, turnOrderCount);
    }
    vpadTurnOrderPanelUpdate(turnOrderCount);
    battleEntryClearFlag2000(gAdvanceBlock.target);
    battlePendingCommit();
    event.unit = gAdvanceBlock.target;
    unitScriptEventSend(4, &event);
}

/* Returns 1 and moves to pending 3 once the target has no queued commands left or is broken. */
s32 advanceTargetReady(void) {
    if (unitCommandQueueDone(gAdvanceBlock.target) != 0 ||
        unitIsBroken(gAdvanceBlock.target) != 0) {
        gAdvanceBlock.step = 0;
        gAdvanceBlock.pending = 3;
        gAdvanceBlock.scriptWaitStep = 0;
        vpadClearPending();
        return 1;
    }
    return 0;
}

/* Runs the current target: a broken unit gets its end command, a unit with targetingFlags bit 4
 * waits for its script, any other unit runs its command menu. */
void advanceRunCurrentEntry(s32 advanceArg) {
    BattleUnit *currentAdvanceEntry;

    currentAdvanceEntry = gAdvanceBlock.target;
    if (unitIsBroken(currentAdvanceEntry) != 0) {
        contextQueueEnd(currentAdvanceEntry);
        return;
    }
    if (currentAdvanceEntry->targetingFlags & 4) {
        if (advanceScriptWait(currentAdvanceEntry) != 0) {
            advanceEntryEnd(currentAdvanceEntry);
        }
    } else if (!(dataVPadReadButtons(0) & (PAD_R2 | PAD_R1)) && (advanceMenuUpdate(currentAdvanceEntry) != 0)) {
        advanceEntryEnd(currentAdvanceEntry);
    }
}

/* Queues the end command (kind 9) for a unit and ends its entry. */
void contextQueueEnd(BattleUnit *battleUnit) {
    BattleCommand endCommand;

    endCommand.kind = 9;
    monsCommandQueueAdd(battleUnit, &endCommand);
    advanceEntryEnd(battleUnit);
}

/* Ends the entry of a unit: it is kept in unk_28 and unk_34, its flag bit 0x10 is cleared, the
 * advance state becomes 1 and the target is cleared. */
void advanceEntryEnd(BattleUnit *battleUnit) {
    gAdvanceBlock.lastEndedUnit = battleUnit;
    gAdvanceBlock.turnEndUnit = battleUnit;
    battleUnit->targetingFlags &= ~0x10;
    gAdvanceBlock.advanceState = 1;
    gAdvanceBlock.pending = 0;
    /* Stored as an int: the plain pointer store does not match. */
    *(s32 *) &gAdvanceBlock.target = 0;
    targetingSlotClearWhenDisabled(battleUnit);
}

/* Sends script event 1 once, then waits for the script result. Returns 1 when the wait is over. */
s32 advanceScriptWait(BattleUnit *battleUnit) {
    ScriptEvent event;

    switch (gAdvanceBlock.scriptWaitStep) {
    case 0:
        sbLastResultClear();
        event.unit = battleUnit;
        unitScriptEventSend(1, &event);
        gAdvanceBlock.scriptWaitStep = 1;
    case 1:
        if (sbLastResultGet() != 0) {
            gAdvanceBlock.scriptWaitStep = 2;
        }
        return 0;
    case 2:
        return 1;
    }
    return 0;
}

void battleCameraResetFacing(void);

void advanceFillCommand(BattleUnit *battleUnit, BattleCommand *command, s32 argument);

/*
 * The command menu of a unit: the state machine on gAdvanceBlock.step reads the pad, builds the
 * menu and picks an entry (SE on each choice). A chosen entry kind queues its command. Returns 1
 * when the command is the end command (kind 9).
 */
s32 advanceMenuUpdate(BattleUnit *battleUnit)
{
    BattleCommand command;
    s32 buttons;
    s32 menuValue;
    CombatCommand *selectedEntry;
    s16 *keyCursor;

    buttons = dataVPadReadButtons(1);
    switch (gAdvanceBlock.step) {
    case 0:
        advanceReset(battleUnit);
        gAdvanceBlock.entry = 0;
        gAdvanceBlock.step = 1;
    case 1:
        advanceMainMenuUpdate(battleUnit);
        break;
    case 2:
        contextSetPhaseNine(battleUnit);
        break;
    case 3:
        gAdvanceBlock.entryIndex = 0;
        if (battleUnit->stats->lookupKey < BATTLE_UNIT_COUNT) {
            keyCursor = roboKeyTableGet(battleUnit->stats->lookupKey);
            keyCursor += gAdvanceBlock.entryIndex;
            selectedEntry = battleChunkedEntryGet(*keyCursor);
            gAdvanceBlock.entry = selectedEntry;
            recordQueueBuildTargets(gAdvanceBlock.target, selectedEntry);
            gAdvanceBlock.step = 5;
        } else {
            buildSmallSlotTable(battleUnit);
            gAdvanceBlock.step = 4;
        }
        break;
    case 4:
        menuValue = activeSlotGetNumber(battleUnit);
        if (buttons & PAD_CIRCLE) {
            if (menuValue != 0) {
                gAdvanceBlock.entryIndex = menuValue - 1;
                keyCursor = roboKeyTableGet(battleUnit->stats->lookupKey);
                keyCursor += gAdvanceBlock.entryIndex;
                selectedEntry = battleChunkedEntryGet(*keyCursor);
                gAdvanceBlock.entry = selectedEntry;
                recordQueueBuildTargets(gAdvanceBlock.target, selectedEntry);
                seVoiceStartDefaultCall(SE_VOICE_CONFIRM);
                battleFlagClearF();
                gAdvanceBlock.step = 5;
            }
        } else if (buttons & PAD_CROSS) {
            seVoiceStartDefaultCall(SE_VOICE_CANCEL);
            battleFlagClearF();
            gAdvanceBlock.step = 0;
        }
        break;
    case 5:
        recordQueueShowTargets(battleUnit);
        gAdvanceBlock.pickedTarget = recordQueueCursorValue(battleUnit);
        if (buttons & PAD_CIRCLE) {
            advanceSetPhaseOne(battleUnit);
            seVoiceStartDefaultCall(SE_VOICE_CONFIRM);
            sceneDisableBlockFlags();
            gAdvanceBlock.step = 2;
        } else if (buttons & PAD_CROSS) {
            seVoiceStartDefaultCall(SE_VOICE_CANCEL);
            sceneDisableBlockFlags();
            gAdvanceBlock.step = 0;
        }
        break;
    case 6:
        buildActiveSlotTable(battleUnit);
        unitTargetApplyPrimary(battleUnit);
        gAdvanceBlock.step = 7;
    case 7:
        menuValue = vpadItemMenuSelect(battleUnit);
        if (buttons & PAD_CIRCLE) {
            if (menuValue != 0) {
                gAdvanceBlock.entryIndex = menuValue;
                selectedEntry = battleItemEntryGet(menuValue);
                gAdvanceBlock.entry = selectedEntry;
                recordQueueBuildTargets(battleUnit, selectedEntry);
                seVoiceStartDefaultCall(SE_VOICE_CONFIRM);
                battleFlagClearA();
                battlePendingCommit();
                gAdvanceBlock.step = 8;
            } else {
                seVoiceStartDefaultCall(SE_VOICE_REFUSE);
            }
        } else if (buttons & PAD_CROSS) {
            seVoiceStartDefaultCall(SE_VOICE_CANCEL);
            battleFlagClearA();
            battlePendingCommit();
            gAdvanceBlock.step = 0;
        }
        break;
    case 8:
        recordQueueShowTargets(battleUnit);
        gAdvanceBlock.pickedTarget = recordQueueCursorValue(battleUnit);
        if (buttons & PAD_CIRCLE) {
            advanceSetPhaseTwo(battleUnit);
            seVoiceStartDefaultCall(SE_VOICE_CONFIRM);
            sceneDisableBlockFlags();
            gAdvanceBlock.step = 2;
        } else if (buttons & PAD_CROSS) {
            seVoiceStartDefaultCall(SE_VOICE_CANCEL);
            sceneDisableBlockFlags();
            gAdvanceBlock.step = 6;
        }
        break;
    case 9:
        vpadSlotMenuBuild(battleUnit);
        unitTargetApplyPrimary(battleUnit);
        gAdvanceBlock.step = 0xA;
    case 10:
        menuValue = vpadSlotMenuSelect(battleUnit);
        if (buttons & PAD_CIRCLE) {
            if (menuValue != 0) {
                gAdvanceBlock.entryIndex = menuValue;
                selectedEntry = battleSlotEntryGet(menuValue);
                gAdvanceBlock.entry = selectedEntry;
                recordQueueBuildTargets(battleUnit, selectedEntry);
                seVoiceStartDefaultCall(SE_VOICE_CONFIRM);
                battleFlagClearB();
                battlePendingCommit();
                if (gAdvanceBlock.entry->flags & 1) {
                    battleCameraResetFacing();
                }
                gAdvanceBlock.step = 0xB;
            } else {
                seVoiceStartDefaultCall(SE_VOICE_REFUSE);
            }
        } else if (buttons & PAD_CROSS) {
            seVoiceStartDefaultCall(SE_VOICE_CANCEL);
            battleFlagClearB();
            battlePendingCommit();
            gAdvanceBlock.step = 0;
        }
        break;
    case 11:
        recordQueueShowTargets(battleUnit);
        gAdvanceBlock.pickedTarget = recordQueueCursorValue(battleUnit);
        if (buttons & PAD_CIRCLE) {
            advanceSetPhaseThree(battleUnit);
            seVoiceStartDefaultCall(SE_VOICE_CONFIRM);
            sceneDisableBlockFlags();
            gAdvanceBlock.step = 2;
        } else if (buttons & PAD_CROSS) {
            seVoiceStartDefaultCall(SE_VOICE_CANCEL);
            sceneDisableBlockFlags();
            gAdvanceBlock.step = 9;
        }
        break;
    case 12:
        vpadBattleSlotMenuBuild(battleUnit);
        unitTargetApplyPrimary(battleUnit);
        gAdvanceBlock.step = 0xD;
    case 13:
        menuValue = vpadBattleSlotMenuSelect(battleUnit);
        if (buttons & PAD_CIRCLE) {
            if (menuValue != 0) {
                gAdvanceBlock.entryIndex = menuValue;
                selectedEntry = battleSlotGet(menuValue);
                gAdvanceBlock.entry = selectedEntry;
                recordQueueBuildTargets(battleUnit, selectedEntry);
                seVoiceStartDefaultCall(SE_VOICE_CONFIRM);
                battleFlagClearC();
                battlePendingCommit();
                if (gAdvanceBlock.entry->flags & 1) {
                    battleCameraResetFacing();
                }
                gAdvanceBlock.step = 0xE;
            } else {
                seVoiceStartDefaultCall(SE_VOICE_REFUSE);
            }
        } else if (buttons & PAD_CROSS) {
            seVoiceStartDefaultCall(SE_VOICE_CANCEL);
            battleFlagClearC();
            battlePendingCommit();
            gAdvanceBlock.step = 0;
        }
        break;
    case 14:
        recordQueueShowTargets(battleUnit);
        gAdvanceBlock.pickedTarget = recordQueueCursorValue(battleUnit);
        if (buttons & PAD_CIRCLE) {
            contextSetPhaseFive(battleUnit);
            seVoiceStartDefaultCall(SE_VOICE_CONFIRM);
            sceneDisableBlockFlags();
            gAdvanceBlock.step = 2;
        } else if (buttons & PAD_CROSS) {
            seVoiceStartDefaultCall(SE_VOICE_CANCEL);
            sceneDisableBlockFlags();
            gAdvanceBlock.step = 0xC;
        }
        break;
    case 15:
        vpadActionMenuBuild(battleUnit);
        unitTargetApplyPrimary(battleUnit);
        gAdvanceBlock.step = 0x10;
    case 16:
        menuValue = vpadActionMenuSelect(battleUnit);
        if (buttons & PAD_CIRCLE) {
            if (menuValue != 0) {
                gAdvanceBlock.entryIndex = menuValue;
                selectedEntry = battleActionEntryGet(menuValue);
                gAdvanceBlock.entry = selectedEntry;
                recordQueueBuildTargets(battleUnit, selectedEntry);
                seVoiceStartDefaultCall(SE_VOICE_CONFIRM);
                battleFlagClearD();
                battlePendingCommit();
                gAdvanceBlock.step = 0x11;
            } else {
                seVoiceStartDefaultCall(SE_VOICE_REFUSE);
            }
        } else if (buttons & PAD_CROSS) {
            seVoiceStartDefaultCall(SE_VOICE_CANCEL);
            battleFlagClearD();
            battlePendingCommit();
            gAdvanceBlock.step = 0;
        }
        break;
    case 17:
        recordQueueShowTargets(battleUnit);
        gAdvanceBlock.pickedTarget = recordQueueCursorValue(battleUnit);
        if (buttons & PAD_CIRCLE) {
            if (unitStockSlotUsable(battleUnit, gAdvanceBlock.entryIndex) != 0) {
                contextSetPhaseFour(battleUnit);
                seVoiceStartDefaultCall(SE_VOICE_CONFIRM);
                sceneDisableBlockFlags();
                gAdvanceBlock.step = 2;
            } else {
                seVoiceStartDefaultCall(SE_VOICE_REFUSE);
                sceneDisableBlockFlags();
                gAdvanceBlock.step = 0xF;
            }
        } else if (buttons & PAD_CROSS) {
            seVoiceStartDefaultCall(SE_VOICE_CANCEL);
            sceneDisableBlockFlags();
            gAdvanceBlock.step = 0xF;
        }
        break;
    case 18:
        contextSetPhaseSix(battleUnit);
        unitTargetApplyTertiary(battleUnit);
        gAdvanceBlock.step = 2;
        break;
    case 19:
        vpadReservePanelsUpdate(battleUnit);
        unitTargetApplyPrimary(battleUnit);
        gAdvanceBlock.step = 0x14;
    case 20:
        menuValue = activeSlotGetValue(battleUnit);
        if (buttons & PAD_CIRCLE) {
            if (menuValue != 0) {
                contextSetPhaseSeven(battleUnit);
                targetingSlotClearWhenEnabled(battleUnit);
                seVoiceStartDefaultCall(SE_VOICE_CONFIRM);
                battleFlagClearE();
                battlePendingCommit();
                gAdvanceBlock.entryIndex = menuValue;
                gAdvanceBlock.step = 2;
            } else {
                seVoiceStartDefaultCall(SE_VOICE_REFUSE);
            }
        } else if (buttons & PAD_CROSS) {
            seVoiceStartDefaultCall(SE_VOICE_CANCEL);
            battleFlagClearE();
            battlePendingCommit();
            gAdvanceBlock.step = 0;
        }
        break;
    case 21:
        contextSetPhaseEight(battleUnit);
        gAdvanceBlock.step = 2;
        break;
    }

    if (gAdvanceBlock.entryKind != 0 && gAdvanceBlock.entryKind != 0xA) {
        advanceFillCommand(battleUnit, &command, (s32) gAdvanceBlock.pickedTarget);
        monsCommandQueueAdd(battleUnit, &command);
        if (gAdvanceBlock.entryKind == 9) {
            return 1;
        }
    }
    return 0;
}

/*
 * While R1 or R2 is held, applies the level mode to the party unit picked by the pad: SQUARE picks
 * slot 0, TRIANGLE slot 1 and CIRCLE slot 2; without one of them nothing is applied. Returns 1 while
 * R1 or R2 is held.
 */
s32 advanceBoostInput(void)
{
    BattleUnit **units;
    s32 pressed;
    s32 pickedSlot;

    if (dataVPadReadButtons(0) & (PAD_R2 | PAD_R1)) {
        vpadActionEnable();
        pickedSlot = 0;
        pressed = dataVPadReadButtons(1);
        if (!(pressed & PAD_SQUARE)) {
            pickedSlot = 1;
            if (!(pressed & PAD_TRIANGLE)) {
                pickedSlot = (pressed & PAD_CIRCLE) ? 2 : -1;
            }
        }
        if (pickedSlot != -1) {
            unitTblGet(0, &units);
            if (units[pickedSlot] != 0 && calcBoostChk(units[pickedSlot], 1) != 0) {
                actorApplyLevelMode(units[pickedSlot], 1);
                counterBlockIncrementBoost();
                vpadActionDisable();
            } else {
                seVoiceStartDefaultCall(SE_VOICE_REFUSE);
            }
        }
        return 1;
    }
    vpadActionDisable();
    return 0;
}

/*
 * Applies a level mode to levelOwner: stores it in the unit table, binds the vpad with the flag
 * for a lookup key at or above BATTLE_UNIT_COUNT, spawns effect 0x12 and plays SE 0x20.
 */
void actorApplyLevelMode(BattleUnit *levelOwner, s32 vpadBindMode)
{
    s32 levelValue;
    int isBelowLevelLimit;
    s32 isAtOrAboveLevelLimit;
    levelValue = levelOwner->stats->lookupKey;
    isBelowLevelLimit = levelValue < BATTLE_UNIT_COUNT;
    isAtOrAboveLevelLimit = isBelowLevelLimit == 0;
    battleUnitTableStore(levelOwner, vpadBindMode);
    vpadBindLookupKey(levelOwner, isAtOrAboveLevelLimit, vpadBindMode);
    unitSpawnSef(levelOwner, ROBO_EFFECT_CATEGORY, 0x12);
    seVoiceStartDefaultCall(0x20);
}

/* kept: the menu timer, its name (gAdvanceMenuTimer) is a proposal for the integrator. */
static s32 gAdvanceMenuTimer;

/* Enables the vpad for the unit, clears the entry kind and the menu timer. */
void advanceReset(BattleUnit *battleUnit) {
    battleUnitVPadEnable(battleUnit);
    gAdvanceBlock.entryKind = 0;
    gAdvanceMenuTimer = 0;
}

void vpadActorSet(s32);

typedef struct AdvancePhaseEntry {
    s32 hitResult;
    s32 menuStep;
} AdvancePhaseEntry;

extern AdvancePhaseEntry gHitResultPhases[];

/*
 * The main menu of the advance: holding up or down sets the menu timer, the primary target is
 * applied at ADVANCE_MENU_TIMEOUT, CIRCLE picks the step of the slot value from gHitResultPhases
 * (the table ends with a zero value) and CROSS clears the pending state. The timer then counts up.
 */
void advanceMainMenuUpdate(BattleUnit *battleUnit)
{
    s32 pressed;
    s32 held;
    s32 hitResult;
    s32 i;

    pressed = dataVPadReadButtons(1);
    held = dataVPadReadButtons(2);
    hitResult = vpadSlotValueGet(battleUnit);
    if (held & (PAD_UP | PAD_DOWN)) {
        gAdvanceMenuTimer = ADVANCE_MENU_TIMER_HOLD;
    }
    if (gAdvanceMenuTimer == ADVANCE_MENU_TIMEOUT) {
        unitTargetApplyPrimary(battleUnit);
        vpadActorSet(0);
    }
    if (pressed & PAD_CIRCLE) {
        if (hitResult != 0) {
            seVoiceStartDefaultCall(SE_VOICE_CONFIRM);
            vpadDisableChannels();
            gAdvanceBlock.step = 2;
            for (i = 0; gHitResultPhases[i].hitResult != 0; i++) {
                if (hitResult == gHitResultPhases[i].hitResult) {
                    gAdvanceBlock.step = gHitResultPhases[i].menuStep;
                    break;
                }
            }
            if (gAdvanceMenuTimer >= ADVANCE_MENU_TIMEOUT) {
                if (hitResult == 1 || hitResult == 8 || hitResult == 9) {
                    battlePendingCommit();
                }
            }
        } else {
            seVoiceStartDefaultCall(SE_VOICE_REFUSE);
        }
    } else if (pressed & PAD_CROSS) {
        vpadClearPending();
    }
    gAdvanceMenuTimer++;
}

/* Sets the entry kind of the advance to N (the command kind the menu chose). */
void contextSetPhaseNine(BattleUnit *battleUnit) {
    gAdvanceBlock.entryKind = 9;
}

void advanceSetPhaseOne(BattleUnit *battleUnit) {
    gAdvanceBlock.entryKind = 1;
}

void advanceSetPhaseTwo(BattleUnit *battleUnit) {
    gAdvanceBlock.entryKind = 2;
}

void advanceSetPhaseThree(BattleUnit *battleUnit) {
    gAdvanceBlock.entryKind = 3;
}

void contextSetPhaseFive(BattleUnit *battleUnit) {
    gAdvanceBlock.entryKind = 5;
}

void contextSetPhaseFour(BattleUnit *battleUnit) {
    gAdvanceBlock.entryKind = 4;
}

void contextSetPhaseSix(BattleUnit *battleUnit) {
    gAdvanceBlock.entryKind = 6;
}

void contextSetPhaseSeven(BattleUnit *battleUnit) {
    gAdvanceBlock.entryKind = 7;
}

void contextSetPhaseEight(BattleUnit *battleUnit) {
    gAdvanceBlock.entryKind = 8;
}

/*
 * Fills the command from the entry kind and the picked index. Entry kinds 1 to 5 look up their menu
 * entry by the picked index; kinds 6 to 9 only set the command kind.
 */
void advanceFillCommand(BattleUnit *battleUnit, BattleCommand *command, s32 argument)
{
    s16 *keyCursor;

    command->argument = gAdvanceBlock.entryIndex;
    command->target = argument;
    switch (gAdvanceBlock.entryKind) {
    case 1:
        command->kind = 1;
        keyCursor = roboKeyTableGet(battleUnit->stats->lookupKey) + gAdvanceBlock.entryIndex;
        command->command = (s32) battleChunkedEntryGet(*keyCursor);
        break;
    case 2:
        command->kind = 2;
        command->command = (s32) battleItemEntryGet(gAdvanceBlock.entryIndex);
        break;
    case 3:
        command->kind = 3;
        command->command = (s32) battleSlotEntryGet(gAdvanceBlock.entryIndex);
        break;
    case 5:
        command->kind = 4;
        command->command = (s32) battleSlotGet(gAdvanceBlock.entryIndex);
        break;
    case 4:
        command->kind = 5;
        command->command = (s32) battleActionEntryGet(gAdvanceBlock.entryIndex);
        break;
    case 6:
        command->kind = 0x1B;
        break;
    case 7:
        command->kind = 6;
        break;
    case 8:
        command->kind = 7;
        break;
    case 9:
        command->kind = 9;
        break;
    default:
        command->kind = 0;
        break;
    }
}

/*
 * The advance state: 1 starts the queued monster commands and moves to 2, 2 polls them.
 * kept: the case 3 label sits inside the if of case 2 and the block is reached through a pointer to
 * the block pointer; the original has this shape and only this shape is STRICT.
 */
void contextAdvanceState(void)
{
    AdvanceBlock *advanceBlock = &gAdvanceBlock;
    AdvanceBlock **advanceBlockPtr;
    advanceBlockPtr = &advanceBlock;
    switch (advanceBlock->advanceState)
    {
        case 1:
            contextStartAdvance();
            (*advanceBlockPtr)->advanceState = 2;

        case 2:
            if (contextPollAdvance() != 0)
        {
            case 3:
                contextFinishAdvance();

        }
            return;

    }

}

/* Starts the queued monster commands. */
void contextStartAdvance(void) {
    monsCommandQueueRun();
}

/*
 * Polls the monster queues. Returns 1 and moves to state 3 when the slot queue is empty; otherwise
 * the state goes back to 1.
 */
s32 contextPollAdvance(void) {
    if (monsSecondaryQueueRun() == 0) {
        if (monsSlotQueueEmpty() != 0) {
            gAdvanceBlock.advanceState = 3;
            return 1;
        }
        gAdvanceBlock.advanceState = 1;
    }
    return 0;
}

/*
 * Finishes the turn of the unit in unk_28 (unitStatTurn) once no flagged unit is left: the record
 * block is cleared, the block becomes pending at step 1 and the result is checked.
 */
s32 contextFinishAdvance(void)
{
    if (unitCountCommandActive(2) == 0) {
        unitStatTurn(gAdvanceBlock.turnEndUnit);
        battleRecordBlockClear();
        gAdvanceBlock.advanceState = 0;
        gAdvanceBlock.turnEndUnit = 0;
        gAdvanceBlock.pending = 1;
        advanceCheckResult();
        return 1;
    }
    return 0;
}

/* Returns 1 when the advance status is set (1 to 4, see ADVANCE_STATUS_*). */
s32 advanceIsFinished(void)
{
    switch (gAdvanceBlock.advanceStatus) {
    case ADVANCE_STATUS_SIDE1_DOWN:
    case ADVANCE_STATUS_SIDE0_DOWN:
    case ADVANCE_STATUS_RELEASE_SIDE1:
    case ADVANCE_STATUS_RELEASE_SIDE2:
        return 1;
    }
    return 0;
}

/*
 * Sets advanceStatus from the live units of each side and from releaseSide (1 or 2), which also
 * resets the event flags.
 */
void advanceCheckResult(void) {
    gAdvanceBlock.advanceStatus = 0;
    if (unitLiveNumGet(0) == 0) {
        gAdvanceBlock.advanceStatus = ADVANCE_STATUS_SIDE0_DOWN;
    }
    if (unitLiveNumGet(1) == 0) {
        gAdvanceBlock.advanceStatus = ADVANCE_STATUS_SIDE1_DOWN;
    }
    if (gAdvanceBlock.releaseSide == 1) {
        gAdvanceBlock.advanceStatus = ADVANCE_STATUS_RELEASE_SIDE1;
        battleResetEventFlagsNow();
    }
    if (gAdvanceBlock.releaseSide == 2) {
        gAdvanceBlock.advanceStatus = ADVANCE_STATUS_RELEASE_SIDE2;
        battleResetEventFlagsNow();
    }
}

/*
 * Queues the result motion of the advance status. SIDE1_DOWN queues command 0x10 or 8 for each
 * targetable side 0 unit and plays the sound of the unit in unk_34 (or of the first free side 0
 * unit). SIDE0_DOWN queues commands 0x19 (code 0x96) and 9 for each targetable side 1 unit. Then the
 * camera move and the vpad task are stopped.
 */
void advanceQueueResultMotion(void)
{
    BattleUnitCommand command;
    BattleUnit **units;
    BattleUnit *motionUnit;
    s32 sideUnitCount;
    s32 i;

    switch (gAdvanceBlock.advanceStatus) {
    case ADVANCE_STATUS_SIDE1_DOWN:
        sideUnitCount = unitTblGet(0, &units);
        for (i = 0; i < sideUnitCount; i++) {
            if (units[i] != 0 && !(units[i]->targetingFlags & BATTLE_UNIT_UNTARGETABLE)) {
                if (!(gSbThreadBlock.threadFlags & 4)) command.command = 0x10; else command.command = 8;
                unitCommandQueuePush(units[i], &command);
            }
        }
        if (!(gSbThreadBlock.threadFlags & 4)) {
            motionUnit = advanceBlockGet()->lastEndedUnit;
            if (motionUnit != 0) {
                if ((motionUnit->targetingFlags & BATTLE_UNIT_UNTARGETABLE) || calcStatGet(motionUnit, 0, 0x1000) != 0) {
                    for (i = 0; i < sideUnitCount; i++) {
                        if (units[i] != 0 && !(units[i]->targetingFlags & BATTLE_UNIT_UNTARGETABLE) && calcStatGet(units[i], 0, 0x1000) == 0) {
                            motionUnit = units[i];
                            break;
                        }
                    }
                }
                if (motionUnit != 0) {
                    unitTargetApplyIfSet(motionUnit);
                    unitSoundPlay(motionUnit, 2);
                }
            }
        }
        break;
    case ADVANCE_STATUS_SIDE0_DOWN:
        sideUnitCount = unitTblGet(1, &units);
        for (i = 0; i < sideUnitCount; i++) {
            if (units[i] != 0 && !(units[i]->targetingFlags & BATTLE_UNIT_UNTARGETABLE)) {
                command.command = 0x19;
                command.code = 0x96;
                unitCommandQueuePush(units[i], &command);
                command.command = 9;
                unitCommandQueuePush(units[i], &command);
            }
        }
        unitTableUpdateFlagged();
        break;
    }
    xglStudioMainCameraMove();
    vpadTaskStop();
}

/* Returns the advance status (see ADVANCE_STATUS_*). */
s32 advanceStatusGet(void) {
    return gAdvanceBlock.advanceStatus;
}

/* .data: the hit result phase table of the advance menu (0x48 bytes; the last entry is the zero terminator). */
AdvancePhaseEntry gHitResultPhases[9] = {
    { 1, 3 },
    { 2, 6 },
    { 3, 9 },
    { 5, 12 },
    { 4, 15 },
    { 6, 18 },
    { 7, 19 },
    { 8, 21 },
    { 0, 0 }
};

/* .bss: the uninitialized data of this file, in address order. */
static AdvanceBlock gAdvanceBlock;
static s32 gAdvanceMenuTimer;
