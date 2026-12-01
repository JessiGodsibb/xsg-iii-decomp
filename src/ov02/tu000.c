/*
 * OV02 original TU 0: 0x00a80000..0x00a81558 (33 functions)
 */
#include "common.h"
#include "ov02/tu060.h"
#include "main/tu007.h"
#include "ov02/tu009.h"
#include "ov02/unit_tbl.h"
#include "ov02/tu061.h"
#include "ov02/tu057.h"
#include "ov02/tu053.h"
#include "ov02/tu044.h"
#include "ov02/tu042.h"
#include "ov02/tu030.h"
#include "ov02/tu023.h"
#include "ov02/tu022.h"
#include "ov02/tu021.h"
#include "ov02/tu019.h"
#include "ov02/tu011.h"
#include "ov02/tu008.h"
#include "ov02/data_vpad.h"
#include "ov02/tu041.h"
#include "ov02/tu003.h"
#include "ov02/tu000.h"
#include "ov02/tu071.h"
#include "main/battle_shared.h"
#include "ov02/tu050.h"
#include "ov02/tu048.h"
#include "ov02/tu004.h"

extern AdvanceBlock gAdvanceBlock;
void *memset(void *destination, int value, unsigned int count);

void advanceInit(void) {
    memset(&gAdvanceBlock, 0, sizeof(gAdvanceBlock));
    gAdvanceBlock.pending = 1;
    gAdvanceBlock.advanceState = 0;
}

AdvanceBlock *advanceBlockGet(void) {
    return &gAdvanceBlock;
}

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

void advanceNextUnit(void)
{
    ScriptEvent event;
    s32 count;
    BattleUnit *entry;

    if (battleTurnOrderIsDone() != 0) {
        battleUnitsFaceFront();
        gAdvanceBlock.unk_04 = gAdvanceBlock.unk_04 + 1;
        battleCountersReset();
        dataVPadReset();
    }
    entry = battleTurnOrderNext(&count);
    gAdvanceBlock.pending = 2;
    gAdvanceBlock.target = entry;
    if (count > 0) {
        vpadApplyCountLimit(entry, count);
    }
    vpadTurnOrderPanelUpdate(count);
    battleEntryClearFlag2000(gAdvanceBlock.target);
    ov02PendingCommit();
    event.unit = gAdvanceBlock.target;
    unitScriptEventSend(4, &event);
}

s32 advanceTargetReady(void) {
    if (unitCommandQueueDone(gAdvanceBlock.target) != 0 ||
        unitIsBroken(gAdvanceBlock.target) != 0) {
        gAdvanceBlock.step = 0;
        gAdvanceBlock.pending = 3;
        gAdvanceBlock.unk_14 = 0;
        vpadClearPending();
        return 1;
    }
    return 0;
}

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

void contextQueueEnd(BattleUnit *entry) {
    BattleCommand param;

    param.kind = 9;
    monsCommandQueueAdd(entry, &param);
    advanceEntryEnd(entry);
}

void advanceEntryEnd(BattleUnit *entry) {
    gAdvanceBlock.unk_34 = entry;
    gAdvanceBlock.unk_28 = entry;
    entry->targetingFlags &= ~0x10;
    gAdvanceBlock.advanceState = 1;
    gAdvanceBlock.pending = 0;
    /* Stored as an int: the plain pointer store does not match. */
    *(s32 *) &gAdvanceBlock.target = 0;
    slotEntryClearUnlessFlag(entry);
}

s32 advanceScriptWait(BattleUnit *unit) {
    ScriptEvent event;

    switch (gAdvanceBlock.unk_14) {
    case 0:
        sbLastResultClear();
        event.unit = unit;
        unitScriptEventSend(1, &event);
        gAdvanceBlock.unk_14 = 1;
    case 1:
        if (sbLastResultGet() != 0) {
            gAdvanceBlock.unk_14 = 2;
        }
        return 0;
    case 2:
        return 1;
    }
    return 0;
}

void func_0025CE58(void);

void advanceFillCommand(BattleUnit *unit, BattleCommand *command, s32 argument);

