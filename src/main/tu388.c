#include "common.h"
#include "main/tu174.h"
#include "main/tu175.h"
typedef signed char s8;

typedef unsigned char u8;

typedef int s32;

#include "main/xc_decode.h"
#include "main/xgl_render.h"
#include "main/sound_driver.h"
#include "main/njString.h"
#include "main/tu162.h"
#include "main/tu054.h"
#include "main/tu282.h"
#include "main/tu178.h"

extern u8 *gRenderCallback;
extern s8 gVsyncsPerFrame;
s32 tuStateMachineRun();
void tuStateEnterReset(void);
void tuStateFrameEnd(void);
extern unsigned char eventViewerTestOpen[];

s32 runGuardedStepFallback(void) {
    s32 guardedStepResult;
    s32 savedFlag;

    savedFlag = gVsyncsPerFrame;
    gVsyncsPerFrame = 1;
    tuStateEnterReset();
    guardedStepResult = tuStateMachineRun();
    tuStateFrameEnd();
    if (guardedStepResult != 0) {
        guardedStepResult = 0;
        gRenderCallback = eventViewerTestOpen;
    }
    gVsyncsPerFrame = savedFlag;
    return guardedStepResult;
}

extern unsigned char stateKeyTableRoot[];
void xglCdWaitQueueDrain();
void xcBlockClear(void *block);

void tableSubmitRequest(void) {
    XcLoadCommand packet;

    xcBlockClear(&packet);
    packet.key = 0x0900000A;
    packet.buffer = stateKeyTableRoot;
    xcLoadFile(&packet);
    xglCdWaitQueueDrain(0, 0, 0);
}

s32 tableGetWord(u8 *table, s32 offset);
s32 func_002C7C50(u8 *table, s32 offset);

s32 stateSlotKeyLookup(s32 slotKey) {
    s32 slotKeyTableOffset;
    slotKeyTableOffset = tableGetWord(stateKeyTableRoot, 0x19);
    return func_002C7C50(&stateKeyTableRoot[slotKeyTableOffset], slotKey);
}

s32 groupKeyLookup(s32 groupId, s32 key) {
    s32 groupKeyTableOffset;
    groupKeyTableOffset = tableGetWord(stateKeyTableRoot, 1);
    return func_002C7C50(&stateKeyTableRoot[groupKeyTableOffset], key + (groupId * 8));
}

s32 groupKeySecondWordGet(s32 groupId) {
    s32 groupKeyTableOffset;
    groupKeyTableOffset = tableGetWord(stateKeyTableRoot, 1);
    return tableGetWord(&stateKeyTableRoot[groupKeyTableOffset], (groupId * 8) + 4);
}

s32 groupPairKeyValueGet(s32 groupId, s32 pairMember) {
    u8 *groupPairKeyTable;

    groupPairKeyTable = &stateKeyTableRoot[tableGetWord(stateKeyTableRoot, 3)];
    if (pairMember == 0) {
        return func_002C7C50(groupPairKeyTable, (groupId * 4) + 1);
    }
    if (pairMember == 1) {
        return func_002C7C50(groupPairKeyTable, (groupId * 4) + 3);
    }
    return 0;
}

s32 groupPairKeyAuxWordGet(s32 groupId) {
    s32 groupPairKeyTableOffset;
    groupPairKeyTableOffset = tableGetWord(stateKeyTableRoot, 3);
    return tableGetWord(&stateKeyTableRoot[groupPairKeyTableOffset], (groupId * 4) + 2);
}

void groupSlotKeyRecordFill(s32 *slotAttributes, s32 groupId, s32 slotNumber) {
    s32 slotKeyOffset;
    u8 *groupSlotKeyTable;

    groupSlotKeyTable = &stateKeyTableRoot[tableGetWord(stateKeyTableRoot, (groupId * 2) + 1)];
    slotKeyOffset = slotNumber * 8;
    slotAttributes[1] = func_002C7C50(groupSlotKeyTable, slotKeyOffset + 1);
    slotAttributes[2] = func_002C7C50(groupSlotKeyTable, slotKeyOffset + 2);
    slotAttributes[3] = tableGetWord(groupSlotKeyTable, slotKeyOffset + 3);
    slotAttributes[4] = tableGetWord(groupSlotKeyTable, slotKeyOffset + 4);
    slotAttributes[5] = tableGetWord(groupSlotKeyTable, slotKeyOffset + 5);
    slotAttributes[6] = tableGetWord(groupSlotKeyTable, slotKeyOffset + 6);
    slotAttributes[7] = tableGetWord(groupSlotKeyTable, slotKeyOffset + 7);
}

s32 memset();

typedef struct DecodeCounter {
    /* 0x00 */ s32 unk_00;
    /* 0x04 */ s32 decodedCount;
    /* 0x08 */ s32 decodedLastIndex;
    /* 0x0C */ s32 decodeStartIndex;
    /* 0x10 */ s32 decodeEndIndex;
    /* 0x14 */ s32 decodeLastIndex;
    /* 0x18 */ s32 decodedCountSaved;
    /* 0x1C */ s32 flag_a;
    /* 0x20 */ s32 flag_b;
    /* 0x24 */ s8 flag_c;
} DecodeCounter;

typedef struct DecodeSlot {
    u8 bytes[0x100];
} DecodeSlot;

typedef struct DecodeBlock {
    u8 unk_00[0x28];
    DecodeCounter counterB; /* 0x28 */
    DecodeCounter counterA; /* 0x50 */
    u8 unk_78[0xA80 - 0x78];
    DecodeSlot names[5]; /* 0xA80 */
    u8 rows[14][0x100];      /* 0xF80 */
    s32 peakRowWidth;        /* 0x1D80: widest row */
    s32 previousReady;       /* 0x1D84 */
    s32 slots[20];           /* 0x1D88 */
    u8 unk_1DD8[0x1DE0 - 0x1DD8];
    u8 statusA[0x100];
    u8 statusB[0x100];
    s32 stateA; /* 0x1FE0 */
    s32 stateB; /* 0x1FE4 */
    s32 unk_1FE8;
    s32 unk_1FEC;
    short seedFirst;  /* 0x1FF0 */
    short seedSecond; /* 0x1FF2 */
    u8 unk_1FF4;
    s8 groupByte; /* 0x1FF5 */
    s8 slotCount; /* 0x1FF6 */
    s8 ordinal;   /* 0x1FF7 */
    s8 unk_1FF8;
    s8 unk_1FF9;
    s8 ctlA; /* 0x1FFA */
    s8 ctlB; /* 0x1FFB */
} DecodeBlock;

extern unsigned char gDecodeBlock[];

#define DECODE_BLOCK ((DecodeBlock *) ((u8 *)&gDecodeBlock))

/*
 * Walks the 0x20-byte records of group groupId; each record starts with the "EVE" tag.
 * For every record it stores the running ordinal of the slots that hit into DECODE_BLOCK->slots.
 */
void decodeEveRecordSlots(s32 groupId) {
    DecodeBlock *block;
    u8 *record;
    u8 *cursor;
    s32 recordOffset;
    s32 recordIndex;
    s32 hitCount;
    s32 slotKeyBase;
    s32 secondHit;

    recordIndex = 0;
    hitCount = 0;
    recordOffset = tableGetWord(stateKeyTableRoot, groupId * 2 + 1);
    DECODE_BLOCK->slotCount = 0;
    record = &stateKeyTableRoot[recordOffset];
    DECODE_BLOCK->ordinal = 0;
    memset(DECODE_BLOCK->slots, -1, 0x50);
    if ((s8) record[0] == 0x45 && (s8) record[1] == 0x56 && (s8) record[2] == 0x45) {
        cursor = record;
        for (;;) {
            slotKeyBase = recordIndex * 8;
            recordIndex++;
            if (func_002C7C50(record, slotKeyBase + 1)) {
                DECODE_BLOCK->slots[hitCount] = DECODE_BLOCK->ordinal;
                hitCount++;
                DECODE_BLOCK->slotCount++;
            }
            block = DECODE_BLOCK;
            secondHit = func_002C7C50(record, slotKeyBase + 2);
            if (secondHit) {
                block->ordinal++;
            }
            cursor += 0x20;
            if (!((s8) cursor[0] == 0x45 && (s8) cursor[1] == 0x56 && (s8) cursor[2] == 0x45)) {
                break;
            }
        }
    }
    DECODE_BLOCK->slots[hitCount] = DECODE_BLOCK->ordinal;
}

/* Shared block at D_005FA500; only the offsets read or written by the routines below are named. */
typedef struct TuState {
    s32 jpegSource;          /* 0x00 */
    s32 jpegDestination;         /* 0x04 */
    s32 initValue08;          /* 0x08 */
    s32 slotKeyThreeLookup;             /* 0x0C */
    s32 initValue10;          /* 0x10 */
    s32 slotKeyTwoLookup;             /* 0x14 */
    s32 initValue18;          /* 0x18 */
    s32 slotKeyOneLookup;             /* 0x1C */
    s32 initValue20;          /* 0x20 */
    s32 slotKeyFourLookup;             /* 0x24 */
    s32 initValue28;          /* 0x28 */
    s32 initValue2C;          /* 0x2C */
    s32 initValue30;          /* 0x30 */
    s32 slotKeyElevenLookup;             /* 0x34 */
    s32 initValue38;          /* 0x38 */
    s32 slotKeyThirteenLookup;             /* 0x3C */
    s32 initValue40;          /* 0x40 */
    s32 initValue44;          /* 0x44 */
    s32 initValue48;          /* 0x48 */
    s32 slotKeyFourteenLookup;             /* 0x4C */
    s32 initValue50;          /* 0x50 */
    s32 slotKeyFifteenLookup;             /* 0x54 */
    s32 initValue58;          /* 0x58 */
    s32 slotKeySixteenLookup;             /* 0x5C */
    s32 initValue60;          /* 0x60 */
    s32 initValue64;          /* 0x64 */
    s32 initValue68;          /* 0x68 */
    s32 slotKeyTwentySixLookup;             /* 0x6C */
    s32 initValue70;          /* 0x70 */
    s32 initValue74;          /* 0x74 */
    u8 unk_78[0x348];
    s32 fadeInFrame;              /* 0x3C0 */
    s32 unk_3C4;
    s32 (*frameCallback)();       /* 0x3C8 */
    void (*decodeTickCallback)(void);  /* 0x3CC */
    s32 sheetIndex;            /* 0x3D0 */
    s32 groupOneKeyOneLookup;          /* 0x3D4 */
    s32 stateIndex;
    s32 unk_3DC;
    s32 unk_3E0;
    s32 unk_3E4;
    s32 unk_3E8;
    s32 unk_3EC;
    s32 unk_3F0;
    s32 unk_3F4;
    s32 unk_3F8;
    s32 unk_3FC;
    s32 unk_400;
    s32 unk_404;
    s32 unk_408;
    s32 unk_40C;
    s32 pendingCount;         /* 0x410 */
    s32 unk_414;
    s8 decodePhase;                 /* 0x418 */
    u8 unk_419[0x2];
    s8 frameCallbackFlag;          /* 0x41B */
    u8 unk_41C[0x4];
} TuState;

extern TuState D_005FA500;
void decodeSlotCountFilter();

/*
 * Re-filters the pending slots of the current group against slotKeyLimit and counts the ones that pass.
 */
void decodeSlotCountFilter(void) {
    s32 slotAttributes[8];
    s32 slotIndex;
    s32 pendingSlotCount;

    pendingSlotCount = (s8) DECODE_BLOCK->slotCount;
    DECODE_BLOCK->slotCount = 0;
    for (slotIndex = 1; slotIndex < pendingSlotCount + 1; slotIndex++) {
        groupSlotKeyRecordFill(slotAttributes, DECODE_BLOCK->groupByte + 2, DECODE_BLOCK->slots[slotIndex] - 1);
        if (D_005FA500.unk_3C4 >= slotAttributes[6]) {
            DECODE_BLOCK->slotCount++;
        }
    }
}

void runGuardedStep(void) {
    s32 savedFlag;

    savedFlag = gVsyncsPerFrame;
    gVsyncsPerFrame = 1;
    tuStateEnterReset();
    tuStateMachineRun();
    tuStateFrameEnd();
    gVsyncsPerFrame = savedFlag;
}

void clearSaveTables(void);
void Game(void);
void tuStateStartupReset(void);
s32 jpegBuffersRelease(void);
void decodePlanesSetup(void);
s32 tuSceneSetupPoll(void);
s32 func_002CEAA0(void);
s32 masterFlagValueGet(void);
void narrEvPlayEpisode(s32 episode);
void saveScreenRun(s32 mode);
void xglPadSetRepeat();
void xglRenderLockClear(void);
void *xglStudioGetActiveCamera(void);
void xglSleep(void);
void tuStateDraw(void);
void allocateBuffers(void);
extern u8 gRenderStateBlock[];
extern void (*gGameLoopCallbacks[])(void);
extern u8 gGameLoopRuntimeStorage[];
extern unsigned char gSoundTableRowFlags[256];
extern char D_00550F00[];
s8 runFrameCallbackAndGetFlag(void);

/*
 * Main state tick of the TU: runs the handler of (&D_005FA500)->stateIndex, repeating until
 * frameCallbackFlag is set, and returns that flag.
 */
