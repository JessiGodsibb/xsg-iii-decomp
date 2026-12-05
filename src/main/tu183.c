#include "common.h"
#include "main/battle_stats.h"
#include "main/runtime.h"
#include "main/sound_driver.h"
#include "main/tu158.h"
#include "main/tu160.h"
#include "main/tu162.h"
#include "main/tu163.h"
#include "main/tu166.h"
#include "main/tu169.h"
#include "main/tu172.h"
#include "main/tu173.h"
#include "main/tu174.h"
#include "main/tu175.h"
#include "main/tu176.h"
#include "main/tu177.h"
#include "main/tu178.h"
#include "main/tu182.h"
#include "main/tu183.h"
#include "main/tu185.h"
#include "main/tu188.h"
#include "main/tu191.h"
#include "main/xgl_cd_clock.h"

s32 xglFRandSeed(f32);
void *memPoolAlloc(s32 size);
s32 bufferPointersRewind();
s32 completionBlockClear();
s32 xglClockReadBcd();
s32 xglPadSetRepeat(s32, s32, s32, s32);
s32 clearStatusBits(s32, s32);
s32 setStatusBits(s32, s32);
s32 func_002D3D38();
s32 releaseStateBuffers();
s32 soundFlagAIsSet();
s32 frameStateUpdate();
s32 seIsEnabled();
s32 seFrameUpdate();
s32 seSystemShutdown();
s32 seIsInitialized();
void seSettingsHookUpdate();

/* The list kind of each entry of page 5's list: five entries for roster 0, then five for roster 1. */
extern s8 D_003E6E80[];

/* Seeds the random generator from the clock and, when roster 0 has entries, allocates and clears the 0x10E0-byte
 * save/load menu block. Returns 1 on success, 0 when roster 0 is empty. seStartEngine passes its start options,
 * which are not read. */
s32 seEngineAllocate(s32 startOptions) {
    u8 clockBcd[0x10];
    SaveLoadMenu *saveLoadMenu;
    s32 soundTableRecords;
    s32 initSucceeded;

    xglClockReadBcd(&clockBcd[0]);
    xglFRandSeed(clockBcd[1]);
    soundTableRecords = battleRosterEntryIdCountGet(0);
    initSucceeded = soundTableRecords;
    if (initSucceeded != 0) {
        completionBlockClear();
        pagedTablePoolInit();
        xglPadSetRepeat(0, 0xF000, 0x12C, 3);
        saveLoadMenu = memPoolAlloc(sizeof(SaveLoadMenu));
        gSaveLoadMenuStorage = saveLoadMenu;
        memset(saveLoadMenu, 0, sizeof(SaveLoadMenu));
        bufferPointersRewind();
        initSucceeded = 1;
    }
    return initSucceeded;
}

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_00226190);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_00226958);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_002269F8);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_00226F18);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_00227450);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_002277E0);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_00227A38);

/* Fills the equip page's detail list for the selected roster entry; the slots of roster 1 follow the five of
   roster 0. */
void func_00227B60(void) {
    SaveLoadMenu *menu = gSaveLoadMenuStorage;
    PagedTable *detailTable = &menu->pages[SAVE_LOAD_PAGE_EQUIP].detailTable;
    SaveLoadPage *page = &menu->pages[SAVE_LOAD_PAGE_EQUIP];
    s32 roster = page->roster;
    s32 cursor = page->table.cursor;
    s32 slot;

    slot = cursor + 5;
    if (roster == 0) {
        slot = cursor;
    }
    equipMenuTableFill(detailTable, battleRosterEntryIdGet(menu->rosterTable[roster].cursor, roster),
                       gSaveLoadMenuStorage->collectedIds, slot);
}

/* Formats message 0xF3 with the text of message audioTrack + 0x7B into sheetText and shows it as the sheet. */
void movieStartPlayback(char *sheetText, s32 audioTrack) {
    const char *formatText;
    const char *trackText;

    formatText = messageTextGet(0xF3);
    trackText = messageTextGet(audioTrack + 0x7B);
    sprintf(sheetText, formatText, trackText);
    sheetSetIndex(0);
    sheetSetIndex(sheetText);
}

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_00227C40);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_00227E60);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_00228058);

/* Opens the equip page on the item (category << 8) | item: the roster shown, the item's slot in the list and the
   item in the detail list. */
void func_00228110(u32 itemKey) {
    SaveLoadPage *page = &gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_EQUIP];
    PagedTable *detailTable;
    s32 itemId = itemKey & 0xFF;
    s32 slot;
    s32 entryCount;
    s32 i;

    /* the category stays in the parameter: a local for it copies the key to another register first */
    itemKey >>= 8;
    page->roster = gSaveLoadMenuStorage->swapTargets & 1;
    func_00227E60(0);
    sceneLockRosterEntries();
    page->tableMode = 0;
    func_00228E18(3);
    slot = itemEquipSlotGet(itemKey, itemId);
    if (slot >= 5) {
        pagedTableSeek(&page->table, (slot - 5) & 0xFFFF);
    } else {
        pagedTableSeek(&page->table, slot & 0xFFFF);
    }
    /* the index is cleared before the page step: "for (i = 0; ...)" clears it after setSteppedValue */
    i = 0;
    func_00228E18(4);
    setSteppedValue(&page->detailFade, 0x80, 0x80);
    entryCount = page->detailTable.filledEntryCount;
    detailTable = &page->detailTable;
    while (i < entryCount) {
        if (itemId == (s32) pagedTableGetEntryAt(detailTable, i)) {
            pagedTableSeek(detailTable, i & 0xFFFF);
            break;
        }
        i++;
    }
    pagedTableUpdatePending(detailTable);
    tiSheetCopyFields(&page->sheet, detailTable);
    gSaveLoadMenuStorage->pendingMode = 0;
}

