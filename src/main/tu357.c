#include "common.h"
#include "main/tu174.h"
#include "main/tu175.h"

void eventViewerTestOpen(void);

typedef int s32;
#include "main/tu362.h"

s32 seReturnFalse(void);
void seNoop(void);
void xglSleep(void);
extern void (*gRenderCallback)(void);

/* Installs eventViewerTestOpen as the pending-step hook and runs it until it returns non-zero,
   calling seReturnFalse/seNoop and xglSleep between tries. */
void func_002AB950(void) {
    s32 hookResult;

    gRenderCallback = eventViewerTestOpen;
    do {
        /* kept: the slot is declared void (*)(void) but the hook returns s32 */
        hookResult = ((s32 (*)(void)) gRenderCallback)();
        if (seReturnFalse()) {
            seNoop();
        }
        xglSleep();
    } while (hookResult == 0);
}

typedef signed char s8;

typedef unsigned char u8;

typedef float f32;

typedef struct SceneWordQuad {
    s32 word0;
    s32 word1;
    s32 word2;
    s32 word3;
} SceneWordQuad;

typedef struct SceneState {
    s32 headWord;                 /* 0x0000, cleared by sceneSystemsInit */
    u8 unmodeled_0004[0xE2C];
    f32 sceneFloatE30;
    f32 sceneFloatE34;
    f32 sceneFloatE38;
    SceneWordQuad quadPair[2];    /* 0xE3C, written by sceneQuadPairSet */
    u8 unmodeled_0E5C[0xF4];
    s32 sceneWordF50;
    s32 counterA;                 /* 0xF54, cleared by sceneStateCountersClear */
    s32 sceneWordF58;
    s32 sceneWordF5C;
    s32 sceneWordF60;
    s32 counterB;                 /* 0xF64, cleared by sceneStateCountersClear */
    u8 unmodeled_0F68[0x04];
    s32 mask;                     /* 0xF6C, set to 0xFFFF by sceneSystemsInit */
    s32 sceneFlags;               /* 0xF70, bit set/clear pairs below */
} SceneState;

typedef struct SceneLinkPairs {
    s32 firstSelector;
    s32 firstLinkId;
    s32 secondSelector;
    s32 secondLinkId;
} SceneLinkPairs;

extern void (*gGameLoopCallbacks[])(void);
static unsigned char sceneLinkPairBlock[16];
extern unsigned char D_005C1240[];
extern f32 sceneTimer;

#define gSceneState (*(SceneState *) D_005C1240)
#define gSceneLinkPairs (*(SceneLinkPairs *) sceneLinkPairBlock)

void mcModuleReset(void);
void sceneFrameUpdate(void);
void mcClearSetupStatus(void);
void sceneWordBlockReset(void);
void sceneDrawLayers(void);
void sceneFlagsClearSlots(void);
void slotMenuPlanesReset(void);
void slotMenuGroupsReset(void);
void sceneCellPlaneReset(void);
void sceneSharedModeSet(s8 mode);
void slotSystemReset(void);
void slotLayoutPlaceAll(s32 mode);
void mrPackSystemInit(void);
void sceneStateBlockClear(void);
void effectPoolInit(void);
void auxBufferClearA(void);
void auxBufferClearB(void);
void planeSlotsReset(void);
void drawPlaneBlockInit(void);
void digitDisplayInit(s32 mode);
void seVoiceStateInit(void);
void seVoiceSlotsClear(void);
void seVoiceCursorReset(void);
void seVoiceBankPlanesInit(void);
void sceneLinkStateClear(void);
void sceneLinkSetFlag45(s32 mode);
s32 sceneLinkLookupEntry(s32 index);
void sineWavesReset(void);

