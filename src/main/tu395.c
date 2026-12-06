#include "common.h"
#include "main/xgl_render.h"
#include "main/pad_data.h"
#include "main/tu374.h"

typedef struct Block72 {
    unsigned char bytes[72];
} Block72;

typedef struct Ring440 {
    s32 headerWord;
    s32 *table;
    s32 reserved08;
    u8 mode;
    u8 count;
    s16 pad_0E;
    s16 x;
    s16 y;
    s16 w;
    s16 h;
    s16 pad_18;
    s16 z;
    s16 last;
    s16 pad_1E;
} Ring440;

typedef struct EsSlotRecord {
    const char *name;
    s32 maxHp;
    s32 hp;
    s32 maxEp;
    s32 ep;
    s32 atk;
    s32 def;
    s32 pad_1C;
    s32 pad_20;
    s32 pad_24;
    s32 flag;
    s32 pad_2C;
    s32 pad_30;
    s32 pad_34;
    s32 pad_38;
    s32 pad_3C;
} EsSlotRecord;

extern s32 gEventViewerState;
extern void (*gRenderCallback)(void);
extern void xglRenderClearFrame(void);
extern s32 gEventViewerEsSlots[];
extern Ring440 gEventViewerRing;
extern s16 D_00602460[];
extern s32 gEventViewerEntry[];
extern s32 D_00602468[];
extern const char *eventViewerEsNames[];
extern s32 D_00403BB8[];
extern s32 D_00403BC8[];
extern Block72 D_00403FB8;
extern s32 D_00550F98[];
extern s32 gEventViewerMenuRow;
extern s32 D_005514E4[1];
extern s32 D_005514E8;
extern s32 D_005514EC;
extern s32 D_005514F0;
extern s32 gEventViewerSlotIndex;
extern s32 eventViewerTestFrame(void);
extern void sceneEnter(void);
extern void packAppendCallsModeA(s32 *p, s32 n);
extern void sceneSlotRecordApply(s32 n, s32 *p);
extern void planeRingSetup(s32 *p);
extern void valueTableStorePrefix(s32 value);
extern void planeRingSetFlag0001(s32 n);
extern void planeRingSetFlagGroup(s32 a, s32 b);
extern void planeRingSetFlag0002(s32 n);
extern void planeRingSetFlag0008(s32 n);
extern void planeRingSetFlag0020(s32 n);
extern void planeRingSetFlag0040(s32 n);
extern void planeRingSetFlag0080(s32 n);
extern void cursorReset(void);
extern void mainSequenceStart(void);
extern void publishedCountSet(s32 count);
extern void stateResetSystems(void);

typedef struct EsSlotTable {
    EsSlotRecord slots[4];
} EsSlotTable;

#define gEsSlots (((EsSlotTable *) gEventViewerEsSlots)->slots)

/* Test setup of the battle screen: clears the frame, sets the test stats of the four E.S. slots (names
 * from eventViewerEsNames), sets up the party tables and the planes, then installs eventViewerTestFrame as the render
 * callback. */