s32 tuStateMachineRun(void) {
    TuState *state;
    s8 frameFlag;
    s8 frameFlagByte;

    StateSaveImage *placement = &gXglMcAgedEntries.savedState;

    do {
        switch ((&D_005FA500)->stateIndex - 1) {
        case 2: {
            TuState *state = (&D_005FA500);
            jpegBuffersRelease();
            xglCdWaitQueueDrain(3, 0, 0);
            gVsyncsPerFrame = 2;
            Game();
            gVsyncsPerFrame = 1;
            xglRenderLockClear();
            *(s32 *) ((u8 *) xglStudioGetActiveCamera() + 4) = 4;
            state->stateIndex = 2;
            tuStateStartupReset();
            allocateBuffers();
            state->stateIndex = 2;
            state->frameCallback = decodePlanesSetup;
            sheetSetIndex(D_00550F00);
            sheetUpdate();
            state->frameCallback();
            xglPadSetRepeat(0, 0xF00C, 0xA, 3);
            break;
        }
        case 0: {
            TuState *state = (&D_005FA500);
            clearSaveTables();
            *(s32 *) gGameLoopRuntimeStorage = 0;
            memset(gSoundTableRowFlags, 0, 0x100);
            saveScreenRun(1);
            frameFlagByte = *(s8 *) ((u8 *) state + 0x41C);
            if (frameFlagByte == 1) {
                state->frameCallbackFlag = frameFlagByte;
            } else if (frameFlagByte >= 0) {
                s32 masterFlagValue = masterFlagValueGet();
                state->unk_3C4 = masterFlagValue;
                state->stateIndex = 2;
                gGameLoopCallbacks[0] = tuStateDraw;
            } else {
                tuStateStartupReset();
                xglPadSetRepeat(0, 0xF00C, 0xA, 3);
                stateRestore(placement);
                xglMcImageUnpack();
                state->unk_404 = func_002CEAA0();
                {
                    s32 masterFlagValue = masterFlagValueGet();
                    state->unk_3C4 = masterFlagValue;
                    state->stateIndex = 2;
                    gGameLoopCallbacks[0] = tuStateDraw;
                }
            }
            break;
        }
        case 3: {
            void **callbackBlock = (void **) gRenderStateBlock;
            callbackBlock[17] = 0;
            narrEvPlayEpisode(0);
            callbackBlock[17] = (void *) tuStateDraw;
            tuStateStartupReset();
            (&D_005FA500)->stateIndex = 2;
            xglPadSetRepeat(0, 0xF00C, 0xA, 3);
/*
 * Polls pad bits 0x40 and 0x10: each one starts the scene setup (tuStateStartupReset, frame callback decodeGroupRowsInit)
 * and sets gSceneSetupDone, which is returned.
 */
            if (tuSceneSetupPoll() == 0) {
                xglSleep();
            }
            break;
        }
        case 4: {
            void **callbackBlock = (void **) gRenderStateBlock;
            callbackBlock[17] = 0;
            narrEvPlayEpisode(1);
            callbackBlock[17] = (void *) tuStateDraw;
            tuStateStartupReset();
            (&D_005FA500)->stateIndex = 2;
            xglPadSetRepeat(0, 0xF00C, 0xA, 3);
            if (tuSceneSetupPoll() == 0) {
                xglSleep();
            }
            break;
        }
        case 5: {
            void **callbackBlock = (void **) gRenderStateBlock;
            callbackBlock[17] = 0;
            narrEvPlayEpisode(3);
            callbackBlock[17] = (void *) tuStateDraw;
            (&D_005FA500)->stateIndex = 2;
            xglPadSetRepeat(0, 0xF00C, 0xA, 3);
            if (tuSceneSetupPoll() == 0) {
                xglSleep();
            }
            break;
        }
        case 1:
        default:
            runFrameCallbackAndGetFlag();
            xglSleep();
            break;
        }
        frameFlag = (&D_005FA500)->frameCallbackFlag;
    } while (frameFlag == 0);
    return frameFlag;
}

void xglRenderClearFrame(void);
void initStateTable(void);
void decodeGroupRowsInit(void);
void tuStateSheetLookupSetup(s32 index);
void sineWavesReset(void);
void xcLoadTablesReset();
void poolInit();
void xglCdReadQueueClear();

/*
 * Startup reset of the TU state: pads, render, CD queue, state table, sine waves and the frame callback.
 */
void tuStateStartupReset(void) {
    gVsyncsPerFrame = 1;
    xglPadInitial();
    seVoiceStatusReset();
    xglRenderClearFrame();
    gEnvFlags.color.red = 0;
    gEnvFlags.color.green = 0;
    gEnvFlags.color.blue = 0;
    gEnvFlags.color.alpha = 0;
    poolInit(0xF00000, 0x1100000);
    xglCdReadQueueClear();
    xcLoadTablesReset();
    tableSubmitRequest();
    (&D_005FA500)->sheetIndex = 0;
    (&D_005FA500)->groupOneKeyOneLookup = 0;
    xcBlockPointersReload();
    initStateTable();
    tuStateSheetLookupSetup(0);
    sheetStateReset();
    sheetSetIndex(0);
    (&D_005FA500)->frameCallback = decodeGroupRowsInit;
    (&D_005FA500)->unk_3DC = 0;
    sineWavesReset();
    (&D_005FA500)->frameCallbackFlag = 0;
    gGameLoopCallbacks[0] = tuStateDraw;
}

void decodeIndexClear(void);

/*
 * Runs tuStateStartupReset, then clears the per-frame decode flags of the state block.
 */
void tuStateEnterReset(void) {
    tuStateStartupReset();
    (&D_005FA500)->decodePhase = 0;
    (&D_005FA500)->stateIndex = 1;
    (&D_005FA500)->unk_3F0 = 0;
    (&D_005FA500)->unk_3EC = 0;
    (&D_005FA500)->unk_3F4 = 0;
    (&D_005FA500)->unk_3FC = 0;
    (&D_005FA500)->unk_3F8 = 0;
    (&D_005FA500)->unk_400 = 0;
    (&D_005FA500)->unk_3E4 = 0;
    (&D_005FA500)->unk_3E0 = 0;
    (&D_005FA500)->unk_3E8 = 0;
    (&D_005FA500)->unk_419[0] = 0;
    (&D_005FA500)->unk_419[1] = 0;
    (&D_005FA500)->unk_408 = 0;
    (&D_005FA500)->unk_3C4 = 0;
    (&D_005FA500)->unk_40C = 1;
    decodeIndexClear();
}

s32 seVoiceStatusUpdateFromPad();
s32 sineWavesAdvance();
void advanceCounter();

/*
 * Runs one frame: sine waves, the frame callback, counter and sheet update; returns the frame callback flag.
 */
s8 runFrameCallbackAndGetFlag(void)
{
  TuState *tuState = (&D_005FA500);
  s32 (*frameCallback)();

  sineWavesAdvance();
  seVoiceStatusUpdateFromPad();
  frameCallback = tuState->frameCallback;
  tuState->frameCallbackFlag = 0;
  frameCallback();
  advanceCounter();
  keyGuideUpdate();
  sheetSetIndex(tuState->sheetIndex);
  sheetUpdate();
  return tuState->frameCallbackFlag;
}

s32 xglFontSetColorIndex();
s32 xglFontGetColorIndex();
s32 xglFontGetStateMask();
s32 mcStateSeekEntry(s32);

/*
 * Queues font state entry stateEntryId, then restores the font colour index and state mask that were active before.
 */
void xglFontRunWithSavedColor(s32 stateEntryId) {
    s32 previousStateMask;
    s32 previousColorIndex;

    previousColorIndex = xglFontGetColorIndex();
    previousStateMask = xglFontGetStateMask();
    xglFontSetColorIndex(0xFFFF01);
    mcStateSeekEntry(stateEntryId);
    fontQueueColorState(previousStateMask);
    xglFontSetColorIndex(previousColorIndex);
}

s32 decodeGetStatus();
void blockFadeInDraw(void);
s32 sheetLatchedPositionGet();
void xglFontFlush();
void tuStateDrawHighlightPanel(void);

/*
 * Per-frame draw of the TU screen: fade-in while decode is idle, the sheet at its latched position,
 * the decode tick callback, then the font flush.
 */
void tuStateDraw(void) {
    if (decodeGetStatus() == 0) {
        blockFadeInDraw();
    }
    xglFontRunWithSavedColor(398 - sheetLatchedPositionGet());
    sheetDrawFrame(415);
    (&D_005FA500)->decodeTickCallback();
    tuStateDrawHighlightPanel();
    xglFontFlush();
}

void xcBlockFlagsRefresh(void);

/*
 * Ends a TU frame: clears the pad repeat and the callback slot, resets the render colour and alpha.
 */
void tuStateFrameEnd(void) {
    xglPadSetRepeat(0, 0xF00C, 5, 1);
    gGameLoopCallbacks[0] = 0;
    xcBlockFlagsRefresh();
    gEnvFlags.color.red = 0;
    gEnvFlags.color.green = 0;
    gEnvFlags.color.blue = 0;
    gEnvFlags.color.alpha = 0x80;
    xglRenderClearFrame();
}

typedef struct FontRectView {
    unsigned short left;
    unsigned short top;
    unsigned short right;
    unsigned short bottom;
} FontRectView;

void xglFontDrawDefault(FontRectView *rect, s32 mode);
void xglFontFreeBuffer(void);
void xglFontQueueHighlightPanel(unsigned short left, unsigned short top, s32 a, s32 b);
void njStringReset(NjString *string);
void njStringDraw(NjString *string);

/*
 * Draws the debug highlight panel with the group-one key counter label.
 */
void tuStateDrawHighlightPanel(void) {
    FontRectView rect;
    u8 stringBuffer[0x100];
    s32 savedColorIndex;
    s32 savedStateMask;

    savedColorIndex = xglFontGetColorIndex();
    savedStateMask = xglFontGetStateMask();
    fontQueueDepthTest(0);
    xglFontSetColorIndex(0xFFFF01);
    rect.left = 0x6FF8;
    rect.top = 0x72A8;
    rect.right = 0x71A8;
    rect.bottom = 0x7438;
    fontQueueColorState(0x734B3E3E);
    xglFontDrawBoxBlend(&rect, 0x22, 0x73221E1D, 1);
    rect.left = 0x71F8;
    rect.right = 0x7E48;
    xglFontDrawDefault(&rect, 0);
    rect.left = 0x71B8;
    rect.top = 0x72D8;
    rect.right = 0x71E8;
    rect.bottom = 0x7438;
    xglFontFreeBuffer();
    xglFontQueueHighlightPanel(rect.left, rect.top, 1, 0x5A);
    njStringReset((NjString *) stringBuffer);
    njStringSetPosition((NjString *) stringBuffer, 44.0f, 13.0f);
    njStringSetColor((NjString *) stringBuffer, 196, 196, 196);
    njStringSetZoom((NjString *) stringBuffer, 14, 14);
    njStringSetCounter((NjString *) stringBuffer,
                       (&D_005FA500)->groupOneKeyOneLookup);
    njStringSetFlags((NjString *) stringBuffer, 12);
    njStringDraw((NjString *) stringBuffer);
    fontQueueColorState(savedStateMask);
    xglFontSetColorIndex(savedColorIndex);
}

extern s32 D_005FA580[];
s32 xcClearPayloadSections();
s32 xcLoadPayloadSections();
s32 blockStatusBitsSet();
s32 shardFieldInit();

void xcBlockPointersReload(void) {
    blockStatusBitsSet(0);
    xcClearPayloadSections();
    xcLoadPayloadSections();
    shardFieldInit(D_005FA580);
    D_005FA580[0x340 / 4] = 0;
}

s32 blockStatusAdvance();

/*
 * Advances the block status and the fade-in frame counter of the TU state.
 */
void advanceCounter(void)
{
  TuState *tuState;
  s32 nextFadeInFrame;

  blockStatusAdvance();
  tuState = (&D_005FA500);
  nextFadeInFrame = tuState->fadeInFrame + 1;
  tuState->fadeInFrame = nextFadeInFrame;
}

s32 shardFieldUpdate();

/*
 * Fade-in overlay of the TU screen: alpha scales with fadeInFrame until the 16-frame fade is done.
 */
void blockFadeInDraw(void)
{
  s32 alphaScale;
  u8 fade;
  xglFontSetColorIndex(0x64);
  alphaScale = 0x80;
  if ((&D_005FA500)->fadeInFrame < 0x10)
  {
    fade = (&D_005FA500)->fadeInFrame;
    alphaScale = (fade * 8) & 0xFF;
  }
  xglFontSetAlphaScale(alphaScale);
  shardFieldUpdate(D_005FA580);
  xglFontSetAlphaScale(0x80);
  xglFontSetColorIndex(0xFFFF01);
}

s32 xcBlockFlagsReset(s32 *);

void xcBlockFlagsRefresh(void) {
    xcBlockFlagsReset(D_005FA580);
}

s32 mcModuleReset();
s32 stateSlotKeyLookup();

void initStateTable(void) {
    s32 slotKeyThreeLookup;
    s32 slotKeyTwoLookup;
    s32 slotKeyOneLookup;
    s32 slotKeyFourLookup;
    s32 slotKeyElevenLookup;
    s32 slotKeyThirteenLookup;
    s32 slotKeyFourteenLookup;
    s32 slotKeyFifteenLookup;
    s32 slotKeySixteenLookup;
    s32 slotKeyTwentySixLookup;

    mcModuleReset();
    (&D_005FA500)->initValue08 = 0x10;
    slotKeyThreeLookup = stateSlotKeyLookup(3);
    (&D_005FA500)->slotKeyThreeLookup = slotKeyThreeLookup;
    (&D_005FA500)->initValue10 = 0x40;
    slotKeyTwoLookup = stateSlotKeyLookup(2);
    (&D_005FA500)->slotKeyTwoLookup = slotKeyTwoLookup;
    (&D_005FA500)->initValue18 = 0x20;
    slotKeyOneLookup = stateSlotKeyLookup(1);
    (&D_005FA500)->initValue20 = 8;
    (&D_005FA500)->slotKeyOneLookup = slotKeyOneLookup;
    slotKeyFourLookup = stateSlotKeyLookup(4);
    (&D_005FA500)->initValue28 = 4;
    (&D_005FA500)->initValue30 = 0x80;
    (&D_005FA500)->slotKeyFourLookup = slotKeyFourLookup;
    (&D_005FA500)->initValue2C = 0;
    slotKeyElevenLookup = stateSlotKeyLookup(0xB);
    (&D_005FA500)->initValue38 = 8;
    (&D_005FA500)->slotKeyElevenLookup = slotKeyElevenLookup;
    slotKeyThirteenLookup = stateSlotKeyLookup(0xD);
    (&D_005FA500)->initValue40 = 4;
    (&D_005FA500)->initValue48 = 0x80;
    (&D_005FA500)->slotKeyThirteenLookup = slotKeyThirteenLookup;
    (&D_005FA500)->initValue44 = 0;
    slotKeyFourteenLookup = stateSlotKeyLookup(0xE);
    (&D_005FA500)->initValue50 = 0x80;
    (&D_005FA500)->slotKeyFourteenLookup = slotKeyFourteenLookup;
    slotKeyFifteenLookup = stateSlotKeyLookup(0xF);
    (&D_005FA500)->initValue58 = 8;
    (&D_005FA500)->slotKeyFifteenLookup = slotKeyFifteenLookup;
    slotKeySixteenLookup = stateSlotKeyLookup(0x10);
    (&D_005FA500)->initValue68 = 8;
    (&D_005FA500)->initValue60 = 4;
    (&D_005FA500)->slotKeySixteenLookup = slotKeySixteenLookup;
    (&D_005FA500)->initValue64 = 0;
    slotKeyTwentySixLookup = stateSlotKeyLookup(0x1A);
    (&D_005FA500)->initValue70 = 4;
    (&D_005FA500)->slotKeyTwentySixLookup = slotKeyTwentySixLookup;
    (&D_005FA500)->initValue74 = 0;
}

void mcClearSetupStatus(void);

/*
 * Sets up the lookup pairs of sheet index: each case passes its (initValue, slotKeyLookup) pairs to
 * keyGuideAddEntry and then calls keyGuideCommit. kept: each case is a fixed call sequence (order is emitted).
 */
