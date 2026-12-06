#include "common.h"
#include "main/tu174.h"
#include "main/tu175.h"

typedef struct MainGlobals {
    unsigned char unk_0000[0x5044];
    int sequenceEnable;
    int sequenceFlags;
    int mcSetupFlag;
    float cursorX;
    float cursorY;
    int cursorMode;
    int cursorActive;
    int cursorIndex;
    int running;
    int sequenceResetA;
    int cursorHold;
    int sequenceResetB;
    int alphaScale;
} MainGlobals;

extern MainGlobals D_00609040[];

typedef struct SceneLinkCache {
    int unk_00;
    int sceneEntryFirst;
    int unk_08;
    int sceneEntrySecond;
} SceneLinkCache;

extern SceneLinkCache D_00609030;
extern int D_00407A88[32];
extern float gPlaneRingPhase;
void mrPackSystemInit(void);
int sceneLinkLookupEntry(int id);
void slotSystemReset(void);
void slotLayoutPlaceAll(int value);
void planeRingInit(void);
void effectPoolInit(void);
void sceneStateBlockClear(void);
void mcModuleReset(void);
void mcClearSetupStatus(void);
void sheetStateReset(void);
void planeSlotsReset(void);
void auxBufferClearA(void);
void digitDisplayInit(int value);
void drawPlaneBlockInit(void);
void seVoiceSlotsClear(void);
void seVoiceCursorReset(void);
void seVoiceStateInit(void);
void seVoiceBankPlanesInit(void);
void sceneLinkStateClear(void);
void sceneLinkSetFlag45(int value);
void sceneSharedModeSet(int value);
void sineWavesReset(void);
void mainFrameUpdate(void);
void sceneDispatchFrame(void);
extern int gGameLoopCallbacks[];

/* Scene setup: clears the slot, effect, sound, sheet and cursor state, then installs sceneDispatchFrame as the frame callback. */
void sceneEnter(void) {
    SceneLinkCache *links = &D_00609030;
    MainGlobals *mainGlobals = D_00609040;
    int four;

    /* kept: the stored 4 comes from a local; a literal changes the emitted code. */
    four = 4;
    mrPackSystemInit();
    links->unk_00 = 8;
    links->sceneEntryFirst = sceneLinkLookupEntry(42);
    links->unk_08 = four;
    links->sceneEntrySecond = sceneLinkLookupEntry(40);
    slotSystemReset();
    slotLayoutPlaceAll(1);
    planeRingInit();
    effectPoolInit();
    sceneStateBlockClear();
    mainGlobals->mcSetupFlag = 0;
    mcModuleReset();
    mcClearSetupStatus();
    keyGuideAddEntry(links->unk_08, links->sceneEntrySecond);
    keyGuideCommit();
    sheetStateReset();
    planeSlotsReset();
    auxBufferClearA();
    digitDisplayInit(1);
    drawPlaneBlockInit();
    seVoiceSlotsClear();
    seVoiceCursorReset();
    seVoiceStateInit();
    seVoiceBankPlanesInit();
    sceneLinkStateClear();
    sceneLinkSetFlag45(1);
    mainGlobals->sequenceEnable = 0xffff;
    mainGlobals->sequenceFlags = 0;
    sceneSharedModeSet(1);
    gPlaneRingPhase = 0.0f;
    sineWavesReset();
    mainGlobals->cursorHold = 0;
    mainGlobals->sequenceResetB = 0;
    mainGlobals->cursorActive = 0;
    mainGlobals->cursorIndex = 0;
    mainGlobals->running = 0;
    mainGlobals->sequenceResetA = 0;
    mainGlobals->alphaScale = 0;
    sineWavesReset();
    mainFrameUpdate();
    gGameLoopCallbacks[0] = (int) sceneDispatchFrame;
}

typedef float f32;

void mainCallbackHookClear(void) {
    gGameLoopCallbacks[0] = 0;
}

int effectPoolClearTails();

void effectPoolTailsClearAll(void) {
    effectPoolClearTails();
}

/* Cursor reset: clears the cursor mode, hold, index and sequence counter B, makes the cursor active and parks it at table entries 28 and 29. */
void cursorReset(void) {
    volatile MainGlobals *cursorState = D_00609040;
    f32 startX = D_00407A88[28];
    f32 startY = D_00407A88[29];

    cursorState->cursorMode = 0;
    cursorState->cursorActive = 1;
    cursorState->cursorHold = 0;
    D_00609040->cursorX = startX;
    D_00609040->cursorY = startY;
    /* kept: the empty do-while separates the two store groups; it decides the emitted order. */
    do {
    } while (0);
    D_00609040->sequenceResetB = 0;
    D_00609040->cursorIndex = 0;
}

