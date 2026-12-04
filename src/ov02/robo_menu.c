/*
 * Battle TU 85: 0x00aad248..0x00ab06c8 (67 functions). The entry records, the source table and the entry text templates.
 */
#include "common.h"
#include "ov02/battle_data_records.h"
#include "ov02/robo_menu.h"
#include "main/assert_fail.h"
#include "ov02/robo.h"
#include "ov02/robo_battle.h"
#include "ov02/robo_res.h"
#include "ov02/sound_effect.h"
#include "main/runtime.h"

typedef int s32;
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned int u32;

/* Table sizes: the array lengths of the source table and the source id list (offsets in the structs below). */
#define BATTLE_SOURCE_ACTIVE_MAX 11
#define ENTRY_SOURCE_ID_MAX 13
/* Words in one unit snapshot (filled by func_00AB0180). */
#define UNIT_SNAPSHOT_WORDS 0x10
/* Bounds checked by the asserts of setBattleEntryRecord and setEntryRecordFromTemplate. */
#define BATTLE_TEXT_RECORD_COUNT 0x40
#define ENTRY_TEMPLATE_COUNT 0x18U
typedef struct EntryOwner {
    u8 unmodeled_00[0x2B4];
    s32 battleUnitHandle;                     /* +0x2B4 */
} EntryOwner;

typedef struct EntryActor {
    u8 unmodeled_00[0xA0];
    EntryOwner *owner;              /* +0xA0 */
    u8 unmodeled_A4[0xE4 - 0xA4];
    s32 entryId;                    /* +0xE4 */
    u8 unmodeled_E8[0x238 - 0xE8];
    s32 mode4Requested;              /* +0x238 */
    s32 mode1Requested;              /* +0x23C */
    u8 unmodeled_240[0x600 - 0x240];
    s32 stateTag;                   /* +0x600 */
    s32 actionState;                 /* +0x604 */
} EntryActor;

typedef struct BattleSourceTable {
    u8 unmodeled_00[0x18];
    BattleSourceRecord *activeSourceRecords[BATTLE_SOURCE_ACTIVE_MAX];       /* +0x18 */
    s32 activeSourceIds[BATTLE_SOURCE_ACTIVE_MAX];             /* +0x44 */
    s32 activeRecordCount;                /* +0x70 */
    u8 unmodeled_74[0x78 - 0x74];
    s32 currentActionKind;                /* +0x78 */
    s32 currentActiveIndex;                /* +0x7C */
    u8 unmodeled_80[0x13C - 0x80];
} BattleSourceTable;

typedef struct EntrySourceIdList {
    s32 sourceIds[ENTRY_SOURCE_ID_MAX];              /* +0x00 */
    s32 sourceIdCount;                      /* +0x34 */
} EntrySourceIdList;

typedef struct BattleTextRecord {  /* 0x18-byte entries indexed by setBattleEntryRecord */
    const char *firstText;              /* +0x00 */
    const char *secondText;             /* +0x04 */
    s32 thirdValue;                      /* +0x08 */
    u8 unmodeled_0C[0x10 - 0x0C];
    s32 usesFlagValue;                       /* +0x10 */
    s32 selectedValue;                      /* +0x14 */
} BattleTextRecord;

/* 0xC-byte entries of gEntryTemplateTable. */
typedef struct EntryTemplate {
    s32 firstTextIndex;                 /* +0x00: a string table index */
    s32 secondTextIndex;                     /* +0x04 */
    s32 flaggedValue;                      /* +0x08 */
} EntryTemplate;

s32 func_002E3850();

/* Clears the battle source table, then runs func_00AAFCC8(0) and func_002E3850. */
void battleSourceTableInit(void) {
    extern BattleSourceTable gBattleSourceTable;
    extern s32 func_00AAFCC8(s32);
    memset(&gBattleSourceTable, 0, sizeof(BattleSourceTable));
    func_00AAFCC8(0);
    func_002E3850();
}