void tuStateSheetLookupSetup(s32 index) {
    switch (index) {
    case 0:
        mcClearSetupStatus();
        keyGuideAddEntry((&D_005FA500)->initValue10,
                      (&D_005FA500)->slotKeyTwoLookup);
        keyGuideAddEntry((&D_005FA500)->initValue18,
                      (&D_005FA500)->slotKeyOneLookup);
        keyGuideCommit();
        return;
    case 1:
        mcClearSetupStatus();
        keyGuideAddEntry((&D_005FA500)->initValue08,
                      (&D_005FA500)->slotKeyThreeLookup);
        keyGuideAddEntry((&D_005FA500)->initValue10,
                      (&D_005FA500)->slotKeyTwoLookup);
        keyGuideAddEntry((&D_005FA500)->initValue18,
                      (&D_005FA500)->slotKeyOneLookup);
        keyGuideCommit();
        return;
    case 2:
        mcClearSetupStatus();
        keyGuideAddEntry((&D_005FA500)->initValue08,
                      (&D_005FA500)->slotKeyThreeLookup);
        keyGuideAddEntry((&D_005FA500)->initValue10,
                      (&D_005FA500)->slotKeyTwoLookup);
        keyGuideAddEntry((&D_005FA500)->initValue18,
                      (&D_005FA500)->slotKeyOneLookup);
        keyGuideAddEntry((&D_005FA500)->initValue20,
                      (&D_005FA500)->slotKeyFourLookup);
        keyGuideAddEntry((&D_005FA500)->initValue28,
                      (&D_005FA500)->initValue2C);
        keyGuideCommit();
        return;
    case 3:
        mcClearSetupStatus();
        keyGuideAddEntry((&D_005FA500)->initValue08,
                      (&D_005FA500)->slotKeyThreeLookup);
        keyGuideAddEntry((&D_005FA500)->initValue10,
                      (&D_005FA500)->slotKeyTwoLookup);
        keyGuideAddEntry((&D_005FA500)->initValue18,
                      (&D_005FA500)->slotKeyOneLookup);
        keyGuideAddEntry((&D_005FA500)->initValue58,
                      (&D_005FA500)->slotKeySixteenLookup);
        keyGuideAddEntry((&D_005FA500)->initValue60,
                      (&D_005FA500)->initValue64);
        keyGuideCommit();
        return;
    case 4:
        mcClearSetupStatus();
        keyGuideAddEntry((&D_005FA500)->initValue08,
                      (&D_005FA500)->slotKeyThreeLookup);
        keyGuideAddEntry((&D_005FA500)->initValue10,
                      (&D_005FA500)->slotKeyTwoLookup);
        keyGuideAddEntry((&D_005FA500)->initValue18,
                      (&D_005FA500)->slotKeyOneLookup);
        keyGuideAddEntry((&D_005FA500)->initValue48,
                      (&D_005FA500)->slotKeyFourteenLookup);
        keyGuideAddEntry((&D_005FA500)->initValue58,
                      (&D_005FA500)->slotKeySixteenLookup);
        keyGuideAddEntry((&D_005FA500)->initValue60,
                      (&D_005FA500)->initValue64);
        keyGuideCommit();
        return;
    case 5:
        mcClearSetupStatus();
        keyGuideAddEntry((&D_005FA500)->initValue08,
                      (&D_005FA500)->slotKeyThreeLookup);
        keyGuideAddEntry((&D_005FA500)->initValue10,
                      (&D_005FA500)->slotKeyTwoLookup);
        keyGuideAddEntry((&D_005FA500)->initValue18,
                      (&D_005FA500)->slotKeyOneLookup);
        keyGuideAddEntry((&D_005FA500)->initValue50,
                      (&D_005FA500)->slotKeyFifteenLookup);
        keyGuideAddEntry((&D_005FA500)->initValue58,
                      (&D_005FA500)->slotKeySixteenLookup);
        keyGuideAddEntry((&D_005FA500)->initValue60,
                      (&D_005FA500)->initValue64);
        keyGuideCommit();
        return;
    case 6:
        mcClearSetupStatus();
        keyGuideAddEntry((&D_005FA500)->initValue10,
                      (&D_005FA500)->slotKeyTwoLookup);
        keyGuideCommit();
        return;
    case 7:
        mcClearSetupStatus();
        keyGuideAddEntry((&D_005FA500)->initValue08,
                      (&D_005FA500)->slotKeyThreeLookup);
        keyGuideAddEntry((&D_005FA500)->initValue10,
                      (&D_005FA500)->slotKeyTwoLookup);
        keyGuideAddEntry((&D_005FA500)->initValue18,
                      (&D_005FA500)->slotKeyOneLookup);
        keyGuideCommit();
        return;
    case 8:
        mcClearSetupStatus();
        keyGuideAddEntry((&D_005FA500)->initValue08,
                      (&D_005FA500)->slotKeyThreeLookup);
        keyGuideAddEntry((&D_005FA500)->initValue10,
                      (&D_005FA500)->slotKeyTwoLookup);
        keyGuideAddEntry((&D_005FA500)->initValue18,
                      (&D_005FA500)->slotKeyOneLookup);
        keyGuideAddEntry((&D_005FA500)->initValue68,
                      (&D_005FA500)->slotKeyTwentySixLookup);
        keyGuideAddEntry((&D_005FA500)->initValue70,
                      (&D_005FA500)->initValue74);
        keyGuideCommit();
        return;
    case 9:
        mcClearSetupStatus();
        keyGuideAddEntry((&D_005FA500)->initValue08,
                      (&D_005FA500)->slotKeyThreeLookup);
        keyGuideAddEntry((&D_005FA500)->initValue10,
                      (&D_005FA500)->slotKeyTwoLookup);
        keyGuideAddEntry((&D_005FA500)->initValue30,
                      (&D_005FA500)->slotKeyElevenLookup);
        keyGuideAddEntry((&D_005FA500)->initValue38,
                      (&D_005FA500)->slotKeyThirteenLookup);
        keyGuideAddEntry((&D_005FA500)->initValue40,
                      (&D_005FA500)->initValue44);
        keyGuideCommit();
        return;
    case 10:
        mcClearSetupStatus();
        keyGuideAddEntry((&D_005FA500)->initValue08,
                      (&D_005FA500)->slotKeyThreeLookup);
        keyGuideAddEntry((&D_005FA500)->initValue10,
                      (&D_005FA500)->slotKeyTwoLookup);
        keyGuideAddEntry((&D_005FA500)->initValue18,
                      (&D_005FA500)->slotKeyOneLookup);
        keyGuideCommit();
    default:
        break;
    }
}

s32 stateSlotKeyLookup(s32 slotKey);

typedef struct DecodeBlockView {
    u8 unk_00[0x6E0];
    s32 maxWidth; /* 0x6E0 */
    s32 litMask;  /* 0x6E4 */
    s32 unk_6E8;
} DecodeBlockView;

unsigned char D_005FA920[1072];

#define DECODE_BLOCKView ((DecodeBlockView *) ((u8 *)&D_005FA920))

extern s32 gDecodeLayoutTable[];
void decodeCounterClear();
void decodeCounterSetFlagC();
void decodeCounterSetDecodedLastIndex();
void decodeCounterSet();
void decodeCounterSetFlagA();
void seSoundObjectInit();
void seObjectSetSetting31();
void njStringSetTint();
s32 njStringLayoutAll();
void decodeGroupFramesDraw(void);
void decodeGroupSelectTick(void);
s32 groupKeyLookup();

/*
 * Builds the four group rows of the decode block: their strings, positions and lit flags, then resets the
 * counters and installs the decode callbacks.
 */
void decodeGroupRowsInit(void) {
    u8 *decodeBlockBase;
    u8 *groupCounter;
    s32 groupIndex;
    NjString *groupString;
    u8 *groupStrings;
    f32 posX;
    f32 posY;
    s32 groupSecondWord;

    decodeBlockBase = D_005FA920;
    groupIndex = 0;
    groupStrings = (u8 *) (decodeBlockBase + 0x30);
    *(s32 *) (decodeBlockBase + 0x6E4) = 0;
    *(s32 *) (decodeBlockBase + 0x6E8) = 0;
    *(s32 *) (decodeBlockBase + 0x6E0) = 0;
    do {
        groupString = (NjString *) (groupStrings + groupIndex * 0x100);
        njStringReset(groupString);
        njStringSetFlags(groupString, 12);
        njStringSetZoom(groupString, 15, 15);
        posX = (f32) (gDecodeLayoutTable[0] + 0x1C);
        posY = (f32) (gDecodeLayoutTable[1] + groupIndex * 0x19 + 1);
        njStringSetPosition(groupString, posX, posY);
        njStringSetCounter(groupString, groupKeyLookup(groupIndex, 1));
        groupSecondWord = groupKeySecondWordGet(groupIndex);
        if ((&D_005FA500)->unk_3C4 >= groupSecondWord) {
            njStringSetTint(groupString, (u64) 0x80626262);
            DECODE_BLOCKView->litMask = DECODE_BLOCKView->litMask | (1 << groupIndex);
        } else {
            njStringSetTint(groupString, (u64) 0x80323232);
        }
        if (DECODE_BLOCKView->maxWidth < njStringLayoutAll(groupString)) {
            DECODE_BLOCKView->maxWidth = njStringLayoutAll(groupString);
        }
        groupIndex++;
    } while (groupIndex < 4);
    decodeCounterClear(D_005FA920);
    decodeCounterSetFlagC(D_005FA920, 2);
    groupCounter = D_005FA920 + 0x430;
    decodeCounterSetDecodedLastIndex(D_005FA920, 4);
    decodeCounterSet(D_005FA920, 0, (s8) (&D_005FA500)->unk_419[0], 4);
    decodeCounterSetFlagA(D_005FA920, 0);
    (&D_005FA500)->decodeTickCallback = decodeGroupFramesDraw;
    (&D_005FA500)->frameCallback = decodeGroupSelectTick;
    (&D_005FA500)->groupOneKeyOneLookup = stateSlotKeyLookup(0);
    seSoundObjectInit(groupCounter);
    seObjectSetSetting31(D_005FA920 + 0x430, stateSlotKeyLookup(6));
    tuStateSheetLookupSetup(0);
}

#define FRAME_DRAW ((FrameDrawBlock *) D_005FA920)

typedef struct FrameDrawBlock {
    u8 unk_000[0x30];
    DecodeSlot slots[4];
    u8 levelPanel[0x2B0];
    u16 frameWidth; /* 0x6E0 */
    u8 unk_6E2[2];
    s32 enabledMask; /* 0x6E4 */
    s32 frameFlag;   /* 0x6E8 */
} FrameDrawBlock;

unsigned char D_005FAD50[704];
s32 decodeCounterGetEnd();
void counterRangeSnapshot();
s32 seVoiceStatusAnyBits02();
void seSoundObjectLayout();
void decodeRowListBuild(void);
void decodeTextSlotsInit(void);

static inline TuState *tuStateGet(void) {
    return &D_005FA500;
}

/*
 * Per-frame selection of the decode groups: draws the group slots, starts the chosen group's read and
 * sets the next frame callback. kept: decodeGroupSelectTick is the frame callback of decodeGroupRowsInit.
 */
void decodeGroupSelectTick(void) {
    s32 index;
    s32 activeGroup;
    s32 selectedKey;
    TuState *state;
    s32 activeSheet;
    s32 lastGroup;
    void (*callback)(void);

    selectedKey = 0;
    if (FRAME_DRAW->frameFlag == 0) {
        counterRangeSnapshot(FRAME_DRAW);
    }
    activeGroup = decodeCounterGetEnd(FRAME_DRAW);
    for (index = 0; index < 4; index++) {
        if (tuStateGet()->unk_3C4 >= groupKeySecondWordGet(index)) {
            if (index == activeGroup) {
                njStringSetTint(&FRAME_DRAW->slots[activeGroup],
                              (unsigned long long) 0x80767B5D);
            } else {
                njStringSetTint(&FRAME_DRAW->slots[index],
                              (unsigned long long) 0x80626262);
            }
        } else {
            njStringSetTint(&FRAME_DRAW->slots[index], (unsigned long long) 0x80323232);
        }
    }
    activeSheet = groupKeyLookup(activeGroup, 2);
    tuStateGet()->sheetIndex = activeSheet;
    if (seVoiceStatusAnyBits02(0x20) != 0) {
        seVoiceStartDefault(2);
        if (FRAME_DRAW->frameFlag != 0) {
            FRAME_DRAW->frameFlag = 0;
        } else {
            switch (decodeCounterGetEnd(FRAME_DRAW)) {
            case 0:
                if ((FRAME_DRAW->enabledMask & 0x1) != 0) {
                    poolInit(0xF00000, 0x1100000);
                    xglCdReadQueueClear();
                    xcLoadTablesReset();
                    allocateBuffers();
                    tuStateGet()->unk_3E0 = 0;
                    tuStateGet()->unk_3E8 = 0;
                    tuStateGet()->frameCallback = decodeRowListBuild;
                    callback = decodeRowListBuild;
                    callback();
                } else {
                    FRAME_DRAW->frameFlag = 1;
                }
                selectedKey = groupKeyLookup(0, 3);
                break;
            case 1:
                if ((FRAME_DRAW->enabledMask & 0x2) != 0) {
                    poolInit(0xE00000, 0x1200000);
                    xglCdReadQueueClear();
                    xcLoadTablesReset();
                    tuStateGet()->frameCallback = decodeTextSlotsInit;
                    callback = decodeTextSlotsInit;
                    callback();
                } else {
                    FRAME_DRAW->frameFlag = 1;
                }
                selectedKey = groupKeyLookup(1, 3);
                break;
            case 2:
                if ((FRAME_DRAW->enabledMask & 0x4) != 0) {
                    poolInit(0xE00000, 0x1200000);
                    xglCdReadQueueClear();
                    xcLoadTablesReset();
                    *(s32 *) gGameLoopCallbacks = 0;
                    tuStateGet()->stateIndex = 4;
                } else {
                    FRAME_DRAW->frameFlag = 1;
                }
                selectedKey = groupKeyLookup(2, 3);
                break;
            case 3:
                if ((FRAME_DRAW->enabledMask & 0x8) != 0) {
                    poolInit(0xE00000, 0x1200000);
                    xglCdReadQueueClear();
                    xcLoadTablesReset();
                    *(s32 *) gGameLoopCallbacks = 0;
                    tuStateGet()->stateIndex = 5;
                } else {
                    FRAME_DRAW->frameFlag = 1;
                }
                selectedKey = groupKeyLookup(3, 3);
                break;
            case 4:
                if ((FRAME_DRAW->enabledMask & 0x10) != 0) {
                    poolInit(0xE00000, 0x1200000);
                    xglCdReadQueueClear();
                    xcLoadTablesReset();
                    *(s32 *) gGameLoopCallbacks = 0;
                    tuStateGet()->stateIndex = 6;
                } else {
                    FRAME_DRAW->frameFlag = 1;
                }
                selectedKey = groupKeyLookup(4, 3);
                break;
            }
        }
        seSoundObjectLayout(D_005FAD50, selectedKey);
    }
    state = tuStateGet();
    state->frameCallbackFlag = 0;
    if (seVoiceStatusAnyBits02(0x40) != 0) {
        seVoiceStartDefault(8);
        if (FRAME_DRAW->frameFlag != 0) {
            FRAME_DRAW->frameFlag = 0;
        } else {
            state->frameCallbackFlag = 1;
        }
    }
    lastGroup = decodeCounterGetEnd(FRAME_DRAW);
    tuStateGet()->unk_419[0] = lastGroup;
}