void sceneSystemsInit(void)
{
    s32 firstLinkId;
    s32 secondLinkId;
    mrPackSystemInit();
    gSceneLinkPairs.firstSelector = 8;
    firstLinkId = sceneLinkLookupEntry(0x29);
    gSceneLinkPairs.firstLinkId = firstLinkId;
    gSceneLinkPairs.secondSelector = 4;
    secondLinkId = sceneLinkLookupEntry(0x28);
    gSceneLinkPairs.secondLinkId = secondLinkId;
    slotSystemReset();
    slotLayoutPlaceAll(0);
    sceneStateBlockClear();
    gSceneState.headWord = 0;
    slotMenuPlanesReset();
    slotMenuGroupsReset();
    effectPoolInit();
    mcModuleReset();
    mcClearSetupStatus();
    keyGuideAddEntry(gSceneLinkPairs.firstSelector, gSceneLinkPairs.firstLinkId);
    firstLinkId = gSceneLinkPairs.secondSelector;
    keyGuideAddEntry(firstLinkId, gSceneLinkPairs.secondLinkId);
    keyGuideCommit();
    sheetStateReset();
    planeSlotsReset();
    auxBufferClearA();
    auxBufferClearB();
    digitDisplayInit(0);
    drawPlaneBlockInit();
    seVoiceSlotsClear();
    sceneCellPlaneReset();
    seVoiceCursorReset();
    seVoiceStateInit();
    seVoiceBankPlanesInit();
    sceneLinkStateClear();
    sceneLinkSetFlag45(0);
    sceneTimer = 0.0f;
    sceneFlagsClearSlots();
    gSceneState.mask = 0xFFFF;
    gSceneState.sceneFlags = 0x4100;
    sceneSharedModeSet(0);
    sineWavesReset();
    sceneFrameUpdate();
    sceneWordBlockReset();
    gGameLoopCallbacks[0] = sceneDrawLayers;
}

void sceneHookClear(void) {
    gGameLoopCallbacks[0] = 0;
}

void effectPoolClearTails(void);

void sceneHookRunStep(void) {
    effectPoolClearTails();
}

/* Resets the scene word block at 0xF50..0xF70 to its start-of-scene values. */
void sceneWordBlockReset(void) {
    gSceneState.sceneWordF5C = 1;
    gSceneState.counterB = 0;
    gSceneState.sceneWordF50 = 0;
    gSceneState.sceneWordF60 = 0;
    gSceneState.sceneWordF58 = 0;
    /* kept: the empty do/while(0) is a scheduling barrier; removing it changes the emitted order */
    do {
    } while (0);
    gSceneState.counterA = 0;
}

extern s32 D_005C21A0[];

s32 sceneFirstWordGet(void) {
    return D_005C21A0[0];
}

void sceneStateCountersClear(void)
{
    gSceneState.counterA = 0;
    gSceneState.counterB = 0;
}

extern s32 D_005C21A4[];

s32 sceneSecondWordGet(void) {
    return D_005C21A4[0];
}

s32 counterGetValue(void);
void mrPackUpdateModes(void);
void func_002ABBA8(void);

/* When counterGetValue is non-zero, resets both scene counters and updates the pack modes. */
void func_002ABBA8(void) {
    if (counterGetValue() != 0) {
        gSceneState.counterA = 0;
        gSceneState.counterB = 0;
        sceneSlotPairsUpdate(0);
        mrPackUpdateModes();
    }
}

void slotLayoutUpdate(s32 slot, s32 value);
void entryStoreClamped(s32 index, f32 value);
extern f32 gSlotLevelMinimum[];
void sceneLevelStep(void);

/* Advances the level counters by one step: the level (sceneWordF50) rises while the
   layout is open, three floats are clamped to 0..128, and the slots take clamped levels. */
