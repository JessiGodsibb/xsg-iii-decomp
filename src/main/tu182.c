#include "common.h"
#include "main/tu169.h"
#include "main/tu176.h"
#include "main/tu185.h"
#include "main/tu175.h"
#include "main/tu182.h"
#include "main/tu183.h"
#include "main/xgl_cd_clock.h"
#include "main/tu158.h"
#include "main/tu160.h"
#include "main/tu162.h"
#include "main/tu188.h"

/* PagedTable.flags bit of the table that takes the pad. */
#define SCENE_RECORD_ACTIVE 0x8

void bufferCursorClear(void);
void xcClearPayloadSections(void);

void sceneSetSwapTargets(s32 shouldSwap) {
    SaveLoadMenu *menu = gSaveLoadMenuStorage;
    s16 primaryTarget;
    u16 secondaryTarget;
    s32 swap;

    swap = shouldSwap > 0;
    if (menu->swapTargets != swap) {
        primaryTarget = menu->primaryStep.targetLevel;
        secondaryTarget = menu->secondaryStep.targetLevel;
        menu->swapTargets = swap;
        menu->secondaryStep.targetLevel = primaryTarget;
        menu->primaryStep.targetLevel = secondaryTarget;
    }
}

void sceneSetStepTargets(s32 activeStepTarget) {

    if (gSaveLoadMenuStorage->swapTargets != 0) {
        setSteppedTarget(&gSaveLoadMenuStorage->primaryStep, 0);
        setSteppedTarget(&gSaveLoadMenuStorage->secondaryStep, activeStepTarget);
        return;
    }
    setSteppedTarget(&gSaveLoadMenuStorage->primaryStep, activeStepTarget);
    setSteppedTarget(&gSaveLoadMenuStorage->secondaryStep, 0);
}

void sceneSetActiveRecord(PagedTable *recordToActivate) {
    PagedTable *previousRecord;
    s32 previousStatusBits;
    s32 activeStatusBits;

    previousRecord = gSaveLoadMenuStorage->activeRecord;
    if (previousRecord != 0) {
        previousStatusBits = previousRecord->flags & ~SCENE_RECORD_ACTIVE;
        previousRecord->flags = previousStatusBits;
    }
    gSaveLoadMenuStorage->activeRecord = recordToActivate;
    if (recordToActivate != 0) {
        recordToActivate->wavePhase = 0;
        activeStatusBits = recordToActivate->flags | SCENE_RECORD_ACTIVE;
        recordToActivate->flags = activeStatusBits;
    }
}

/* Mirrors setupFlags bits 0x8 and 0x10 into voiceControlBits bits 0x1 and 0x2, then forwards the request to
   mcStateSetupRequest. The menu pointer is read in each arm of the first test and kept for the second: the
   original loads the global once per arm and never again. */
void sceneMcStateSetupRequest(s32 setupFlags, const char *buttonText) {
    SaveLoadMenu *menu;

    if (setupFlags & 8) {
        menu = gSaveLoadMenuStorage;
        menu->voiceControlBits |= SAVE_LOAD_CONTROL_ROSTER_KEYS;
    } else {
        menu = gSaveLoadMenuStorage;
        menu->voiceControlBits &= ~SAVE_LOAD_CONTROL_ROSTER_KEYS;
    }
    if (setupFlags & 0x10) {
        menu->voiceControlBits |= SAVE_LOAD_CONTROL_MAIN_KEYS;
    } else {
        menu->voiceControlBits &= ~SAVE_LOAD_CONTROL_MAIN_KEYS;
    }
    mcStateSetupRequest(setupFlags, buttonText);
}

void sceneCommitMode(void) {
    gSaveLoadMenuStorage->pendingMode = 0;
    gSaveLoadMenuStorage->activeMode = gSaveLoadMenuStorage->requestedMode;

}

/* Moves the cursor of rosterTable[0] one entry per step until its roster id is not one of the ids 8..12 the cursor may
   not select, and stores that id as the character of cameraActor. */
void sceneRosterCursorSkipReserved(s32 stepBackward) {
    s32 rosterId;

    rosterId = battleRosterEntryIdGet(gSaveLoadMenuStorage->rosterTable[0].cursor, 0);
    while (rosterId >= BATTLE_ROSTER0_CURSOR_ENTRY_ID_LIMIT && rosterId < BATTLE_ROSTER1_FIRST_ENTRY_ID) {
        if (stepBackward != 0) {
            pagedTableMoveCursor(&gSaveLoadMenuStorage->rosterTable[0], -1);
        } else {
            pagedTableMoveCursor(&gSaveLoadMenuStorage->rosterTable[0], 1);
        }
        rosterId = battleRosterEntryIdGet(gSaveLoadMenuStorage->rosterTable[0].cursor, 0);
    }
    gSaveLoadMenuStorage->cameraActor.character = rosterId;
}