void rectDrawLevelFrame(s16 *rect, s32 level, s32 flag);
s32 statusByte0Get(void);
s32 seSoundObjectDraw();

typedef struct LevelFrameRect {
    s16 left;   /* 0x0 */
    s16 top;    /* 0x2 */
    s16 right;  /* 0x4 */
    s16 bottom; /* 0x6 */
} LevelFrameRect;

/*
 * Draws the four group frames of the decode block; the active group gets a level bar from
 * statusByte0Get, and the level panel is drawn when the frame flag is set.
 */
void decodeGroupFramesDraw(void) {
    LevelFrameRect rect;
    s32 savedColorIndex;
    s32 savedStateMask;
    s32 groupIndex;
    s32 frameLevel;
    s32 rowTop;

    savedColorIndex = xglFontGetColorIndex();
    savedStateMask = xglFontGetStateMask();
    xglFontSetColorIndex(0xFFFF01);
    xglFontFreeBuffer();
    for (groupIndex = 0; groupIndex < 4; groupIndex++) {
        rect.left = (((u16) gDecodeLayoutTable[0] + 0x6FF) << 4) + 8;
        rowTop = ((u16) gDecodeLayoutTable[1] + groupIndex * 25) << 4;
        rect.right = rect.left + ((FRAME_DRAW->frameWidth + 0x32) << 4);
        rect.top = rowTop + 0x71F8;
        rect.bottom = rowTop + 0x7388;
        if (decodeCounterGetEnd(FRAME_DRAW) == groupIndex) {
            frameLevel = (0x7F - (((u8 (*)(void)) statusByte0Get)() >> 1)) & 0xff;
            rectDrawLevelFrame(&rect, frameLevel, 0);
        } else {
            rectDrawLevelFrame(&rect, 0, 0);
        }
        njStringDraw(&FRAME_DRAW->slots[groupIndex]);
    }
    if (FRAME_DRAW->frameFlag != 0) {
        seSoundObjectDraw(FRAME_DRAW->levelPanel);
    }
    fontQueueColorState(savedStateMask);
    xglFontSetColorIndex(savedColorIndex);
}

unsigned char D_005FD010[48];
void decodeTextSlotsTick(void);
void decodeTextFramesDraw(void);
void func_002DFF10();
s32 func_002E02F8();

#define DECODE_TEXT ((DecodeTextBlock *) D_005FD010)

typedef struct DecodeTextBlock {
    u8 unk_00[0x30];
    DecodeSlot slots[3];
    s32 peakWidth; /* 0x330 */
    s32 unk_334;
} DecodeTextBlock;

/*
 * Sets up the three text slots of the decode text block (strings, colour, position, counter), tracks the
 * peak width and installs the next callbacks.
 */
void decodeTextSlotsInit(void) {
    TuState *state;
    s32 slotIndex;
    s32 slotPeakWidth;

    state = (&D_005FA500);
    func_002DFF10(state->unk_3C4);
    DECODE_TEXT->peakWidth = 0;
    for (slotIndex = 0; slotIndex < 3; slotIndex++) {
        njStringReset(&DECODE_TEXT->slots[slotIndex]);
        njStringSetFlags(&DECODE_TEXT->slots[slotIndex], 12);
        njStringSetZoom(&DECODE_TEXT->slots[slotIndex], 15, 15);
        njStringSetTint(&DECODE_TEXT->slots[slotIndex], (unsigned long long) 0x80626262);
        njStringSetPosition(&DECODE_TEXT->slots[slotIndex], (float) (gDecodeLayoutTable[0] + 28),
                            (float) (gDecodeLayoutTable[1] + slotIndex * 25 + 1));
        njStringSetCounter(&DECODE_TEXT->slots[slotIndex],
                                          func_002E02F8(slotIndex + 3));
        slotPeakWidth = njStringLayoutAll(&DECODE_TEXT->slots[slotIndex]);
        if (DECODE_TEXT->peakWidth < slotPeakWidth) {
            DECODE_TEXT->peakWidth =
                njStringLayoutAll(&DECODE_TEXT->slots[slotIndex]);
        }
    }
    decodeCounterClear(D_005FD010);
    decodeCounterSetFlagC(D_005FD010, 2);
    decodeCounterSetDecodedLastIndex(D_005FD010, 3);
    decodeCounterSet(D_005FD010, 0, (s8) (&D_005FA500)->unk_419[1], 3);
    decodeCounterSetFlagA(D_005FD010, 0);
    (&D_005FA500)->groupOneKeyOneLookup = groupKeyLookup(1, 1);
    DECODE_TEXT->unk_334 = 0;
    (&D_005FA500)->decodeTickCallback = decodeTextFramesDraw;
    (&D_005FA500)->frameCallback = decodeTextSlotsTick;
    tuStateSheetLookupSetup(7);
}

s32 timingTableGet();
void decodeShutdown();
void decodeTextStepA(void);

/*
 * Per-frame tick of the decode text: paints the three group slots (idle, lit, active) and moves on to
 * decodeTextStepA or back to decodeGroupRowsInit when the pad bits 0x20, 0x40 or 0x10 are set.
 */
void decodeTextSlotsTick(void) {
    u8 *blockBase;
    u8 *idleSlot;
    u8 *litSlot;
    u8 *activeSlot;
    s32 groupIndex;
    s32 (*nextCallback)();

    blockBase = (u8 *) D_005FD010;
    idleSlot = blockBase + 0x30;
    counterRangeSnapshot(blockBase);
    litSlot = idleSlot;
    activeSlot = idleSlot;
    groupIndex = 0;
    do {
        if (timingTableGet(groupIndex) != 0) {
            if (groupIndex == decodeCounterGetEnd(D_005FD010)) {
                njStringSetTint(activeSlot, (unsigned long long) 0x80767B5D);
            } else {
                njStringSetTint(litSlot, (unsigned long long) 0x80626262);
            }
        } else {
            njStringSetTint(idleSlot, (unsigned long long) 0x80323232);
        }
        groupIndex++;
        idleSlot += 0x100;
        litSlot += 0x100;
        activeSlot += 0x100;
    } while (groupIndex < 3);
    (&D_005FA500)->sheetIndex = 0;
    (&D_005FA500)->unk_419[1] = decodeCounterGetEnd(D_005FD010);
    if (seVoiceStatusAnyBits02(0x20) != 0) {
        if (timingTableGet(decodeCounterGetEnd(D_005FD010)) != 0) {
            seVoiceStartDefault(2);
            DECODE_TEXT->unk_334 = 1;
            (&D_005FA500)->frameCallback = decodeTextStepA;
            nextCallback = decodeTextStepA;
            nextCallback();
        } else {
            seVoiceStartDefault(3);
        }
    }
    if (seVoiceStatusAnyBits02(0x40) != 0) {
        decodeShutdown();
        seVoiceStartDefault(8);
        (&D_005FA500)->frameCallback = decodeGroupRowsInit;
        nextCallback = decodeGroupRowsInit;
        nextCallback();
    }
    if (seVoiceStatusAnyBits02(0x10) != 0) {
        decodeShutdown();
        seVoiceStartDefault(8);
        (&D_005FA500)->frameCallback = decodeGroupRowsInit;
        nextCallback = decodeGroupRowsInit;
        nextCallback();
    }
}

unsigned char D_005FD040[832];

/*
 * Draws the three group frames of the decode text at the gDecodeLayoutTable positions; the active group gets a
 * level bar from statusByte0Get.
 */
void decodeTextFramesDraw(void) {
    s16 frameRect[4];
    s32 groupIndex;
    s32 rowOffset;
    unsigned char *slotString;
    unsigned short *positionTable;

    positionTable = (unsigned short *) gDecodeLayoutTable;
    slotString = D_005FD040;
    rowOffset = 0;
    for (groupIndex = 0; groupIndex < 3; groupIndex++) {
        s32 frameLeft;
        s32 frameTop;

        frameLeft = positionTable[0] << 4;
        frameTop = (positionTable[2] + rowOffset) << 4;
        frameRect[0] = frameLeft + 28664;
        frameRect[1] = frameTop + 29176;
        frameRect[2] = frameLeft + 32072;
        frameRect[3] = frameTop + 29576;
        if (decodeCounterGetEnd(D_005FD010) == groupIndex) {
            rectDrawLevelFrame(frameRect, (127 - ((unsigned int) statusByte0Get() >> 1)) & 0xff, 0);
        } else {
            rectDrawLevelFrame(frameRect, 0, 0);
        }
        njStringDraw(slotString);
        slotString += 256;
        rowOffset += 25;
    }
}

void decodeStateTickA(void);
void decodeTextStepB(void);
void decodeSetupPlanes(void);
void decodeCounterReset(void);

typedef struct DecodeCounterView {
    u8 unk_000[0x334];
    s32 pendingReset;
} DecodeCounterView;

void decodeSetSlotRow(s32 value);

/*
 * Decode-text step after the group read: clears the pending reset, sets the group-one key lookup and
 * switches the frame callback to decodeTextStepB.
 */
void decodeTextStepA(void) {
    s32 lastGroup;
    s32 groupOneKey;

    decodeSetupPlanes();
    lastGroup = decodeCounterGetEnd(D_005FD010);
    decodeSetSlotRow(lastGroup);
    if (((DecodeCounterView *) D_005FD010)->pendingReset != 0) {
        decodeCounterReset();
    }
    ((DecodeCounterView *) D_005FD010)->pendingReset = 0;
    lastGroup = decodeCounterGetEnd(D_005FD010);
    groupOneKey = func_002E02F8(lastGroup + 3);
    (&D_005FA500)->groupOneKeyOneLookup = groupOneKey;
    (&D_005FA500)->decodeTickCallback = decodeStateTickA;
    (&D_005FA500)->frameCallback = (s32 (*)()) decodeTextStepB;
    decodeCounterSetFlagA(D_005FD010, 2);
    tuStateSheetLookupSetup(8);
}

void decodeRefreshSlotList(void);
void initDecodeState(void);

/*
 * Decode-text step after the first group read: the pad bits 0x20, 0x40 and 0x10 pick the next frame
 * callback (initDecodeState, decodeTextSlotsInit or decodeGroupRowsInit).
 */
void decodeTextStepB(void) {
    s32 (*nextCallback)();

    counterRangeSnapshot(D_005FD010);
    decodeSetSlotRow(decodeCounterGetEnd(D_005FD010));
    decodeRefreshSlotList();
    (&D_005FA500)->groupOneKeyOneLookup =
        func_002E02F8(decodeCounterGetEnd(D_005FD010) + 3);
    (&D_005FA500)->sheetIndex = 0;
    (&D_005FA500)->unk_419[1] = decodeCounterGetEnd(D_005FD010);
    if (seVoiceStatusAnyBits02(32) != 0) {
        s32 (*initDecodeCallback)();

        seVoiceStartDefault(2);
        initDecodeCallback = (s32 (*)()) initDecodeState;
        (&D_005FA500)->frameCallback = initDecodeCallback;
        initDecodeCallback();
    }
    if (seVoiceStatusAnyBits02(64) != 0) {
        seVoiceStartDefault(8);
        decodeShutdown();
        nextCallback = (s32 (*)()) decodeTextSlotsInit;
        (&D_005FA500)->frameCallback = nextCallback;
        nextCallback();
    }
    if (seVoiceStatusAnyBits02(16) != 0) {
        seVoiceStartDefault(8);
        decodeShutdown();
        nextCallback = decodeGroupRowsInit;
        (&D_005FA500)->frameCallback = nextCallback;
        nextCallback();
    }
}

s32 decodeDrawViewer();

void decodeStateTickA(void) {
    decodeDrawViewer();
}

void decodeStateUpdate(void);
void decodeStateTickB(void);
s32 decodeStateInit();
s32 decodeSetFlag();

void initDecodeState(void)
{
  s32 groupOneKeyOneLookup;
  decodeStateInit();
  groupOneKeyOneLookup = groupKeyLookup(1, 1);
  (&D_005FA500)->groupOneKeyOneLookup = groupOneKeyOneLookup;
  (&D_005FA500)->decodeTickCallback = decodeStateTickB;
  (&D_005FA500)->frameCallback = decodeStateUpdate;
  (&D_005FA500)->unk_3DC = 0;
  decodeSetFlag(0);
  tuStateSheetLookupSetup(9);
}

void decodeReleaseActor(void);
void decodeStateRefresh(void);

/*
 * Decode-state update: pad bits 0x40 and 0x10 switch to decodeTextStepA or decodeGroupRowsInit, bit 0x80 toggles
 * unk_3DC; then the state is refreshed.
 */
void decodeStateUpdate(void) {
    (&D_005FA500)->sheetIndex = 0;
    if (seVoiceStatusAnyBits02(64) != 0) {
        seVoiceStartDefault(8);
        decodeReleaseActor();
        (&D_005FA500)->frameCallback = (s32 (*)()) decodeTextStepA;
        (&D_005FA500)->frameCallback();
        return;
    }
    if (seVoiceStatusAnyBits02(16) != 0) {
        seVoiceStartDefault(8);
        decodeReleaseActor();
        decodeShutdown();
        (&D_005FA500)->frameCallback = (s32 (*)()) decodeGroupRowsInit;
        (&D_005FA500)->frameCallback();
        return;
    }
    if (seVoiceStatusAnyBits02(128) != 0) {
        if ((&D_005FA500)->unk_3DC != 0) {
            seVoiceStartDefault(5);
            (&D_005FA500)->unk_3DC = 0;
        } else {
            seVoiceStartDefault(4);
            (&D_005FA500)->unk_3DC = 1;
        }
    }
    decodeStateRefresh();
    decodeSetFlag((&D_005FA500)->unk_3DC);
}

s32 decodeUpdate();

void decodeStateTickB(void) {
    decodeUpdate();
}

s32 poolBlockAlloc();

void allocateBuffers(void) {
    s32 jpegSource;
    s32 jpegDestination;

    jpegSource = poolBlockAlloc(0x9800);
    (&D_005FA500)->jpegSource = jpegSource;
    jpegDestination = poolBlockAlloc(0x25000);
    (&D_005FA500)->jpegDestination = jpegDestination;
}

s32 poolBlockFree(void *payload);

/*
 * Clears the JPEG source and destination buffers and frees the destination (and then the source) if set.
 */
