#include "common.h"
#include "main/tu176.h"
#include "main/tu185.h"
#include "main/tu175.h"
#include "main/tu182.h"
#include "main/xgl_cd_clock.h"

typedef signed char s8;
typedef unsigned char u8;
typedef short s16;
typedef int s32;

typedef struct SteppedValue {
    s16 steppedLevel;
    s16 steppedGoal;
} SteppedValue;

typedef struct SceneRecord {
    u8 pad_00[0x20];
    s32 recordStatusBits;
    u8 pad_24[0x14];
    s32 clearedOnActivate;
} SceneRecord;

#define SCENE_RECORD_ACTIVE 0x8

typedef struct SaveLoadMenu {
    SceneRecord *activeRecord;
    u8 pad_04[0x880 - 0x4];
    PagedTable rosterTable;             /* 0x880 */
    u8 pad_8bc[0xA08 - 0x8BC];
    u8 requestedMode;
    u8 swapTargets;
    SteppedValue primaryStep;
    SteppedValue secondaryStep;
    u8 pad_0A12[0xDA0 - 0xA12];
    s32 selectedRosterId;               /* 0xDA0 */
    u8 pad_da4[0x10CE - 0xDA4];
    u16 voiceControlBits;               /* 0x10CE */
    u8 pad_10d0[0x10D6 - 0x10D0];
    s8 pendingMode;
    u8 activeMode;
} SaveLoadMenu;

/* gSaveLoadMenuStorage is gSaveLoadMenu (pointer to the 0x10E0-byte menu block, allocated by seEngineAllocate). */
extern SaveLoadMenu *gSaveLoadMenuStorage;
void setSteppedTarget(SteppedValue *stepped, s16 target);