void sceneLevelStep(void) {
    SceneState *scene = &gSceneState;
    f32 level;
    f32 levelMinusTwo;
    s32 raise = 0;
    f32 levelScale;

    if (scene->sceneWordF5C != 0) {
        scene->sceneWordF50 += 1;
    }
    scene->counterA += 1;
    if (scene->counterA >= 101) {
        scene->counterA = 100;
    }
    slotLayoutUpdate(scene->sceneWordF50, 0);
    scene->counterB = sceneSlotPairsUpdate(scene->counterA);

    level = (f32) scene->sceneWordF50;
    if (6.0f < level) {
        scene->sceneWordF58 = (s32) ((level - 6.0f) * 19.166666f);
    }
    if (scene->sceneWordF58 >= 129) {
        scene->sceneWordF58 = 128;
        raise = 1;
    }

    levelScale = 19.166666f;
    scene->sceneFloatE30 = level * levelScale;
    if (128.0f < scene->sceneFloatE30) {
        scene->sceneFloatE30 = 128.0f;
    }
    if (scene->sceneFloatE30 < 0.0f) {
        scene->sceneFloatE30 = 0.0f;
    }
    levelMinusTwo = level - 2.0f;
    scene->sceneFloatE34 = levelMinusTwo * levelScale;
    if (128.0f < scene->sceneFloatE34) {
        scene->sceneFloatE34 = 128.0f;
    }
    if (scene->sceneFloatE34 < 0.0f) {
        scene->sceneFloatE34 = 0.0f;
    }
    scene->sceneFloatE38 = (level - 4.0f) * levelScale;
    if (128.0f < scene->sceneFloatE38) {
        scene->sceneFloatE38 = 128.0f;
    }
    if (scene->sceneFloatE38 < 0.0f) {
        scene->sceneFloatE38 = 0.0f;
    }

    entryStoreClamped(0, gSlotLevelMinimum[0] - levelMinusTwo * 10.0f);
    entryStoreClamped(1, gSlotLevelMinimum[0] - ((f32) scene->sceneWordF50 - 4.0f) * 10.0f);
    entryStoreClamped(2, gSlotLevelMinimum[0] - ((f32) scene->sceneWordF50 - 6.0f) * 10.0f);

    if (raise != 0) {
        if (128.0f <= scene->sceneFloatE38) {
            scene->sceneWordF5C = 0;
            scene->sceneWordF60 = 1;
        }
    }
}

void slotMenuAnimate(void);
void slotMenuBarsUpdate(void);
void sceneCellPlaneFollow(void);
void slotPulseUpdate(s32 mode);
s32 mrPackCurrentValue(void);
void sceneSlotPairUpdate(s32 mode);
void effectPoolTick(void);
void func_002BC7D8(void);
void markerSlotTick(void);
void planeSlotsStep(s32 mode);
void drawLevelRampUpdate(void);
void digitDisplayUpdate(void);
void seVoiceLayoutBox(void);
void seVoiceSlotsRefresh(void);
void seVoiceCursorUpdate(void);
void seVoiceBankUpdateRing(void);
void sceneLinkSlideUpdate(void);
void sineWavesAdvance(void);

/* Advances the scene timer (wrapping at 2*pi) and runs the per-frame update chain. */
void sceneFrameUpdate(void) {
    f32 timer;
    s32 currentSheetIndex;

    timer = sceneTimer + 0.2f;
    if (6.2831855f < timer) {
        sceneTimer = 0.0f;
    } else {
        sceneTimer = timer;
    }
    sineWavesAdvance();
    sceneLevelStep();
    mrPackUpdateModes();
    effectPoolTick();
    slotPulseUpdate(0);
    sceneSlotPairUpdate(0);
    slotMenuAnimate();
    slotMenuBarsUpdate();
    drawLevelRampUpdate();
    planeSlotsStep(1);
    func_002BC7D8();
    digitDisplayUpdate();
    markerSlotTick();
    seVoiceSlotsRefresh();
    sceneCellPlaneFollow();
    seVoiceCursorUpdate();
    seVoiceLayoutBox();
    keyGuideUpdate();
    currentSheetIndex = mrPackCurrentValue();
    sheetSetIndex(currentSheetIndex);
    sheetUpdate();
    sceneLinkSlideUpdate();
    seVoiceBankUpdateRing();
    func_002ABBA8();
}