s32 jpegBuffersRelease(void) {
    TuState *tuState = (&D_005FA500);
    s32 freeStatus;
    s32 jpegDestinationPtr;
    s32 clearedDestination;

    memset(tuState->jpegSource, 0, 0x9800);
    clearedDestination = memset(tuState->jpegDestination, 0, 0x25000);
    jpegDestinationPtr = tuState->jpegDestination;
    freeStatus = clearedDestination;
    if (jpegDestinationPtr != 0) {
        poolBlockFree(jpegDestinationPtr);
        freeStatus = tuState->jpegDestination;
        if (freeStatus != 0) {
            return poolBlockFree(tuState->jpegSource);
        }
    }
    return freeStatus;
}

s32 groupKeyLookup(s32 groupId, s32 key);

typedef struct DecodeBlockAlt {
    u8 unk_0000[0x80];
    DecodeSlot slots[0x1F];
    u8 unk_1F80[0x74];
    s8 frameCount;  /* 0x1FF4 */
    s8 activeFrame; /* 0x1FF5 */
} DecodeBlockAlt;

void decodeRowFramesDraw(void);
void decodeRowListTick(void);
s32 groupPairKeyValueGet(s32 groupId, s32 pairMember);

/*
 * Builds the ten-row list of the decode block: strings for the rows whose aux word passes the state
 * counter, the widest row in 0x1D80 and the counter setup for the next frame callback decodeRowListTick.
 */
void decodeRowListBuild(void) {
    TuState *tuState;
    DecodeBlockAlt *block;
    DecodeBlockAlt *peakBlock;
    DecodeBlockAlt *counterBlock;
    u8 *slotString;
    u8 *firstSlotString;
    s32 groupIndex;
    s32 rowTop;
    s32 stringPeak;

    block = (DecodeBlockAlt *) gDecodeBlock;
    tuState = (&D_005FA500);
    ((DecodeBlock *) block)->peakRowWidth = 0;
    block->frameCount = 0;
    firstSlotString = (u8 *) block + 0x80;
    rowTop = 0;
    slotString = firstSlotString;
    for (groupIndex = 0; groupIndex < 10; groupIndex++) {
        if (tuState->unk_3C4 >= groupPairKeyAuxWordGet(groupIndex)) {
            peakBlock = (DecodeBlockAlt *) (firstSlotString - 0x80);
            njStringReset(slotString);
            njStringSetFlags(slotString, 12);
            njStringSetZoom(slotString, 15, 15);
            njStringSetTint(slotString, (unsigned long long) 0x80626262);
            njStringSetPosition(slotString, (float) (gDecodeLayoutTable[0] + 28), (float) (gDecodeLayoutTable[1] + rowTop + 1));
            njStringSetCounter(slotString, groupPairKeyValueGet(groupIndex, 0));
            stringPeak = njStringLayoutAll(slotString);
            if (((DecodeBlock *) peakBlock)->peakRowWidth < stringPeak) {
                ((DecodeBlock *) peakBlock)->peakRowWidth = njStringLayoutAll(slotString);
            }
            peakBlock->frameCount++;
        }
        rowTop += 25;
        slotString += 0x100;
    }
    counterBlock = (DecodeBlockAlt *) gDecodeBlock;
    peakBlock = (DecodeBlockAlt *) (&D_005FA500);
    decodeCounterClear(counterBlock);
    decodeCounterSetFlagC(counterBlock, 2);
    decodeCounterSetDecodedLastIndex(counterBlock, counterBlock->frameCount);
    decodeCounterSet(counterBlock, 0, ((TuState *) peakBlock)->unk_3E0, counterBlock->frameCount);
    decodeCounterSetFlagA(counterBlock, 0);
    ((TuState *) peakBlock)->groupOneKeyOneLookup = groupKeyLookup(0, 1);
    ((TuState *) peakBlock)->decodeTickCallback = decodeRowFramesDraw;
    ((TuState *) peakBlock)->frameCallback = decodeRowListTick;
    ((DecodeBlock *) counterBlock)->previousReady = 0;
    counterBlock->activeFrame = 0;
    tuStateSheetLookupSetup(1);
}

s32 decodeCounterGetStart();

/*
 * Decode-list tick: paints the rows (the active one highlighted), sets the sheet index and selects the
 * next callback on pad bits 0x20, 0x40 and 0x10.
 */
void decodeRowListTick(void) {
    s32 groupIndex;
    s32 (*nextCallback)();

    groupIndex = 0;
    counterRangeSnapshot((DecodeBlockAlt *) gDecodeBlock);
    ((DecodeBlockAlt *) gDecodeBlock)->activeFrame = decodeCounterGetEnd((DecodeBlockAlt *) gDecodeBlock);
    if (((DecodeBlockAlt *) gDecodeBlock)->frameCount > 0) {
        do {
            if (groupIndex == ((DecodeBlockAlt *) gDecodeBlock)->activeFrame) {
                njStringSetTint(&((DecodeBlockAlt *) gDecodeBlock)->slots[groupIndex],
                              (unsigned long long) 0x80767B5D);
            } else {
                njStringSetTint(&((DecodeBlockAlt *) gDecodeBlock)->slots[groupIndex],
                              (unsigned long long) 0x80626262);
            }
            groupIndex++;
        } while (groupIndex < ((DecodeBlockAlt *) gDecodeBlock)->frameCount);
    }
    (&D_005FA500)->sheetIndex =
        groupPairKeyValueGet(((DecodeBlockAlt *) gDecodeBlock)->activeFrame, 1);
    if (seVoiceStatusAnyBits02(0x20) != 0) {
        seVoiceStartDefault(2);
        D_005FA500.unk_3EC = 0;
        D_005FA500.unk_3F4 = 0;
        nextCallback = decodePlanesSetup;
        (&D_005FA500)->frameCallback = nextCallback;
        nextCallback();
    }
    if (seVoiceStatusAnyBits02(0x40) != 0) {
        jpegBuffersRelease();
        seVoiceStartDefault(8);
        nextCallback = decodeGroupRowsInit;
        (&D_005FA500)->frameCallback = nextCallback;
        nextCallback();
    }
    if (seVoiceStatusAnyBits02(0x10) != 0) {
        jpegBuffersRelease();
        seVoiceStartDefault(8);
        nextCallback = decodeGroupRowsInit;
        (&D_005FA500)->frameCallback = nextCallback;
        nextCallback();
    }
    D_005FA500.unk_3E8 = decodeCounterGetStart((DecodeBlockAlt *) gDecodeBlock);
    D_005FA500.unk_3E0 = decodeCounterGetEnd((DecodeBlockAlt *) gDecodeBlock);
}

typedef struct {
    unsigned short f_0;
    unsigned char pad_2[0x2];
    unsigned short f_4;
    unsigned char pad_6[0xA];
} RowBase;

typedef struct DecodeRowTable {
    unsigned char counter[0x80];
    unsigned char rows[31][0x100];
    unsigned char unmodeled_1F80[0x74];
    s8 rowCount;
} DecodeRowTable;

/*
 * Draws the group frames of the decode row list (one per row of DecodeRowTable), with a level bar on the active row.
 */
void decodeRowFramesDraw(void) {
    s32 groupIndex;
    short frameRect[4];
    s32 levelColor;

    for (groupIndex = 0; groupIndex < ((DecodeRowTable *) gDecodeBlock)->rowCount; groupIndex++) {
        frameRect[0] = (((RowBase *) gDecodeLayoutTable)->f_0 << 4) + 0x6FF8;
        frameRect[1] = ((((RowBase *) gDecodeLayoutTable)->f_4 + groupIndex * 25) << 4) + 0x71F8;
        frameRect[2] = (((RowBase *) gDecodeLayoutTable)->f_0 << 4) + 0x7D48;
        frameRect[3] = ((((RowBase *) gDecodeLayoutTable)->f_4 + groupIndex * 25) << 4) + 0x7388;
        if (decodeCounterGetEnd((s32) gDecodeBlock) == groupIndex) {
            levelColor = (0x7F - ((unsigned int) statusByte0Get() >> 1)) & 0xFF;
            rectDrawLevelFrame((s32) frameRect, levelColor, 0);
        } else {
            rectDrawLevelFrame((s32) frameRect, 0, 0);
        }
        njStringDraw((s32) ((DecodeRowTable *) gDecodeBlock)->rows[groupIndex]);
    }
}

extern unsigned char D_005FD005[7];

typedef struct FontBox {
    u16 left;
    u16 top;
    s16 right;
    s16 bottom;
} FontBox;

void decodeRowPanelDraw();

/*
 * Draws the highlight panel of the decode row list with its counter label.
 */
void decodeRowPanelDraw(void) {
    FontBox panelRect;
    s32 panelString[0x40];
    s32 savedColorIndex;
    s32 savedStateMask;
    s32 panelX;
    s32 panelY;
    s32 panelCounterValue;

    savedColorIndex = xglFontGetColorIndex();
    panelX = gDecodeLayoutTable[2];
    panelY = gDecodeLayoutTable[3];
    savedStateMask = xglFontGetStateMask();
    ((void (*)()) xglFontSetColorIndex)(0xFFFF01);
    panelRect.left = (((panelX + 0x6FF) << 4) + 8);
    panelRect.top = (((panelY + 0x71F) << 4) + 8);
    panelRect.right = (((panelX + 0x70B) << 4) + 8);
    panelRect.bottom = (((panelY + 0x738) << 4) + 8);
    fontQueueColorState(0x734B3E3E);
    xglFontDrawBoxBlend(&panelRect, 0x22, 0x73221E1D, 1);
    panelRect.left = (((panelX + 0x70F) << 4) + 8);
    panelRect.right = (((panelX + 0x7D4) << 4) + 8);
    xglFontDrawDefault(&panelRect, 0);
    panelRect.left = (((panelX + 0x70B) << 4) + 8);
    panelRect.top = (((panelY + 0x722) << 4) + 8);
    panelRect.bottom = (((panelY + 0x738) << 4) + 8);
    panelRect.right = (((panelX + 0x70E) << 4) + 8);
    panelY += 2;
    panelX += 28;
    xglFontFreeBuffer();
    xglFontQueueHighlightPanel(panelRect.left, panelRect.top, 0, 0x5A);
    njStringReset(panelString);
    njStringSetPosition(panelString, (float) panelX, (float) panelY);
    njStringSetColor(panelString, 196, 196, 196);
    njStringSetZoom(panelString, 14, 14);
    panelCounterValue = groupPairKeyValueGet((s8) D_005FD005[0], 0);
    njStringSetCounter(panelString, panelCounterValue);
    njStringSetFlags(panelString, 12);
    njStringDraw(panelString);
    fontQueueColorState(savedStateMask);
    xglFontSetColorIndex(savedColorIndex);
}

void planeHostInit(u8 *plane);
void planeHostSetChannelHandle(u8 *plane, s32 handle);
void planeHostSetWordFC(u8 *plane, s32 value);
void planeHostSetLevel(u8 *plane, float level);
void planeHostSetWordE4(u8 *plane, s32 value);
void planeHostSetWordE0(u8 *plane, s32 value);
void planeHostSetOffset(u8 *plane, float x, float y);
void seVoiceHeaderSetPosition(u8 *plane, float x, float y);
void decodeEveRecordSlots(s32 groupId);
void decodePhaseTick(void);
s32 xglCdDiskCheck();
void advanceState(void);
extern unsigned char D_005FCDF0[256];
extern unsigned char D_005FCEF0[277];
extern unsigned char D_005FB038[40];

/*
 * Sets up the two decode planes (channel handles from stateSlotKeyLookup 7 and 8, their string rows),
 * the decode counters and block state, then installs advanceState and decodePhaseTick and checks the CD disk.
 */
void decodePlanesSetup(void) {
    DecodeCounter *counterCursor;
    DecodeCounter *counterBlock;
    u8 *planeMain;
    u8 *planeSub;
    u8 *planeString;
    s32 channelHandle;
    s32 stringsLeft;
    s32 offsetY;
    s32 *positionTable;
    s32 decodePhaseValue;

    positionTable = gDecodeLayoutTable;
    planeMain = D_005FCDF0;
    stringsLeft = 4;
    offsetY = 0;
    planeHostInit(planeMain);
    channelHandle = stateSlotKeyLookup(7);
    planeHostSetChannelHandle(planeMain, channelHandle);
    planeHostSetWordFC(planeMain, 5);
    planeHostSetLevel(planeMain, 197.0f);
    planeHostSetWordE4(planeMain, 0x10);
    planeHostSetWordE0(planeMain, 0x16);
    planeHostSetOffset(planeMain, (float) positionTable[4], (float) positionTable[5]);
    seVoiceHeaderSetPosition(planeMain, 8.0f, 3.0f);
    planeString = planeMain - 0x1360;
    do {
        njStringReset(planeString);
        stringsLeft--;
        njStringSetPosition(planeString, (float) (gDecodeLayoutTable[4] + 8), (float) (gDecodeLayoutTable[5] + offsetY + 0x10));
        offsetY += 0x16;
        njStringSetFlags(planeString, 0x80C);
        njStringSetZoom(planeString, 0xD, 0xF);
        planeString += 0x100;
    } while (stringsLeft >= 0);

    planeSub = D_005FCEF0;
    offsetY = 0;
    planeHostInit(planeSub);
    stringsLeft = 0xD;
    channelHandle = stateSlotKeyLookup(8);
    planeHostSetChannelHandle(planeSub, channelHandle);
    planeHostSetWordFC(planeSub, 0xE);
    planeHostSetLevel(planeSub, 233.0f);
    planeHostSetWordE4(planeSub, 0x10);
    planeHostSetWordE0(planeSub, 0x16);
    planeHostSetOffset(planeSub, (float) gDecodeLayoutTable[10], (float) gDecodeLayoutTable[11]);
    seVoiceHeaderSetPosition(planeSub, 8.0f, 3.0f);
    planeString = planeSub - 0xF60;
    do {
        njStringReset(planeString);
        stringsLeft--;
        njStringSetPosition(planeString, (float) (gDecodeLayoutTable[10] + 8), (float) (gDecodeLayoutTable[11] + offsetY + 0x10));
        offsetY += 0x16;
        njStringSetFlags(planeString, 0x80C);
        njStringSetZoom(planeString, 0xD, 0xF);
        planeString += 0x100;
    } while (stringsLeft >= 0);

    counterBlock = (DecodeCounter *) D_005FB038;
    decodeCounterClear((u8 *) counterBlock);
    counterCursor = counterBlock + 1;
    decodeCounterSetFlagC((u8 *) counterBlock, 2);
    decodeCounterSetFlagA((u8 *) counterBlock, 0);
    decodeCounterClear((u8 *) counterCursor);
    decodeCounterSetFlagC((u8 *) counterCursor, 2);
    decodeCounterSetFlagA((u8 *) counterCursor, 0);
    counterCursor = counterBlock - 1;
    decodeCounterSetFlagA((u8 *) counterCursor, 2);
    (&D_005FA500)->groupOneKeyOneLookup = groupKeyLookup(0, 1);
    (&D_005FA500)->decodeTickCallback = advanceState;
    (&D_005FA500)->frameCallback = decodePhaseTick;
    tuStateSheetLookupSetup(2);
    decodeEveRecordSlots(((DecodeBlock *) counterCursor)->groupByte + 2);
    decodeSlotCountFilter();
    if (((DecodeBlock *) counterCursor)->slotCount >= 6) {
        decodeCounterSetDecodedLastIndex((u8 *) counterBlock, ((DecodeBlock *) counterCursor)->slotCount);
        decodeCounterSet((u8 *) counterBlock, (&D_005FA500)->unk_3F4,
                         (&D_005FA500)->unk_3EC, 5);
    } else {
        decodeCounterSetDecodedLastIndex((u8 *) counterBlock, ((DecodeBlock *) counterCursor)->slotCount);
        decodeCounterSet((u8 *) counterBlock, (&D_005FA500)->unk_3F4,
                         (&D_005FA500)->unk_3EC, ((DecodeBlock *) counterCursor)->slotCount);
    }
    counterCursor = (DecodeCounter *) gDecodeBlock;
    decodePhaseValue = (&D_005FA500)->decodePhase;
    ((DecodeBlock *) counterCursor)->unk_1FF9 = ((DecodeBlock *) counterCursor)->unk_1FF8 = -1;
    ((DecodeBlock *) counterCursor)->unk_1FEC = -1;
    ((DecodeBlock *) counterCursor)->stateA = 1;
    ((DecodeBlock *) counterCursor)->stateB = 1;
    ((DecodeBlock *) counterCursor)->unk_1FE8 = 0;
    if (decodePhaseValue == 1) {
        decodePhaseTick();
        ((DecodeBlock *) counterCursor)->stateA = 0;
        ((DecodeBlock *) counterCursor)->stateB = decodePhaseValue;
        tuStateSheetLookupSetup(3);
    }
    (&D_005FA500)->pendingCount = xglCdDiskCheck();
}