void mainSequenceStart(void)
{
    MainGlobals *globals = D_00609040;
    int nextSequenceFlags;

    globals->running = 1;
    nextSequenceFlags = globals->sequenceFlags | 1;
    globals->sequenceFlags = nextSequenceFlags;
    globals->sequenceResetA = 0;
    globals->sequenceResetB = 0;
}

static int D_0060E0A0[2];

int mainGetStatusA(void) {
    return D_0060E0A0[0];
}

static int D_0060E0A8[6];

int mainGetStatusB(void) {
    return D_0060E0A8[0];
}

extern f32 D_0054FB78;

typedef struct FloatPair {
    f32 lo;
    f32 hi;
} FloatPair;

int sceneSlotPairsUpdate(int value);
void slotLayoutUpdate(int value, int flag);
void recordWordSet(int value);
void planeRingSetOrigin(FloatPair range);

/* Per-frame cursor update: advances the hold and sequence counters, moves the slot layout and the record word, and sets the cursor position, mode and alpha scale from the table entries 0, 28 and 29. */
void cursorFrameUpdate(void) {
    MainGlobals *globals = D_00609040;
    int *positionTable;
    FloatPair cursorRange;
    int cursorRecordValue;
    f32 xPosition;
    f32 rightEdgeX;
    f32 scaleFactor;
    f32 holdValue;
    f32 holdOffset;
    f32 positionStep;
    f32 alphaOffset;
    int scaleCap;

    if (globals->cursorActive != 0) {
        globals->cursorHold++;
    }
    if (globals->running != 0) {
        globals->sequenceResetB++;
    }
    if (globals->sequenceResetB >= 101) {
        globals->sequenceResetB = 100;
    }
    holdOffset = 6.0f;
    slotLayoutUpdate(globals->cursorHold, 1);
    positionStep = 10.0f;
    globals->sequenceResetA = sceneSlotPairsUpdate(globals->sequenceResetB);

    positionTable = D_00407A88;
    cursorRange.hi = (f32) positionTable[1];
    xPosition = (f32) positionTable[0] + ((f32) globals->sequenceResetB - holdOffset) * positionStep;
    cursorRange.lo = xPosition;
    if ((f32) positionTable[0] < xPosition) {
        cursorRange.lo = (f32) positionTable[0];
    }
    planeRingSetOrigin(cursorRange);

    scaleCap = 128;
    alphaOffset = 4.0f;
    cursorRecordValue = (int) (((f32) globals->sequenceResetB - alphaOffset) * D_0054FB78);
    scaleFactor = D_0054FB78;
    if (cursorRecordValue >= 129) {
        cursorRecordValue = scaleCap;
    }
    if (cursorRecordValue < 0) {
        cursorRecordValue = 0;
    }
    recordWordSet(cursorRecordValue);

    rightEdgeX = (f32) positionTable[28];
    holdValue = (f32) globals->cursorHold;
    globals->cursorY = (f32) positionTable[29];
    xPosition = rightEdgeX - (holdValue - holdOffset) * positionStep;
    globals->cursorX = xPosition;
    if (xPosition < rightEdgeX) {
        globals->cursorX = rightEdgeX;
    }

    globals->cursorMode = (int) ((holdValue - alphaOffset) * scaleFactor);
    if (globals->cursorMode >= 129) {
        globals->cursorMode = scaleCap;
    }
    if (globals->cursorMode < 0) {
        globals->cursorMode = 0;
    }

    if (holdOffset < holdValue) {
        globals->alphaScale = (int) ((holdValue - holdOffset) * scaleFactor);
    }
    if (globals->alphaScale >= 129) {
        globals->alphaScale = scaleCap;
    }

    if (cursorRecordValue >= 128 && globals->alphaScale >= 128 && globals->cursorMode >= 128) {
        globals->cursorActive = 0;
        globals->cursorIndex = 1;
    }
}

extern f32 gPlaneRingPhase;
int slotPulseUpdate(int);
int mrPackUpdateModes();
int mrPackCurrentValue();
int sceneSlotPairUpdate(int);
int effectPoolTick();
int func_002BC7D8();
int planeSlotsStep(int);
int drawLevelRampUpdate();
int digitDisplayUpdate();
int seVoiceLayoutBox();
int seVoiceSlotsRefresh();
int seVoiceCursorUpdate();
int seVoiceBankUpdateRing();
int sceneLinkSlideUpdate();
int sineWavesAdvance();
void cursorFrameUpdate(void);
int planeRingUpdateSpans();