s32 advanceMenuUpdate(BattleUnit *entry)
{
    BattleCommand command;
    s32 buttons;
    s32 value;
    CombatCommand *item;
    s16 *key;

    buttons = dataVPadReadButtons(1);
    switch (gAdvanceBlock.step) {
    case 0:
        advanceReset(entry);
        gAdvanceBlock.entry = 0;
        gAdvanceBlock.step = 1;
    case 1:
        advanceMainMenuUpdate(entry);
        break;
    case 2:
        contextSetPhaseNine(entry);
        break;
    case 3:
        gAdvanceBlock.entryIndex = 0;
        if (entry->stats->lookupKey < BATTLE_UNIT_COUNT) {
            key = roboKeyTableGet(entry->stats->lookupKey);
            key += gAdvanceBlock.entryIndex;
            item = ov02ChunkedEntryGet(*key);
            gAdvanceBlock.entry = item;
            recordQueueBuildTargets(gAdvanceBlock.target, item);
            gAdvanceBlock.step = 5;
        } else {
            buildSmallSlotTable(entry);
            gAdvanceBlock.step = 4;
        }
        break;
    case 4:
        value = activeSlotGetNumber(entry);
        if (buttons & PAD_CIRCLE) {
            if (value != 0) {
                gAdvanceBlock.entryIndex = value - 1;
                key = roboKeyTableGet(entry->stats->lookupKey);
                key += gAdvanceBlock.entryIndex;
                item = ov02ChunkedEntryGet(*key);
                gAdvanceBlock.entry = item;
                recordQueueBuildTargets(gAdvanceBlock.target, item);
                seVoiceStartDefaultCall(2);
                battleFlagClearF();
                gAdvanceBlock.step = 5;
            }
        } else if (buttons & PAD_CROSS) {
            seVoiceStartDefaultCall(6);
            battleFlagClearF();
            gAdvanceBlock.step = 0;
        }
        break;
    case 5:
        recordQueueShowTargets(entry);
        gAdvanceBlock.pickedTarget = ov02RecordQueueCursorValue(entry);
        if (buttons & PAD_CIRCLE) {
            advanceSetPhaseOne(entry);
            seVoiceStartDefaultCall(2);
            sceneDisableBlockFlags();
            gAdvanceBlock.step = 2;
        } else if (buttons & PAD_CROSS) {
            seVoiceStartDefaultCall(6);
            sceneDisableBlockFlags();
            gAdvanceBlock.step = 0;
        }
        break;
    case 6:
        buildActiveSlotTable(entry);
        unitTargetApplyPrimary(entry);
        gAdvanceBlock.step = 7;
    case 7:
        value = vpadItemMenuSelect(entry);
        if (buttons & PAD_CIRCLE) {
            if (value != 0) {
                gAdvanceBlock.entryIndex = value;
                item = ov02ItemEntryGet(value);
                gAdvanceBlock.entry = item;
                recordQueueBuildTargets(entry, item);
                seVoiceStartDefaultCall(2);
                battleFlagClearA();
                ov02PendingCommit();
                gAdvanceBlock.step = 8;
            } else {
                seVoiceStartDefaultCall(3);
            }
        } else if (buttons & PAD_CROSS) {
            seVoiceStartDefaultCall(6);
            battleFlagClearA();
            ov02PendingCommit();
            gAdvanceBlock.step = 0;
        }
        break;
    case 8:
        recordQueueShowTargets(entry);
        gAdvanceBlock.pickedTarget = ov02RecordQueueCursorValue(entry);
        if (buttons & PAD_CIRCLE) {
            advanceSetPhaseTwo(entry);
            seVoiceStartDefaultCall(2);
            sceneDisableBlockFlags();
            gAdvanceBlock.step = 2;
        } else if (buttons & PAD_CROSS) {
            seVoiceStartDefaultCall(6);
            sceneDisableBlockFlags();
            gAdvanceBlock.step = 6;
        }
        break;
    case 9:
        vpadSlotMenuBuild(entry);
        unitTargetApplyPrimary(entry);
        gAdvanceBlock.step = 0xA;
    case 10:
        value = vpadSlotMenuSelect(entry);
        if (buttons & PAD_CIRCLE) {
            if (value != 0) {
                gAdvanceBlock.entryIndex = value;
                item = ov02SlotEntryGet(value);
                gAdvanceBlock.entry = item;
                recordQueueBuildTargets(entry, item);
                seVoiceStartDefaultCall(2);
                battleFlagClearB();
                ov02PendingCommit();
                if (gAdvanceBlock.entry->flags & 1) {
                    func_0025CE58();
                }
                gAdvanceBlock.step = 0xB;
            } else {
                seVoiceStartDefaultCall(3);
            }
        } else if (buttons & PAD_CROSS) {
            seVoiceStartDefaultCall(6);
            battleFlagClearB();
            ov02PendingCommit();
            gAdvanceBlock.step = 0;
        }
        break;
    case 11:
        recordQueueShowTargets(entry);
        gAdvanceBlock.pickedTarget = ov02RecordQueueCursorValue(entry);
        if (buttons & PAD_CIRCLE) {
            advanceSetPhaseThree(entry);
            seVoiceStartDefaultCall(2);
            sceneDisableBlockFlags();
            gAdvanceBlock.step = 2;
        } else if (buttons & PAD_CROSS) {
            seVoiceStartDefaultCall(6);
            sceneDisableBlockFlags();
            gAdvanceBlock.step = 9;
        }
        break;
    case 12:
        vpadBattleSlotMenuBuild(entry);
        unitTargetApplyPrimary(entry);
        gAdvanceBlock.step = 0xD;
    case 13:
        value = vpadBattleSlotMenuSelect(entry);
        if (buttons & PAD_CIRCLE) {
            if (value != 0) {
                gAdvanceBlock.entryIndex = value;
                item = ov02BattleSlotGet(value);
                gAdvanceBlock.entry = item;
                recordQueueBuildTargets(entry, item);
                seVoiceStartDefaultCall(2);
                battleFlagClearC();
                ov02PendingCommit();
                if (gAdvanceBlock.entry->flags & 1) {
                    func_0025CE58();
                }
                gAdvanceBlock.step = 0xE;
            } else {
                seVoiceStartDefaultCall(3);
            }
        } else if (buttons & PAD_CROSS) {
            seVoiceStartDefaultCall(6);
            battleFlagClearC();
            ov02PendingCommit();
            gAdvanceBlock.step = 0;
        }
        break;
    case 14:
        recordQueueShowTargets(entry);
        gAdvanceBlock.pickedTarget = ov02RecordQueueCursorValue(entry);
        if (buttons & PAD_CIRCLE) {
            contextSetPhaseFive(entry);
            seVoiceStartDefaultCall(2);
            sceneDisableBlockFlags();
            gAdvanceBlock.step = 2;
        } else if (buttons & PAD_CROSS) {
            seVoiceStartDefaultCall(6);
            sceneDisableBlockFlags();
            gAdvanceBlock.step = 0xC;
        }
        break;
    case 15:
        vpadActionMenuBuild(entry);
        unitTargetApplyPrimary(entry);
        gAdvanceBlock.step = 0x10;
    case 16:
        value = vpadActionMenuSelect(entry);
        if (buttons & PAD_CIRCLE) {
            if (value != 0) {
                gAdvanceBlock.entryIndex = value;
                item = ov02ActionEntryGet(value);
                gAdvanceBlock.entry = item;
                recordQueueBuildTargets(entry, item);
                seVoiceStartDefaultCall(2);
                battleFlagClearD();
                ov02PendingCommit();
                gAdvanceBlock.step = 0x11;
            } else {
                seVoiceStartDefaultCall(3);
            }
        } else if (buttons & PAD_CROSS) {
            seVoiceStartDefaultCall(6);
            battleFlagClearD();
            ov02PendingCommit();
            gAdvanceBlock.step = 0;
        }
        break;
    case 17:
        recordQueueShowTargets(entry);
        gAdvanceBlock.pickedTarget = ov02RecordQueueCursorValue(entry);
        if (buttons & PAD_CIRCLE) {
            if (unitStockSlotUsable(entry, gAdvanceBlock.entryIndex) != 0) {
                contextSetPhaseFour(entry);
                seVoiceStartDefaultCall(2);
                sceneDisableBlockFlags();
                gAdvanceBlock.step = 2;
            } else {
                seVoiceStartDefaultCall(3);
                sceneDisableBlockFlags();
                gAdvanceBlock.step = 0xF;
            }
        } else if (buttons & PAD_CROSS) {
            seVoiceStartDefaultCall(6);
            sceneDisableBlockFlags();
            gAdvanceBlock.step = 0xF;
        }
        break;
    case 18:
        contextSetPhaseSix(entry);
        unitTargetApplyTertiary(entry);
        gAdvanceBlock.step = 2;
        break;
    case 19:
        vpadReservePanelsUpdate(entry);
        unitTargetApplyPrimary(entry);
        gAdvanceBlock.step = 0x14;
    case 20:
        value = activeSlotGetValue(entry);
        if (buttons & PAD_CIRCLE) {
            if (value != 0) {
                contextSetPhaseSeven(entry);
                slotEntryClearIfFlag(entry);
                seVoiceStartDefaultCall(2);
                battleFlagClearE();
                ov02PendingCommit();
                gAdvanceBlock.entryIndex = value;
                gAdvanceBlock.step = 2;
            } else {
                seVoiceStartDefaultCall(3);
            }
        } else if (buttons & PAD_CROSS) {
            seVoiceStartDefaultCall(6);
            battleFlagClearE();
            ov02PendingCommit();
            gAdvanceBlock.step = 0;
        }
        break;
    case 21:
        contextSetPhaseEight(entry);
        gAdvanceBlock.step = 2;
        break;
    }

    if (gAdvanceBlock.entryKind != 0 && gAdvanceBlock.entryKind != 0xA) {
        advanceFillCommand(entry, &command, (s32) gAdvanceBlock.pickedTarget);
        monsCommandQueueAdd(entry, &command);
        if (gAdvanceBlock.entryKind == 9) {
            return 1;
        }
    }
    return 0;
}