void xglFontFreeBuffer(void);
void xglFontFlush(void);
void xglFontDrawMaskedDefault(void);
void xglFontDrawMaskedWith(s32 value);
s32 xglFontGetAlphaScale(void);
void xglFontSetAlphaScale(s32 alphaScale);
void slotSetWordA(s32 slot, s32 value);
s32 slotGetWordA(s32 slot);
void sceneDispatchGroupUpdate(void);
void wavePlaneDraw(void);
void slotMenuDraw(void);
void effectPoolPlanePass(void);
void fallbackSlotDraw(s32 mode);
void effectPoolClearHeads(void);
void mrPackTickModeBOff(void);
void hudSlotPanelsDraw(s32 mode);
void slotPreviewsDraw(void);
void menuWepSpPanelGlowDraw(s32 slot);
void mrPackModeBDraw(void);
void sceneCellUpdateIfEnabled(void);
void drawGaugeMenuDraw(void);
void auxSlotMarkerTexts(void);
void planeSlotsDraw(void);
void markerSlotTexts(void);
void digitReadoutDraw(void);
void seVoiceSlotsRelease(void);
void seVoiceCursorDrawStatusPanel(s32 mode);
void seVoiceUpdate(void);
void seVoiceBankRelease(void);
void sceneLinkDraw(void);
void sceneHookRunStep(void);

/* Runs the per-frame scene layers; most are gated by a sceneFlags bit and a non-zero mask. */
void sceneDrawLayers(void) {
    xglFontFreeBuffer();
    if ((gSceneState.sceneFlags & 0x200) != 0 && gSceneState.mask != 0) {
        slotSetWordA(0, 1);
    } else {
        slotSetWordA(0, 0);
    }
    if ((gSceneState.sceneFlags & 0x400) != 0 && gSceneState.mask != 0) {
        slotSetWordA(1, 1);
    } else {
        slotSetWordA(1, 0);
    }
    if ((gSceneState.sceneFlags & 0x800) != 0 && gSceneState.mask != 0) {
        slotSetWordA(2, 1);
    } else {
        slotSetWordA(2, 0);
    }
    if ((gSceneState.sceneFlags & 0x1000) != 0 && gSceneState.mask != 0) {
        slotSetWordA(3, 1);
    } else {
        slotSetWordA(3, 0);
    }
    xglFontFreeBuffer();
    if ((gSceneState.sceneFlags & 0x8) != 0 && gSceneState.mask != 0) {
        sceneDispatchGroupUpdate();
        wavePlaneDraw();
    }
    if ((gSceneState.sceneFlags & 0x20) != 0 && gSceneState.mask != 0) {
        slotMenuDraw();
    }
    if ((gSceneState.sceneFlags & 0x40) != 0 && gSceneState.mask != 0) {
        effectPoolPlanePass();
        fallbackSlotDraw(0);
    } else {
        effectPoolClearHeads();
    }
    if ((gSceneState.sceneFlags & 0x1) != 0 && gSceneState.mask != 0) {
        mrPackTickModeBOff();
    }
    hudSlotPanelsDraw(0);
    if ((gSceneState.sceneFlags & 0x2000) != 0 && gSceneState.mask != 0) {
        slotPreviewsDraw();
    }
    if (slotGetWordA(0) != 0) {
        menuWepSpPanelGlowDraw(0);
    }
    if (slotGetWordA(1) != 0) {
        menuWepSpPanelGlowDraw(1);
    }
    if (slotGetWordA(2) != 0) {
        menuWepSpPanelGlowDraw(2);
    }
    if (slotGetWordA(3) != 0) {
        menuWepSpPanelGlowDraw(3);
    }
    if ((gSceneState.sceneFlags & 0x2) != 0 && gSceneState.mask != 0) {
        mrPackModeBDraw();
        xglFontDrawMaskedDefault();
    } else if ((gSceneState.sceneFlags & 0x1) != 0 && gSceneState.mask != 0) {
        sceneCellUpdateIfEnabled();
    }
    if ((gSceneState.sceneFlags & 0x4000) != 0 && gSceneState.mask != 0) {
        drawGaugeMenuDraw();
    }
    if ((gSceneState.sceneFlags & 0x100) != 0 && gSceneState.mask != 0) {
        auxSlotMarkerTexts();
        planeSlotsDraw();
        markerSlotTexts();
    }
    digitReadoutDraw();
    if ((gSceneState.sceneFlags & 0x10) != 0 && gSceneState.mask != 0) {
        s32 savedAlpha = xglFontGetAlphaScale();
        xglFontSetAlphaScale((u8) gSceneState.sceneWordF58);
        xglFontDrawMaskedWith(0xB);
        xglFontSetAlphaScale(savedAlpha & 0xFF);
    }
    if ((gSceneState.sceneFlags & 0x80) != 0 && gSceneState.mask != 0) {
        xglFontDrawMaskedDefault();
    }
    seVoiceSlotsRelease();
    seVoiceCursorDrawStatusPanel(0);
    seVoiceUpdate();
    seVoiceBankRelease();
    sceneLinkDraw();
    sceneHookRunStep();
    xglFontFlush();
}

