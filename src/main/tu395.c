#include "common.h"
#include "main/xgl_render.h"
#include "main/pad_data.h"
#include "main/tu374.h"

typedef struct Block72 {
    s32 words[18];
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
static s32 gEventViewerEsSlots[64];
static Ring440 gEventViewerRing;
static s16 D_00602460[4];
static s32 gEventViewerEntry[18];
static s32 D_00602468[2];
extern const char *eventViewerEsNames[];
extern s32 D_00403BB8[];
extern s32 D_00403BC8[];
extern Block72 D_00403FB8;
extern s32 D_00550F98[];
extern s32 gEventViewerMenuRow;
static s32 D_005514E8;
static s32 D_005514EC;
static s32 D_005514F0;
static s32 gEventViewerSlotIndex;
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
    extern s32 D_005514E4[1];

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
static s32 D_00602470[2];
static s32 D_00602478[44];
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

extern const char D_0053DE40[];
extern const char D_0053DE58[];
extern const char D_0053DE68[];
extern const char D_0053DE78[];
extern const char D_0053DE88[];
extern const char D_0053DEA0[];
extern const char D_0053DEA8[];
extern const char D_0053DEC0[];
extern const char D_0053DEC8[];
extern const char D_0053DEE0[];
extern const char D_0053DEF0[];
extern const char D_0053DF20[];
extern const char D_0053DF30[];
extern const char D_0053DF58[];
extern const char D_0053DF68[];
extern const char D_0053DF90[];
extern const char D_0053DFA0[];
extern const char D_0053DFB8[];
extern const char D_0053DFC0[];
extern const char D_0053DFD0[];
extern const char D_0053DFD8[];
extern const char D_0053DFE8[];
extern const char D_0053DFF0[];
extern const char D_0053E000[];
extern const char D_0053E008[];
extern const char D_0053E018[];
extern const char D_0053E020[];
extern const char D_0053E028[];
extern const char D_0053E030[];
extern const char D_0053E038[];
extern const char D_0053E040[];
extern const char D_0053E048[];
extern const char D_0053E050[];
extern const char D_0053E058[];
extern const char D_0053E060[];
extern const char D_0053E068[];
extern const char D_0053E070[];
extern const char D_0053E078[];
extern const char D_0053E080[];
extern const char D_0053E088[];
extern const char D_0053E090[];
extern const char D_0053E098[];
extern const char D_0053E0A0[];
extern const char D_0053E0A8[];
extern const char D_0053E0B0[];
extern const char D_0053E0B8[];
extern const char D_0053E0C0[];
extern const char D_0053E0C8[];
extern const char D_0053E0D0[];
extern const char D_0053E0D8[];
extern const char D_0053E0E0[];
extern const char D_0053E0E8[];
extern const char D_0053E0F0[];
extern const char D_0053E0F8[];
extern const char D_0053E100[];
extern const char D_0053E108[];
extern const char D_0053E110[];
extern const char D_0053E118[];
extern const char D_0053E128[];
extern const char D_0053E138[];
extern const char D_0053E148[];
extern const char D_0053E158[];
extern const char D_0053E160[];
extern const char D_0053E168[];
extern const char D_0053E170[];
extern const char D_0053E178[];
extern const char D_0053E180[];

const char *eventViewerEsNames[6] = { D_0053DE78, D_0053DE68, D_0053DE58, D_0053DE78, D_0053DE40, 0 };

s32 D_00403B88[12] = {
    16, 16, 16, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

s32 D_00403BB8[4] = {
    (s32) D_00403B88, 0, 0, 0,
};

s32 D_00403BC8[42] = {
    (s32) D_0053DFB8, (s32) D_0053DFA0, 0, 0, 1, 1,
    (s32) D_0053DF90, (s32) D_0053DF68, 0, 0, 1, 2,
    (s32) D_0053DF58, (s32) D_0053DF30, 0, 0, 1, 3,
    (s32) D_0053DF20, (s32) D_0053DEF0, 0, 0, 1, 4,
    (s32) D_0053DEE0, (s32) D_0053DEC8, 0, 0, 1, 5,
    (s32) D_0053DEC0, (s32) D_0053DEA8, 0, 0, 1, 6,
    (s32) D_0053DEA0, (s32) D_0053DE88, 0, 0, 1, 7,
};

s32 D_00403C70[24] = {
    (s32) D_0053E018, (s32) D_0053E008, 100, 1, 10, 0,
    (s32) D_0053E000, (s32) D_0053DFF0, 200, 1, 11, 0,
    (s32) D_0053DFE8, (s32) D_0053DFD8, 300, 0, 12, 0,
    (s32) D_0053DFD0, (s32) D_0053DFC0, 0, 0, 13, 0,
};

s32 D_00403CD0[186] = {
    (s32) D_0053E110, (s32) D_0053E008, 10, 1, 100, 0,
    (s32) D_0053E108, (s32) D_0053DFF0, 20, 1, 101, 0,
    (s32) D_0053E100, (s32) D_0053DFD8, 30, 0, 102, 0,
    (s32) D_0053E0F8, (s32) D_0053E008, 10, 1, 103, 0,
    (s32) D_0053E0F0, (s32) D_0053DFF0, 20, 1, 104, 0,
    (s32) D_0053E0E8, (s32) D_0053DFD8, 30, 0, 105, 0,
    (s32) D_0053E0E0, (s32) D_0053E008, 10, 1, 106, 0,
    (s32) D_0053E0D8, (s32) D_0053DFF0, 20, 1, 107, 0,
    (s32) D_0053E0D0, (s32) D_0053DFD8, 30, 0, 108, 0,
    (s32) D_0053E0C8, (s32) D_0053E008, 10, 1, 109, 0,
    (s32) D_0053E0C0, (s32) D_0053DFF0, 20, 1, 110, 0,
    (s32) D_0053E0B8, (s32) D_0053DFD8, 30, 0, 111, 0,
    (s32) D_0053E0B0, (s32) D_0053E008, 10, 1, 112, 0,
    (s32) D_0053E0A8, (s32) D_0053DFF0, 20, 1, 113, 0,
    (s32) D_0053E0A0, (s32) D_0053DFD8, 30, 0, 114, 0,
    (s32) D_0053E098, (s32) D_0053E008, 10, 1, 115, 0,
    (s32) D_0053E090, (s32) D_0053DFF0, 20, 1, 116, 0,
    (s32) D_0053E088, (s32) D_0053DFD8, 30, 0, 117, 0,
    (s32) D_0053E080, (s32) D_0053E008, 10, 1, 118, 0,
    (s32) D_0053E078, (s32) D_0053DFF0, 20, 1, 119, 0,
    (s32) D_0053E070, (s32) D_0053DFD8, 30, 0, 120, 0,
    (s32) D_0053E068, (s32) D_0053E008, 10, 1, 121, 0,
    (s32) D_0053E060, (s32) D_0053DFF0, 20, 1, 122, 0,
    (s32) D_0053E058, (s32) D_0053DFD8, 30, 0, 123, 0,
    (s32) D_0053E050, (s32) D_0053E008, 10, 1, 124, 0,
    (s32) D_0053E048, (s32) D_0053DFF0, 20, 1, 125, 0,
    (s32) D_0053E040, (s32) D_0053DFD8, 30, 0, 126, 0,
    (s32) D_0053E038, (s32) D_0053E008, 10, 1, 127, 0,
    (s32) D_0053E030, (s32) D_0053DFF0, 20, 1, 128, 0,
    (s32) D_0053E028, (s32) D_0053DFD8, 30, 0, 129, 0,
    (s32) D_0053E020, (s32) D_0053DFC0, 0, 0, 130, 0,
};

Block72 D_00403FB8 = {
    {
        (s32) D_0053E180, (s32) D_0053E178, (s32) D_0053E170, (s32) D_0053E168, (s32) D_0053E160, (s32) D_0053E158,
        (s32) D_0053E148, (s32) D_0053E138, (s32) D_0053E128, (s32) D_0053E118, 0, 0,
        0, 0, 0, 0, 0, 0,
    }
};

s32 gEventViewerState = 0;
s32 D_00550F8C = (s32) (D_0053E180 + 8);
s32 D_00550F90 = (s32) (D_0053E180 + 0x50);
s32 gEventViewerMenuRow = 0;
s32 D_00550F98[2] = { 0x5045, 1 };

/* .bss/.sbss, autobss: the uninitialized data of this file, in address order. */
s32 D_005514E4;
static s32 D_005514E8;
static s32 D_005514EC;
static s32 D_005514F0;
static s32 gEventViewerSlotIndex;
static s32 gEventViewerEsSlots[64];
static Ring440 gEventViewerRing;
static s16 D_00602460[4];
static s32 D_00602468[2];
static s32 D_00602470[2];
static s32 D_00602478[44];
static s32 gEventViewerEntry[18];