s32 advanceBoostInput(void)
{
    BattleUnit **units;
    s32 pressed;
    s32 slot;

    if (dataVPadReadButtons(0) & (PAD_R2 | PAD_R1)) {
        vpadActionEnable();
        slot = 0;
        pressed = dataVPadReadButtons(1);
        if (!(pressed & PAD_SQUARE)) {
            slot = 1;
            if (!(pressed & PAD_TRIANGLE)) {
                slot = (pressed & PAD_CIRCLE) ? 2 : -1;
            }
        }
        if (slot != -1) {
            unitTblGet(0, &units);
            if (units[slot] != 0 && calcBoostChk(units[slot], 1) != 0) {
                actorApplyLevelMode(units[slot], 1);
                counterBlockIncrementBoost();
                vpadActionDisable();
            } else {
                seVoiceStartDefaultCall(3);
            }
        }
        return 1;
    }
    vpadActionDisable();
    return 0;
}

void actorApplyLevelMode(BattleUnit *levelOwner, s32 vpadBindMode)
{
    s32 levelValue;
    int isBelowLevelLimit;
    s32 isAtOrAboveLevelLimit;
    levelValue = levelOwner->stats->lookupKey;
    isBelowLevelLimit = levelValue < 0x12;
    isAtOrAboveLevelLimit = isBelowLevelLimit == 0;
    battleUnitTableStore(levelOwner, vpadBindMode);
    vpadBindLookupKey(levelOwner, isAtOrAboveLevelLimit, vpadBindMode);
    unitSpawnSef(levelOwner, ROBO_EFFECT_CATEGORY, 0x12);
    seVoiceStartDefaultCall(0x20);
}