void sceneSetSwapTargets(s32 shouldSwap) {
    SaveLoadMenu *menu = gSaveLoadMenuStorage;
    s16 oldGoal;
    u16 swapGoal;
    s32 swap;

    swap = shouldSwap > 0;
    if (menu->swapTargets != swap) {
        oldGoal = menu->primaryStep.steppedGoal;
        swapGoal = menu->secondaryStep.steppedGoal;
        menu->swapTargets = swap;
        menu->secondaryStep.steppedGoal = oldGoal;
        menu->primaryStep.steppedGoal = swapGoal;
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

void sceneSetActiveRecord(SceneRecord *recordToActivate) {
    SceneRecord *previousRecord;
    s32 previousStatusBits;
    s32 activeStatusBits;

    previousRecord = gSaveLoadMenuStorage->activeRecord;
    if (previousRecord != 0) {
        previousStatusBits = previousRecord->recordStatusBits & ~SCENE_RECORD_ACTIVE;
        previousRecord->recordStatusBits = previousStatusBits;
    }
    gSaveLoadMenuStorage->activeRecord = recordToActivate;
    if (recordToActivate != 0) {
        recordToActivate->clearedOnActivate = 0;
        activeStatusBits = recordToActivate->recordStatusBits | SCENE_RECORD_ACTIVE;
        recordToActivate->recordStatusBits = activeStatusBits;
    }
}

/* Mirrors setupFlags bits 0x8 and 0x10 into voiceControlBits bits 0x1 and 0x2, then forwards the request to
   mcStateSetupRequest. The menu pointer is read in each arm of the first test and kept for the second: the
   original loads the global once per arm and never again. */
void sceneMcStateSetupRequest(s32 setupFlags, const char *id) {
    SaveLoadMenu *menu;

    if (setupFlags & 8) {
        menu = gSaveLoadMenuStorage;
        menu->voiceControlBits |= 1;
    } else {
        menu = gSaveLoadMenuStorage;
        menu->voiceControlBits &= ~1;
    }
    if (setupFlags & 0x10) {
        menu->voiceControlBits |= 2;
    } else {
        menu->voiceControlBits &= ~2;
    }
    mcStateSetupRequest(setupFlags, id);
}

void sceneCommitMode(void) {
    gSaveLoadMenuStorage->pendingMode = 0;
    gSaveLoadMenuStorage->activeMode = gSaveLoadMenuStorage->requestedMode;

}

/* Moves the rosterTable cursor one entry per step until its roster id is not one of the ids 8..12 the cursor may not
   select, and stores that id in selectedRosterId. */
void sceneRosterCursorSkipReserved(s32 stepBackward) {
    s32 rosterId;

    rosterId = battleRosterEntryIdGet(gSaveLoadMenuStorage->rosterTable.cursor, 0);
    while (rosterId >= BATTLE_ROSTER0_CURSOR_ENTRY_ID_LIMIT && rosterId < BATTLE_ROSTER1_FIRST_ENTRY_ID) {
        if (stepBackward != 0) {
            pagedTableMoveCursor(&gSaveLoadMenuStorage->rosterTable, -1);
        } else {
            pagedTableMoveCursor(&gSaveLoadMenuStorage->rosterTable, 1);
        }
        rosterId = battleRosterEntryIdGet(gSaveLoadMenuStorage->rosterTable.cursor, 0);
    }
    gSaveLoadMenuStorage->selectedRosterId = rosterId;
}

/* Sets voiceControlBits 0x20 and marks (key flag 0x100) every rosterTable entry whose roster id is one of 8..12. */
void sceneLockRosterEntries(void) {
    s32 filledEntryCount = gSaveLoadMenuStorage->rosterTable.filledEntryCount;
    s32 i;
    s32 id;

    gSaveLoadMenuStorage->voiceControlBits |= 0x20;
    for (i = 0; i < filledEntryCount; i++) {
        id = battleRosterEntryIdGet(i, 0);
        if (id >= BATTLE_ROSTER0_CURSOR_ENTRY_ID_LIMIT && id < BATTLE_ROSTER1_FIRST_ENTRY_ID) {
            PagedTable *table = &gSaveLoadMenuStorage->rosterTable;

            if (table->capacity != 0) {
                table->entryKeys[i].flags |= 0x100;
            }
        }
    }
}

/* Clears voiceControlBits 0x20 and key flag 0x100 of every rosterTable entry. */
void sceneUnlockRosterEntries(void) {
    s32 filledEntryCount = gSaveLoadMenuStorage->rosterTable.filledEntryCount;
    s32 i;

    gSaveLoadMenuStorage->voiceControlBits &= ~0x20;
    for (i = 0; i < filledEntryCount; i++) {
        PagedTable *table = &gSaveLoadMenuStorage->rosterTable;
        /* the original keeps the mask -0x101 in a register (and, not andi): plain "flags &= ~0x100" compiles to
           andi 0xFEFF */
        s32 disabledMask = ~0x100;

        if (table->capacity != 0) {
            table->entryKeys[i].flags &= disabledMask;
        }
    }
}

void bufferCursorClear(void);
void xcClearPayloadSections(void);

void sceneReset(void) {
    gSaveLoadMenuStorage = 0;
    bufferCursorClear();
    xcClearPayloadSections();
    xglMcOptionsReset();
}

s32 fontQueueColorState(s32 value);
s32 fontQueueSprite(s32 left, s32 top, s32 right, s32 bottom);
void xglFontSetAlphaScale(s32 scale);
s32 func_0021A7E0(s32 x, s32 y, s32 secondTextId, s32 firstTextId);
void xglFontResetState(void);

void sceneShowMessagePair(s32 firstTextId, s32 secondTextId) {
    xglFontSetAlphaScale(0x80);
    xglFontResetState();
    fontQueueColorState(0x40000000);
    fontQueueSprite(0x6FF8, 0x71F8, 0x8FF8, 0x8DF8);
    func_0021A7E0(0x100, 0xA0, secondTextId, firstTextId);
}

s32 messageTextGet(s32 messageId);

void sceneShowMsgPair139(void) {
    s32 firstTextId;
    s32 secondTextId;

    firstTextId = messageTextGet(0x139);
    secondTextId = messageTextGet(0x5A);
    sceneShowMessagePair(firstTextId, secondTextId);
}

void sceneShowMsgPair1D1(void) {
    s32 firstTextId;
    s32 secondTextId;

    firstTextId = messageTextGet(0x1D1);
    secondTextId = messageTextGet(0x5A);
    sceneShowMessagePair(firstTextId, secondTextId);
}

void sceneShowMsgPairD7(void) {
    s32 firstTextId;
    s32 secondTextId;

    firstTextId = messageTextGet(0xD7);
    secondTextId = messageTextGet(0x5A);
    sceneShowMessagePair(firstTextId, secondTextId);
}

void sceneShowMsgPairE5(void) {
    s32 firstTextId;
    s32 secondTextId;

    firstTextId = messageTextGet(0xE5);
    secondTextId = messageTextGet(0xE4);
    sceneShowMessagePair(firstTextId, secondTextId);
}

void sceneShowMsgPairE7(void) {
    s32 firstTextId;
    s32 secondTextId;

    firstTextId = messageTextGet(0xE7);
    secondTextId = messageTextGet(0xE4);
    sceneShowMessagePair(firstTextId, secondTextId);
}

void sceneShowMsgPairE8(void) {
    s32 firstTextId;
    s32 secondTextId;

    firstTextId = messageTextGet(0xE8);
    secondTextId = messageTextGet(0xE9);
    sceneShowMessagePair(firstTextId, secondTextId);
}

void sceneShowMsgPair166(void) {
    s32 firstTextId;
    s32 secondTextId;

    firstTextId = messageTextGet(0x166);
    secondTextId = messageTextGet(0xE4);
    sceneShowMessagePair(firstTextId, secondTextId);
}

void sceneShowMsgPair167(void) {
    s32 firstTextId;
    s32 secondTextId;

    firstTextId = messageTextGet(0x167);
    secondTextId = messageTextGet(0xE4);
    sceneShowMessagePair(firstTextId, secondTextId);
}