s32 eventViewerTestSetup(void) {
    xglRenderClearFrame();
    gEnvFlags.color.red = 80;
    gEnvFlags.color.green = 80;
    gEnvFlags.color.blue = 80;
    gEnvFlags.color.alpha = 0;
    D_005514E4[0] = 1;
    gEventViewerState = 0;
    D_005514EC = 0;
    D_005514F0 = 0;
    D_005514E8 = 1;
    gEsSlots[0].name = eventViewerEsNames[0];
    gEsSlots[0].maxHp = 99999;
    gEsSlots[0].hp = 99999;
    gEsSlots[0].maxEp = 999;
    gEsSlots[0].ep = 999;
    gEsSlots[0].atk = 50;
    gEsSlots[0].def = 100;
    gEsSlots[1].name = eventViewerEsNames[1];
    gEsSlots[1].maxHp = 9999;
    gEsSlots[1].hp = 99999;
    gEsSlots[1].maxEp = 99;
    gEsSlots[1].ep = 999;
    gEsSlots[1].atk = 170;
    gEsSlots[1].def = 200;
    gEsSlots[2].name = eventViewerEsNames[2];
    gEsSlots[2].maxHp = 999;
    gEsSlots[2].hp = 99999;
    gEsSlots[2].maxEp = 9;
    gEsSlots[2].ep = 999;
    gEsSlots[2].atk = 270;
    gEsSlots[2].def = 300;
    gEsSlots[2].flag = 1;
    gEsSlots[3].name = eventViewerEsNames[3];
    gEsSlots[3].maxHp = 99999;
    gEsSlots[3].hp = 99999;
    gEsSlots[3].maxEp = 999;
    gEsSlots[3].ep = 999;
    gEsSlots[3].atk = 30;
    gEsSlots[3].def = 100;
    sceneEnter();
    packAppendCallsModeA(D_00403BC8, 7);
    valueTableStorePrefix(D_00403BB8[0]);
    sceneSlotRecordApply(1, gEventViewerEsSlots);
    sceneSlotRecordApply(2, gEventViewerEsSlots + 16);
    sceneSlotRecordApply(3, gEventViewerEsSlots + 32);
    sceneSlotRecordApply(5, gEventViewerEsSlots + 48);
    planeRingSetFlag0001(1);
    planeRingSetFlagGroup(4, 1);
    planeRingSetFlagGroup(5, 1);
    planeRingSetFlag0002(1);
    planeRingSetFlag0008(1);
    planeRingSetFlag0020(1);
    planeRingSetFlag0040(1);
    planeRingSetFlag0080(1);
    publishedCountSet(13);
    gEventViewerSlotIndex = 1;
    gEventViewerRing.x = 29144;
    gEventViewerRing.table = D_00550F98;
    gEventViewerRing.y = 30776;
    gEventViewerRing.w = 1600;
    gEventViewerRing.h = 800;
    gEventViewerRing.mode = 2;
    gEventViewerRing.count = 10;
    gEventViewerRing.z = 100;
    gEventViewerRing.last = 0;
    D_00602460[0] = 29144;
    D_00602460[1] = 29656;
    D_00602460[2] = 29400;
    D_00602460[3] = -32680;
    D_00602468[0] = 500;
    D_00602468[1] = 999;
    gEventViewerMenuRow = 0;
    planeRingSetup(D_00602468);
    {
        Block72 *dstBlock = (Block72 *) gEventViewerEntry;
        *dstBlock = D_00403FB8;
    }
    stateResetSystems();
    cursorReset();
    mainSequenceStart();
    gRenderCallback = eventViewerTestFrame;
    return 0;
}

extern void (*gGameLoopCallbacks[])(void);
extern void mainCallbackHookClear(void);
extern void xglRenderIoBegin(void);
extern void eventViewerTestOpen(void);

/* Exit step of the battle test: clears the game-loop hooks and the frame. The state gEventViewerState selects
 * the next step: 1 reopens eventViewerTestOpen, 2 finishes the test (returns 1). */
s32 eventViewerTestExit(void) {
    s32 isExitRequested;

    isExitRequested = 0;
    gGameLoopCallbacks[0] = 0;
    mainCallbackHookClear();
    xglRenderClearFrame();
    gEnvFlags.color.red = 0;
    gEnvFlags.color.green = 0;
    gEnvFlags.color.blue = 0;
    gEnvFlags.color.alpha = 0;
    xglRenderIoBegin();
    switch (gEventViewerState) {
    case 0:
        break;
    case 1:
        gRenderCallback = eventViewerTestOpen;
        break;
    case 2:
        isExitRequested = 1;
        break;
    }
    return isExitRequested;
}

s32 eventViewerTestFrame(void);