void mainFrameUpdate(void) {
    f32 advancedSinePhase;
    int sheetIndex;

    advancedSinePhase = gPlaneRingPhase + 0.2f;
    if (6.2831855f < advancedSinePhase) {
        gPlaneRingPhase = 0.0f;
    } else {
        gPlaneRingPhase = advancedSinePhase;
    }
    sineWavesAdvance();
    cursorFrameUpdate();
    mrPackUpdateModes();
    effectPoolTick();
    slotPulseUpdate(1);
    planeRingUpdateSpans();
    sceneSlotPairUpdate(1);
    sheetIndex = mrPackCurrentValue();
    sheetSetIndex(sheetIndex);
    sheetUpdate();
    planeSlotsStep(0);
    func_002BC7D8();
    digitDisplayUpdate();
    seVoiceSlotsRefresh();
    drawLevelRampUpdate();
    seVoiceCursorUpdate();
    seVoiceLayoutBox();
    keyGuideUpdate();
    sceneLinkSlideUpdate();
    seVoiceBankUpdateRing();
}

void xglFontFlush(void);
void xglFontSetAlphaScale(s32 alphaScale);
int xglFontGetAlphaScale(void);
void xglFontFreeBuffer(void);
void slotSetWordA(int slot, int value);
void hudSlotPanelsDraw(int value);
void fallbackSlotDraw(int value);
void mrPackTickModeBOff(void);
void mrPackTickModeB(void);
void sceneDispatchGroupUpdate(void);
void effectPoolPlanePass(void);
void effectPoolClearHeads(void);
void auxSlotMarkerTexts(void);
void planeSlotsDraw(void);
void xglFontDrawMaskedDefault(void);
void xglFontDrawMaskedWith(int slot);
void drawGaugeMenuDraw(void);
void digitReadoutDraw(void);
void seVoiceUpdate(void);
void seVoiceSlotsRelease(void);
void seVoiceCursorDrawStatusPanel(int value);
void seVoiceBankRelease(void);
void sceneLinkDraw(void);
void planeRingDrawCursor(void);
void layoutDrawCounterBox(void);
void layoutDrawCaptionBox(void);

/* Per-frame dispatch: each sequenceFlags bit runs one subsystem when sequenceEnable is set; the bits are tested in this order. */
void sceneDispatchFrame(void) {
    int savedAlphaScale;

    if ((D_00609040->sequenceFlags & 0x200) != 0 && D_00609040->sequenceEnable != 0) {
        slotSetWordA(0, 1);
    } else {
        slotSetWordA(0, 0);
    }
    if ((D_00609040->sequenceFlags & 0x400) != 0 && D_00609040->sequenceEnable != 0) {
        slotSetWordA(1, 1);
    } else {
        slotSetWordA(1, 0);
    }
    if ((D_00609040->sequenceFlags & 0x800) != 0 && D_00609040->sequenceEnable != 0) {
        slotSetWordA(2, 1);
    } else {
        slotSetWordA(2, 0);
    }
    if ((D_00609040->sequenceFlags & 0x1000) != 0 && D_00609040->sequenceEnable != 0) {
        slotSetWordA(3, 1);
    } else {
        slotSetWordA(3, 0);
    }
    xglFontFreeBuffer();
    if ((D_00609040->sequenceFlags & 0x20) != 0 && D_00609040->sequenceEnable != 0) {
        sceneDispatchGroupUpdate();
    }
    if ((D_00609040->sequenceFlags & 8) != 0 && D_00609040->sequenceEnable != 0) {
        layoutDrawCounterBox();
    }
    if ((D_00609040->sequenceFlags & 0x10) != 0 && D_00609040->sequenceEnable != 0) {
        effectPoolPlanePass();
    } else {
        effectPoolClearHeads();
    }
    if ((D_00609040->sequenceFlags & 2) != 0 && D_00609040->sequenceEnable != 0) {
        planeRingDrawCursor();
    }
    if ((D_00609040->sequenceFlags & 1) != 0 && D_00609040->sequenceEnable != 0) {
        mrPackTickModeBOff();
        mrPackTickModeB();
    }
    hudSlotPanelsDraw(1);
    fallbackSlotDraw(1);
    drawGaugeMenuDraw();
    xglFontFreeBuffer();
    if ((D_00609040->sequenceFlags & 0x40) != 0 && D_00609040->sequenceEnable != 0) {
        savedAlphaScale = xglFontGetAlphaScale();
        xglFontSetAlphaScale(*(unsigned char *) &D_00609040->alphaScale);
        xglFontDrawMaskedWith(0xB);
        xglFontSetAlphaScale(savedAlphaScale & 0xFF);
    }
    if ((D_00609040->sequenceFlags & 0x80) != 0 && D_00609040->sequenceEnable != 0) {
        xglFontDrawMaskedDefault();
    }
    if ((D_00609040->sequenceFlags & 0x100) != 0 && D_00609040->sequenceEnable != 0) {
        auxSlotMarkerTexts();
        planeSlotsDraw();
    }
    digitReadoutDraw();
    seVoiceSlotsRelease();
    if ((D_00609040->sequenceFlags & 0x2000) != 0 && D_00609040->sequenceEnable != 0) {
        layoutDrawCaptionBox();
    }
    seVoiceCursorDrawStatusPanel(1);
    seVoiceUpdate();
    seVoiceBankRelease();
    sceneLinkDraw();
    effectPoolTailsClearAll();
    xglFontFlush();
}