extern s32 D_00ABCD0C;

void advanceReset(BattleUnit *entry) {
    battleUnitVPadEnable(entry);
    gAdvanceBlock.entryKind = 0;
    D_00ABCD0C = 0;
}

void vpadActorSet(s32);

typedef struct AdvancePhaseEntry {
    s32 value;
    s32 phase;
} AdvancePhaseEntry;

extern AdvancePhaseEntry gHitResultPhases[];

void advanceMainMenuUpdate(BattleUnit *entry)
{
    s32 pressed;
    s32 held;
    s32 value;
    s32 i;

    pressed = dataVPadReadButtons(1);
    held = dataVPadReadButtons(2);
    value = vpadSlotValueGet(entry);
    if (held & (PAD_UP | PAD_DOWN)) {
        D_00ABCD0C = 0x12D;
    }
    if (D_00ABCD0C == 0x12C) {
        unitTargetApplyPrimary(entry);
        vpadActorSet(0);
    }
    if (pressed & PAD_CIRCLE) {
        if (value != 0) {
            seVoiceStartDefaultCall(2);
            vpadDisableChannels();
            gAdvanceBlock.step = 2;
            for (i = 0; gHitResultPhases[i].value != 0; i++) {
                if (value == gHitResultPhases[i].value) {
                    gAdvanceBlock.step = gHitResultPhases[i].phase;
                    break;
                }
            }
            if (D_00ABCD0C >= 0x12C) {
                if (value == 1 || value == 8 || value == 9) {
                    ov02PendingCommit();
                }
            }
        } else {
            seVoiceStartDefaultCall(3);
        }
    } else if (pressed & PAD_CROSS) {
        vpadClearPending();
    }
    D_00ABCD0C++;
}

void contextSetPhaseNine(BattleUnit *entry) {
    gAdvanceBlock.entryKind = 9;
}

void advanceSetPhaseOne(BattleUnit *entry) {
    gAdvanceBlock.entryKind = 1;
}

void advanceSetPhaseTwo(BattleUnit *entry) {
    gAdvanceBlock.entryKind = 2;
}

void advanceSetPhaseThree(BattleUnit *entry) {
    gAdvanceBlock.entryKind = 3;
}