extern s32 sceneMaskBits[];

void sceneMaskSet(s32 maskOn) {
    if (maskOn != 0) {
        sceneMaskBits[0] = 0xFFFF;
        return;
    }
    sceneMaskBits[0] = 0;
}

s32 mrPackGetCurrentField(void);

s32 sceneStateTick(void) {
    return mrPackGetCurrentField();
}

typedef struct PackQuad {
    s32 w0;
    s32 w4;
    s32 w8;
    s32 w12;
} PackQuad;

typedef struct PackCall {
    s32 w0;
    s32 w4;
    s32 w8;
    u8 unmodeled_0C[4];
    s32 w16;
    s32 index;
} PackCall;

void mrPackClearPendingFlag(void);
void mrPackModeAAppendEntry(PackCall *call);

/* Calls mrPackModeAAppendEntry for each PackQuad record, passing a PackCall built from it. */
void mrPackModeAAppendRecords(PackQuad *records, s32 count) {
    PackCall call;
    s32 i;

    mrPackClearPendingFlag();
    for (i = 0; i < count; i++) {
        call.index = i;
        call.w0 = records[i].w0;
        call.w4 = records[i].w4;
        call.w8 = records[i].w8;
        call.w16 = records[i].w12;
        mrPackModeAAppendEntry(&call);
    }
}

void njPlanePendingSet(s32 plane);
void mrPackArmModeB(void);

/* Sets scene flag 0x2; modes 2..5 and 7 pick a plane through njPlanePendingSet and call mrPackArmModeB, modes 1 and 6 only set the flag. */
void scenePlaneSelect(s32 mode) {
    gSceneState.sceneFlags |= 2;
    switch (mode - 1) {
    case 0:
    case 5:
        break;
    case 1:
        njPlanePendingSet(4);
        mrPackArmModeB();
        return;
    case 2:
        njPlanePendingSet(3);
        mrPackArmModeB();
        return;
    case 4:
        njPlanePendingSet(2);
        mrPackArmModeB();
        return;
    case 3:
        njPlanePendingSet(6);
        mrPackArmModeB();
        return;
    case 6:
        njPlanePendingSet(5);
        mrPackArmModeB();
        break;
    }
}

void mrPackArmModeA(void);

void stateFlag0002ClearAndReset(void)
{
    gSceneState.sceneFlags &= 0xFFFD;
    mrPackArmModeA();
}

typedef struct PackLatchRecord {
    void *w0;
    s32 w4;
    s32 w8;
    void *w12;
} PackLatchRecord;

typedef struct PackCallLatch {
    void *w0;
    s32 w4;
    s32 w8;
    s32 statusLatch;
    void *w16;
    s32 index;
} PackCallLatch;

void mrPackClearStatusLatch(void);
void mrPackModeBAppendEntry(void *call);

/* Calls mrPackModeBAppendEntry for each record, passing a PackCallLatch built from it with a cleared status latch. */
void mrPackModeBAppendLatchRecords(PackLatchRecord *records, s32 count) {
    PackCallLatch call;
    s32 i;

    mrPackClearStatusLatch();
    for (i = 0; i < count; i++) {
        call.index = i;
        call.w0 = records[i].w0;
        call.w4 = records[i].w4;
        call.w8 = records[i].w8;
        call.w16 = records[i].w12;
        call.statusLatch = 0;
        mrPackModeBAppendEntry(&call);
    }
}