int mrPackGetCurrentField();

void mainReadPackCurrentField(void) {
    mrPackGetCurrentField();
}

typedef struct PackCall {
    int w0;
    int w4;
    int w8;
    unsigned char unmodeled_0C[4];
    int w16;
    int index;
} PackCall;

void mrPackClearPendingFlag(void);
void mrPackModeAAppendEntry(PackCall *call);

/* Clears the pending flag, then appends callCount pack calls to mode A. */
void packAppendCallsModeA(PackCall *calls, int callCount) {
    int i;

    mrPackClearPendingFlag();
    for (i = 0; i < callCount; i++) {
        mrPackModeAAppendEntry(&calls[i]);
    }
}

void mrPackClearStatusLatch(void);
void mrPackModeBAppendEntry(void *call);

/* Clears the status latch, then appends callCount pack calls to mode B. */
void packAppendCallsModeB(PackCall *calls, int callCount) {
    int i;

    mrPackClearStatusLatch();
    for (i = 0; i < callCount; i++) {
        mrPackModeBAppendEntry(&calls[i]);
    }
}

int njStateBindEntry();

void mainSelectEntry(void) {
    njStateBindEntry();
}

void njPlanePendingSet(int kind);
void mrPackArmModeB(void);

/* Sets the pending value for pack packMode 1..7 (0 for any other packMode) and arms pack packMode B. */
void packSetModeAndArm(int packMode) {
    switch (packMode) {
    case 1:
        njPlanePendingSet(1);
        mrPackArmModeB();
        return;
    case 2:
        njPlanePendingSet(2);
        mrPackArmModeB();
        return;
    case 3:
        njPlanePendingSet(7);
        mrPackArmModeB();
        return;
    case 4:
        njPlanePendingSet(1);
        mrPackArmModeB();
        return;
    case 5:
        njPlanePendingSet(8);
        mrPackArmModeB();
        return;
    case 6:
        njPlanePendingSet(9);
        mrPackArmModeB();
        return;
    case 7:
        njPlanePendingSet(10);
        mrPackArmModeB();
        return;
    }
    if (packMode < 1 || packMode > 7) {
        njPlanePendingSet(0);
        mrPackArmModeB();
    }
}

int mrPackArmModeA();
int planeRingResetStrings();

void mainActorPrepare(void) {
    planeRingResetStrings();
    mrPackArmModeA();
}

typedef struct SlotTail {
    int field00;
    int field04;
} SlotTail;

typedef struct SlotSetRecord {
    int field00;
    int field04;
    int field08;
    int field0C;
    int field10;
    int field14;
    int field18;
    int field1C;
    int field20;
    int field24;
    int field28;
    int field2C;
    int field30;
    int field34;
    SlotTail tail;
} SlotSetRecord;

void slotSetWordB(int slot, int value);
void slotSetPairA(int slot, int a, int b);
void slotSetCounterPairs(int slot, int a, int b);
void slotSetPairB(int slot, int a, int b);
void slotSetWordC(int slot, int value);
void slotSetWordE(int slot, int value);
void slotSetWordD(int slot, int value);
void slotSetWordMaskedF(int slot, int value);
void slotSetWordG(int slot, int value);
void slotSetStyleBytes(int slot, SlotTail *tail);
void slotSetWordH(int slot, int value);