void contextSetPhaseFive(BattleUnit *entry) {
    gAdvanceBlock.entryKind = 5;
}

void contextSetPhaseFour(BattleUnit *entry) {
    gAdvanceBlock.entryKind = 4;
}

void contextSetPhaseSix(BattleUnit *entry) {
    gAdvanceBlock.entryKind = 6;
}

void contextSetPhaseSeven(BattleUnit *entry) {
    gAdvanceBlock.entryKind = 7;
}

void contextSetPhaseEight(BattleUnit *entry) {
    gAdvanceBlock.entryKind = 8;
}

void advanceFillCommand(BattleUnit *unit, BattleCommand *command, s32 argument)
{
    s16 *keys;

    command->argument = gAdvanceBlock.entryIndex;
    command->target = argument;
    switch (gAdvanceBlock.entryKind) {
    case 1:
        command->kind = 1;
        keys = roboKeyTableGet(unit->stats->lookupKey) + gAdvanceBlock.entryIndex;
        command->command = (s32) ov02ChunkedEntryGet(*keys);
        break;
    case 2:
        command->kind = 2;
        command->command = (s32) ov02ItemEntryGet(gAdvanceBlock.entryIndex);
        break;
    case 3:
        command->kind = 3;
        command->command = (s32) ov02SlotEntryGet(gAdvanceBlock.entryIndex);
        break;
    case 5:
        command->kind = 4;
        command->command = (s32) ov02BattleSlotGet(gAdvanceBlock.entryIndex);
        break;
    case 4:
        command->kind = 5;
        command->command = (s32) ov02ActionEntryGet(gAdvanceBlock.entryIndex);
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

void contextStartAdvance(void) {
    monsCommandQueueRun();
}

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

s32 contextFinishAdvance(void)
{
    if (unitCountFlagged(2) == 0) {
        unitStatTurn(gAdvanceBlock.unk_28);
        battleRecordBlockClear();
        gAdvanceBlock.advanceState = 0;
        gAdvanceBlock.unk_28 = 0;
        gAdvanceBlock.pending = 1;
        advanceCheckResult();
        return 1;
    }
    return 0;
}

s32 advanceIsFinished(void)
{
    switch (gAdvanceBlock.advanceStatus) {
    case 1:
    case 2:
    case 3:
    case 4:
        return 1;
    }
    return 0;
}

void advanceCheckResult(void) {
    gAdvanceBlock.advanceStatus = 0;
    if (unitLiveNumGet(0) == 0) {
        gAdvanceBlock.advanceStatus = 2;
    }
    if (unitLiveNumGet(1) == 0) {
        gAdvanceBlock.advanceStatus = 1;
    }
    if (gAdvanceBlock.releaseSide == 1) {
        gAdvanceBlock.advanceStatus = 3;
        ov02ResetEventFlagsNow();
    }
    if (gAdvanceBlock.releaseSide == 2) {
        gAdvanceBlock.advanceStatus = 4;
        ov02ResetEventFlagsNow();
    }
}

void advanceQueueResultMotion(void)
{
    BattleUnitCommand command;
    BattleUnit **units;
    BattleUnit *unit;
    s32 count;
    s32 i;

    switch (gAdvanceBlock.advanceStatus) {
    case 1:
        count = unitTblGet(0, &units);
        for (i = 0; i < count; i++) {
            if (units[i] != 0 && !(units[i]->targetingFlags & BATTLE_UNIT_UNTARGETABLE)) {
                if (!(gSbThreadBlock.threadFlags & 4)) command.command = 0x10; else command.command = 8;
                unitCommandQueuePush(units[i], &command);
            }
        }
        if (!(gSbThreadBlock.threadFlags & 4)) {
            unit = advanceBlockGet()->unk_34;
            if (unit != 0) {
                if ((unit->targetingFlags & BATTLE_UNIT_UNTARGETABLE) || calcStatGet(unit, 0, 0x1000) != 0) {
                    for (i = 0; i < count; i++) {
                        if (units[i] != 0 && !(units[i]->targetingFlags & BATTLE_UNIT_UNTARGETABLE) && calcStatGet(units[i], 0, 0x1000) == 0) {
                            unit = units[i];
                            break;
                        }
                    }
                }
                if (unit != 0) {
                    unitTargetApplyIfSet(unit);
                    unitSoundPlay(unit, 2);
                }
            }
        }
        break;
    case 2:
        count = unitTblGet(1, &units);
        for (i = 0; i < count; i++) {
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

s32 advanceStatusGet(void) {
    return gAdvanceBlock.advanceStatus;
}