/* Sets voiceControlBits 0x20 and marks (key flag disabled) every rosterTable entry whose roster id is one of 8..12. */
void sceneLockRosterEntries(void) {
    s32 filledEntryCount = gSaveLoadMenuStorage->rosterTable[0].filledEntryCount;
    s32 i;
    s32 id;

    gSaveLoadMenuStorage->voiceControlBits |= SAVE_LOAD_CONTROL_ROSTER_LOCKED;
    for (i = 0; i < filledEntryCount; i++) {
        id = battleRosterEntryIdGet(i, 0);
        if (id >= BATTLE_ROSTER0_CURSOR_ENTRY_ID_LIMIT && id < BATTLE_ROSTER1_FIRST_ENTRY_ID) {
            PagedTable *table = &gSaveLoadMenuStorage->rosterTable[0];

            if (table->capacity != 0) {
                table->entryKeys[i].flags |= PAGED_TABLE_KEY_DISABLED;
            }
        }
    }
}

/* Clears voiceControlBits 0x20 and the disabled key flag of every rosterTable entry. */
void sceneUnlockRosterEntries(void) {
    s32 filledEntryCount = gSaveLoadMenuStorage->rosterTable[0].filledEntryCount;
    s32 i;

    gSaveLoadMenuStorage->voiceControlBits &= ~SAVE_LOAD_CONTROL_ROSTER_LOCKED;
    for (i = 0; i < filledEntryCount; i++) {
        PagedTable *table = &gSaveLoadMenuStorage->rosterTable[0];
        /* the original keeps the mask -0x101 in a register (and, not andi): plain
           "flags &= ~PAGED_TABLE_KEY_DISABLED" compiles to andi 0xFEFF */
        s32 disabledMask = ~PAGED_TABLE_KEY_DISABLED;

        if (table->capacity != 0) {
            table->entryKeys[i].flags &= disabledMask;
        }
    }
}

void sceneReset(void) {
    gSaveLoadMenuStorage = 0;
    bufferCursorClear();
    xcClearPayloadSections();
    xglMcOptionsReset();
}

/* Shows bodyText under titleText in the centred window; the callers pass messageTextGet results. */
void sceneShowMessagePair(const char *bodyText, const char *titleText) {
    xglFontSetAlphaScale(0x80);
    xglFontResetState();
    fontQueueColorState(0x40000000);
    fontQueueSprite(0x6FF8, 0x71F8, 0x8FF8, 0x8DF8);
    centeredTextWindowDraw(0x100, 0xA0, titleText, bodyText);
}

void sceneShowMsgPair139(void) {
    const char *bodyText;
    const char *titleText;

    bodyText = messageTextGet(0x139);
    titleText = messageTextGet(0x5A);
    sceneShowMessagePair(bodyText, titleText);
}

void sceneShowMsgPair1D1(void) {
    const char *bodyText;
    const char *titleText;

    bodyText = messageTextGet(0x1D1);
    titleText = messageTextGet(0x5A);
    sceneShowMessagePair(bodyText, titleText);
}

void sceneShowMsgPairD7(void) {
    const char *bodyText;
    const char *titleText;

    bodyText = messageTextGet(0xD7);
    titleText = messageTextGet(0x5A);
    sceneShowMessagePair(bodyText, titleText);
}

void sceneShowMsgPairE5(void) {
    const char *bodyText;
    const char *titleText;

    bodyText = messageTextGet(0xE5);
    titleText = messageTextGet(0xE4);
    sceneShowMessagePair(bodyText, titleText);
}

void sceneShowMsgPairE7(void) {
    const char *bodyText;
    const char *titleText;

    bodyText = messageTextGet(0xE7);
    titleText = messageTextGet(0xE4);
    sceneShowMessagePair(bodyText, titleText);
}

void sceneShowMsgPairE8(void) {
    const char *bodyText;
    const char *titleText;

    bodyText = messageTextGet(0xE8);
    titleText = messageTextGet(0xE9);
    sceneShowMessagePair(bodyText, titleText);
}

void sceneShowMsgPair166(void) {
    const char *bodyText;
    const char *titleText;

    bodyText = messageTextGet(0x166);
    titleText = messageTextGet(0xE4);
    sceneShowMessagePair(bodyText, titleText);
}

void sceneShowMsgPair167(void) {
    const char *bodyText;
    const char *titleText;

    bodyText = messageTextGet(0x167);
    titleText = messageTextGet(0xE4);
    sceneShowMessagePair(bodyText, titleText);
}