s32 mainCallbackHookClear();

/* Clears the battle source table, then clears the main callback hook. */
void battleSourceTableInitWithCallback(void) {
    extern BattleSourceTable gBattleSourceTable;
    memset(&gBattleSourceTable, 0, sizeof(BattleSourceTable));
    mainCallbackHookClear();
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AAD2A0);

s32 padPressedAll();
s32 padHeldAll();
s32 seVoiceIsEnabled();
s32 seVoiceAdvanceText();
s32 mainSetPlaybackFlag();
s32 func_00AA1928();

/* Reads the voice pad record: while the voice is enabled, a press of the 0x800, 0x20 or 0x40 buttons advances the text.
 * The playback flag is set while the held buttons 4 or 1 are down. */
void seVoiceUpdateFlags(s32 padButtonsRecord) {
    extern unsigned char gBattleEntrySourceFile[];
    s32 voiceUnitSlot;
    voiceUnitSlot = func_00AA1928();
    roboBattleUnitGet(voiceUnitSlot, gBattleEntrySourceFile, 0x107);
    if (padButtonsRecord == 0) {
        return;
    }
    if (seVoiceIsEnabled() != 0) {
        if ((padPressedAll(padButtonsRecord, 0x800) != 0) || (padPressedAll(padButtonsRecord, 0x20) != 0) || (padPressedAll(padButtonsRecord, 0x40) != 0)) {
            seVoiceAdvanceText();
        }
    }
    if ((padHeldAll(padButtonsRecord, 4) != 0) || (padHeldAll(padButtonsRecord, 1) != 0)) {
        mainSetPlaybackFlag(1);
        return;
    }
    mainSetPlaybackFlag(0);
}

s32 mainFrameUpdate();

/* Calls mainFrameUpdate. */
void entryCancelCurrent(void) {
    mainFrameUpdate();
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AAD490);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AAD5B8);

void publishEntryRecords(void);
s32 func_002E39D0();

/* Publishes the entry records, then runs func_002E39D0. */
void publishEntryRecordsAndSync(void) {
    publishEntryRecords();
    func_002E39D0();
}

void entryTeardown(void);
s32 effectPoolResetCounters();

/* Resets the effect pool counters, then tears the entry down. */
void entryDrainThenTeardown(void) {
    effectPoolResetCounters();
    entryTeardown();
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AAD680);

s32 publishMaskSet();

/* Calls publishMaskSet. */
void entryStopWait(void) {
    publishMaskSet();
}

void battleSlotsAndVoiceClear(void);
s32 sceneEntryStopCurrent();
s32 entryResetSeVoiceSlots();

/* Clears the battle slots and the voice, resets the voice slots and stops the current scene entry. */
void entryTeardown(void) {
    battleSlotsAndVoiceClear();
    entryResetSeVoiceSlots();
    sceneEntryStopCurrent();
}

s32 entryPrepareStart();

/* Starts the entry with the text. sideMode is 2 for a player actor, 1 for an enemy actor and 0 without an actor. */
void battleEntryStartWithMode(const char *text, BattleActor *actor, s32 actionFlags) {
    s32 sideMode;

    sideMode = 0;
    if (actor != 0) {
        sideMode = 2;
        if (roboCurrentIsPlayer(actor) == 0) {
            sideMode = 1;
        }
    }
    entryPrepareStart(text, actionFlags, sideMode);
}

/* Starts the entry with the text and no actor. */
void battleEntryStartDefault(const char *text) {
    battleEntryStartWithMode(text, 0, 0);
}

s32 entrySyncStep(s32);

/* For an enemy actor, passes its owner's battle unit handle (0 without an owner) to entrySyncStep. */
void notifyOwnerHandle(EntryActor *actor) {
    s32 ownerHandle;
    EntryOwner *owner;

    if (roboCurrentIsEnemy((BattleActor *) actor) == 0) {
        return;
    }
    owner = actor->owner;
    ownerHandle = 0;
    if (owner != 0) {
        ownerHandle = owner->battleUnitHandle;
    }
    entrySyncStep(ownerHandle);
}