extern s32 D_00550F8C;
extern s32 D_00550F90;
extern s32 D_00602470[];
extern s32 D_00602478[];
extern s32 D_00403C70[];
extern s32 D_00403CD0[];
extern s32 padCirclePressedAlone(s32 button);
extern s32 seVoiceIsEnabled(void);
extern void seVoiceAdvanceText(void);
extern s32 mrPackGetCurrentField(void);
extern void mrPackStepCurrent(s32 step);
extern void mrPackFlushCurrent(void);
extern void mrPackFinishCurrent(void);
extern void packDispatchUpdate(s32 n);
extern void packAppendCallsModeB(s32 *dst, s32 n);
extern void packSetModeAndArm(s32 n);
extern void seVoiceTextStart(s32 a, s32 b, s32 c);
extern void drawPlaneBlockInit(void);
extern void drawSceneLayoutSetText(s32 text);
extern void drawSetFlagB(s32 flag);
extern void entrySetCodeAndFlush(s32 mode);
extern void entryCommitStep(void);
extern void mainActorPrepare(void);
extern void mainSelectEntry(s32 *entry);
extern void njStateBindEntry(s32 *entry);
extern void slotEntryClear(s32 slot, s32 kind);
extern void recordListFlush(s32 *records, s32 count);
extern void *memset(void *dst, s32 value, u32 size);
extern s32 mainReadPackCurrentField(void);
extern void slotUsedFlagsClearAll(void);
extern void slotMarkUsed(s32 usedSlotId);
extern void mainFrameUpdate(void);
extern void seVoiceBankSetOrigin(SeVoiceOrigin origin);
extern void seVoiceCounterNoop(void);
void eventViewerTestInput(void);

/* Per-frame step of the battle test: runs the input step, reads the current pack field, refreshes the
 * ES slot tables and the voice origin, then switches to eventViewerTestExit when gEventViewerState is set. */
s32 eventViewerTestFrame(void) {
    SeVoiceOrigin voiceOrigin;
    s32 packField;
    f32 originY;

    originY = 200.0f;
    eventViewerTestInput();
    packField = mainReadPackCurrentField();
    if (packField == 1) {
        D_00602468[3] = packField;
        D_00602468[5] = D_00403C70[0];
        D_00602468[6] = 100;
        D_00602468[45] = D_00403C70[6];
        D_00602468[46] = D_00403C70[8];
    }
    planeRingSetup(D_00602468);
    packAppendCallsModeA(D_00403BC8, 7);
    sceneSlotRecordApply(1, gEventViewerEsSlots);
    sceneSlotRecordApply(2, gEventViewerEsSlots + 16);
    sceneSlotRecordApply(3, gEventViewerEsSlots + 32);
    sceneSlotRecordApply(5, gEventViewerEsSlots + 48);
    slotUsedFlagsClearAll();
    slotMarkUsed(gEventViewerSlotIndex);
    mainFrameUpdate();
    voiceOrigin.x = 100.0f;
    voiceOrigin.y = originY;
    seVoiceBankSetOrigin(voiceOrigin);
    seVoiceCounterNoop();
    if (gEventViewerState != 0) {
        gRenderCallback = eventViewerTestExit;
    }
    return 0;
}

/* Input step of the battle test: the D-pad moves the menu row (gEventViewerMenuRow) and the slot (gEventViewerSlotIndex),
 * circle runs the action of the current pack field, and the other buttons clear, reset or flush. */