/* Fills the five name rows of the decode block (from its counterB window): each row gets a group slot label, its colour and a counter. */
void decodeNameRowsFill(void) {
    s32 slotAttributes[8];
    s32 groupId;
    s32 counterStartIndex;
    s32 rowIndex;
    s32 slot;
    s32 slotListIndex;

    groupId = DECODE_BLOCK->groupByte + 2;
    counterStartIndex = decodeCounterGetStart(&DECODE_BLOCK->counterB);
    for (rowIndex = 0; rowIndex < 5; rowIndex++) {
        slotListIndex = counterStartIndex + rowIndex;
        if (slotListIndex < DECODE_BLOCK->slotCount) {
            slot = DECODE_BLOCK->slots[slotListIndex];
            if (slot >= 0 && slot < DECODE_BLOCK->ordinal) {
                groupSlotKeyRecordFill(slotAttributes, groupId, slot);
                if (slotListIndex == decodeCounterGetCount(&DECODE_BLOCK->counterB)) {
                    if (DECODE_BLOCK->stateA != 0) {
                        njStringSetTint((u8 *) DECODE_BLOCK->names + rowIndex * 0x100,
                                      (unsigned long long) 0x80767B5D);
                    } else {
                        njStringSetTint((u8 *) DECODE_BLOCK->names + rowIndex * 0x100,
                                      (unsigned long long) 0x80AC5B5A);
                    }
                } else {
                    njStringSetTint((u8 *) DECODE_BLOCK->names + rowIndex * 0x100, (unsigned long long) 0x80626262);
                }
                njStringSetCounter((NjString *) &DECODE_BLOCK->names[rowIndex], slotAttributes[1]);
            } else {
                njStringSetCounter((NjString *) &DECODE_BLOCK->names[rowIndex], 0);
            }
        } else {
            njStringSetCounter((NjString *) &DECODE_BLOCK->names[rowIndex], 0);
        }
    }
    seVoiceHeaderSetPlane(D_005FCDF0);
}

s32 decodeCounterGetCount(DecodeCounter *decodeCounter);
extern unsigned char D_005FB060[7568];

/* Recomputes the seed span of the decode counter window (counterB of the decode block) and resets the decode phase words. */
void decodeCounterSpanUpdate(void) {
    DecodeBlock *block;
    DecodeCounter *counterB;
    s32 decodeCountValue;
    s32 seedSpan;

    counterB = &DECODE_BLOCK->counterB;
    seedSpan = 0;
    decodeCountValue = decodeCounterGetCount(counterB);
    if (decodeCountValue < 19 && decodeCountValue < ((DecodeBlock *) ((unsigned char *) counterB - 0x28))->slotCount) {
        block = (DecodeBlock *) ((unsigned char *) counterB - 0x28);
        block->seedFirst = block->slots[decodeCountValue];
        block->seedSecond = block->slots[decodeCountValue + 1];
        seedSpan = block->seedSecond - block->seedFirst + 1;
    }
    if (D_005FA500.decodePhase == 0) {
        D_005FA500.unk_3FC = 0;
        D_005FA500.unk_3F8 = 0;
        D_005FA500.unk_400 = 0;
    } else {
        D_005FA500.decodePhase = 0;
    }
    if (seedSpan >= 15) {
        decodeCounterSetDecodedLastIndex((DecodeCounter *) D_005FB060, seedSpan);
        decodeCounterSet((DecodeCounter *) D_005FB060, D_005FA500.unk_400, D_005FA500.unk_3F8, 14);
    } else {
        decodeCounterSetDecodedLastIndex((DecodeCounter *) D_005FB060, seedSpan);
        decodeCounterSet((DecodeCounter *) D_005FB060, D_005FA500.unk_400, D_005FA500.unk_3F8, seedSpan);
    }
    if (D_005FA500.unk_408 != 0) {
        D_005FA500.unk_40C = 0;
    } else {
        D_005FA500.unk_40C = 1;
    }
}

/* Writes the 13 detail rows of the decode block (rows[1] onward, 0x100 bytes apart): colour, label and counter per row, under a header row. */
void decodeDetailRowsFill(void) {
    DecodeBlock *block;
    s32 slotAttributes[8];
    u8 *rowPtr;
    u8 *rowDst;
    s32 groupId;
    s32 windowStart;
    s32 windowEnd;
    s32 lastWindowIndex;
    s32 headerLabelKey;
    s32 slotSeed;
    s32 rowIndex;
    s32 rowByteOffset;

    block = DECODE_BLOCK;
    rowByteOffset = 0;
    rowIndex = 0;
    groupId = block->groupByte + 2;
    windowStart = decodeCounterGetStart((u8 *) &block->counterA);
    windowEnd = decodeCounterGetEnd((u8 *) &block->counterA);
    rowPtr = block->rows[1];
    lastWindowIndex = windowEnd - 1;
    njStringSetTint(block->rows[0], (unsigned long long) 0x80351399);
    headerLabelKey = stateSlotKeyLookup(10);
    njStringSetCounter((NjString *) block->rows[0], headerLabelKey);
    rowDst = rowPtr;
    do {
        slotSeed = DECODE_BLOCK->seedFirst + rowIndex + windowStart;
        if (slotSeed < DECODE_BLOCK->seedSecond) {
            groupSlotKeyRecordFill(slotAttributes, groupId, slotSeed);
            switch (slotAttributes[3]) {
            case 0:
                njStringSetTint((u8 *) (rowByteOffset + (s32) rowDst), (unsigned long long) 0x80626262);
                break;
            case 1:
                njStringSetTint((u8 *) (rowByteOffset + (s32) rowDst), (unsigned long long) 0x8080781A);
                break;
            case 2:
                njStringSetTint((u8 *) (rowByteOffset + (s32) rowDst), (unsigned long long) 0x80105580);
                break;
            }
            njStringSetCounter((NjString *) (DECODE_BLOCK->rows[1] + rowByteOffset), slotAttributes[2]);
            if (lastWindowIndex == -1) {
                DECODE_BLOCK->ctlA = 0;
            } else if (rowIndex == lastWindowIndex) {
                DECODE_BLOCK->ctlA = (u8) slotAttributes[3];
            }
        } else {
            njStringSetCounter((NjString *) rowPtr, 0);
        }
        rowIndex++;
        rowPtr += 0x100;
        rowByteOffset += 0x100;
    } while (rowIndex < 13);
    seVoiceHeaderSetPlane(D_005FCEF0);
}

extern unsigned short gDecodeSlotWords[];

typedef struct BootModeView {
    short mode;
} BootModeView;

void decodeGroupSlotCapture();

/*
 * Captures the group slot words of the current decode step into gDecodeSlotWords and the saved counter bounds,
 * then sets the boot mode to 2 and the decode phase to 1.
 */
void decodeGroupSlotCapture(void) {
    s32 slotAttributes[8];
    DecodeBlock *groupBlock;
    DecodeCounter *counterA;
    DecodeCounter *counterB;
    s32 secondSlotIndex;
    s32 groupId;
    s32 counterCount;
    s32 seededSlotIndex;
    s32 counterBStart;
    s32 counterBEnd;
    s32 counterAEnd;

    counterA = (DecodeCounter *) D_005FB060;
    groupBlock = (DecodeBlock *) ((unsigned char *) counterA - 0x50);
    counterB = counterA - 1;
    counterCount = decodeCounterGetCount(counterA);
    groupId = groupBlock->groupByte + 2;
    seededSlotIndex = groupBlock->seedFirst + counterCount - 1;
    counterBStart = decodeCounterGetStart(counterB);
    (&D_005FA500)->unk_3F4 = counterBStart;
    counterBEnd = decodeCounterGetEnd(counterB);
    (&D_005FA500)->unk_3EC = counterBEnd;
    counterAEnd = decodeCounterGetEnd(counterA);
    if (counterAEnd == 0) {
        groupSlotKeyRecordFill(slotAttributes, groupId, groupBlock->seedFirst);
        secondSlotIndex = groupBlock->seedSecond - 1;
        gDecodeSlotWords[1] = slotAttributes[4];
        groupSlotKeyRecordFill(slotAttributes, groupId, secondSlotIndex);
        gDecodeSlotWords[2] = slotAttributes[4];
    } else {
        groupSlotKeyRecordFill(slotAttributes, groupId, seededSlotIndex);
        gDecodeSlotWords[1] = slotAttributes[4];
        gDecodeSlotWords[2] = slotAttributes[5];
    }
    if ((&D_005FA500)->unk_408 != 0) {
        gDecodeSlotWords[0] = 1;
    } else {
        gDecodeSlotWords[0] = 0;
    }
    ((BootModeView *) &gGameBootMode)->mode = 2;
    gGameLoopCallbacks[0] = 0;
    (&D_005FA500)->stateIndex = 3;
    (&D_005FA500)->decodePhase = 1;
}

void decodeCounterSpanUpdate(void);
void decodeSlotFlagRefresh(void);
extern s32 D_005FA904[];
extern s8 D_005FA918[];
extern void *D_005FA8C8[];

/*
 * Decode step dispatch: pad bits 0x20 and 0x40 change stateA of the decode block, 0x80 toggles the sheet
 * ready flag, 0x10 installs decodeGroupRowsInit.
 */
void decodeStepDispatch(void) {
    DecodeBlock *block;
    void (*nextCallback)(void);

    block = (DecodeBlock *) gDecodeBlock;
    if (block->stateA != 0) {
        if (seVoiceStatusAnyBits02(0x20)) {
            seVoiceStartDefault(2);
            block->stateA = 0;
            decodeCounterSpanUpdate();
            if (D_005FA904[0] == 0) {
                tuStateSheetLookupSetup(3);
            }
        }
        if (seVoiceStatusAnyBits02(0x40)) {
            seVoiceStartDefault(8);
            D_005FA8C8[0] = nextCallback = decodeRowListBuild;
            nextCallback();
        }
    } else {
        if (seVoiceStatusAnyBits02(0x20)) {
            seVoiceStartDefault(2);
            D_005FA918[0] = 2;
        }
        if (seVoiceStatusAnyBits02(0x40)) {
            seVoiceStartDefault(8);
            block->stateA = 1;
            block->unk_1FF8 = -1;
            block->unk_1FEC = 0;
            decodeSlotFlagRefresh();
            if (D_005FA904[0] == 0) {
                tuStateSheetLookupSetup(2);
            }
        }
        if (seVoiceStatusAnyBits02(0x80) && ((DecodeBlock *) gDecodeBlock)->ctlA != 2) {
            seVoiceStartDefault(7);
            if (D_005FA500.unk_408 != 0) {
                D_005FA500.unk_408 = 0;
            } else {
                D_005FA500.unk_408 = 1;
            }
        }
    }
    if (seVoiceStatusAnyBits02(0x10)) {
        jpegBuffersRelease();
        seVoiceStartDefault(8);
        D_005FA8C8[0] = nextCallback = decodeGroupRowsInit;
        nextCallback();
    }
}

#define BLK ((DecodeBlock *) gDecodeBlock)

/*
 * Decode state change handler: compares the block's stateB with stateA and ctlB with ctlA, then installs the
 * sheet setup tuStateSheetLookupSetup that matches the new state.
 */
void decodeStateChangeSetup(void) {
    if (D_005FA500.unk_404 != 0) {
        if (BLK->stateB != BLK->stateA) {
            if (BLK->stateA != 0) {
                tuStateSheetLookupSetup(2);
            } else if (BLK->ctlB != BLK->ctlA && BLK->ctlA == 2) {
                tuStateSheetLookupSetup(3);
            } else {
                tuStateSheetLookupSetup(4);
            }
        }
        if (BLK->stateA == 0) {
            if (BLK->ctlB != BLK->ctlA) {
                if (BLK->ctlA == 2) {
                    tuStateSheetLookupSetup(3);
                } else if (D_005FA500.unk_408 != 0) {
                    tuStateSheetLookupSetup(5);
                } else {
                    tuStateSheetLookupSetup(4);
                }
            } else if (D_005FA500.unk_408 !=
                       D_005FA500.unk_40C) {
                if (BLK->ctlB == 2) {
                    tuStateSheetLookupSetup(3);
                } else if (D_005FA500.unk_408 != 0) {
                    tuStateSheetLookupSetup(5);
                } else {
                    tuStateSheetLookupSetup(4);
                }
            }
        }
    }
}

s32 decodeRecordRead(s32 a0);

/*
 * Refreshes the slot flag of the decode block when counter B or counter A moved: it refills the slot words
 * from the seed tables and calls decodeRecordRead when the flag changed or the gate is open.
 */