s32 recordQueueSetup();
s32 recordSubmitQueued(s32, s32, s32);

/* Sets up the record queue and submits the queued amount and value. */
void battleUnitSubmitQueuedValue(s32 unused, s32 queuedAmount, s32 queuedValue) {
    recordQueueSetup();
    recordSubmitQueued(queuedAmount, queuedValue, 0);
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AAD7F8);

s32 ownerModeRequest(s32, s32);

/* Asks the owner for mode 1 once per actor (the mode1Requested flag); returns the flag. */
s32 requestOwnerMode1(EntryActor *actor) {
    s32 requestDone;
    s32 ownerHandle;
    EntryOwner *owner;

    requestDone = actor->mode1Requested;
    if (requestDone == 0) {
        owner = actor->owner;
        ownerHandle = 0;
        if (owner != 0) {
            ownerHandle = owner->battleUnitHandle;
        }
        ownerModeRequest(ownerHandle, 1);
        requestDone = 1;
        actor->mode1Requested = 1;
    }
    return requestDone;
}

/* Asks the owner for mode 4 once per actor (the mode4Requested flag); returns the flag. */
s32 requestOwnerMode4(EntryActor *actor) {
    s32 requestDone;
    s32 ownerHandle;
    EntryOwner *owner;

    requestDone = actor->mode4Requested;
    if (requestDone == 0) {
        owner = actor->owner;
        ownerHandle = 0;
        if (owner != 0) {
            ownerHandle = owner->battleUnitHandle;
        }
        ownerModeRequest(ownerHandle, 4);
        requestDone = 1;
        actor->mode4Requested = 1;
    }
    return requestDone;
}

s32 recordSubmitRelease(s32);

/* Releases the owner's battle unit handle (0 without an owner). */
void actorOwnerHandleRelease(EntryActor *actor) {
    s32 ownerHandle;
    EntryOwner *owner;

    owner = actor->owner;
    ownerHandle = 0;
    if (owner != 0) {
        ownerHandle = owner->battleUnitHandle;
    }
    recordSubmitRelease(ownerHandle);
}

s32 func_002E69B8();

/* Runs func_002E69B8. */
void robotEntryUpdateStep(void) {
    func_002E69B8();
}

s32 func_002E4B00(s32);
s32 seVoiceStateReset();

/* Runs func_002E4B00 for entry slot sets 0 and 1, then clears the voice state. */
void battleSlotsAndVoiceClear(void) {
    func_002E4B00(0);
    func_002E4B00(1);
    seVoiceStateReset();
}

/* Publishes the record of one battle unit slot that holds a handle, as record 5. */
void publishEntryRecord(s32 battleUnitSlot) {
    extern unsigned char gBattleEntrySourceFile[];
    extern s32 func_002E4290();
    extern s32 func_002E4858();
    extern s32 func_00AB0180();
    s32 unitSnapshot[UNIT_SNAPSHOT_WORDS];
    BattleActor *battleUnitHandle;

    if (battleUnitSlot != -1) {
        battleUnitHandle = roboBattleUnitGet(battleUnitSlot, gBattleEntrySourceFile, 0x219);
        if (battleActorHasUnitHandle(battleUnitHandle) != 0) {
            func_00AB0180(&unitSnapshot[0], battleUnitHandle);
            func_002E4290(5, &unitSnapshot[0]);
            func_002E4858(5, 1);
        }
    }
}

void func_002E49D0();
void publishedCountSet();
s32 roboRemainingEnemiesGet();
s32 roboUnitTblIndexFind();