typedef struct PackRecord5 {
    void *w0;
    s32 w4;
    s32 w8;
    s32 w12;
    void *w16;
} PackRecord5;

typedef struct PackCallWide {
    void *w0;
    s32 w4;
    s32 w8;
    s32 w12;
    void *w16;
    s32 index;
} PackCallWide;

/* Calls mrPackModeBAppendEntry for each PackRecord5, passing a PackCallWide built from it. */
void mrPackModeBAppendWideRecords(PackRecord5 *records, s32 count) {
    PackCallWide call;
    s32 i;

    mrPackClearStatusLatch();
    for (i = 0; i < count; i++) {
        call.index = i;
        call.w0 = records[i].w0;
        call.w4 = records[i].w4;
        call.w8 = records[i].w8;
        call.w12 = records[i].w12;
        call.w16 = records[i].w16;
        mrPackModeBAppendEntry(&call);
    }
}

void mrPackClearStates(void);

void sceneStateBlocksClear(void) {
    mrPackClearStates();
}

void mrPackTickStateA(void);

void sceneStateRelease(void) {
    mrPackTickStateA();
}

void mrPackStepCurrent(void);

void sceneStateDispatch(void) {
    mrPackStepCurrent();
}

void mrPackUpdateByState(void);
void mrPackCheckCurrentEntry(void);
void mrPackRefreshModeB(void);
void mrPackUpdateModeB(void);
void mrPackFinishCurrent(void);
void mrPackFlushCurrent(void);

