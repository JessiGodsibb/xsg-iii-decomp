/*
 * OV02 original TU 0: 0x00a80000..0x00a81558 (33 functions)
 */
#include "common.h"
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

struct BattleUnit;

extern AdvanceBlock gAdvanceBlock;
void *memset(void *, s32, s32);

void advanceInit(void) {
    memset(&gAdvanceBlock, 0, 0x3C);
    gAdvanceBlock.pending = 1;
    gAdvanceBlock.advanceState = 0;
}

AdvanceBlock *advanceBlockGet(void) {
    return &gAdvanceBlock;
}

void advanceUpdate(void)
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
    advanceIsFinished();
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

/* 16-byte payload block handed to unitScriptEventSend (only the word at +0 is set here). */
typedef struct AdvanceParam {
    void *value;
    s32 unk_04;
    s32 unk_08;
    s32 unk_0C;
} AdvanceParam;

/* 16-byte scan result battleTurnOrderNext fills in; the count is the word at +0. */
typedef struct AdvanceScanResult {
    s32 count;
    s32 unk_04;
    s32 unk_08;
    s32 unk_0C;
} AdvanceScanResult;

void *battleTurnOrderNext(AdvanceScanResult *scan);

void unitScriptEventSend(s32 kind, AdvanceParam *param);

void vpadApplyCountLimit(void *battleUnit, s32 count);

void advanceNextUnit(void)
{
    AdvanceParam param;
    AdvanceScanResult scan;
    void *entry;

    if (battleTurnOrderIsDone() != 0) {
        battleUnitsFaceFront();
        gAdvanceBlock.unk_04 = gAdvanceBlock.unk_04 + 1;
        battleCountersReset();
        dataVPadReset();
    }
    entry = battleTurnOrderNext(&scan);
    gAdvanceBlock.pending = 2;
    gAdvanceBlock.target = entry;
    if (scan.count > 0) {
        vpadApplyCountLimit(entry, scan.count);
    }
    vpadTurnOrderPanelUpdate(scan.count);
    battleEntryClearFlag2000(gAdvanceBlock.target);
    ov02PendingCommit();
    param.value = gAdvanceBlock.target;
    unitScriptEventSend(4, &param);
}

struct BattleUnit;

s32 unitIsBroken(void *);

s32 advanceTargetReady(void) {
    if (unitCommandQueueDone((BattleUnit *) gAdvanceBlock.target) != 0 ||
        unitIsBroken(gAdvanceBlock.target) != 0) {
        gAdvanceBlock.step = 0;
        gAdvanceBlock.pending = 3;
        gAdvanceBlock.unk_14 = 0;
        vpadClearPending();
        return 1;
    }
    return 0;
}

extern BattleUnitSide *gAdvanceCurrentEntry;

void advanceRunCurrentEntry(s32 advanceArg) {
    BattleUnitSide *currentAdvanceEntry;

    currentAdvanceEntry = gAdvanceCurrentEntry;
    if (unitIsBroken(currentAdvanceEntry) != 0) {
        contextQueueEnd(currentAdvanceEntry);
        return;
    }
    if (currentAdvanceEntry->targetingFlags & 4) {
        if (advanceScriptWait(currentAdvanceEntry) != 0) {
            advanceEntryEnd(currentAdvanceEntry);
        }
    } else if (!(dataVPadReadButtons(0) & 0xA) && (advanceMenuUpdate(currentAdvanceEntry) != 0)) {
        advanceEntryEnd(currentAdvanceEntry);
    }
}


void monsCommandQueueAdd(void *entry, BattleCommand *param);

s32 contextQueueEnd(void *entry) {
    BattleCommand param;

    param.kind = 9;
    monsCommandQueueAdd(entry, &param);
    return advanceEntryEnd(entry);
}

extern s32 slotEntryClearUnlessFlag(BattleUnitSide *entry);

s32 advanceEntryEnd(void *arg0) {
    BattleUnitSide *entry = arg0;

    gAdvanceBlock.unk_34 = entry;
    gAdvanceBlock.unk_28 = entry;
    entry->targetingFlags &= ~0x10;
    gAdvanceBlock.advanceState = 1;
    gAdvanceBlock.pending = 0;
    *(s32 *) &gAdvanceBlock.target = 0;
    return slotEntryClearUnlessFlag(entry);
}

typedef struct AdvanceWork {
    void *entry;
    unsigned char unmodeled_04[0xC];
} AdvanceWork;