/* Publishes the records of the four battle unit slots that hold a handle, then the remaining enemy count. */
void publishEntryRecords(void) {
    extern unsigned char gBattleEntrySourceFile[];
    extern void func_002E4290();
    extern void func_002E4858();
    extern void func_00AB0180();
    s32 unitSnapshot[UNIT_SNAPSHOT_WORDS];
    s32 unitSlotCursor;
    s32 battleUnitSlot;
    BattleActor *battleUnitHandle;
    s32 unitActorSlot;
    s32 recordId;
    s32 publishedCount;

    unitSlotCursor = 0;
    do {
        battleUnitSlot = unitSlotCursor;
        unitSlotCursor += 1;
        battleUnitHandle = roboBattleUnitGet(battleUnitSlot, gBattleEntrySourceFile, 0x22C);
        if (battleActorHasUnitHandle(battleUnitHandle) != 0) {
            unitActorSlot = roboUnitTblIndexFind(battleUnitHandle);
            func_00AB0180(&unitSnapshot[0], battleUnitHandle);
            recordId = unitActorSlot + 1;
            func_002E4290(recordId, &unitSnapshot[0]);
            func_002E4858(recordId, 1);
        }
    } while (unitSlotCursor < 4);
    func_002E49D0(1);
    publishedCount = roboRemainingEnemiesGet();
    publishedCountSet(publishedCount);
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AADBA0);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AADC40);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AADDA0);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AADE80);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AADFC8);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AAE040);

s32 slotEntryClear();

void battleSourceRecordRelease(BattleSourceRecord *releasedRecord) {
    extern BattleSourceTable gBattleSourceTable;
    BattleSourceTable *activeSourceTable = &gBattleSourceTable;
    s32 activeIndex;
    BattleSourceRecord **activeSourceSlot;

    activeIndex = 0;
    if (activeSourceTable->activeRecordCount > 0) {
        activeSourceSlot = activeSourceTable->activeSourceRecords;
        do {
            if (*activeSourceSlot == releasedRecord) {
                slotEntryClear(activeIndex, 4);
                *activeSourceSlot = 0;
            }
            activeIndex += 1;
            activeSourceSlot += 1;
        } while (activeIndex < activeSourceTable->activeRecordCount);
    }
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AAE158);

/* Clears the source id list. */
void battleSourceIdListClear(void) {
    extern EntrySourceIdList gBattleSourceIdList;
    memset(&gBattleSourceIdList, 0, sizeof(EntrySourceIdList));
}

/* Appends the record's source id to the source id list and to the active source table. */
void appendEntryRecord(BattleSourceRecord *battleSourceRecord)
{
    extern BattleSourceTable gBattleSourceTable;
    extern EntrySourceIdList gBattleSourceIdList;
    BattleSourceTable *activeSourceTable = &gBattleSourceTable;
    EntrySourceIdList *sourceIdList = &gBattleSourceIdList;
    BattleSourceRecord *appendedRecord = battleSourceRecord;
    s32 *sourceIdCountPtr;
    s32 sourceId;
    s32 newSourceIdCount;
    s32 updatedActiveCount;

    sourceIdCountPtr = &sourceIdList->sourceIdCount;
    sourceId = appendedRecord->sourceId;
    newSourceIdCount = *sourceIdCountPtr + 1;
    sourceIdList->sourceIds[*sourceIdCountPtr] = sourceId;
    *sourceIdCountPtr = newSourceIdCount;
    activeSourceTable->activeSourceRecords[activeSourceTable->activeRecordCount] = appendedRecord;
    activeSourceTable->activeSourceIds[activeSourceTable->activeRecordCount] = appendedRecord->sourceId;
    updatedActiveCount = activeSourceTable->activeRecordCount + 1;
    activeSourceTable->activeRecordCount = updatedActiveCount;
}

s32 recordListFlush(s32 *, s32);

/* Flushes the source id list when it holds entries. */
void flushRecordList(void) {
    extern EntrySourceIdList gBattleSourceIdList;

    if (gBattleSourceIdList.sourceIdCount > 0) {
        recordListFlush(gBattleSourceIdList.sourceIds, gBattleSourceIdList.sourceIdCount);
    }
}