void decodeSlotFlagRefresh(void) {
    DecodeCounter *counterA;
    s32 slotAttributes[8];
    s32 groupId;
    s32 counterBCountSeen;
    s32 counterACountSeen;
    s32 counterAStart;
    s32 counterAEnd;
    s32 previousSlotFlag;
    s32 slotFlag;

    groupId = BLK->groupByte + 2;
    if (BLK->stateA != 0) {
        counterBCountSeen = BLK->unk_1FF8;
        if (counterBCountSeen != decodeCounterGetCount(&BLK->counterB)) {
            groupSlotKeyRecordFill(
                slotAttributes, groupId,
                BLK->slots[decodeCounterGetCount(&BLK->counterB)]);
            BLK->unk_1FE8 = slotAttributes[7];
        }
    } else {
        counterBCountSeen = BLK->unk_1FF8;
        if (counterBCountSeen != decodeCounterGetCount(&BLK->counterB)) {
            groupSlotKeyRecordFill(
                slotAttributes, groupId,
                BLK->slots[decodeCounterGetCount(&BLK->counterB)]);
            BLK->unk_1FE8 = slotAttributes[7];
        }
        counterA = &BLK->counterA;
        counterACountSeen = BLK->unk_1FF9;
        if (counterACountSeen != decodeCounterGetCount(counterA)) {
            counterAStart = decodeCounterGetStart(counterA);
            counterAEnd = decodeCounterGetEnd(counterA);
            if (counterAEnd == 0) {
                groupSlotKeyRecordFill(slotAttributes, groupId,
                                       BLK->slots[decodeCounterGetCount(
                                               &BLK->counterB)]);
                BLK->unk_1FE8 = slotAttributes[7];
            } else {
                groupSlotKeyRecordFill(slotAttributes, groupId,
                                       BLK->seedFirst + counterAEnd + counterAStart - 1);
                BLK->unk_1FE8 = slotAttributes[4];
            }
        }
    }
    slotFlag = BLK->unk_1FE8;
    previousSlotFlag = BLK->unk_1FEC;
    if (slotFlag != previousSlotFlag || (D_005FA500.unk_414 <= 0 &&
                              (&D_005FA500)->pendingCount > 0)) {
        decodeRecordRead(slotFlag);
    }
}

typedef struct DecodeBlockSixth {
    u8 unmodeled_0000[0x28];
    u8 counterA[0x28];
    u8 counterB[0xA30];
    u8 slotsA[5][0x100];
    u8 slotsB[14][0x100];
    u8 unmodeled_1D80[0x4];
    s32 previousReady;
    u8 unmodeled_1D88[0x58];
    u8 statusA[0x100];
    u8 statusB[0x100];
    s32 busy;
    s32 busyPrevious;
    s32 flagsNow;
    s32 flagsPrevious;
    s16 rangeStart;
    s16 rangeEnd;
    u8 unmodeled_1FF4[1];
    s8 ready;
    s8 entryCount;
    u8 unmodeled_1FF7[1];
    s8 previousCount;
    s8 secondCount;
    u8 modeNow;
    u8 modePrevious;
} DecodeBlockSixth;

void xglCdArcReset();
void decodeNameRowsFill(void);
void decodeDetailRowsFill(void);

#define DECODE_SIXTH (*(DecodeBlockSixth *) &gDecodeBlock)

/*
 * Decode phase tick: refreshes the ready counts from counters A and B, reloads the slot lists when they
 * change, then dispatches on decodePhase (0/1 normal, 2 waits for pad bit 0x40, 3 resets the CD arc and
 * re-arms the planes).
 */
void decodePhaseTick(void) {
    s8 readyCount;
    s32 counterTotal;

    D_005FA500.pendingCount = xglCdDiskCheck();
    switch (D_005FA500.decodePhase) {
    case 0:
    case 1:
        if (DECODE_SIXTH.busy != 0) {
            counterRangeSnapshot(&gDecodeBlock);
            if (DECODE_SIXTH.busy != 0) {
                decodeCounterSetFlagA(DECODE_SIXTH.counterA, 0);
                goto flagSet;
            }
        }
        decodeCounterSetFlagA(DECODE_SIXTH.counterA, 2);
    flagSet:
        counterTotal = decodeCounterGetCount(&gDecodeBlock);
        DECODE_SIXTH.ready = counterTotal;
        readyCount = counterTotal;
        if (DECODE_SIXTH.previousReady != readyCount) {
            decodeEveRecordSlots(readyCount + 2);
            decodeSlotCountFilter();
            if (DECODE_SIXTH.entryCount >= 6) {
                decodeCounterSetDecodedLastIndex(DECODE_SIXTH.counterA,
                                                 DECODE_SIXTH.entryCount);
                decodeCounterSet(DECODE_SIXTH.counterA, 0, 0, 5);
            } else {
                decodeCounterSetDecodedLastIndex(DECODE_SIXTH.counterA,
                                                 DECODE_SIXTH.entryCount);
                decodeCounterSet(DECODE_SIXTH.counterA, 0, 0,
                                 DECODE_SIXTH.entryCount);
            }
            DECODE_SIXTH.previousCount = -1;
        }
        if (D_005FA500.pendingCount > 0) {
            counterRangeSnapshot(DECODE_SIXTH.counterA);
        }
        if (DECODE_SIXTH.busy == 0 &&
            D_005FA500.pendingCount > 0) {
            counterRangeSnapshot(DECODE_SIXTH.counterB);
        }
        if (DECODE_SIXTH.previousCount !=
            decodeCounterGetCount(DECODE_SIXTH.counterA)) {
            decodeCounterSpanUpdate();
        }
        decodeSlotFlagRefresh();
        decodeNameRowsFill();
        decodeDetailRowsFill();
        D_005FA500.sheetIndex = 0;
        if (D_005FA500.pendingCount > 0 &&
            *((s8 *) &gDecodeBlock + 0x1FFC) != 0) {
            decodeStepDispatch();
        }
        decodeStateChangeSetup();
        D_005FA500.unk_400 =
            decodeCounterGetStart(DECODE_SIXTH.counterB);
        D_005FA500.unk_3F8 =
            decodeCounterGetEnd(DECODE_SIXTH.counterB);
        DECODE_SIXTH.previousCount =
            decodeCounterGetCount(DECODE_SIXTH.counterA);
        DECODE_SIXTH.secondCount =
            decodeCounterGetCount(DECODE_SIXTH.counterB);
        DECODE_SIXTH.previousReady = DECODE_SIXTH.ready;
        DECODE_SIXTH.busyPrevious = DECODE_SIXTH.busy;
        if (DECODE_SIXTH.busy == 0) {
            D_005FA500.unk_40C = D_005FA500.unk_408;
        }
        DECODE_SIXTH.modePrevious = DECODE_SIXTH.modeNow;
        DECODE_SIXTH.flagsPrevious = DECODE_SIXTH.flagsNow;
        break;
    case 2:
        if (D_005FA500.pendingCount > 0) {
            if (seVoiceStatusAnyBits02(0x40) != 0) {
                D_005FA500.decodePhase = 1;
            }
        }
        break;
    case 3:
        xglCdArcReset();
        D_005FA500.decodePhase = 1;
        decodeGroupSlotCapture();
        break;
    }
    D_005FA500.unk_3E8 =
        decodeCounterGetStart(&gDecodeBlock);
    D_005FA500.unk_3E0 =
        decodeCounterGetEnd(&gDecodeBlock);
    D_005FA500.unk_414 = D_005FA500.pendingCount;
}

typedef struct GaugeEntry {
    u16 fillX;
    u16 unmodeled_02;
    u16 fillY;
    u16 unmodeled_06;
    u16 boxX;
    u16 unmodeled_0A;
    u16 boxY;
    u16 unmodeled_0E;
    u16 boxWidth;
    u16 unmodeled_12;
    u16 boxHeight;
    u16 unmodeled_16;
} GaugeEntry;

typedef struct GaugeLayout {
    u8 unmodeled_00[0x10];
    GaugeEntry gauges[2];
} GaugeLayout;

typedef struct DecodeBlockLocal {
    u8 unmodeled_0000[0x28];
    u8 counterA[0x28];
    u8 counterB[0xA30];
    u8 slotsA[5][0x100];
    u8 slotsB[14][0x100];
    u8 unmodeled_1D80[0x60];
    u8 statusA[0x100];
    u8 statusB[0x100];
    s32 busy;
    u8 unmodeled_1FE4[0xC];
    s16 rangeStart;
    s16 rangeEnd;
    u8 unmodeled_1FF4[1];
    s8 ready;
    s8 entryCount;
    u8 unmodeled_1FF7[5];
} DecodeBlockLocal;

s32 seVoiceHeaderDraw();
void func_0021B740(short *rect, s32 a, s32 b, s32 c);
s32 sineWaveValue32();
void fontQueueRectTwoColors(FontRect *rect, u32 firstColour, u32 secondColour, u32 colourNibbles);
void decodeGaugeDrawA();

/*
 * Draws the gauge of the decode block: the status box, the five slot strings and the fill bar of the active
 * group (animated with sineWaveValue32 while busy). kept: the busy and idle branches keep their own call order.
 */
void decodeGaugeDrawA(void) {
    FontRect statusBox;
    GaugeLayout *boxLayout;
    s32 slotIndex;

    seVoiceHeaderDraw((*(DecodeBlockLocal *) &gDecodeBlock).statusA);
    xglFontFreeBuffer();
    boxLayout = (GaugeLayout *) gDecodeLayoutTable;
    statusBox.left = ((boxLayout->gauges[0].boxX + 0x6FF) << 4) + 8;
    statusBox.top = ((boxLayout->gauges[0].boxY + 0x71F) << 4) + 8;
    statusBox.right = ((boxLayout->gauges[0].boxX + boxLayout->gauges[0].boxWidth + 0x6FF) << 4) + 8;
    statusBox.bottom = ((boxLayout->gauges[0].boxY + boxLayout->gauges[0].boxHeight + 0x71F) << 4) + 8;
    func_0021B740((short *) &statusBox, (*(DecodeBlockLocal *) &gDecodeBlock).entryCount, 5,
                  decodeCounterGetStart((*(DecodeBlockLocal *) &gDecodeBlock).counterA));
    for (slotIndex = 0; slotIndex < 5; slotIndex++) {
        njStringDraw((*(DecodeBlockLocal *) &gDecodeBlock).slotsA[slotIndex]);
    }
    if ((*(DecodeBlockLocal *) &gDecodeBlock).busy != 0) {
        FontRect fillBar;
        GaugeLayout *gaugeLayout;
        s32 activeGroup;
        s32 savedColorIndex;

        gaugeLayout = (GaugeLayout *) gDecodeLayoutTable;
        activeGroup = decodeCounterGetEnd((*(DecodeBlockLocal *) &gDecodeBlock).counterA);
        savedColorIndex = xglFontGetColorIndex();
        fontQueueDepthTest(0);
        fillBar.left = ((gaugeLayout->gauges[0].fillX + 0x6FF) << 4) + 8;
        fillBar.right = ((gaugeLayout->gauges[0].fillX + 0x74D) << 4) + 8;
        fillBar.top = ((gaugeLayout->gauges[0].fillY + activeGroup * 22 + 0x72F) << 4) + 8;
        fillBar.bottom = ((gaugeLayout->gauges[0].fillY + activeGroup * 22 + 0x745) << 4) + 8;
        xglFontSetColorIndex(0xFFFFF0);
        fontQueueRectTwoColors(&fillBar, 0xE3FF5F,
                               (s32) ((u64) (((u32) sineWaveValue32() >> 1 & 0xFF) + 42) << 24 | 0xE3FF5F),
                               0x101);
        fillBar.left = ((gaugeLayout->gauges[0].fillX + 0x74D) << 4) + 8;
        fillBar.right = ((gaugeLayout->gauges[0].fillX + 0x7C4) << 4) + 8;
        fontQueueRectTwoColors(&fillBar,
                               (s32) ((u64) (((u32) sineWaveValue32() >> 1 & 0xFF) + 42) << 24 | 0xE3FF5F),
                               0xE3FF5F, 0x101);
        xglFontSetColorIndex(savedColorIndex);
    } else {
        FontRect fillBar;
        GaugeLayout *gaugeLayout;
        s32 activeGroup;
        s32 savedColorIndex;

        gaugeLayout = (GaugeLayout *) gDecodeLayoutTable;
        activeGroup = decodeCounterGetEnd((*(DecodeBlockLocal *) &gDecodeBlock).counterA);
        savedColorIndex = xglFontGetColorIndex();
        fontQueueDepthTest(0);
        fillBar.left = ((gaugeLayout->gauges[0].fillX + 0x6FF) << 4) + 8;
        fillBar.right = ((gaugeLayout->gauges[0].fillX + 0x74D) << 4) + 8;
        fillBar.top = ((gaugeLayout->gauges[0].fillY + activeGroup * 22 + 0x72F) << 4) + 8;
        fillBar.bottom = ((gaugeLayout->gauges[0].fillY + activeGroup * 22 + 0x745) << 4) + 8;
        xglFontSetColorIndex(0xFFFFF0);
        fontQueueRectTwoColors(&fillBar, 0xF98980, 0x4AF98980, 0x101);
        fillBar.left = ((gaugeLayout->gauges[0].fillX + 0x74D) << 4) + 8;
        fillBar.right = ((gaugeLayout->gauges[0].fillX + 0x7C4) << 4) + 8;
        fontQueueRectTwoColors(&fillBar, 0x4AF98980, 0xF98980, 0x101);
        xglFontSetColorIndex(savedColorIndex);
    }
}

typedef struct GaugeLayoutView {
    u8 unmodeled_00[0x28];
    u16 fillX;
    u16 unmodeled_2A;
    u16 fillY;
    u16 unmodeled_2E;
    u16 boxX;
    u16 unmodeled_32;
    u16 boxY;
    u16 unmodeled_36;
    u16 boxWidth;
    u16 unmodeled_3A;
    u16 boxHeight;
    u16 unmodeled_3E;
} GaugeLayoutView;

void decodeGaugeDrawB();

/*
 * Draws the second decode gauge: status box, fourteen slot strings and, when not busy, the fill bar of the
 * active group. kept: the same gauge as decodeGaugeDrawA, drawn for the other block.
 */
