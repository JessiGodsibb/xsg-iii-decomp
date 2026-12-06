#include "common.h"
#include "main/tu174.h"
#include "main/tu176.h"
#include "main/tu177.h"
#include "main/tu185.h"
#include "main/sound_driver.h"
#include "main/tu160.h"
#include "main/tu162.h"
#include "main/tu169.h"
#include "main/tu163.h"
#include "main/tu158.h"
#include "main/runtime.h"

/* Voice record at SaveLoadMenu +0x720 (alpha at +0xAC). */
typedef struct SeVoice {
    PagedTable table;       /* 0x00: the option list */
    u8 unmodeled_3C[0xAC - 0x3C];
    s16 alpha;
} SeVoice;

/* Save/load menu block at gSaveLoadMenuStorage (gSaveLoadMenu, 0x10E0 bytes) and the parts this file touches. */
typedef struct SaveLoadMenu {
    u8 unk0000[0x720];
    SeVoice voice;          /* 0x720 */
    u8 unmodeled_7D0[0xA20 - 0x7D0];
    DecodeBlock voiceStartBlock;         /* 0xA20: the block shardFieldInit resets */
    u8 unmodeled_D60[0x10CE - 0xD60];
    u16 voiceControlBits;        /* 0x10CE: bit 0x2 set, bit 0x4 cleared on start */
    u8 unk10D0[0xA];
    s8 startPending;        /* 0x10DA */
} SaveLoadMenu;

extern SaveLoadMenu *gSaveLoadMenuStorage;

s32 xglFRandSeed(f32);
void *memPoolAlloc(s32 size);
s32 bufferPointersRewind();
s32 completionBlockClear();
s32 xglClockReadBcd();
s32 xglPadSetRepeat(s32, s32, s32, s32);
void *func_00226F18(s32 mode);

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
        saveLoadMenu = memPoolAlloc(0x10E0);
        gSaveLoadMenuStorage = saveLoadMenu;
        memset(saveLoadMenu, 0, 0x10E0);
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

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_00227B60);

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

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_00228110);

s32 clearStatusBits(s32, s32);
s32 setStatusBits(s32, s32);

void statusReadSync(s8 *statusOut, s32 statusIndex) {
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

INCLUDE_ASM("asm/main/nonmatchings/tu183", func_0022A810);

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
    SeVoice *voice;

    fontAlpha = rawAlpha & 0xFF;
    voice = &gSaveLoadMenuStorage->voice;
    xglFontSetAlphaScale(((fontAlpha * (0x80 - voice->alpha)) >> 7) & 0xFF);
    optionListDraw(0x30, 0x30, &voice->table, 0);
    xglFontSetAlphaScale(fontAlpha);
}

s32 func_002D3D38();
s32 releaseStateBuffers();
s32 soundFlagAIsSet();

void seVoiceRestart(void) {
    func_002D3D38();
    gSaveLoadMenuStorage->voiceControlBits |= 2;
    if (soundFlagAIsSet() == 0) {
        return;
    }
    gSaveLoadMenuStorage->voiceControlBits &= 0xFFFB;
    releaseStateBuffers();
    if (getStatusHeader()->pressed & 0x10) {
        gSaveLoadMenuStorage->startPending = 1;
        seVoiceStartDefault(7);
        return;
    }
    func_00226F18(0);
}

s32 frameStateUpdate();

void seFontApplyAlpha(s32 rawAlpha) {
    xglFontSetAlphaScale(rawAlpha & 0xFF);
    frameStateUpdate();
    fontQueueSpriteBlack();
}

s32 seIsEnabled();
s32 seFrameUpdate();
s32 seSystemShutdown();
s32 seIsInitialized();

void seVoiceRefreshState(void)
{
  s32 voiceControlBitsRefreshed;
  seFrameUpdate();
  if (seIsEnabled() != 0)
  {
    voiceControlBitsRefreshed = gSaveLoadMenuStorage->voiceControlBits | 2;
  }
  else
  {
    voiceControlBitsRefreshed = gSaveLoadMenuStorage->voiceControlBits & 0xFFFD;
  }
  gSaveLoadMenuStorage->voiceControlBits = voiceControlBitsRefreshed;
  if (!(seIsInitialized() != 0))
  {
    return;
  }
  gSaveLoadMenuStorage->voiceControlBits &= 0xFFFB;
  seSystemShutdown();
  if (getStatusHeader()->pressed & 0x10)
  {
    seVoiceStartDefault(7);
    gSaveLoadMenuStorage->startPending = 1;
    return;
  }
  func_00226F18(0);
}

void seSettingsHookUpdate();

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

extern s8 gSeStartInProgress;
s32 func_00226190(s32);
s32 func_00226958();
s32 func_00230348(s32);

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