s32 slotRecord2CountDiff();

/* 1 while slotRecord2CountDiff is positive. */
s32 entryQueueHasItems(void) {
    return slotRecord2CountDiff() > 0;
}

extern s32 gEntryQueueDefaultBlock;
s32 scratchpadSendCmd23Mode1(s32 *);

/* Flushes the default entry queue block. */
void entryQueueFlushDefault(void) {
    scratchpadSendCmd23Mode1(&gEntryQueueDefaultBlock);
}

extern s32 gEntryQueuePrimaryBlock;
extern s32 gEntryQueueAlternateBlock;
s32 scratchpadSendCmd23Mode0(s32 *);

/* Flushes the alternate block when alternate is nonzero, else the primary block. */
void entryQueueFlushSelected(s32 alternate) {
    if (alternate != 0) {
        scratchpadSendCmd23Mode0(&gEntryQueueAlternateBlock);
        return;
    }
    scratchpadSendCmd23Mode0(&gEntryQueuePrimaryBlock);
}

/* An empty hook. */
void entryHookNoop(void) {

}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AAE318);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AAE5A0);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AAE6C0);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AAE9B8);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AAEA78);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AAEC80);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AAEDA8);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AAEEE8);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AAF0B0);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AAF200);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AAF368);

void publishEntryRecord(s32 unitIndex);
s32 func_002E4A08(s32);
s32 func_00AAE040(s32);
s32 battleUnitSetStatValue(s32, s32, s32);

/* Sends the unit action (0x12 for action kind 0x1A, else 0x11), publishes the records and sets the stat value of the current source. */
void entryPublishCurrent(s32 battleUnitHandle) {
    extern s32 gBattleEntrySourceFile;
    extern BattleSourceTable gBattleSourceTable;
    extern s32 func_002E4858(s32, s32);
    extern s32 func_00AAB820(s32, s32, s32, s32 *, s32);
    BattleSourceTable *activeSourceTable = &gBattleSourceTable;
    s32 activeIndex;
    CombatCommand *actionStat;

    actionStat = battleSlotGet(activeSourceTable->currentActionKind);
    activeIndex = activeSourceTable->currentActiveIndex;
    if (activeSourceTable->currentActionKind == 0x1A) {
        func_00AAB820(0x12, battleUnitHandle, 0, &gBattleEntrySourceFile, 0x5BC);
    } else {
        func_00AAB820(0x11, battleUnitHandle, 0, &gBattleEntrySourceFile, 0x5BE);
    }
    if (actionStat->flags & ITEM_TARGETS_PARTY) {
        func_002E4858(5, 0);
    }
    publishEntryRecords();
    publishEntryRecord(activeIndex);
    battleUnitSetStatValue(battleUnitHandle, activeSourceTable->currentActionKind, activeSourceTable->currentActiveIndex);
    func_00AAE040(activeIndex);
    func_002E4A08(1);
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AAF690);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AAF918);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AAFB60);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AAFCC8);

s32 mainClearPackStateB();

/* Starts the default voice 4, clears pack state B and resets the action slot. */
void battleResetToSlot(s32 actionSlot) {
    extern s32 func_00AAFCC8(s32);
    seStartDefaultVoice(4);
    mainClearPackStateB();
    func_00AAFCC8(actionSlot);
}

extern s32 gActorEntryStarted;
s32 mainActorPrepare();

/* Starts the actor's entry: prepares it, sends its unit to the entry action and resets slot 1. */
void startActorEntry(EntryActor *actor) {
    extern unsigned char gBattleEntrySourceFile[];
    extern s32 func_00AAB820(s32, void *, void *, void *, s32);
    extern s32 func_00AAFCC8(s32);
    void *actorUnitSlot;
    gActorEntryStarted = 1;
    mainActorPrepare();
    actorUnitSlot = roboBattleUnitGet(actor->entryId, gBattleEntrySourceFile, 0x6B8);
    func_00AAB820(1, actor, actorUnitSlot, gBattleEntrySourceFile, 0x6B8);
    func_00AAFCC8(1);
}