s32 advanceScriptWait(void *arg0) {
    AdvanceWork work;

    switch (gAdvanceBlock.unk_14) {
    case 0:
        sbLastResultClear();
        work.entry = arg0;
        unitScriptEventSend(1, (AdvanceParam *) &work);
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

s32 seVoiceStartDefaultCall(s32);

void buildActiveSlotTable(BattleUnitSide *entry);

void buildSmallSlotTable(BattleUnitSide *entry);

void unitTargetApplyPrimary(BattleUnitSide *entry);

void unitTargetApplyTertiary(BattleUnitSide *entry);

s32 unitStockSlotUsable(BattleUnitSide *entry, s32 selection);

s32 activeSlotGetNumber(BattleUnitSide *entry);

s32 activeSlotGetValue(BattleUnitSide *entry);

void recordQueueBuildTargets(void *target, CombatCommand *item);

s32 vpadItemMenuSelect(BattleUnitSide *entry);

void vpadSlotMenuBuild(BattleUnitSide *entry);

s32 vpadSlotMenuSelect(BattleUnitSide *entry);

void vpadBattleSlotMenuBuild(BattleUnitSide *entry);

s32 vpadBattleSlotMenuSelect(BattleUnitSide *entry);

void vpadActionMenuBuild(BattleUnitSide *entry);

s32 vpadActionMenuSelect(BattleUnitSide *entry);

void vpadReservePanelsUpdate(BattleUnitSide *entry);

s32 ov02RecordQueueCursorValue(BattleUnitSide *entry);

s16 *roboKeyTableGet(s32 key);

struct AdvanceCommand;
void advanceFillCommand(BattleUnitSide *unit, struct AdvanceCommand *command, s32 argument);

s32 advanceMenuUpdate(BattleUnitSide *entry)
{
    unsigned char context[0x20];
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
        if (((BattleUnitSide *) entry)->stats->lookupKey < 0x12) {
            key = roboKeyTableGet(((BattleUnitSide *) entry)->stats->lookupKey);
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
                key = roboKeyTableGet(((BattleUnitSide *) entry)->stats->lookupKey);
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
        gAdvanceBlock.queueCursor = ov02RecordQueueCursorValue(entry);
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
        gAdvanceBlock.queueCursor = ov02RecordQueueCursorValue(entry);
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
                if ((u8)(gAdvanceBlock.entry->flags & 1)) {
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
        gAdvanceBlock.queueCursor = ov02RecordQueueCursorValue(entry);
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
                if ((u8)(gAdvanceBlock.entry->flags & 1)) {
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
        gAdvanceBlock.queueCursor = ov02RecordQueueCursorValue(entry);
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
        gAdvanceBlock.queueCursor = ov02RecordQueueCursorValue(entry);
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
        advanceFillCommand((BattleUnitSide *) entry, (struct AdvanceCommand *) context, gAdvanceBlock.queueCursor);
        monsCommandQueueAdd(entry, (BattleCommand *) context);
        if (gAdvanceBlock.entryKind == 9) {
            return 1;
        }
    }
    return 0;
}

struct BattleUnit;

extern int unitTblGet(int side, struct BattleUnit ***sideUnitTable);

extern s32 calcBoostChk(struct BattleUnit *unit, s32 value);

void actorApplyLevelMode(BattleUnitSide *levelOwner, s32 vpadBindMode);

s32 advanceBoostInput(void)
{
    struct BattleUnit **units;
    s32 pressed;
    s32 slot;

    if (dataVPadReadButtons(0) & 0xA) {
        vpadActionEnable();
        slot = 0;
        pressed = dataVPadReadButtons(1);
        if (!(pressed & 0x80)) {
            slot = 1;
            if (!(pressed & 0x10)) {
                slot = (pressed & 0x20) ? 2 : -1;
            }
        }
        if (slot != -1) {
            unitTblGet(0, &units);
            if (units[slot] != 0 && calcBoostChk(units[slot], 1) != 0) {
                actorApplyLevelMode((BattleUnitSide *) units[slot], 1);
                counterBlockIncrementEventA();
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

s32 vpadBindLookupKey(void *, s32, s32);
s32 battleUnitTableStore();

void actorApplyLevelMode(BattleUnitSide *levelOwner, s32 vpadBindMode)
{
    s32 levelValue;
    int isBelowLevelLimit;
    s32 isAtOrAboveLevelLimit;
    levelValue = levelOwner->stats->lookupKey;
    isBelowLevelLimit = levelValue < 0x12;
    isAtOrAboveLevelLimit = isBelowLevelLimit == 0;
    battleUnitTableStore();
    vpadBindLookupKey(levelOwner, isAtOrAboveLevelLimit, vpadBindMode);
    unitSpawnSef(levelOwner, 0x136, 0x12);
    seVoiceStartDefaultCall(0x20);
}

extern s32 gAdvancePhase;
extern s32 D_00ABCD0C;
void battleUnitVPadEnable();

void advanceReset(BattleUnitSide *entry) {
    battleUnitVPadEnable();
    gAdvancePhase = 0;
    D_00ABCD0C = 0;
}

void vpadActorSet(s32);

typedef struct AdvancePhaseEntry {
    s32 value;
    s32 phase;
} AdvancePhaseEntry;

extern AdvancePhaseEntry gHitResultPhases[];

void advanceMainMenuUpdate(BattleUnitSide *entry)
{
    s32 pressed;
    s32 held;
    s32 value;
    s32 i;

    pressed = dataVPadReadButtons(1);
    held = dataVPadReadButtons(2);
    value = vpadSlotValueGet((s32) entry);
    if (held & 0x5000) {
        D_00ABCD0C = 0x12D;
    }
    if (D_00ABCD0C == 0x12C) {
        unitTargetApplyPrimary(entry);
        vpadActorSet(0);
    }
    if (pressed & 0x20) {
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
    } else if (pressed & 0x40) {
        vpadClearPending();
    }
    D_00ABCD0C++;
}

void contextSetPhaseNine(BattleUnitSide *entry) {
    gAdvancePhase = 9;
}

void advanceSetPhaseOne(BattleUnitSide *entry) {
    gAdvancePhase = 1;
}

void advanceSetPhaseTwo(BattleUnitSide *entry) {
    gAdvancePhase = 2;
}

void advanceSetPhaseThree(BattleUnitSide *entry) {
    gAdvancePhase = 3;
}

void contextSetPhaseFive(BattleUnitSide *entry) {
    gAdvancePhase = 5;
}

void contextSetPhaseFour(BattleUnitSide *entry) {
    gAdvancePhase = 4;
}

void contextSetPhaseSix(BattleUnitSide *entry) {
    gAdvancePhase = 6;
}

void contextSetPhaseSeven(BattleUnitSide *entry) {
    gAdvancePhase = 7;
}

void contextSetPhaseEight(BattleUnitSide *entry) {
    gAdvancePhase = 8;
}

typedef struct AdvanceCommand {
    s32 command;                        /* +0x00 */
    unsigned char *entry;               /* +0x04 */
    s32 entryIndex;                     /* +0x08 */
    s32 argument;                       /* +0x0C */
} AdvanceCommand;

void advanceFillCommand(BattleUnitSide *unit, AdvanceCommand *command, s32 argument)
{
    s16 *keys;

    command->entryIndex = gAdvanceBlock.entryIndex;
    command->argument = argument;
    switch (gAdvanceBlock.entryKind) {
    case 1:
        command->command = 1;
        keys = (s16 *) roboKeyTableGet(unit->stats->lookupKey) + gAdvanceBlock.entryIndex;
        command->entry = (void *) ov02ChunkedEntryGet(*keys);
        break;
    case 2:
        command->command = 2;
        command->entry = (void *) ov02ItemEntryGet(gAdvanceBlock.entryIndex);
        break;
    case 3:
        command->command = 3;
        command->entry = (void *) ov02SlotEntryGet(gAdvanceBlock.entryIndex);
        break;
    case 5:
        command->command = 4;
        command->entry = (void *) ov02BattleSlotGet(gAdvanceBlock.entryIndex);
        break;
    case 4:
        command->command = 5;
        command->entry = (void *) ov02ActionEntryGet(gAdvanceBlock.entryIndex);
        break;
    case 6:
        command->command = 0x1B;
        break;
    case 7:
        command->command = 6;
        break;
    case 8:
        command->command = 7;
        break;
    case 9:
        command->command = 9;
        break;
    default:
        command->command = 0;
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

extern s32 gAdvancePollResult;
s32 contextPollAdvance(void) {
    if (monsSecondaryQueueRun() == 0) {
        if (monsSlotQueueEmpty() != 0) {
            gAdvancePollResult = 3;
            return 1;
        }
        gAdvancePollResult = 1;
        goto done;
    }
done:
    return 0;
}

void battleStateReset(s32 arg);

s32 contextFinishAdvance(void)
{
    if (unitCountFlagged(2) == 0) {
        battleStateReset((s32) gAdvanceBlock.unk_28);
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


s32 calcStatGet(BattleUnitSide *, s32, s32);

void unitTargetApplyIfSet(BattleUnitSide *);

void unitSoundPlay(BattleUnitSide *, s32);

void advanceQueueResultMotion(void)
{
    BattleUnitCommand command;
    BattleUnitSide **units;
    BattleUnitSide *unit;
    s32 count;
    s32 i;

    switch (gAdvanceBlock.advanceStatus) {
    case 1:
        count = unitTblGet(0, (struct BattleUnit ***) &units);
        for (i = 0; i < count; i++) {
            if (units[i] != 0 && !(units[i]->targetingFlags & 0x8000)) {
                if (!(gSbThreadBlock.threadFlags & 4)) command.command = 0x10; else command.command = 8;
                unitCommandQueuePush((BattleUnit *) units[i], &command);
            }
        }
        if (!(gSbThreadBlock.threadFlags & 4)) {
            unit = advanceBlockGet()->unk_34;
            if (unit != 0) {
                if ((unit->targetingFlags & 0x8000) || calcStatGet(unit, 0, 0x1000) != 0) {
                    for (i = 0; i < count; i++) {
                        if (units[i] != 0 && !(units[i]->targetingFlags & 0x8000) && calcStatGet(units[i], 0, 0x1000) == 0) {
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
        count = unitTblGet(1, (struct BattleUnit ***) &units);
        for (i = 0; i < count; i++) {
            if (units[i] != 0 && !(units[i]->targetingFlags & 0x8000)) {
                command.command = 0x19;
                command.code = 0x96;
                unitCommandQueuePush((BattleUnit *) units[i], &command);
                command.command = 9;
                unitCommandQueuePush((BattleUnit *) units[i], &command);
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