void eventViewerTestInput(void) {
    s32 packetWords[4];
    s32 packetBytes;
    PadRecord *port0Pad;

    if ((PadData[0].held & PAD_L1) != 0 && (PadData[0].held & PAD_L2) != 0 &&
        (PadData[0].heldAndPressed & 0x90A) == 0x90A) {
        gEventViewerState = 2;
    }
    if ((PadData[0].repeated & PAD_UP) != 0) {
        packDispatchUpdate(1);
        gEventViewerMenuRow = gEventViewerMenuRow - 1;
        if (gEventViewerMenuRow < 0) {
            gEventViewerMenuRow = 0;
        }
    } else if ((PadData[0].repeated & PAD_DOWN) != 0) {
        packDispatchUpdate(2);
        gEventViewerMenuRow = gEventViewerMenuRow + 1;
        if (gEventViewerMenuRow >= 4) {
            gEventViewerMenuRow = 3;
        }
    }
    if ((PadData[0].repeated & PAD_LEFT) != 0) {
        gEventViewerSlotIndex = gEventViewerSlotIndex - 1;
        if (gEventViewerSlotIndex < 0) {
            gEventViewerSlotIndex = 0;
        }
        packDispatchUpdate(4);
    } else if ((PadData[0].repeated & PAD_RIGHT) != 0) {
        gEventViewerSlotIndex = gEventViewerSlotIndex + 1;
        if (gEventViewerSlotIndex >= 11) {
            gEventViewerSlotIndex = 10;
        }
        packDispatchUpdate(3);
    }
    if (padCirclePressedAlone(PAD_CIRCLE) != 0) {
        if (seVoiceIsEnabled() != 0) {
            seVoiceAdvanceText();
        } else {
            switch (mrPackGetCurrentField()) {
            case 1:
                packAppendCallsModeB(D_00403C70, 3);
                packSetModeAndArm(1);
                mrPackStepCurrent(0);
                D_00602478[0] = 1;
                break;
            case 2:
                packAppendCallsModeB(D_00403C70, 3);
                packSetModeAndArm(5);
                mrPackStepCurrent(1);
                break;
            case 3:
                packAppendCallsModeB(D_00403CD0, 31);
                packSetModeAndArm(2);
                mrPackStepCurrent(2);
                break;
            case 4:
                packAppendCallsModeB(D_00403C70, 3);
                packSetModeAndArm(3);
                break;
            case 5:
                mainSelectEntry(gEventViewerEntry);
                packSetModeAndArm(7);
                break;
            case 6:
                njStateBindEntry(gEventViewerEntry);
                packSetModeAndArm(7);
                break;
            case 7:
                packAppendCallsModeB(D_00403C70, 3);
                packSetModeAndArm(6);
                break;
            }
        }
    }
    if (padCirclePressedAlone(PAD_CROSS) != 0) {
        mainActorPrepare();
        D_00602470[0] = 0;
    }
    if (padCirclePressedAlone(PAD_TRIANGLE) != 0) {
        seVoiceTextStart(-1, 150, D_00550F8C);
        drawPlaneBlockInit();
        drawSceneLayoutSetText(D_00550F90);
        drawSetFlagB(0);
        entrySetCodeAndFlush(2);
    }
    if (padCirclePressedAlone(PAD_SQUARE) != 0) {
        drawPlaneBlockInit();
        entryCommitStep();
    }
    if (padCirclePressedAlone(PAD_START) != 0) {
        gEventViewerState = 1;
    }
    port0Pad = PadData;
    if ((port0Pad->pressed & PAD_R2) != 0) {
        slotEntryClear(gEventViewerSlotIndex, 4);
    }
    if ((port0Pad->pressed & PAD_L2) != 0) {
        valueTableStorePrefix(D_00403BB8[0]);
        stateResetSystems();
    }
    if ((port0Pad->pressed & PAD_L1) != 0) {
        packetBytes = 16;
        memset(packetWords, 0, packetBytes);
        packetWords[0] = 132;
        packetWords[1] = packetBytes;
        packetWords[2] = 13;
        recordListFlush(packetWords, 3);
    }
    if ((port0Pad->groupRepeated & PAD_SQUARE) != 0) {
        mrPackFlushCurrent();
    }
    if ((port0Pad->groupRepeated & PAD_CIRCLE) != 0) {
        mrPackFinishCurrent();
    }
}