/* 1 when the slot entry targets through commandArgA. */
s32 entryRecordIsMarked(s32 entryNumber) {
    return (battleSlotGet(entryNumber)->flags & BATTLE_SLOT_TARGETS_ARG_A) != 0;
}

/* Sets the action state of the actor and clears its state tag. */
void setActorState(EntryActor *actor, s32 actionState) {
    actor->stateTag = 0;
    actor->actionState = actionState;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AAFDF0);

extern char gSetEntryRecordAssertMessage[];

/* Fills text record textRecordIndex: its two texts, the third value, then the flagged value (usesFlagValue) or the fallback. */
void setBattleEntryRecord(BattleTextRecord *textRecords, s32 textRecordIndex, const char *firstText, const char *secondText, s32 thirdValue, s32 flaggedValue, s32 fallbackValue, s32 usesFlagValue) {
    extern char gBattleEntrySourceFile[];
    BattleTextRecord *textRecord;

    if (textRecordIndex >= BATTLE_TEXT_RECORD_COUNT) {
        assertFailed(gSetEntryRecordAssertMessage, gBattleEntrySourceFile, 0x6DE);
    }
    textRecord = &textRecords[textRecordIndex];
    textRecord->firstText = firstText;
    textRecord->secondText = secondText;
    if (usesFlagValue != 0) {
        textRecord->selectedValue = flaggedValue;
        textRecord->thirdValue = thirdValue;
        textRecord->usesFlagValue = 1;
        return;
    }
    textRecord->thirdValue = thirdValue;
    textRecord->usesFlagValue = 0;
    textRecord->selectedValue = fallbackValue;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AAFF88);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AAFFD0);

extern EntryTemplate gEntryTemplateTable[];
extern unsigned char gEntryTemplateAssertMessage[];

/* Fills text record textRecordIndex from entry template templateIndex, its two texts through stringTableEntryGet. */
void setEntryRecordFromTemplate(BattleTextRecord *textRecords, s32 textRecordIndex, u32 templateIndex, s32 usesFlagValue) {
    extern unsigned char gBattleEntrySourceFile[];
    const char *firstText;
    EntryTemplate *templateEntry;
    const char *secondText;

    if (templateIndex >= ENTRY_TEMPLATE_COUNT) {
        assertFailed(gEntryTemplateAssertMessage, gBattleEntrySourceFile, 0x711);
    }
    templateEntry = &gEntryTemplateTable[templateIndex];
    firstText = stringTableEntryGet(templateEntry->firstTextIndex);
    secondText = stringTableEntryGet(templateEntry->secondTextIndex);
    setBattleEntryRecord(textRecords, textRecordIndex, firstText, secondText, 0, templateEntry->flaggedValue, 0, usesFlagValue);
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AB0180);

s32 mainSetPlaybackMode();
s32 stateApplyEnableLevel();
s32 roboParamSumMatching();

/* Sets the owner mode of the actor's owner. Mode 0 plays playback mode 3 when roboParamSumMatching is set, else 2; other modes play 0. */
void actorSetOwnerMode(EntryActor *actor, s32 ownerMode) {
    s32 ownerHandle;
    EntryOwner *owner;

    owner = actor->owner;
    ownerHandle = 0;
    if (owner != 0) {
        ownerHandle = owner->battleUnitHandle;
    }
    stateApplyEnableLevel(ownerHandle, ownerMode);
    if (ownerMode == 0) {
        if (roboParamSumMatching(0xB, 2, 0) != 0) {
            mainSetPlaybackMode(3);
            return;
        }
        mainSetPlaybackMode(2);
        return;
    }
    mainSetPlaybackMode(0);
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_menu", func_00AB0350);