/* Dispatches the pack update for mode 1..6. */
void mrPackDispatchMode(s32 mode) {
    switch (mode) {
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

typedef struct SlotTail {
    s32 field2C;
    s32 field30;
} SlotTail;

typedef struct SlotParam {
    s32 field00;
    s32 field04;
    s32 field08;
    s32 field0C;
    s32 field10;
    s32 field14;
    s32 field18;
    s32 field1C;
    s32 field20;
    s32 field24;
    s32 field28;
    SlotTail tail;
} SlotParam;

void slotSetWordB(s32 slot, s32 value);
void slotSetPairA(s32 slot, s32 a, s32 b);
void slotSetCounterPairs(s32 slot, s32 a, s32 b);
void slotSetPairB(s32 slot, s32 a, s32 b);
void slotSetWordE(s32 slot, s32 value);
void slotSetWordH(s32 slot, s32 value);
void slotSetWordMaskedF(s32 slot, s32 value);
void slotSetWordG(s32 slot, s32 value);
void slotSetStyleBytes(s32 slot, SlotTail *tail);
void drawObjectSetMode(s32 slot, s32 value);
void drawTableASetPairB(s32 slot, s32 a, s32 b);
void drawTableBSetPairA(s32 slot, s32 a, s32 b);
void drawTableBSetPairB(s32 slot, s32 a, s32 b);

void sceneSlotParamApply(s32 slotIndex, SlotParam *params) {
    SlotParam slotParams;
    SlotParam *rec;

    slotParams = *params;
    rec = &slotParams;
    switch (slotIndex) {
    case 1:
        slotSetWordB(0, rec->field00);
        slotSetPairA(0, rec->field04, rec->field08);
        slotSetCounterPairs(0, rec->field0C, rec->field10);
        slotSetPairB(0, rec->field14, rec->field18);
        slotSetWordE(0, rec->field1C);
        slotSetWordMaskedF(0, rec->field24);
        slotSetWordG(0, rec->field28);
        slotSetStyleBytes(0, &rec->tail);
        slotSetWordH(0, rec->field20);
        break;
    case 2:
        slotSetWordB(1, rec->field00);
        slotSetPairA(1, rec->field04, rec->field08);
        slotSetCounterPairs(1, rec->field0C, rec->field10);
        slotSetPairB(1, rec->field14, rec->field18);
        slotSetWordE(1, rec->field1C);
        slotSetWordMaskedF(1, rec->field24);
        slotSetWordG(1, rec->field28);
        slotSetStyleBytes(1, &rec->tail);
        slotSetWordH(1, rec->field20);
        break;
    case 3:
        slotSetWordB(2, rec->field00);
        slotSetPairA(2, rec->field04, rec->field08);
        slotSetCounterPairs(2, rec->field0C, rec->field10);
        slotSetPairB(2, rec->field14, rec->field18);
        slotSetWordE(2, rec->field1C);
        slotSetWordMaskedF(2, rec->field24);
        slotSetWordG(2, rec->field28);
        slotSetStyleBytes(2, &rec->tail);
        slotSetWordH(2, rec->field20);
        break;
    case 5:
        slotSetWordB(3, rec->field00);
        slotSetPairA(3, rec->field04, rec->field08);
        slotSetCounterPairs(3, rec->field0C, rec->field10);
        slotSetPairB(3, rec->field14, rec->field18);
        slotSetWordE(3, rec->field1C);
        slotSetWordMaskedF(3, rec->field24);
        slotSetWordG(3, rec->field28);
        slotSetStyleBytes(3, &rec->tail);
        slotSetWordH(3, rec->field20);
        break;
    case 6:
        drawObjectSetMode(0, rec->field00);
        drawTableASetPairB(0, rec->field04, rec->field08);
        drawTableBSetPairA(0, rec->field0C, rec->field10);
        drawTableBSetPairB(0, rec->field14, rec->field18);
        break;
    case 7:
        drawObjectSetMode(1, rec->field00);
        drawTableASetPairB(1, rec->field04, rec->field08);
        drawTableBSetPairA(1, rec->field0C, rec->field10);
        drawTableBSetPairB(1, rec->field14, rec->field18);
        break;
    case 8:
        drawObjectSetMode(2, rec->field00);
        drawTableASetPairB(2, rec->field04, rec->field08);
        drawTableBSetPairA(2, rec->field0C, rec->field10);
        drawTableBSetPairB(2, rec->field14, rec->field18);
        break;
    case 9:
        drawObjectSetMode(3, rec->field00);
        drawTableASetPairB(3, rec->field04, rec->field08);
        drawTableBSetPairA(3, rec->field0C, rec->field10);
        drawTableBSetPairB(3, rec->field14, rec->field18);
        break;
    }
}

void playbackModeSet(s8 value);

void sceneDataByteSet(s8 sceneByte) {
    playbackModeSet(sceneByte);
}

void slotSetDisplayModeAll(s8 value);

void sceneCellBytesSet(s8 cellByte) {
    slotSetDisplayModeAll(cellByte);
}

void counterSet(s32 value);

void counterSetNonNegative(s32 counterAmount) {
    counterSet((counterAmount < 0) ? 0 : counterAmount);
}

/* Sets or clears flag 0x2000 and stores bitOn in headWord. */
void vpadActionEntriesSet(s32 bitOn) {
    if (bitOn != 0) {
        gSceneState.sceneFlags |= 0x2000;
    } else {
        gSceneState.sceneFlags &= 0xDFFF;
    }
    gSceneState.headWord = bitOn;
}

/* Sets or clears flag 0x1. */
void vpadChannelsSetEnabled(s32 bitOn) {
    if (bitOn != 0) {
        gSceneState.sceneFlags |= 0x1;
        return;
    }
    gSceneState.sceneFlags &= 0xFFFE;
}



/* Sets or clears the 0x200/0x400/0x800 slot flag for mode 1..3; mode 4 sets or clears all three. */
void vpadSetSubMode(s32 mode, s32 bitOn) {
    if (mode == 4) {
        if (bitOn != 0) {
            gSceneState.sceneFlags |= 0xE00;
            return;
        }
        gSceneState.sceneFlags &= 0xF1FF;
        return;
    }
    if (mode == 1) {
        if (bitOn != 0) {
            gSceneState.sceneFlags |= 0x200;
            return;
        }
        gSceneState.sceneFlags &= 0xFDFF;
        return;
    }
    if (mode == 2) {
        if (bitOn != 0) {
            gSceneState.sceneFlags |= 0x400;
            return;
        }
        gSceneState.sceneFlags &= 0xFBFF;
        return;
    }
    if (mode == 3) {
        if (bitOn != 0) {
            gSceneState.sceneFlags |= 0x800;
            return;
        }
        gSceneState.sceneFlags &= 0xF7FF;
    }
}

void stateFlag1000Set(s32 bitOn)
{
    if (bitOn != 0)
    {
        gSceneState.sceneFlags |= 0x1000;
        return;
    }
    gSceneState.sceneFlags &= 0xEFFF;
}

void stateFlag0008Set(s32 bitOn)
{
    if (bitOn != 0)
    {
        gSceneState.sceneFlags |= 8;
        return;
    }
    gSceneState.sceneFlags &= 0xFFF7;
}

void stateFlag0010Set(s32 bitOn)
{
    if (bitOn != 0)
    {
        gSceneState.sceneFlags |= 0x10;
        return;
    }
    gSceneState.sceneFlags &= 0xFFEF;
}

void stateFlag0020Set(s32 bitOn)
{
    if (bitOn != 0)
    {
        gSceneState.sceneFlags |= 0x20;
        return;
    }
    gSceneState.sceneFlags &= 0xFFDF;
}

void effectPoolModeSet(s32 enable);

void stateFlag0040Set(s32 bitOn)
{
    if (bitOn != 0)
    {
        gSceneState.sceneFlags |= 0x40;
        return;
    }
    gSceneState.sceneFlags &= 0xFFBF;
    effectPoolModeSet(bitOn);
}

void stateFlag0080Set(s32 bitOn)
{
    if (bitOn != 0)
    {
        gSceneState.sceneFlags |= 0x80;
        return;
    }
    gSceneState.sceneFlags &= 0xFF7F;
}

/* Sets flag 0x100; clearing it also runs planeSlotsReset. */
void sceneSetFlagClearsPlanes(s32 bitOn) {
    if (bitOn != 0) {
        gSceneState.sceneFlags |= 0x100;
        return;
    }
    gSceneState.sceneFlags &= 0xFEFF;
    planeSlotsReset();
}

void slotUsedFlagSet(s32 index, s32 value);

void sceneIndexFlagSet(s32 slotNumber) {
    slotUsedFlagSet(slotNumber, 1);
}

void sceneRecordFlagWordSet(s32 index, s32 value);

void sceneRecordFlagSet(s32 recordNumber) {
    sceneRecordFlagWordSet(recordNumber, 1);
}

/* Clears the 32 slot-used flags and the two record flag words. */
void sceneFlagsClearSlots(void) {
    s32 i;

    for (i = 0; i < 32; i++) {
        slotUsedFlagSet(i, 0);
    }
    sceneRecordFlagWordSet(0, 0);
    sceneRecordFlagWordSet(1, 0);
}

void sceneStatusFlagIsOne(void);

void scenePollStatus(void) {
    sceneStatusFlagIsOne();
}

/* Copies a SceneWordQuad from source into quadPair[0] (mode 0) or quadPair[1] (mode 1). */
void sceneQuadPairSet(s32 mode, SceneWordQuad *source) {
    SceneWordQuad srcQuad;

    srcQuad = *source;
    if (mode == 0) {
        gSceneState.quadPair[0].word0 = srcQuad.word0;
        gSceneState.quadPair[0].word1 = srcQuad.word1;
        gSceneState.quadPair[0].word2 = srcQuad.word2;
        gSceneState.quadPair[0].word3 = srcQuad.word3;
    } else if (mode == 1) {
        gSceneState.quadPair[1].word0 = srcQuad.word0;
        gSceneState.quadPair[1].word1 = srcQuad.word1;
        gSceneState.quadPair[1].word2 = srcQuad.word2;
        gSceneState.quadPair[1].word3 = srcQuad.word3;
    }
}

/* The scene and slot menu block: tu357 reads it as SceneState, tu359 as SlotMenuState with its plane records
   (gSlotMenuPlanes, gSlotLabelPlane) and the level table (gSlotLevelTable) inside. */
unsigned char D_005C1240[0xE60];

const s32 gSlotSparkOffsets[18] = {
    -2, 0, -1, -1,
    0, -2, 1, -1,
    2, 0, 1, 1,
    0, 2, -1, 1,
    0, 0,
};