void decodeGaugeDrawB(void) {
    FontRect statusBox;
    FontRect fillBar;
    GaugeLayoutView *boxLayout;
    GaugeLayoutView *gaugeLayout;
    s32 slotIndex;
    s32 activeGroup;
    s32 savedColorIndex;

    seVoiceHeaderDraw((*(DecodeBlockLocal *) &gDecodeBlock).statusB);
    boxLayout = (GaugeLayoutView *) gDecodeLayoutTable;
    statusBox.left = ((boxLayout->boxX + 0x6FF) << 4) + 8;
    statusBox.top = ((boxLayout->boxY + 0x71F) << 4) + 8;
    statusBox.right = ((boxLayout->boxX + boxLayout->boxWidth + 0x6FF) << 4) + 8;
    statusBox.bottom = ((boxLayout->boxY + boxLayout->boxHeight + 0x71F) << 4) + 8;
    func_0021B740((short *) &statusBox,
                  (*(DecodeBlockLocal *) &gDecodeBlock).rangeEnd -
                      (*(DecodeBlockLocal *) &gDecodeBlock).rangeStart + 1,
                  14, decodeCounterGetStart((*(DecodeBlockLocal *) &gDecodeBlock).counterB));
    for (slotIndex = 0; slotIndex < 14; slotIndex++) {
        njStringDraw((*(DecodeBlockLocal *) &gDecodeBlock).slotsB[slotIndex]);
    }
    if ((*(DecodeBlockLocal *) &gDecodeBlock).busy != 0) {
        return;
    }
    gaugeLayout = (GaugeLayoutView *) gDecodeLayoutTable;
    activeGroup = decodeCounterGetEnd((*(DecodeBlockLocal *) &gDecodeBlock).counterB);
    savedColorIndex = xglFontGetColorIndex();
    fontQueueDepthTest(0);
    fillBar.left = ((gaugeLayout->fillX + 0x6FF) << 4) + 8;
    fillBar.right = ((gaugeLayout->fillX + 0x75C) << 4) + 8;
    fillBar.top = ((gaugeLayout->fillY + activeGroup * 22 + 0x72F) << 4) + 8;
    fillBar.bottom = ((gaugeLayout->fillY + activeGroup * 22 + 0x745) << 4) + 8;
    xglFontSetColorIndex(0xFFFFF0);
    fontQueueRectTwoColors(
        &fillBar, 0xE3FF5F, (s32) ((u64) (((u32) sineWaveValue32() >> 1 & 0xFF) + 42) << 24 | 0xE3FF5F), 0x101);
    fillBar.left = ((gaugeLayout->fillX + 0x75C) << 4) + 8;
    fillBar.right = ((gaugeLayout->fillX + 0x7E8) << 4) + 8;
    fontQueueRectTwoColors(&fillBar, (s32) ((u64) (((u32) sineWaveValue32() >> 1 & 0xFF) + 42) << 24 | 0xE3FF5F),
                           0xE3FF5F, 0x101);
    xglFontSetColorIndex(savedColorIndex);
}

s32 decodeSoundObjectUpdate(void);
void decodeOverlayPlanesDraw();

void advanceState(void)
{
  TuState *tuState;

  decodeRowPanelDraw();
  decodeGaugeDrawA();
  decodeGaugeDrawB();
  decodeOverlayPlanesDraw();
  tuState = (&D_005FA500);
  if ((tuState->decodePhase == 2) && (decodeSoundObjectUpdate() != 0))
  {
    tuState->decodePhase = 3;
  }
  decodeSoundObjectUpdate();
}

/* Lays out the decode sound object for D_005FA500.pendingCount and draws it when the decode phase or pending count asks for it; returns the ready flag. */
s32 decodeSoundObjectUpdate(void) {
    u8 soundObject[0x2B0];
    s32 ready;
    s32 lookupKey;

    ready = 0;
    seSoundObjectInit(soundObject);
    switch (D_005FA500.pendingCount) {
    case -3:
        seObjectSetSetting31(soundObject, stateSlotKeyLookup(17));
        ready = 0;
        seSoundObjectLayout(soundObject, stateSlotKeyLookup(18));
        break;
    case -2:
        break;
    case -1:
        seObjectSetSetting31(soundObject, stateSlotKeyLookup(17));
        if ((s8) D_005FD005[0] >= 7) {
            ready = 0;
            /* kept: the (u64) argument width decides the cross-jump of cases 21/25. */
            seSoundObjectLayout(soundObject, (u64) stateSlotKeyLookup(21));
        } else {
            lookupKey = 20;
            goto loTail;
        }
        break;
    case 1:
        ready = 1;
        if ((s8) D_005FD005[0] >= 7) {
            seObjectSetSetting31(soundObject, stateSlotKeyLookup(17));
            ready = 0;
            seSoundObjectLayout(soundObject, stateSlotKeyLookup(22));
        }
        break;
    case 2:
        ready = 1;
        if ((s8) D_005FD005[0] < 7) {
            seObjectSetSetting31(soundObject, stateSlotKeyLookup(17));
            ready = 0;
            seSoundObjectLayout(soundObject, stateSlotKeyLookup(23));
        }
        break;
    case 0:
        seObjectSetSetting31(soundObject, stateSlotKeyLookup(17));
        if ((s8) D_005FD005[0] >= 7) {
            ready = 0;
            seSoundObjectLayout(soundObject, (u64) stateSlotKeyLookup(25));
        } else {
            lookupKey = 24;
        loTail:
            ready = 0;
            seSoundObjectLayout(soundObject, stateSlotKeyLookup(lookupKey));
        }
        break;
    }
    if (D_005FA500.decodePhase == 2) {
        seSoundObjectDraw(soundObject);
        return ready;
    }
    if (D_005FA500.pendingCount == -1 || D_005FA500.pendingCount == -3 || D_005FA500.pendingCount == 0) {
        seSoundObjectDraw(soundObject);
    }
    return ready;
}

static s32 gSceneSetupDone;

s32 tuSceneSetupPoll(void) {
    gSceneSetupDone = 0;
    seVoiceStatusUpdateFromPad();
    seVoiceStatusAnyBits02(0x20);
    if (seVoiceStatusAnyBits02(0x40) != 0) {
        TuState *armState;
        armState = (&D_005FA500);
        armState->stateIndex = 2;
        tuStateStartupReset();
        armState->stateIndex = 2;
        armState->frameCallback = decodeGroupRowsInit;
        sheetSetIndex(D_00550F00);
        sheetUpdate();
        gSceneSetupDone = 1;
    }
    if (seVoiceStatusAnyBits02(0x10) != 0) {
        TuState *armState;
        armState = (&D_005FA500);
        armState->stateIndex = 2;
        tuStateStartupReset();
        armState->stateIndex = 2;
        armState->frameCallback = decodeGroupRowsInit;
        sheetSetIndex(D_00550F00);
        sheetUpdate();
        gSceneSetupDone = 1;
    }
    return gSceneSetupDone;
}

s32 rollHitAny(s32 mode, s32 key);
s32 masterFlagTest();

/*
 * Checks the master flag, then the key ranges 65..74 (type 2) and 49 (type 8); returns 0 when the master flag
 * is clear and 1 otherwise.
 */
s32 func_002CEAA0(void) {
    s32 i;

    if (masterFlagTest() == 0) {
        return 0;
    }
    for (i = 0; i < 10; i++) {
        if (rollHitAny(2, i + 65) != 0) {
            break;
        }
    }
    for (i = 0; i <= 0; i++) {
        if (rollHitAny(8, i + 49) != 0) {
            break;
        }
    }
    return 1;
}

s32 masterFlagIsSet(void) {
    return masterFlagTest() != 0;
}

extern unsigned char jpegDecodeStatus[];
s32 xglCdReadQueuedCount();
s32 xglJpegDecode();

void runJpegDecode(void)
{
  TuState *tuState = (&D_005FA500);
  s32 jpegRequest[8];
  s32 pollStatus;
  s32 jpegSource;

  if (tuState->pendingCount <= 0)
  {
    jpegDecodeStatus[0] = 0;
    return;
  }
  pollStatus = xglCdReadQueuedCount(0);
  if (pollStatus == 1)
  {
    memset(&jpegRequest[0], 0, 0x20);
    jpegSource = tuState->jpegSource;
    jpegRequest[1] = tuState->jpegDestination;
    jpegRequest[0] = jpegSource;
    xglJpegDecode(&jpegRequest[0]);
    jpegDecodeStatus[0] = pollStatus;
  }
}

extern unsigned char D_00402AA8[];
extern unsigned char D_00402B28[];

typedef struct {
    long long f_0;
    unsigned short f_8 : 16;
    unsigned char f_A;
} DecodeKeyRecord;

const char D_0053D9A8[8] = "%04d";
const DecodeKeyRecord D_0053D9B0 = { 0x6d69636d5c67706aLL, 0x5f67, 0 };
const char D_0053D9C0[16] = ".jpg";
extern s32 strcat(s32, s32);

/*
 * Builds the CD path of record recordNumber from the format at "%04d", clears the JPEG buffers and starts
 * the record read that feeds runJpegDecode. Returns the read result, or 0 when no pending count is set.
 */
s32 decodeRecordRead(s32 recordNumber) {
    CdFileRequest request;
    TuState *tuState;
    DecodeKeyRecord *record;
    s32 result;
    s32 keyValue;

    result = 0;
    tuState = (&D_005FA500);
    if (tuState->pendingCount > 0) {
        memset(D_00402AA8, 0, 0x80);
        memset(D_00402B28, 0, 0xA);
        sprintf(D_00402B28, D_0053D9A8, recordNumber);
        record = (DecodeKeyRecord *) D_00402AA8;
        record->f_0 = D_0053D9B0.f_0;
        keyValue = D_0053D9B0.f_8;
        record->f_A = D_0053D9B0.f_A;
        record->f_8 = keyValue;
        strcat((s32) D_00402AA8, (s32) D_00402B28);
        strcat((s32) D_00402AA8, (s32) D_0053D9C0);
        memset(tuState->jpegSource, 0, 0x9800);
        memset(tuState->jpegDestination, 0, 0x25000);
        jpegDecodeStatus[0] = 0;
        xglCdFileRequestClear(&request);
        request.path = (const char *) D_00402AA8;
        request.fileBuffer = tuState->jpegSource;
        request.callback = (void (*)(void *)) runJpegDecode;
        request.callbackParam = (int) tuState;
        result = xglCdReadRecordPrepare(&request);
        xglCdWaitQueueDrain(0, 0, 0);
    }
    return result;
}

void njPlaneInit(void *plane);
void njPlaneSetOffset(void *plane, float x, float y);
void njPlaneSetOrigin(void *plane, float x, float y);
void njPlaneSetTintWord(void *plane, unsigned long long color);
void njPlaneSubmitGsRecords(void *plane);
s32 njPlaneDrawJpgQuad();
s32 xglDirectQueueLoadImage();
s32 xglFontDrawRightAlignedHalfCell();
extern s32 D_005FA504[];

/*
 * Draws the JPEG overlay planes: with jpegDecodeStatus set, two planes at the positions of gDecodeLayoutTable; otherwise
 * three planes and a right-aligned half-cell label at their centre.
 */
void decodeOverlayPlanesDraw(void) {
    u8 planes[3][192];
    s32 savedStateMask;
    s32 *positionTable;
    s32 *positionTableB;
    s32 centerX;
    s32 centerY;
    s32 centerKeySlot;

    savedStateMask = xglFontGetStateMask();
    njPlaneInit(planes[0]);
    njPlaneInit(planes[1]);
    njPlaneInit(planes[2]);
    if (((s8 *) &jpegDecodeStatus)[0] != 0) {
        positionTable = gDecodeLayoutTable;
        xglDirectQueueLoadImage(D_005FA504[0], positionTable[18], positionTable[19]);
        njPlaneSetOffset(planes[0], (float) positionTable[16], (float) positionTable[17]);
        njPlaneSetOrigin(planes[0], (float) (positionTable[18] + 2), (float) (positionTable[19] + 2));
        njPlaneSetTintWord(planes[0], 0x80000000ULL);
        njPlaneSetOffset(planes[1], (float) (positionTable[16] + 1), (float) (positionTable[17] + 1));
        njPlaneSetOrigin(planes[1], (float) positionTable[18], (float) positionTable[19]);
        njPlaneSetTintWord(planes[1], 0x80808080ULL);
        njPlaneSubmitGsRecords(planes[0]);
        njPlaneDrawJpgQuad(planes[1], positionTable[18], positionTable[19]);
    } else {
        positionTableB = gDecodeLayoutTable;
        njPlaneSetOffset(planes[0], (float) positionTableB[16], (float) positionTableB[17]);
        njPlaneSetOrigin(planes[0], (float) positionTableB[18], (float) positionTableB[19]);
        njPlaneSetTintWord(planes[0], 0x80000000ULL);
        njPlaneSetOffset(planes[1], (float) (positionTableB[16] + 2), (float) (positionTableB[17] + 2));
        njPlaneSetOrigin(planes[1], (float) (positionTableB[18] - 4), (float) (positionTableB[19] - 4));
        njPlaneSetTintWord(planes[1], 0x80562E2DULL);
        njPlaneSetOffset(planes[2], (float) (positionTableB[16] + 4), (float) (positionTableB[17] + 4));
        njPlaneSetOrigin(planes[2], (float) (positionTableB[18] - 8), (float) (positionTableB[19] - 8));
        njPlaneSetTintWord(planes[2], 0x80000000ULL);
        njPlaneSubmitGsRecords(planes[0]);
        njPlaneSubmitGsRecords(planes[1]);
        njPlaneSubmitGsRecords(planes[2]);
        centerX = (positionTableB[16] + positionTableB[18] / 2) << 4;
        centerY = (positionTableB[17] + positionTableB[19] / 2) << 4;
        fontQueueColorState(0x80562E2D);
        centerKeySlot = stateSlotKeyLookup(9);
        xglFontDrawRightAlignedHalfCell((centerX + 28664) & 0xfff8, (centerY + 29048) & 0xfff8, centerKeySlot, 16);
    }
    fontQueueColorState(savedStateMask);
}

extern unsigned char decodeIndexCurrent[];

void decodeIndexClear(void) {
    decodeIndexCurrent[0] = -1;
}

void decodeIndexSet(s32 decodeIndex) {
    decodeIndexCurrent[0] = decodeIndex;
}

/* Starts a CD read of path into *buffer with no callback, then clears the read state. */
void func_002CF038(void **buffer, const char *path) {
    CdFileRequest request;

    xglCdFileRequestClear(&request);
    request.path = path;
    request.fileBuffer = *buffer;
    request.callback = 0;
    request.channel = 0;
    xglCdReadRecordPrepare(&request);
    xglCdWaitQueueDrain(0, 0, 0);
}

/* Initialized data, in address order. */
s32 gDecodeLayoutTable[20] = {
    16, 47, 16, 47, 16, 72, 213, 72,
    16, 142, 245, 72, 478, 72, 16, 340,
    16, 232, 205, 179
};

unsigned char D_00402AA8[128] = { 0 };

unsigned char D_00402B28[16] = { 0 };

unsigned char gSoundTableRowFlags[256] = { 0 };

char D_00550F00[4] = "   ";

/* Uninitialized data, in address order. */
unsigned char stateKeyTableRoot[3653];
static u8 D_005F3345[13352];
static u8 D_005F676D[1014];
static u8 D_005F6B63[15];
static u8 D_005F6B72[14734];
TuState D_005FA500;
extern unsigned char D_005FB018[32];

/* .bss/.sbss, autobss: the uninitialized data of this file, in address order. */
static s32 gSceneSetupDone;
/* The decode block, 0x2000 bytes: the code reaches all of it through gDecodeBlock (DecodeBlock fields up to
   +0x1FFC). D_005FB018, D_005FB038, D_005FB060, D_005FCDF0, D_005FCEF0, D_005FD005 and jpegDecodeStatus are inner
   labels of it (extern above). */
unsigned char gDecodeBlock[0x2000];