void statusReadSync(u8 *statusOut, s32 statusIndex) {
    s8 statusByte;

    statusByte = equipPairSlotOpen(statusIndex);
    *statusOut = statusByte;
    /* the low-byte mask is what the original tests (andi 0xFF on the s8 it stored) */
    if (statusByte & 0xFF) {
        clearStatusBits(0x1F, 0);
        return;
    }
    setStatusBits(0x1F, 0);
}

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_002282A0);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_002282C8);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_00228E18);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_00229828);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_0022A490);

/* 1 when page 5's selection can be confirmed: list kind 5, or list kind 0 with the detail cursor at 2 or more on
   roster 0; never while choice is set. */
s32 func_0022A810(void) {
    SaveLoadPage *page = &gSaveLoadMenuStorage->pages[5];
    s32 kindIndex = page->selectedEntry;
    s32 listKind;
    s32 canConfirm;

    if (page->roster) {
        kindIndex += 5;
    }
    listKind = D_003E6E80[kindIndex];
    canConfirm = 0;
    if (page->choice == 0) {
        if (listKind == 5 || (listKind == 0 && page->detailTable.cursor >= 2 && !page->roster)) {
            canConfirm = 1;
        }
    }
    return canConfirm;
}

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_0022A888);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_0022A928);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_0022AE58);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_0022B3A0);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_0022B768);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_0022C130);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_0022C438);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_0022C878);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_0022C938);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_0022CBC0);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_0022D1C8);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_0022D540);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_0022D970);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_0022DAF8);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_0022DF20);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_0022E320);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_0022E5D8);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_0022E740);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_0022EF20);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_0022F498);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_0022F910);

void seVoiceDrawAlpha(s32 rawAlpha) {
    s32 fontAlpha;
    SaveLoadPage *voice;

    fontAlpha = rawAlpha & 0xFF;
    voice = &gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_VOICE];
    xglFontSetAlphaScale(((fontAlpha * (0x80 - voice->alpha.level)) >> 7) & 0xFF);
    optionListDraw(0x30, 0x30, &voice->table, 0);
    xglFontSetAlphaScale(fontAlpha);
}

void seVoiceRestart(s32 status, s32 statusBits) {
    func_002D3D38();
    gSaveLoadMenuStorage->voiceControlBits |= SAVE_LOAD_CONTROL_MAIN_KEYS;
    if (soundFlagAIsSet() == 0) {
        return;
    }
    gSaveLoadMenuStorage->voiceControlBits &= ~SAVE_LOAD_CONTROL_NO_EXIT;
    releaseStateBuffers();
    if (getStatusHeader()->pressed & 0x10) {
        gSaveLoadMenuStorage->startPending = 1;
        seVoiceStartDefault(7);
        return;
    }
    func_00226F18(0);
}

void seFontApplyAlpha(s32 rawAlpha) {
    xglFontSetAlphaScale(rawAlpha & 0xFF);
    frameStateUpdate();
    fontQueueSpriteBlack();
}

void seVoiceRefreshState(s32 status, s32 statusBits)
{
  s32 voiceControlBitsRefreshed;
  seFrameUpdate();
  if (seIsEnabled() != 0)
  {
    voiceControlBitsRefreshed = gSaveLoadMenuStorage->voiceControlBits | SAVE_LOAD_CONTROL_MAIN_KEYS;
  }
  else
  {
    voiceControlBitsRefreshed = gSaveLoadMenuStorage->voiceControlBits & ~SAVE_LOAD_CONTROL_MAIN_KEYS;
  }
  gSaveLoadMenuStorage->voiceControlBits = voiceControlBitsRefreshed;
  if (!(seIsInitialized() != 0))
  {
    return;
  }
  gSaveLoadMenuStorage->voiceControlBits &= ~SAVE_LOAD_CONTROL_NO_EXIT;
  seSystemShutdown();
  if (getStatusHeader()->pressed & 0x10)
  {
    seVoiceStartDefault(7);
    gSaveLoadMenuStorage->startPending = 1;
    return;
  }
  func_00226F18(0);
}

void seFontApplyFullAlpha(s32 rawAlpha) {
    s32 fontAlpha;

    fontAlpha = rawAlpha & 0xFF;
    xglFontSetAlphaScale(fontAlpha);
    if (fontAlpha != 0x80) {
        return;
    }
    seSettingsHookUpdate();
    fontQueueSpriteBlack();
}

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_0022FE10);

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_00230218);

s32 seStartEngine(s32 requested)
{
  s32 sequenceResult;
  s32 startOptions;
  s32 isStarted;
  gSeStartInProgress = 0;
  startOptions = requested;
  if (startOptions & 0x10)
  {
    startOptions = startOptions | 1;
    startOptions = startOptions & (~0x10);
  }
  if ((startOptions & 1) && (battleRosterEntryIdCountGet(1) == 0))
  {
    startOptions &= ~1;
  }
  isStarted = seEngineAllocate(startOptions);
  if (isStarted != 0)
  {
    shardFieldInit(&gSaveLoadMenuStorage->voiceStartBlock);
    seVoiceStartDefault(0xB);
    func_00226190(startOptions);
    sequenceResult = func_00230348(startOptions);
    func_00226958();
    isStarted = sequenceResult;
  }
  return isStarted;
}

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_00230348);