/* Copies slotNumber-set record rec into slotNumber 0..3 for modes 1, 2, 3 and 5 and returns 1; other modes return 0. */
int sceneSlotRecordApply(int packMode, SlotSetRecord *rec) {
    int slotNumber;

    if (packMode == 1) {
        slotSetWordB(0, rec->field00);
        slotSetPairA(0, rec->field04, rec->field08);
        slotSetCounterPairs(0, rec->field0C, rec->field10);
        slotSetPairB(0, rec->field14, rec->field18);
        slotSetWordC(0, rec->field1C);
        slotSetWordE(0, rec->field24);
        slotSetWordD(0, rec->field28);
        slotSetWordMaskedF(0, rec->field30);
        slotSetWordG(0, rec->field34);
        slotSetStyleBytes(0, &rec->tail);
        slotNumber = 0;
    } else if (packMode == 2) {
        slotSetWordB(1, rec->field00);
        slotSetPairA(1, rec->field04, rec->field08);
        slotSetCounterPairs(1, rec->field0C, rec->field10);
        slotSetPairB(1, rec->field14, rec->field18);
        slotSetWordC(1, rec->field1C);
        slotSetWordE(1, rec->field24);
        slotSetWordD(1, rec->field28);
        slotSetWordMaskedF(1, rec->field30);
        slotSetWordG(1, rec->field34);
        slotSetStyleBytes(1, &rec->tail);
        slotNumber = 1;
    } else if (packMode == 3) {
        slotSetWordB(2, rec->field00);
        slotSetPairA(2, rec->field04, rec->field08);
        slotSetCounterPairs(2, rec->field0C, rec->field10);
        slotSetPairB(2, rec->field14, rec->field18);
        slotSetWordC(2, rec->field1C);
        slotSetWordE(2, rec->field24);
        slotSetWordD(2, rec->field28);
        slotSetWordMaskedF(2, rec->field30);
        slotSetWordG(2, rec->field34);
        slotSetStyleBytes(2, &rec->tail);
        slotNumber = 2;
    } else if (packMode == 5) {
        slotSetWordB(3, rec->field00);
        slotSetPairA(3, rec->field04, rec->field08);
        slotSetCounterPairs(3, rec->field0C, rec->field10);
        slotSetPairB(3, rec->field14, rec->field18);
        slotSetWordC(3, rec->field1C);
        slotSetWordE(3, rec->field24);
        slotSetWordD(3, rec->field28);
        slotSetWordMaskedF(3, rec->field30);
        slotSetWordG(3, rec->field34);
        slotSetStyleBytes(3, &rec->tail);
        slotNumber = 3;
    } else {
        return 0;
    }
    slotSetWordH(slotNumber, rec->field2C);
    return 1;
}

int playbackModeSet(signed char);

void mainSetPlaybackMode(signed char playbackMode) {
    playbackModeSet(playbackMode);
}

int slotSetDisplayModeAll(signed char);

void mainSetPlaybackFlag(signed char playbackFlag) {
    slotSetDisplayModeAll(playbackFlag);
}

int mrPackClearStates();

void mainClearPackStates(void) {
    mrPackClearStates();
}

int mrPackClearStateA();

void mainClearPackStateA(void) {
    mrPackClearStateA();
}

int mrPackClearStateB();

void mainClearPackStateB(void) {
    mrPackClearStateB();
}

int mrPackTickStateA();

void mainTickSubsystemC(void) {
    mrPackTickStateA();
}

int mrPackStepCurrent();

void mainStepPackCurrent(void) {
    mrPackStepCurrent();
}

void mrPackUpdateByState(void);
void mrPackCheckCurrentEntry(void);
void mrPackUpdateModeB(void);
void mrPackRefreshModeB(void);
void mrPackFinishCurrent(void);
void mrPackFlushCurrent(void);

/* Dispatches the pack update for packMode 1..6. */
void packDispatchUpdate(int packMode) {
    switch (packMode) {
    case 1:
        mrPackUpdateByState();
        return;
    case 2:
        mrPackCheckCurrentEntry();
        return;
    case 4:
        mrPackRefreshModeB();
        return;
    case 3:
        mrPackUpdateModeB();
        return;
    case 5:
        mrPackFinishCurrent();
        return;
    case 6:
        mrPackFlushCurrent();
        break;
    }
}
